#include "RingWidget.h"
#include <QPainter>

static const QColor Accent  ("#E8572A");   // 倒數中的橘色
static const QColor Over    ("#B83A14");   // 逾時的深紅
static const QColor Track   ("#D3D3CE");   // 灰色軌道
static const QColor Dial    ("#EDEDEA");   // 底盤
static const QColor Tick    ("#6B6B66");   // 刻度
static const QColor Lcd     ("#141414");   // 中間黑色小螢幕
static const QColor LcdText ("#F1F1EC");

RingWidget::RingWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(200, 200);
}

void RingWidget::setTotal(int s)     { m_total = qMax(1, s); update(); }
void RingWidget::setRemaining(int s) { m_remaining = s;      update(); }

void RingWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 用固定的 240×240 座標系畫，再依視窗大小縮放
    const qreal side = qMin(width(), height());
    p.translate(width() / 2.0, height() / 2.0);
    p.scale(side / 240.0, side / 240.0);

    const bool over = m_remaining < 0;

    // 1. 底盤
    p.setPen(QPen(QColor("#BDBDB7"), 1));
    p.setBrush(Dial);
    p.drawEllipse(QPointF(0, 0), 104, 104);

    // 2. 60 條刻度，每 5 條一條長的
    for (int i = 0; i < 60; ++i) {
        bool major = (i % 5 == 0);
        p.setPen(QPen(Tick, major ? 1.5 : 0.8));
        p.drawLine(QPointF(0, -101), QPointF(0, major ? -93 : -97));
        p.rotate(6);
    }

    // 3. 灰色軌道
    QRectF ring(-88, -88, 176, 176);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Track, 10, Qt::SolidLine, Qt::FlatCap));
    p.drawEllipse(ring);

    // 4. 進度弧：從 12 點鐘方向順時針畫，長度 = 剩餘比例
    //    Qt 的角度單位是 1/16 度；0 度在 3 點鐘，逆時針為正
    qreal ratio = over ? 1.0 : qreal(m_remaining) / m_total;
    p.setPen(QPen(over ? Over : Accent, 10, Qt::SolidLine, Qt::FlatCap));
    p.drawArc(ring, 90 * 16, int(-ratio * 360 * 16));

    // 5. 中間的黑色小螢幕與時間
    p.setPen(Qt::NoPen);
    p.setBrush(Lcd);
    QRectF lcd(-50, -22, 100, 44);
    p.drawRoundedRect(lcd, 5, 5);

    int s = qAbs(m_remaining);
    QString text = QString("%1%2:%3")
                       .arg(over ? "+" : "")
                       .arg(s / 60, 2, 10, QChar('0'))
                       .arg(s % 60, 2, 10, QChar('0'));
    QFont f("Consolas");
    f.setStyleHint(QFont::Monospace);
    f.setPixelSize(over ? 20 : 24);
    p.setFont(f);
    p.setPen(over ? Accent : LcdText);
    p.drawText(lcd, Qt::AlignCenter, text);

    // 6. 下方小字
    f.setPixelSize(10);
    p.setFont(f);
    p.setPen(over ? Over : Tick);
    p.drawText(QRectF(-80, 30, 160, 20), Qt::AlignCenter,
               over ? "OVERTIME" : QString("ESTIMATE %1 MIN").arg(m_total / 60));
}
