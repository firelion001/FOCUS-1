#pragma once
#include <QWidget>

// 圓環計時器的「畫面」：只負責畫，不負責計時
class RingWidget : public QWidget {
    Q_OBJECT
public:
    explicit RingWidget(QWidget *parent = nullptr);

    void setTotal(int seconds);       // 預估總秒數
    void setRemaining(int seconds);   // 剩餘秒數（負數 = 逾時）
    QSize sizeHint() const override { return {260, 260}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    int m_total = 25 * 60;
    int m_remaining = 25 * 60;
};
