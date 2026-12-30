#include "RingWidget.h"
#include "Style.h"
#include <QPainter>

RingWidget::RingWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(220, 220);
}

void RingWidget::setTotal(int s)     { m_total = qMax(1, s); update(); }
void RingWidget::setRemaining(int s) { m_remaining = s;      update(); }
void RingWidget::setEmpty(bool e)    { m_empty = e;          update(); }
void RingWidget::setBreak(bool on)    { m_break = on;         update(); }
void RingWidget::setPulse(qreal p)   { m_pulse = p;          update(); }

void RingWidget::paintEvent(QPaintEvent *) {
    const Style::Theme &t = Style::current();   // 每次重畫都拿目前主題的顏色
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 固定用 240×240 的座標畫，再依視窗大小縮放
    const qreal side = qMin(width(), height());
    p.translate(width() / 2.0, height() / 2.0);
    p.scale(side / 240.0, side / 240.0);

    const bool over = !m_empty && m_remaining < 0;

    // 1. 外圈底盤（淺色圓 + 細邊）
    p.setPen(QPen(t.dialLine, 1.2));
    p.setBrush(t.dial);
    p.drawEllipse(QPointF(0, 0), 117, 117);

    // 2. 刻度：60 格，每 5 格（＝每 5 分鐘位置）一條長的
    //    每畫一條就把畫布轉 6 度，轉完 360 度剛好回到原位
    p.save();
    for (int i = 0; i < 60; ++i) {
        const bool major = (i % 5 == 0);
        p.setPen(QPen(t.label, major ? 1.8 : 0.9, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(0, -114), QPointF(0, major ? -105 : -109));
        p.rotate(6);
    }
    p.restore();

    // 3. 灰色軌道
    const QRectF ring(-94, -94, 188, 188);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(t.track, 14, Qt::SolidLine, Qt::FlatCap));
    p.drawEllipse(ring);

    // 4. 橘色進度弧：從 12 點鐘方向順時針，長度 = 剩餘比例
    //    Qt 角度單位是 1/16 度；0 度在 3 點鐘，逆時針為正
    const qreal ratio = m_empty ? 0.0 : over ? 1.0 : qreal(m_remaining) / m_total;
    // 逾時：整圈變深橘色；呼吸燈開著時，透明度在 35%～100% 之間慢慢變化
    QColor arc = m_break ? Style::focusGreen() : over ? t.over : t.accent;
    if (over && m_pulse >= 0) arc.setAlphaF(0.35 + 0.65 * m_pulse);
    p.setPen(QPen(arc, 14, Qt::SolidLine, Qt::FlatCap));
    p.drawArc(ring, 90 * 16, int(-ratio * 360 * 16));

    // 5. 中間黑色小螢幕
    const QRectF lcd(-50, -24, 100, 48);
    p.setPen(t.dark ? QPen(t.lcdBorder, 1) : QPen(Qt::NoPen));
    p.setBrush(t.lcd);
    p.drawRoundedRect(lcd, 5, 5);

    const int s = qAbs(m_remaining);
    const QString text = m_empty ? QString("--:--") : QString("%1%2:%3")
                             .arg(over ? "+" : "")
                             .arg(s / 60, 2, 10, QChar('0'))
                             .arg(s % 60, 2, 10, QChar('0'));
    QFont f = Style::monoFont(10);
    f.setPixelSize(over ? 22 : 26);
    p.setFont(f);
    // 逾時的數字跟著圓環一起呼吸：暗橘 ↔ 亮橘（不會完全消失，隨時看得清楚）
    QColor numColor = over ? t.accent : t.lcdText;
    if (over && m_pulse >= 0) numColor = Style::mix(t.lcd, t.over, 0.4 + 0.6 * m_pulse);
    p.setPen(numColor);
    p.drawText(lcd, Qt::AlignCenter, text);
}
