#pragma once
#include <QWidget>

class QLabel;
class DotsBar;
#include <QColor>
#include <QList>
#include <QStringList>

// 懸浮小視窗（圖上的 ④）：無邊框、永遠置頂、可拖曳，雙擊回到主視窗
class MiniTimer : public QWidget {
    Q_OBJECT
public:
    explicit MiniTimer(QWidget *parent = nullptr);
    void setTaskName(const QString &name);
    void setNoTask();          // 清單裡沒有可以做的任務 → 顯示「無任務」
    void retranslate();        // 切換語言時更新「無任務」
    void setRemaining(int seconds);
    void setEndText(const QString &text, bool over);   // 名稱下面的小字：預計完成／已超過
    void setPulse(qreal p);    // 逾時呼吸燈亮度 0～1；-1 = 不呼吸
    void applyTheme();         // 切換深淺色時呼叫
    // 共讀房間：名稱下面一排小圓點，每顆代表一個人的狀態（空清單 = 不在房間，隱藏）
    void setRoomDots(const QList<QColor> &colors, const QList<bool> &online, const QStringList &names);
    void showPoke(const QString &text);   // 被戳：名稱位置顯示「某某 戳了你一下」3 秒，外框亮起

signals:
    void restoreRequested();   // 雙擊時發出：請主視窗回來

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void showEvent(QShowEvent *e) override;   // 顯示時依螢幕解析度重新產生 logo

private:
    void updateLogo();
    void applyColors();       // 依主題、是否逾時、呼吸燈亮度重新上色
    QWidget *m_card;          // 真正有圓角、有底色的那一塊
    QLabel *m_logo;
    QLabel *m_name;
    QLabel *m_end;            // 名稱下面那行小字
    bool m_endOver = false;
    qreal m_pulse = -1;
    QLabel *m_time;
    DotsBar *m_dots;
    QString m_taskName;       // 目前任務名稱（被戳的訊息顯示完要換回來）
    QString m_pokeText;       // 正在顯示的「被戳」訊息
    int m_pokeSerial = 0;     // 連續被戳時，只讓最後一次的計時器把訊息收掉
    QPoint m_dragOffset;
    int m_remaining = 0;
    bool m_hasTask = false;
};
