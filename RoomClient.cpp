#include "RoomClient.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QJsonDocument>
#include <QJsonArray>
#include <QTimer>
#include <QUuid>
#include <QDateTime>
#include <QRandomGenerator>
#include <algorithm>
#include <functional>

static qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

static constexpr int OfflineAfterMs = 6000;    // 6 秒沒消息 → 顯示離線
static constexpr int RemoveAfterMs  = 60000;   // 離線 1 分鐘 → 從房間移除
static constexpr int HostLostMs     = 8000;    // 組員 8 秒沒收到房主消息 → 當作房間關閉
static constexpr int MaxFindTries   = 8;       // 找房間最多廣播 8 次（約 4 秒）

RoomClient::RoomClient(QObject *parent) : QObject(parent) {
    m_tick = new QTimer(this);
    m_tick->setInterval(1000);
    connect(m_tick, &QTimer::timeout, this, [this] {
        if (m_role == Host) {
            hostTick();
        } else if (m_role == Guest && nowMs() - m_lastFromHost > HostLostMs) {
            cleanup();
            emit roomClosed();
        }
    });

    m_findTimer = new QTimer(this);
    m_findTimer->setInterval(500);
    connect(m_findTimer, &QTimer::timeout, this, &RoomClient::sendFindQuery);
}

RoomClient::~RoomClient() {
    leave();     // 關掉程式時通知其他人
}

QString RoomClient::randomCode() {
    return QString::number(QRandomGenerator::global()->bounded(1000, 10000));
}

QList<Member> RoomClient::sortedMembers() const {
    QList<Member> list;
    for (const QString &id : m_order)
        if (m_members.contains(id)) list << m_members.value(id);

    auto rank = [this](const Member &m) {
        if (m.id == m_myId) return 0;
        if (!m.online) return 5;
        if (m.state == "over") return 1;
        if (m.state == "focus") return 2;
        if (m.state == "pause" || m.state == "break") return 3;
        return 4;
    };
    std::stable_sort(list.begin(), list.end(),
                     [&](const Member &a, const Member &b) { return rank(a) < rank(b); });
    return list;
}

// ============================ 共用 ============================

void RoomClient::send(QTcpSocket *sock, const QJsonObject &o) {
    if (!sock || sock->state() != QAbstractSocket::ConnectedState) return;
    sock->write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
}

void RoomClient::readLines(QTcpSocket *sock, const std::function<void(const QJsonObject &)> &handler) {
    while (sock->canReadLine()) {
        const QJsonDocument doc = QJsonDocument::fromJson(sock->readLine().trimmed());
        if (doc.isObject()) handler(doc.object());
    }
}

void RoomClient::cleanup() {
    m_tick->stop();
    m_findTimer->stop();
    m_joining = false;

    for (QTcpSocket *s : m_guests.keys()) {
        s->disconnect(this);
        s->abort();
        s->deleteLater();
    }
    m_guests.clear();
    if (m_server) { m_server->close(); m_server->deleteLater(); m_server = nullptr; }
    if (m_discovery) { m_discovery->close(); m_discovery->deleteLater(); m_discovery = nullptr; }
    if (m_finder) { m_finder->close(); m_finder->deleteLater(); m_finder = nullptr; }
    if (m_host) {
        m_host->disconnect(this);
        m_host->abort();
        m_host->deleteLater();
        m_host = nullptr;
    }

    m_members.clear();
    m_order.clear();
    m_lastSeen.clear();
    m_role = None;
    m_code.clear();
}

void RoomClient::leave() {
    if (m_role == Host) {
        const QJsonObject bye{{"t", "closed"}};
        for (QTcpSocket *s : m_guests.keys()) { send(s, bye); s->flush(); }
    } else if (m_role == Guest && m_host) {
        send(m_host, QJsonObject{{"t", "bye"}});
        m_host->flush();
    }
    cleanup();
}

void RoomClient::setMyState(const QString &state, const QString &task, int remaining) {
    m_self.state = state;
    m_self.task = task;
    m_self.remaining = remaining;

    if (m_role == Host && m_members.contains(m_myId)) {
        Member &me = m_members[m_myId];
        me.state = state;
        me.task = task;
        me.remaining = remaining;
    } else if (m_role == Guest) {
        // 每秒送一次，同時也是「我還在」的心跳
        send(m_host, QJsonObject{{"t", "state"}, {"s", state}, {"task", task}, {"rem", remaining}});
    }
}

void RoomClient::poke(const QString &targetId) {
    if (m_role == Host) deliverPoke(targetId, m_myName);
    else if (m_role == Guest) send(m_host, QJsonObject{{"t", "poke"}, {"to", targetId}});
}

// ============================ 房主 ============================

void RoomClient::createRoom(const QString &code, const QString &name) {
    cleanup();
    m_code = code;
    m_myName = name;
    m_myId = QUuid::createUuid().toString(QUuid::WithoutBraces);

    m_server = new QTcpServer(this);
    if (!m_server->listen(QHostAddress::AnyIPv4, 0)) {       // 0 = 讓系統挑一個空的連接埠
        cleanup();
        emit joinFailed("roomErrNet");
        return;
    }
    connect(m_server, &QTcpServer::newConnection, this, &RoomClient::onNewConnection);

    // 同一台電腦可以同時開好幾個房間（測試用），所以要允許共用 45820 埠
    m_discovery = new QUdpSocket(this);
    if (!m_discovery->bind(QHostAddress::AnyIPv4, DiscoveryPort,
                           QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        cleanup();
        emit joinFailed("roomErrNet");
        return;
    }
    connect(m_discovery, &QUdpSocket::readyRead, this, &RoomClient::onDiscoveryQuery);

    m_role = Host;
    Member me;
    me.id = m_myId;
    me.name = name;
    me.host = true;
    me.state = m_self.state;
    me.task = m_self.task;
    me.remaining = m_self.remaining;
    m_members.insert(m_myId, me);
    m_order << m_myId;

    m_tick->start();
    emit joined();
    emit membersChanged();
}

// 收到「FOCUS1?4821」→ 代碼一樣就回覆「FOCUS1!4821:連接埠」
void RoomClient::onDiscoveryQuery() {
    while (m_discovery && m_discovery->hasPendingDatagrams()) {
        const QNetworkDatagram d = m_discovery->receiveDatagram();
        if (d.data() != QByteArray("FOCUS1?") + m_code.toUtf8()) continue;
        const QByteArray reply = "FOCUS1!" + m_code.toUtf8() + ":" + QByteArray::number(m_server->serverPort());
        m_discovery->writeDatagram(reply, d.senderAddress(), quint16(d.senderPort()));
    }
}

void RoomClient::onNewConnection() {
    while (m_server && m_server->hasPendingConnections()) {
        QTcpSocket *sock = m_server->nextPendingConnection();
        connect(sock, &QTcpSocket::readyRead, this, [this, sock] {
            readLines(sock, [this, sock](const QJsonObject &o) { handleFromGuest(sock, o); });
        });
        connect(sock, &QTcpSocket::disconnected, this, [this, sock] { dropGuest(sock); });
    }
}

void RoomClient::handleFromGuest(QTcpSocket *sock, const QJsonObject &o) {
    const QString t = o.value("t").toString();

    if (t == "hello") {
        const QString id = o.value("id").toString();
        if (id.isEmpty()) return;
        if (!m_members.contains(id) && m_members.size() >= MaxMembers) {
            send(sock, QJsonObject{{"t", "full"}});
            sock->flush();
            sock->disconnectFromHost();
            return;
        }
        Member m;
        m.id = id;
        m.name = o.value("name").toString().left(16);
        m_members.insert(id, m);
        if (!m_order.contains(id)) m_order << id;
        m_guests.insert(sock, id);
        m_lastSeen.insert(id, nowMs());
        send(sock, QJsonObject{{"t", "welcome"}, {"code", m_code}});
        broadcastMembers();
        emit membersChanged();
        return;
    }

    const QString id = m_guests.value(sock);
    if (id.isEmpty() || !m_members.contains(id)) return;
    m_lastSeen[id] = nowMs();

    if (t == "state") {
        Member &m = m_members[id];
        m.state = o.value("s").toString();
        m.task = o.value("task").toString().left(40);
        m.remaining = o.value("rem").toInt();
        m.online = true;
    } else if (t == "poke") {
        deliverPoke(o.value("to").toString(), m_members.value(id).name);
    } else if (t == "bye") {
        sock->disconnectFromHost();
    }
}

void RoomClient::dropGuest(QTcpSocket *sock) {
    const QString id = m_guests.take(sock);
    sock->deleteLater();
    if (id.isEmpty()) return;
    m_members.remove(id);
    m_order.removeAll(id);
    m_lastSeen.remove(id);
    broadcastMembers();
    emit membersChanged();
}

void RoomClient::deliverPoke(const QString &to, const QString &fromName) {
    if (to == m_myId) {
        emit poked(fromName);
        return;
    }
    for (auto it = m_guests.cbegin(); it != m_guests.cend(); ++it)
        if (it.value() == to) send(it.key(), QJsonObject{{"t", "poke"}, {"from", fromName}});
}

// 每秒：標記離線、移除太久沒回來的人、把名單廣播給大家
void RoomClient::hostTick() {
    const qint64 now = nowMs();
    QStringList expired;
    for (auto it = m_lastSeen.cbegin(); it != m_lastSeen.cend(); ++it) {
        if (!m_members.contains(it.key())) continue;
        m_members[it.key()].online = (now - it.value() < OfflineAfterMs);
        if (now - it.value() > RemoveAfterMs) expired << it.key();
    }
    // 迴圈結束後才斷線（斷線會改到 m_lastSeen，不能在迴圈裡做）
    for (const QString &id : expired)
        for (QTcpSocket *s : m_guests.keys(id)) s->abort();      // 會觸發 dropGuest
    broadcastMembers();
    emit membersChanged();
}

void RoomClient::broadcastMembers() {
    QJsonArray list;
    for (const QString &id : m_order) {
        const Member m = m_members.value(id);
        list.append(QJsonObject{{"id", m.id}, {"name", m.name}, {"s", m.state}, {"task", m.task},
                                {"rem", m.remaining}, {"host", m.host}, {"on", m.online}});
    }
    const QJsonObject msg{{"t", "members"}, {"list", list}};
    for (QTcpSocket *s : m_guests.keys()) send(s, msg);
}

// ============================ 組員 ============================

void RoomClient::joinRoom(const QString &code, const QString &name) {
    cleanup();
    m_code = code;
    m_myName = name;
    m_myId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_joining = true;

    m_finder = new QUdpSocket(this);
    m_finder->bind(QHostAddress::AnyIPv4, 0);
    connect(m_finder, &QUdpSocket::readyRead, this, &RoomClient::onFindReply);

    m_findTries = 0;
    sendFindQuery();
    m_findTimer->start();
}

// 對所有網路介面廣播「誰是這個代碼的房間？」，也問本機（同一台電腦測試用）
void RoomClient::sendFindQuery() {
    if (!m_finder) return;
    if (++m_findTries > MaxFindTries) {
        cleanup();
        emit joinFailed("roomErrNotFound");
        return;
    }
    const QByteArray query = "FOCUS1?" + m_code.toUtf8();
    m_finder->writeDatagram(query, QHostAddress::Broadcast, DiscoveryPort);
    m_finder->writeDatagram(query, QHostAddress::LocalHost, DiscoveryPort);
    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        const auto flags = iface.flags();
        if (!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::CanBroadcast) ||
            (flags & QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries())
            if (!entry.broadcast().isNull())
                m_finder->writeDatagram(query, entry.broadcast(), DiscoveryPort);
    }
}

void RoomClient::onFindReply() {
    while (m_finder && m_finder->hasPendingDatagrams()) {
        const QNetworkDatagram d = m_finder->receiveDatagram();
        const QByteArray prefix = "FOCUS1!" + m_code.toUtf8() + ":";
        if (!d.data().startsWith(prefix)) continue;
        const quint16 port = quint16(d.data().mid(prefix.size()).toUInt());
        if (port == 0) continue;
        m_findTimer->stop();
        m_finder->close();
        m_finder->deleteLater();
        m_finder = nullptr;
        connectToHost(d.senderAddress(), port);
        return;
    }
}

void RoomClient::connectToHost(const QHostAddress &addr, quint16 port) {
    m_host = new QTcpSocket(this);
    connect(m_host, &QTcpSocket::connected, this, [this] {
        send(m_host, QJsonObject{{"t", "hello"}, {"id", m_myId}, {"name", m_myName}});
    });
    connect(m_host, &QTcpSocket::readyRead, this, [this] {
        if (m_host) readLines(m_host, [this](const QJsonObject &o) { handleFromHost(o); });
    });
    connect(m_host, &QTcpSocket::disconnected, this, [this] {
        const bool wasIn = (m_role == Guest);
        const bool wasJoining = m_joining;
        cleanup();
        if (wasIn) emit roomClosed();
        else if (wasJoining) emit joinFailed("roomErrNet");
    });
    connect(m_host, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        if (m_role == None && m_joining) {
            cleanup();
            emit joinFailed("roomErrNet");
        }
    });
    m_host->connectToHost(addr, port);
}

void RoomClient::handleFromHost(const QJsonObject &o) {
    const QString t = o.value("t").toString();
    m_lastFromHost = nowMs();

    if (t == "welcome") {
        m_role = Guest;
        m_joining = false;
        m_tick->start();
        setMyState(m_self.state, m_self.task, m_self.remaining);
        emit joined();
    } else if (t == "full") {
        m_joining = false;
        cleanup();
        emit joinFailed("roomErrFull");
    } else if (t == "members") {
        m_members.clear();
        m_order.clear();
        for (const QJsonValue &v : o.value("list").toArray()) {
            const QJsonObject j = v.toObject();
            Member m;
            m.id = j.value("id").toString();
            m.name = j.value("name").toString();
            m.state = j.value("s").toString();
            m.task = j.value("task").toString();
            m.remaining = j.value("rem").toInt();
            m.host = j.value("host").toBool();
            m.online = j.value("on").toBool(true);
            m_members.insert(m.id, m);
            m_order << m.id;
        }
        emit membersChanged();
    } else if (t == "poke") {
        emit poked(o.value("from").toString());
    } else if (t == "closed") {
        cleanup();
        emit roomClosed();
    }
}
