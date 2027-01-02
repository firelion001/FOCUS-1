#pragma once
#include "RoomClient.h"
#include <QWidget>

class QLabel;
class DotsBar;

// 懸浮小視窗：無邊框、永遠置頂、可拖曳，雙擊回到主視窗
class MiniTimer : public QWidget {
    Q_OBJECT
public:
    MiniTimer();
    void setTask(const QString &name);                // 空字串 = 沒有任務，顯示「無任務」
    void setRemaining(int seconds);
    void setEndText(const QString &text, bool over);  // 名稱下面的小字：預計完成／已超過
    void setPulse(qreal p);                           // 逾時呼吸燈亮度 0～1；-1 = 不呼吸
    void setMembers(const QList<Member> &members);    // 共讀房間的狀態小圓點（空的 = 不在房間）
    void showPoke(const QString &text);               // 名稱位置顯示「某某 戳了你一下」3 秒，外框亮起
    void applyTheme();                                // 切換深淺色時呼叫

signals:
    void restoreRequested();                          // 雙擊：請主視窗回來

protected:
    void mouseDoubleClickEvent(QMouseEvent *) override { emit restoreRequested(); }
    void showEvent(QShowEvent *e) override;

private:
    void updateLogo();        // 依螢幕解析度產生清楚的 logo
    void updateName();
    void applyColors();

    QWidget *m_card;          // 真正有圓角、有底色的那一塊
    QLabel *m_logo, *m_name, *m_end, *m_time;
    DotsBar *m_dots;
    QString m_task;           // 目前任務名稱
    QString m_poke;           // 正在顯示的「被戳」訊息
    QTimer *m_pokeTimer;
    int m_remaining = 0;
    bool m_over = false;      // 小字要不要用橘色
    qreal m_pulse = -1;
};
