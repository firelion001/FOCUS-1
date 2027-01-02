#pragma once
#include <QWidget>

// 左邊的圓環計時器：只負責畫，時間由外面告訴它
class RingWidget : public QWidget {
public:
    RingWidget() { setMinimumSize(220, 220); }

    void setTotal(int seconds)     { m_total = qMax(1, seconds); update(); }   // 預估總秒數
    void setRemaining(int seconds) { m_remaining = seconds; update(); }        // 剩餘秒數（負數 = 逾時）
    void setEmpty(bool empty)      { m_empty = empty; update(); }              // 沒有任務：顯示 --:--
    void setBreak(bool on)         { m_break = on; update(); }                 // 休息中：圓弧改成綠色
    void setPulse(qreal p)         { m_pulse = p; update(); }                  // 呼吸燈亮度 0～1；-1 = 不呼吸
    QSize sizeHint() const override { return {260, 260}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    int m_total = 45 * 60;
    int m_remaining = 45 * 60;
    bool m_empty = false;
    bool m_break = false;
    qreal m_pulse = -1;
};
