#pragma once
#include <QWidget>

// 左邊的圓環計時器（圖上的 ①）：只負責畫
class RingWidget : public QWidget {
    Q_OBJECT
public:
    explicit RingWidget(QWidget *parent = nullptr);

    void setTotal(int seconds);       // 預估總秒數
    void setRemaining(int seconds);   // 剩餘秒數（負數 = 逾時）
    void setEmpty(bool empty);        // 沒有任務：圓環變灰、顯示 --:--
    void setBreak(bool on);           // 休息中：圓弧改成綠色
    void setPulse(qreal p);           // 逾時呼吸燈亮度 0～1；-1 = 不呼吸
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
