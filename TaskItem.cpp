#include "TaskItem.h"
#include "Style.h"
#include <QCheckBox>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QStyle>

TaskItem::TaskItem(const QString &name, int minutes, QWidget *parent)
    : QWidget(parent), m_name(name) {
    setObjectName("TaskItem");
    setAttribute(Qt::WA_StyledBackground);   // 讓 QSS 背景生效
    setCursor(Qt::PointingHandCursor);

    m_check = new QCheckBox(name.toUpper());
    m_check->setFont(Style::monoFont(12));
    // 勾選框不直接吃點擊：點整列＝選這項，完成要按右邊的 ✓ 才會記錄時間
    m_check->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_dot = new QLabel;
    m_dot->setFixedSize(8, 8);
    m_dot->setStyleSheet("background:#E8572A; border-radius:4px;");
    m_dot->setVisible(false);

    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setRange(5, 90);
    m_slider->setValue(minutes);

    m_lcd = new QLabel(QString::number(minutes));
    m_lcd->setProperty("role", "lcd");
    m_lcd->setAlignment(Qt::AlignCenter);
    m_lcd->setFont(Style::monoFont(13));

    m_result = new QLabel;
    m_result->setProperty("role", "caption");
    m_result->setFont(Style::monoFont(9));
    m_result->setVisible(false);

    // 滑桿和數字窗連動
    connect(m_slider, &QSlider::valueChanged, this, [this](int v) {
        m_lcd->setText(QString::number(v));
        emit minutesChanged(v);
    });

    auto top = new QHBoxLayout;
    top->addWidget(m_check);
    top->addStretch();
    top->addWidget(m_dot);

    auto bottom = new QHBoxLayout;
    bottom->setSpacing(12);
    bottom->addWidget(m_slider, 1);
    bottom->addWidget(m_lcd);

    auto v = new QVBoxLayout(this);
    v->setContentsMargins(8, 6, 8, 6);
    v->setSpacing(8);
    v->addLayout(top);
    v->addLayout(bottom);
    v->addWidget(m_result);
}

int TaskItem::minutes() const { return m_slider->value(); }
bool TaskItem::isDone() const { return m_check->isChecked(); }

void TaskItem::setActive(bool on) {
    m_dot->setVisible(on);
    setProperty("active", on);
    style()->unpolish(this);   // 屬性變了要重新套 QSS
    style()->polish(this);
}

void TaskItem::markDone(int actualSeconds) {
    m_check->setChecked(true);
    QFont f = m_check->font();
    f.setStrikeOut(true);
    m_check->setFont(f);
    m_slider->setEnabled(false);

    int actualMin = (actualSeconds + 30) / 60;
    int diff = actualMin - minutes();
    m_result->setText(QString("EST %1 → ACTUAL %2  (%3%4)")
                          .arg(minutes()).arg(actualMin)
                          .arg(diff >= 0 ? "+" : "").arg(diff));
    m_result->setVisible(true);
    setActive(false);
}

void TaskItem::mousePressEvent(QMouseEvent *e) {
    if (!isDone()) emit selected(this);
    QWidget::mousePressEvent(e);
}
