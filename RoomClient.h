#pragma once
#include <QHostAddress>
#include <QJsonObject>
#include <QList>
#include <QObject>

class QTcpServer;
class QTcpSocket;
class QUdpSocket;
class QTimer;

// 房間裡的一個人
struct Member {
    QString id;                    // 每次進房間隨機產生
    QString name;                  // 暱稱
    QString state = "idle";        // focus 專注 / pause 暫停 / over 逾時 / break 休息 / idle 未開始
    QString task;                  // 目前任務名稱
    int remaining = 0;             // 剩餘秒數（逾時是負的）
    bool online = true;            // 太久沒收到消息 → 離線

    // 只有房主用得到
    QTcpSocket *socket = nullptr;  // 跟這個組員的連線
    qint64 lastSeen = 0;           // 最後收到消息的時間
};

// 共讀房間的網路部分（區域網路版）
//
// 房主：開一個 TCP 伺服器，並在 UDP 45820 埠聽「誰是 4821 房間？」的廣播，回覆自己的連接埠
// 組員：用 UDP 廣播找房間 → 用 TCP 連進去，每秒回報一次自己的狀態
// 訊息格式：一行一個 JSON（例如 {"t":"state","s":"focus",...}）
class RoomClient : public QObject {
    Q_OBJECT
public:
    static constexpr int MaxMembers = 8;

    explicit RoomClient(QObject *parent = nullptr);
    ~RoomClient() override { leave(); }           // 關掉程式時通知其他人

    bool inRoom() const { return m_role != None; }
    bool isHost() const { return m_role == Host; }
    QString code() const { return m_code; }
    QString myId() const { return m_me.id; }
    int memberCount() const { return m_members.size(); }
    QList<Member> sortedMembers() const;          // 自己第一，其他人依「逾時 → 專注 → 暫停 → 未開始 → 離線」

    void createRoom(const QString &code, const QString &name);
    void joinRoom(const QString &code, const QString &name);
    void leave();                                 // 自己按離開（不會發 roomClosed）
    void setMyState(const QString &state, const QString &task, int remaining);
    void poke(const QString &targetId);

signals:
    void joined();                                // 建立或加入成功
    void joinFailed(const QString &reasonKey);    // 翻譯 key：roomErrNotFound / roomErrFull / roomErrNet
    void membersChanged();
    void poked(const QString &fromName);
    void roomClosed();                            // 房主關閉房間或斷線

private:
    enum Role { None, Host, Guest };

    // ---- 房主 ----
    void answerFindQuery();
    void acceptGuests();
    void handleFromGuest(QTcpSocket *socket, const QJsonObject &msg);
    void dropGuest(QTcpSocket *socket);
    void deliverPoke(const QString &to, const QString &fromName);
    void broadcastMembers();

    // ---- 組員 ----
    void sendFindQuery();
    void readFindReply();
    void connectToHost(const QHostAddress &addr, quint16 port);
    void handleFromHost(const QJsonObject &msg);

    // ---- 共用 ----
    void start(const QString &code, const QString &name);
    void everySecond();
    void cleanup();
    void fail(const QString &reasonKey) { cleanup(); emit joinFailed(reasonKey); }

    Role m_role = None;
    QString m_code;
    Member m_me;
    QList<Member> m_members;                      // 依加入順序

    QTcpServer *m_server = nullptr;               // 房主：接受連線
    QUdpSocket *m_udp = nullptr;                  // 房主：聽廣播；組員：發廣播
    QTcpSocket *m_host = nullptr;                 // 組員：跟房主的連線
    QTimer *m_tick, *m_findTimer;
    int m_findTries = 0;
    qint64 m_lastFromHost = 0;
};
