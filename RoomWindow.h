#pragma once
#include <QDialog>
#include <QHash>

class RoomClient;
class QLabel;
class QVBoxLayout;
class QWidget;
class QPushButton;

// 房間視窗：列出房間裡每個人的狀態，可以「戳一下」提醒
// 不是對話框式的（不會擋住主畫面），可以拖到主畫面旁邊並排
// 按「收起」或 Esc 只是把視窗藏起來，人還在房間裡
class RoomWindow : public QDialog {
    Q_OBJECT
public:
    RoomWindow(RoomClient *room, QWidget *parent = nullptr);
    void applyTheme();
    void retranslate();

signals:
    void leaveRequested();        // 按「離開房間」→ 主視窗負責確認

private:
    void rebuild();               // 名單有變化就重畫

    RoomClient *m_room;
    QLabel *m_title;
    QLabel *m_icon;
    QLabel *m_sub;                // 代碼 4821 · 4/8 人
    QLabel *m_stats;              // 專注 2 · 逾時 1 · 暫停 1
    QWidget *m_listHost;
    QVBoxLayout *m_list;
    QPushButton *m_hideBtn;
    QPushButton *m_leaveBtn;
    QHash<QString, qint64> m_lastPoke;   // 每個人最後一次被我戳的時間（30 秒內不能再戳）
};
