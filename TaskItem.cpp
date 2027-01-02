#include "TaskItem.h"
#include "Style.h"
#include "I18n.h"

// 做一個小標籤；role 對應 Style.h 裡的 QLabel[role="..."]
static QLabel *makeLabel(const QString &text, const char *role, int pt, bool bold = false) {
    auto l = new QLabel(text);
    l->setProperty("role", role);
    l->setFont(Style::monoFont(pt, bold));
    return l;
}

TaskItem::TaskItem(const History::Record &i) : info(i) {
    setObjectName("TaskItem");
    setAttribute(Qt::WA_StyledBackground);   // 讓 QSS 背景生效
    setCursor(Qt::PointingHandCursor);

    m_check = new QCheckBox(info.displayName().toUpper());
    m_check->setFont(Style::monoFont(12));
    m_check->setCursor(Qt::PointingHandCursor);
    connect(m_check, &QCheckBox::clicked, this, [this](bool checked) {
        // 先還原，交給主視窗決定要不要記錄時間，再由 setDone() 真正打勾或取消
        m_check->setChecked(!checked);
        if (checked) emit doneRequested(this);
        else         emit reopenRequested(this);
    });

    m_handle = makeLabel("⋮⋮", "caption", 11, true);
    m_handle->setCursor(Qt::OpenHandCursor);
    m_diffTag = makeLabel("", info.difficulty == 3 ? "tagHard" : "tag", 9);   // 困難用橘色
    m_result = makeLabel("", "caption", 9);
    m_result->hide();

    m_dot = new QLabel;
    m_dot->setFixedSize(8, 8);
    m_dot->setStyleSheet("background:#E8572A; border-radius:4px;");
    m_dot->hide();

    m_deleteBtn = new QPushButton("✕");
    m_deleteBtn->setObjectName("DeleteBtn");
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    connect(m_deleteBtn, &QPushButton::clicked, this, [this] { emit deleteRequested(this); });

    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setRange(1, 180);
    m_slider->setValue(info.estimate / 60);
    m_slider->setMinimumHeight(28);          // 留足高度，圓形把手才不會被切掉
    m_slider->setCursor(Qt::ArrowCursor);

    m_spin = new QSpinBox;
    m_spin->setProperty("role", "lcd");
    m_spin->setRange(1, 180);
    m_spin->setValue(info.estimate / 60);
    m_spin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // 不要上下箭頭，看起來像小螢幕
    m_spin->setAlignment(Qt::AlignCenter);
    m_spin->setKeyboardTracking(false);      // 打完按 Enter 或點別處才生效
    m_spin->setFixedWidth(56);
    m_spin->setFont(Style::monoFont(13));
    m_spin->setCursor(Qt::IBeamCursor);
    m_spin->findChild<QLineEdit *>()->setAcceptDrops(false);   // 任務拖到數字框上時，交給清單處理

    // 滑桿和數字框雙向連動（值沒變時 Qt 不會再發訊號，所以不會無限循環）
    connect(m_slider, &QSlider::valueChanged, m_spin, &QSpinBox::setValue);
    connect(m_spin, &QSpinBox::valueChanged, m_slider, &QSlider::setValue);
    connect(m_spin, &QSpinBox::valueChanged, this, &TaskItem::minutesChanged);

    auto top = new QHBoxLayout;
    top->addWidget(m_handle);
    top->addSpacing(4);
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

int TaskItem::minutes() const { return m_spin->value(); }
bool TaskItem::isDone() const { return m_check->isChecked(); }

// 所有會隨語言改變的文字都放這裡
void TaskItem::retranslate() {
    m_diffTag->setText(I18n::difficulty(info.difficulty));
    m_check->setToolTip(TR("checkTip"));
    m_deleteBtn->setToolTip(TR("deleteTip"));
    m_handle->setToolTip(TR("dragTip"));
    m_spin->setToolTip(TR("spinTip"));

    const int actual = (m_doneSeconds + 30) / 60, diff = actual - minutes();
    m_result->setText(m_doneSeconds < 0 ? TR("doneNoTime")
                                        : TR("doneResult").arg(minutes()).arg(actual).arg(diff >= 0 ? "+" : "").arg(diff));
}

void TaskItem::setActive(bool on) {
    m_dot->setVisible(on);
    Style::setProp(this, "active", on);
}

void TaskItem::setDone(bool done, int actualSeconds) {
    m_check->setChecked(done);
    QFont f = m_check->font();
    f.setStrikeOut(done);                    // 完成的任務畫刪除線
    m_check->setFont(f);
    m_slider->setEnabled(!done);
    m_spin->setEnabled(!done);
    m_doneSeconds = actualSeconds;
    retranslate();
    m_result->setVisible(done);
    if (done) setActive(false);
}

void TaskItem::contextMenuEvent(QContextMenuEvent *e) {
    QMenu menu(this);
    if (isDone()) menu.addAction(TR("undoDone"), this, [this] { emit reopenRequested(this); });
    else          menu.addAction(TR("markDone"), this, [this] { emit doneRequested(this); });
    menu.addSeparator();
    menu.addAction(TR("moveUp"),   this, [this] { emit moveRequested(this, -1); });
    menu.addAction(TR("moveDown"), this, [this] { emit moveRequested(this, +1); });
    menu.addSeparator();
    menu.addAction(TR("deleteTask"), this, [this] { emit deleteRequested(this); });
    menu.exec(e->globalPos());
}

// ---- 點一下 = 選這項；按住拖曳 = 調整順序 ----
void TaskItem::mousePressEvent(QMouseEvent *e) {
    m_pressed = (e->button() == Qt::LeftButton);
    m_pressPos = e->position().toPoint();
}

void TaskItem::mouseMoveEvent(QMouseEvent *e) {
    // 移動距離太短當作手抖，不算拖曳
    if (!m_pressed || (e->position().toPoint() - m_pressPos).manhattanLength() < QApplication::startDragDistance())
        return;
    m_pressed = false;

    // 拖曳時跟著滑鼠的是這一列的半透明截圖
    const QPixmap shot = grab();
    QPixmap ghost(shot.size());
    ghost.setDevicePixelRatio(shot.devicePixelRatio());
    ghost.fill(Qt::transparent);
    QPainter p(&ghost);
    p.setOpacity(0.75);
    p.drawPixmap(0, 0, shot);
    p.end();

    auto mime = new QMimeData;
    mime->setData("application/x-focus1-task", {});   // 只用來辨認是任務在拖
    auto drag = new QDrag(this);
    drag->setMimeData(mime);
    drag->setPixmap(ghost);
    drag->setHotSpot(m_pressPos);
    setCursor(Qt::ClosedHandCursor);
    drag->exec(Qt::MoveAction);      // 放開之前會停在這裡，主視窗負責實際移動
    setCursor(Qt::PointingHandCursor);
}

void TaskItem::mouseReleaseEvent(QMouseEvent *) {
    if (m_pressed && !isDone()) emit selected(this);   // 有按下、沒有拖曳 → 點一下選這項
    m_pressed = false;
}
