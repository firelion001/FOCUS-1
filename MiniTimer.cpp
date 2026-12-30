#include "MiniTimer.h"
#include "Style.h"
#include <QLabel>
#include <QHBoxLayout>
#include <QMouseEvent>

MiniTimer::MiniTimer(QWidget *parent) : QWidget(parent) {
    // 無邊框 + 永遠置頂 + 不在工作列多一個圖示
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_StyledBackground);
    setObjectName("Mini");
    setCursor(Qt::SizeAllCursor);

    m_name = new QLabel;
    m_name->setFont(Style::monoFont(9));
    m_name->setStyleSheet("color:#6B6B66; background:transparent;");

    m_time = new QLabel("00:00");
    m_time->setFont(Style::monoFont(16, true));
    m_time->setStyleSheet("background:#141414; color:#F1F1EC; border-radius:4px; padding:2px 8px;");

    auto row = new QHBoxLayout(this);
    row->setContentsMargins(12, 8, 12, 8);
    row->setSpacing(10);
    row->addWidget(m_name);
    row->addWidget(m_time);

    setRemaining(0);
}

void MiniTimer::setTaskName(const QString &name) {
    m_name->setText(name.toUpper());
    adjustSize();
}

void MiniTimer::setRemaining(int seconds) {
    const bool over = seconds < 0;
    const int s = qAbs(seconds);
    m_time->setText(QString("%1%2:%3")
                        .arg(over ? "+" : "")
                        .arg(s / 60, 2, 10, QChar('0'))
                        .arg(s % 60, 2, 10, QChar('0')));
    // 逾時時整個小視窗變淡紅底、數字變橘
    setStyleSheet(over
        ? "QWidget#Mini { background:#FBEDE7; border:1px solid #E8572A; border-radius:10px; }"
        : "QWidget#Mini { background:#F4F4F1; border:1px solid #B4B2A9; border-radius:10px; }");
    m_time->setStyleSheet(QString("background:#141414; color:%1; border-radius:4px; padding:2px 8px;")
                              .arg(over ? "#E8572A" : "#F1F1EC"));
}

// ---- 拖曳：記住按下時滑鼠跟視窗左上角的距離 ----
void MiniTimer::mousePressEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton)
        m_dragOffset = e->globalPosition().toPoint() - frameGeometry().topLeft();
}

void MiniTimer::mouseMoveEvent(QMouseEvent *e) {
    if (e->buttons() & Qt::LeftButton)
        move(e->globalPosition().toPoint() - m_dragOffset);
}

void MiniTimer::mouseDoubleClickEvent(QMouseEvent *) {
    emit restoreRequested();
}
