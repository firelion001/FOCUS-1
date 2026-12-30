#pragma once
#include <QObject>
#include <QHash>
#include <QList>
#include <QStringList>
#include <QHostAddress>
#include <QJsonObject>
#include <functional>

class QTcpServer;
class QTcpSocket;
class QUdpSocket;
class QTimer;

// 房間裡的一個人
struct Member {
    QString id;               // 每次進房間隨機產生
    QString name;             // 暱稱
    QString state = "idle";   // focus 專注 / pause 暫停 / over 逾時 / break 休息 / idle 未開始
    QString task;             // 目前任務名稱
    int remaining = 0;        // 剩餘秒數（逾時是負的）
    bool host = false;        // 是不是房主
    bool online = true;       // 太久沒收到消息 → 離線
};

// 共讀房間的網路部分（區域網路版）
//
// 房主：開一個 TCP 伺服器，並在 UDP 45820 埠聽「誰是 4821 房間？」的廣播，回覆自己的連接埠
// 組員：用 UDP 廣播找房間 → 用 TCP 連進去，每秒回報一次自己的狀態
// 訊息格式：一行一個 JSON（例如 {"t":"state","s":"focus",...}）
//
// 畫面只跟這個類別溝通；之後想改成遠端版（例如 Firebase），換掉這個類別就好
class RoomClient : public QObject {
    Q_OBJECT
public:
    static constexpr quint16 DiscoveryPort = 45820;
    static constexpr int MaxMembers = 8;
    enum Role { None, Host, Guest };

    explicit RoomClient(QObject *parent = nullptr);
    ~RoomClient() override;

    bool inRoom() const { return m_role != None; }
    bool isHost() const { return m_role == Host; }
    QString code() const { return m_code; }
    QString myId() const { return m_myId; }
    int memberCount() const { return m_order.size(); }

    // 排好順序的成員：自己第一，其他人依「逾時 → 專注 → 暫停 → 未開始 → 離線」
    QList<Member> sortedMembers() const;

    static QString randomCode();     // 1000～9999

    void createRoom(const QString &code, const QString &name);
    void joinRoom(const QString &code, const QString &name);
    void leave();                    // 自己按離開（不會發 roomClosed）

    void setMyState(const QString &state, const QString &task, int remaining);
    void poke(const QString &targetId);

signals:
    void joined();                                // 建立或加入成功
    void joinFailed(const QString &reasonKey);    // 翻譯 key：roomErrNotFound / roomErrFull / roomErrNet
    void membersChanged();
    void poked(const QString &fromName);
    void roomClosed();                            // 房主關閉房間或斷線

private:
    // ---- 房主 ----
    void onNewConnection();
    void onDiscoveryQuery();
    void handleFromGuest(QTcpSocket *sock, const QJsonObject &o);
    void dropGuest(QTcpSocket *sock);
    void deliverPoke(const QString &to, const QString &fromName);
    void hostTick();
    void broadcastMembers();

    // ---- 組員 ----
    void sendFindQuery();
    void onFindReply();
    void connectToHost(const QHostAddress &addr, quint16 port);
    void handleFromHost(const QJsonObject &o);

    // ---- 共用 ----
    void send(QTcpSocket *sock, const QJsonObject &o);
    void readLines(QTcpSocket *sock, const std::function<void(const QJsonObject &)> &handler);
    void cleanup();

    Role m_role = None;
    QString m_code;
    QString m_myId;
    QString m_myName;
    Member m_self;

    QHash<QString, Member> m_members;      // id → 成員
    QStringList m_order;                   // 加入順序

    // 房主
    QTcpServer *m_server = nullptr;
    QUdpSocket *m_discovery = nullptr;
    QHash<QTcpSocket *, QString> m_guests; // 連線 → 成員 id
    QHash<QString, qint64> m_lastSeen;     // 成員 id → 最後收到消息的時間

    // 組員
    QUdpSocket *m_finder = nullptr;
    QTcpSocket *m_host = nullptr;
    int m_findTries = 0;
    bool m_joining = false;
    qint64 m_lastFromHost = 0;

    QTimer *m_tick;                        // 房主：每秒廣播；組員：檢查是否斷線
    QTimer *m_findTimer;                   // 組員：每 0.5 秒廣播一次找房間
};
