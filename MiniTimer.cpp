#include "MiniTimer.h"
#include "Style.h"
#include <QLabel>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPixmap>

MiniTimer::MiniTimer(QWidget *parent) : QWidget(parent) {
    // 無邊框 + 永遠置頂 + 不在工作列多一個圖示
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    // 視窗本身透明，只畫裡面那張圓角卡片 → 四個角不會露出直角的白底
    setAttribute(Qt::WA_TranslucentBackground);
    setCursor(Qt::SizeAllCursor);

    m_card = new QWidget(this);
    m_card->setObjectName("MiniCard");
    m_card->setAttribute(Qt::WA_StyledBackground);
    auto outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(m_card);

    m_logo = new QLabel;
    m_logo->setFixedSize(22, 22);

    m_name = new QLabel;
    m_name->setFont(Style::monoFont(9));

    m_time = new QLabel("00:00");
    m_time->setFont(Style::monoFont(16, true));

    auto row = new QHBoxLayout(m_card);
    row->setContentsMargins(10, 8, 12, 8);
    row->setSpacing(10);
    row->addWidget(m_logo);
    row->addWidget(m_name);
    row->addWidget(m_time);

    applyTheme();
}

void MiniTimer::setTaskName(const QString &name) {
    m_name->setText(name.toUpper());
    adjustSize();
}

void MiniTimer::setRemaining(int seconds) {
    m_remaining = seconds;
    const bool over = seconds < 0;
    const int s = qAbs(seconds);
    m_time->setText(QString("%1%2:%3")
                        .arg(over ? "+" : "")
                        .arg(s / 60, 2, 10, QChar('0'))
                        .arg(s % 60, 2, 10, QChar('0')));

    // 依目前主題與是否逾時決定顏色
    const Style::Theme &t = Style::current();
    m_card->setStyleSheet(QString("QWidget#MiniCard { background:%1; border:1px solid %2; border-radius:10px; }")
                      .arg(over ? t.overBg.name() : t.panel.name(),
                           over ? t.accent.name() : t.panelBorder.name()));
    m_name->setStyleSheet(QString("color:%1; background:transparent;").arg(t.label.name()));
    m_time->setStyleSheet(QString("background:%1; color:%2; border-radius:4px; padding:2px 8px;")
                              .arg(t.lcd.name(), over ? t.accent.name() : t.lcdText.name()));
}

void MiniTimer::applyTheme() {
    m_logo->setPixmap(QPixmap(Style::logoPath(64))
                          .scaled(22, 22, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    setRemaining(m_remaining);   // 用新主題重新上色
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
