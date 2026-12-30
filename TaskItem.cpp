#include "TaskItem.h"
#include "Style.h"
#include "I18n.h"
#include <QCheckBox>
#include <QSlider>
#include <QSpinBox>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSignalBlocker>
#include <QStyle>
#include <QPushButton>
#include <QMenu>
#include <QContextMenuEvent>

static constexpr int MinMinutes = 1;
static constexpr int MaxMinutes = 180;

TaskItem::TaskItem(const QString &name, const QString &detail, int minutes,
                   int difficulty, int userEstimate, int suggested, QWidget *parent)
    : QWidget(parent), m_name(name.trimmed()), m_detail(detail.trimmed()),
      m_difficulty(qBound(1, difficulty, 3)), m_userEstimate(userEstimate), m_suggested(suggested) {
    setObjectName("TaskItem");
    setAttribute(Qt::WA_StyledBackground);   // 讓 QSS 背景生效
    setCursor(Qt::PointingHandCursor);

    m_check = new QCheckBox(displayName().toUpper());
    m_check->setFont(Style::monoFont(12));
    m_check->setCursor(Qt::PointingHandCursor);
    // 按框框時，checked 是「按下後」的新狀態
    connect(m_check, &QCheckBox::clicked, this, [this](bool checked) {
        if (checked) {
            // 原本未完成 → 先不要自己打勾，交給主視窗判斷要不要記錄時間，再由 markDone() 打勾
            m_check->setChecked(false);
            emit doneRequested(this);
        } else {
            // 原本已完成 → 誤按了，要取消完成
            m_check->setChecked(true);
            emit reopenRequested(this);
        }
    });

    // 難度小標籤：困難用橘色，其他用灰色
    m_diffTag = new QLabel;
    m_diffTag->setProperty("role", m_difficulty == 3 ? "tagHard" : "tag");
    m_diffTag->setFont(Style::monoFont(9));

    m_dot = new QLabel;
    m_dot->setFixedSize(8, 8);
    m_dot->setStyleSheet("background:#E8572A; border-radius:4px;");
    m_dot->setVisible(false);

    // 刪除按鈕：右上角的小 ✕
    m_deleteBtn = new QPushButton("✕");
    m_deleteBtn->setObjectName("DeleteBtn");
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    connect(m_deleteBtn, &QPushButton::clicked, this, [this] { emit deleteRequested(this); });

    // ---- 滑桿 ----
    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setRange(MinMinutes, MaxMinutes);
    m_slider->setValue(minutes);
    m_slider->setMinimumHeight(28);          // 留足高度，圓形把手才不會被切掉
    m_slider->setCursor(Qt::ArrowCursor);

    // ---- 數字框：可以直接輸入分鐘 ----
    m_spin = new QSpinBox;
    m_spin->setProperty("role", "lcd");
    m_spin->setRange(MinMinutes, MaxMinutes);
    m_spin->setValue(minutes);
    m_spin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // 不要上下箭頭，看起來像小螢幕
    m_spin->setAlignment(Qt::AlignCenter);
    m_spin->setKeyboardTracking(false);      // 打完按 Enter 或點別處才生效
    m_spin->setFixedWidth(56);
    m_spin->setFont(Style::monoFont(13));
    m_spin->setCursor(Qt::IBeamCursor);

    m_result = new QLabel;
    m_result->setProperty("role", "caption");
    m_result->setFont(Style::monoFont(9));
    m_result->setVisible(false);

    // ---- 滑桿和數字框雙向連動 ----
    // QSignalBlocker 避免「滑桿改數字 → 數字又改滑桿」無限循環
    connect(m_slider, &QSlider::valueChanged, this, [this](int v) {
        QSignalBlocker block(m_spin);
        m_spin->setValue(v);
        emit minutesChanged(v);
    });
    connect(m_spin, &QSpinBox::valueChanged, this, [this](int v) {
        QSignalBlocker block(m_slider);
        m_slider->setValue(v);
        emit minutesChanged(v);
    });

    auto top = new QHBoxLayout;
    top->addWidget(m_check);
    top->addSpacing(6);
    top->addWidget(m_diffTag);
    top->addStretch();
    top->addWidget(m_dot);
    top->addSpacing(6);
    top->addWidget(m_deleteBtn);

    auto bottom = new QHBoxLayout;
    bottom->setSpacing(14);
    bottom->addWidget(m_slider, 1);
    bottom->addWidget(m_spin);

    auto v = new QVBoxLayout(this);
    v->setContentsMargins(10, 8, 10, 8);     // 左右留空，把手滑到最邊也看得到整顆
    v->setSpacing(6);
    v->addLayout(top);
    v->addLayout(bottom);
    v->addWidget(m_result);

    retranslate();
}

// 所有會隨語言改變的文字都放這裡
void TaskItem::retranslate() {
    static const char *DiffKeys[] = {"diffEasy", "diffNormal", "diffHard"};
    m_diffTag->setText(TR(DiffKeys[m_difficulty - 1]));
    m_check->setToolTip(TR("checkTip"));
    m_deleteBtn->setToolTip(TR("deleteTip"));
    m_spin->setToolTip(TR("spinTip"));
    if (isDone()) updateResult();
}

void TaskItem::updateResult() {
    if (m_doneSeconds < 0) {
        m_result->setText(TR("doneNoTime"));
    } else {
        const int actualMin = (m_doneSeconds + 30) / 60;
        const int diff = actualMin - minutes();
        m_result->setText(TR("doneResult").arg(minutes()).arg(actualMin)
                                         .arg(diff >= 0 ? "+" : "").arg(diff));
    }
}

QString TaskItem::displayName() const {
    return m_detail.isEmpty() ? m_name : m_name + " · " + m_detail;
}

int TaskItem::minutes() const { return m_spin->value(); }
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
    m_spin->setEnabled(false);

    m_doneSeconds = actualSeconds;
    updateResult();
    m_result->setVisible(true);
    setActive(false);
}

void TaskItem::reopen() {
    m_check->setChecked(false);
    QFont f = m_check->font();
    f.setStrikeOut(false);
    m_check->setFont(f);
    m_slider->setEnabled(true);
    m_spin->setEnabled(true);
    m_doneSeconds = -1;
    m_result->clear();
    m_result->setVisible(false);
}

void TaskItem::contextMenuEvent(QContextMenuEvent *e) {
    QMenu menu(this);
    if (isDone())
        menu.addAction(TR("undoDone"), this, [this] { emit reopenRequested(this); });
    else
        menu.addAction(TR("markDone"), this, [this] { emit doneRequested(this); });
    menu.addSeparator();
    menu.addAction(TR("deleteTask"), this, [this] { emit deleteRequested(this); });
    menu.exec(e->globalPos());
}

void TaskItem::mousePressEvent(QMouseEvent *e) {
    if (!isDone()) emit selected(this);
    QWidget::mousePressEvent(e);
}
