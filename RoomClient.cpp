#include "RoomClient.h"
#include <QtNetwork>

static constexpr quint16 DiscoveryPort = 45820;
static constexpr int OfflineAfterMs = 6000;    // 6 秒沒消息 → 顯示離線
static constexpr int RemoveAfterMs  = 60000;   // 1 分鐘沒消息 → 從房間移除
static constexpr int HostLostMs     = 8000;    // 組員 8 秒沒收到房主消息 → 當作房間關閉
static constexpr int MaxFindTries   = 8;       // 找房間最多廣播 8 次（約 4 秒）

static qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

static void send(QTcpSocket *socket, const QJsonObject &msg) {
    if (socket && socket->state() == QAbstractSocket::ConnectedState)
        socket->write(QJsonDocument(msg).toJson(QJsonDocument::Compact) + '\n');
}

// 讀出收到的每一行，轉成 JSON 交給 handler
template <class Handler>
static void readLines(QTcpSocket *socket, Handler handler) {
    while (socket->canReadLine()) {
        const QJsonDocument doc = QJsonDocument::fromJson(socket->readLine().trimmed());
        if (doc.isObject()) handler(doc.object());
    }
}

// 關閉連線並刪除
template <class Socket>
static void discard(QObject *owner, Socket *&socket) {
    if (!socket) return;
    socket->disconnect(owner);
    socket->close();
    socket->deleteLater();
    socket = nullptr;
}

static QJsonObject toJson(const Member &m) {
    return {{"id", m.id}, {"name", m.name}, {"s", m.state}, {"task", m.task}, {"rem", m.remaining}, {"on", m.online}};
}

static Member fromJson(const QJsonObject &o) {
    return {o["id"].toString(), o["name"].toString().left(16), o["s"].toString("idle"),
            o["task"].toString().left(40), o["rem"].toInt(), o["on"].toBool(true)};
}

RoomClient::RoomClient(QObject *parent) : QObject(parent) {
    m_tick = new QTimer(this);
    m_tick->setInterval(1000);
    connect(m_tick, &QTimer::timeout, this, &RoomClient::everySecond);
    m_findTimer = new QTimer(this);
    m_findTimer->setInterval(500);
    connect(m_findTimer, &QTimer::timeout, this, &RoomClient::sendFindQuery);
}

QList<Member> RoomClient::sortedMembers() const {
    auto rank = [this](const Member &m) {
        if (m.id == m_me.id) return 0;
        if (!m.online) return 5;
        if (m.state == "over") return 1;
        if (m.state == "focus") return 2;
        return m.state == "pause" || m.state == "break" ? 3 : 4;
    };
    QList<Member> list = m_members;
    std::stable_sort(list.begin(), list.end(), [&](const Member &a, const Member &b) { return rank(a) < rank(b); });
    return list;
}

// ============================ 共用 ============================

void RoomClient::start(const QString &code, const QString &name) {
    cleanup();
    m_code = code;
    m_me.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_me.name = name;
    m_udp = new QUdpSocket(this);
}

void RoomClient::cleanup() {
    m_tick->stop();
    m_findTimer->stop();
    for (Member &m : m_members) discard(this, m.socket);
    discard(this, m_server);
    discard(this, m_udp);
    discard(this, m_host);
    m_members.clear();
    m_role = None;
    m_code.clear();
}

void RoomClient::leave() {
    if (m_role == Host) {
        for (const Member &m : m_members)
            if (m.socket) { send(m.socket, {{"t", "closed"}}); m.socket->flush(); }
    } else if (m_role == Guest) {
        send(m_host, {{"t", "bye"}});
        m_host->flush();
    }
    cleanup();
}

void RoomClient::setMyState(const QString &state, const QString &task, int remaining) {
    m_me.state = state;
    m_me.task = task;
    m_me.remaining = remaining;
    if (m_role == Host) {
        m_members[0] = m_me;                       // 房主永遠是第一個加入的
    } else if (m_role == Guest) {
        QJsonObject msg = toJson(m_me);            // 每秒送一次，同時也表示「我還在」
        msg["t"] = "state";
        send(m_host, msg);
    }
}

void RoomClient::poke(const QString &targetId) {
    if (m_role == Host) deliverPoke(targetId, m_me.name);
    else                send(m_host, {{"t", "poke"}, {"to", targetId}});
}

void RoomClient::everySecond() {
    const qint64 now = nowMs();
    if (m_role == Guest) {
        if (now - m_lastFromHost > HostLostMs) { cleanup(); emit roomClosed(); }
        return;
    }
    // 房主：標記離線、移除太久沒回來的人，再把名單傳給大家
    const QList<Member> list = m_members;          // 移除時會改到 m_members，所以用副本跑迴圈
    for (int i = 1; i < list.size(); ++i)
        m_members[i].online = (now - list[i].lastSeen < OfflineAfterMs);
    for (const Member &m : list)
        if (m.socket && now - m.lastSeen > RemoveAfterMs) m.socket->abort();   // 會觸發 dropGuest
    broadcastMembers();
}

// ============================ 房主 ============================

void RoomClient::createRoom(const QString &code, const QString &name) {
    start(code, name);
    m_server = new QTcpServer(this);
    // 伺服器用 0 = 讓系統挑一個空的連接埠；廣播埠允許共用，同一台電腦才能開好幾個房間測試
    if (!m_server->listen(QHostAddress::AnyIPv4, 0) ||
        !m_udp->bind(QHostAddress::AnyIPv4, DiscoveryPort, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint))
        return fail("roomErrNet");
    connect(m_server, &QTcpServer::newConnection, this, &RoomClient::acceptGuests);
    connect(m_udp, &QUdpSocket::readyRead, this, &RoomClient::answerFindQuery);

    m_role = Host;
    m_members = {m_me};
    m_tick->start();
    emit joined();
    emit membersChanged();
}

// 收到「FOCUS1?4821」→ 代碼一樣就回覆「FOCUS1!4821:連接埠」
void RoomClient::answerFindQuery() {
    while (m_udp && m_udp->hasPendingDatagrams()) {
        const QNetworkDatagram d = m_udp->receiveDatagram();
        if (d.data() == "FOCUS1?" + m_code.toUtf8())
            m_udp->writeDatagram("FOCUS1!" + m_code.toUtf8() + ":" + QByteArray::number(m_server->serverPort()),
                                 d.senderAddress(), quint16(d.senderPort()));
    }
}

void RoomClient::acceptGuests() {
    while (QTcpSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
            readLines(socket, [&](const QJsonObject &msg) { handleFromGuest(socket, msg); });
        });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] { dropGuest(socket); });
    }
}

void RoomClient::handleFromGuest(QTcpSocket *socket, const QJsonObject &msg) {
    const QString type = msg["t"].toString();
    for (Member &m : m_members) {
        if (m.socket != socket) continue;
        m.lastSeen = nowMs();
        if (type == "state") {
            const Member now = fromJson(msg);
            m.state = now.state;
            m.task = now.task;
            m.remaining = now.remaining;
            m.online = true;
        } else if (type == "poke") {
            deliverPoke(msg["to"].toString(), m.name);
        } else if (type == "bye") {
            socket->disconnectFromHost();
        }
        return;
    }
    if (type != "hello") return;

    // 新組員報到
    if (m_members.size() >= MaxMembers) {
        send(socket, {{"t", "full"}});
        socket->disconnectFromHost();
        return;
    }
    Member m = fromJson(msg);
    m.socket = socket;
    m.lastSeen = nowMs();
    m_members << m;
    send(socket, {{"t", "welcome"}});
    broadcastMembers();
}

void RoomClient::dropGuest(QTcpSocket *socket) {
    socket->deleteLater();
    m_members.removeIf([socket](const Member &m) { return m.socket == socket; });
    broadcastMembers();
}

void RoomClient::deliverPoke(const QString &to, const QString &fromName) {
    if (to == m_me.id) emit poked(fromName);
    for (const Member &m : m_members)
        if (m.id == to) send(m.socket, {{"t", "poke"}, {"from", fromName}});
}

void RoomClient::broadcastMembers() {
    QJsonArray list;
    for (const Member &m : m_members) list << toJson(m);
    for (const Member &m : m_members) send(m.socket, {{"t", "members"}, {"list", list}});
    emit membersChanged();
}

// ============================ 組員 ============================

void RoomClient::joinRoom(const QString &code, const QString &name) {
    start(code, name);
    m_udp->bind(QHostAddress::AnyIPv4, 0);
    connect(m_udp, &QUdpSocket::readyRead, this, &RoomClient::readFindReply);
    m_findTries = 0;
    m_findTimer->start();
    sendFindQuery();
}

// 對所有網路介面廣播「誰是這個代碼的房間？」，也問本機（同一台電腦測試用）
void RoomClient::sendFindQuery() {
    if (++m_findTries > MaxFindTries) return fail("roomErrNotFound");

    QList<QHostAddress> targets = {QHostAddress::Broadcast, QHostAddress::LocalHost};
    for (const QNetworkInterface &net : QNetworkInterface::allInterfaces())
        if (net.flags().testFlags(QNetworkInterface::IsUp | QNetworkInterface::CanBroadcast))
            for (const QNetworkAddressEntry &entry : net.addressEntries())
                if (!entry.broadcast().isNull()) targets << entry.broadcast();
    for (const QHostAddress &to : targets)
        m_udp->writeDatagram("FOCUS1?" + m_code.toUtf8(), to, DiscoveryPort);
}

void RoomClient::readFindReply() {
    const QByteArray prefix = "FOCUS1!" + m_code.toUtf8() + ":";
    while (m_udp && m_udp->hasPendingDatagrams()) {
        const QNetworkDatagram d = m_udp->receiveDatagram();
        const quint16 port = d.data().startsWith(prefix) ? d.data().mid(prefix.size()).toUShort() : 0;
        if (port == 0) continue;
        m_findTimer->stop();
        discard(this, m_udp);
        connectToHost(d.senderAddress(), port);
    }
}

void RoomClient::connectToHost(const QHostAddress &addr, quint16 port) {
    m_host = new QTcpSocket(this);
    connect(m_host, &QTcpSocket::connected, this, [this] {
        QJsonObject msg = toJson(m_me);
        msg["t"] = "hello";
        send(m_host, msg);
    });
    connect(m_host, &QTcpSocket::readyRead, this, [this] {
        readLines(m_host, [this](const QJsonObject &msg) { handleFromHost(msg); });
    });
    // 連不上或斷線：已經在房間裡 → 房間關閉；還在加入 → 加入失敗
    connect(m_host, &QTcpSocket::errorOccurred, this, [this] {
        if (m_role == Guest) { cleanup(); emit roomClosed(); }
        else fail("roomErrNet");
    });
    m_host->connectToHost(addr, port);
}

void RoomClient::handleFromHost(const QJsonObject &msg) {
    const QString type = msg["t"].toString();
    m_lastFromHost = nowMs();
    if (type == "welcome") {
        m_role = Guest;
        m_tick->start();
        setMyState(m_me.state, m_me.task, m_me.remaining);   // 馬上讓大家看到我的狀態
        emit joined();
    } else if (type == "full") {
        fail("roomErrFull");
    } else if (type == "members") {
        m_members.clear();
        for (const QJsonValue &v : msg["list"].toArray()) m_members << fromJson(v.toObject());
        emit membersChanged();
    } else if (type == "poke") {
        emit poked(msg["from"].toString());
    } else if (type == "closed") {
        cleanup();
        emit roomClosed();
    }
}
