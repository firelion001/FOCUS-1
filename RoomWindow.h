#pragma once
#include "Kit.h"

class RoomClient;
struct Member;

// 房間視窗：列出房間裡每個人的狀態，可以「戳一下」提醒
// 不會擋住主畫面，可以並排；按「收起」或 Esc 只是藏起來，人還在房間裡
class RoomWindow : public QDialog {
    Q_OBJECT
public:
    RoomWindow(RoomClient *room, QWidget *parent = nullptr);
    void refresh();               // 換主題、換語言時呼叫

signals:
    void leaveRequested();        // 按「離開房間」→ 主視窗負責確認

private:
    void rebuild();               // 名單有變化就重畫
    QWidget *makeRow(const Member &m, bool first);

    RoomClient *m_room;
    Kit::Shell m_shell;
    QLabel *m_sub, *m_stats;      // 代碼 4821 · 4/8 人、專注 2 · 逾時 1 · 暫停 1
    QVBoxLayout *m_list;
    QPushButton *m_hideBtn, *m_leaveBtn;
    QHash<QString, QDateTime> m_lastPoke;   // 每個人最後一次被我戳的時間
};
