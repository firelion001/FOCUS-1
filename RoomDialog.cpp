#include "RoomDialog.h"
#include "RoomClient.h"
#include "Kit.h"

RoomDialog::RoomDialog(RoomClient *room, const QString &nickname, QWidget *parent)
    : QDialog(parent), m_room(room), m_name(nickname),
      m_newCode(QString::number(QRandomGenerator::global()->bounded(1000, 10000))) {
    QVBoxLayout *body = Kit::makeShell(*this, Kit::Glyph::Users, 300, TR("roomTitle")).body;

    auto tabs = Kit::segments(body, {TR("roomCreate"), TR("roomJoin")}, 0, 0);
    connect(tabs, &QButtonGroup::idClicked, this, &RoomDialog::setMode);
    body->addSpacing(14);

    m_pages = new QStackedWidget;
    m_pages->addWidget(createPage());
    m_pages->addWidget(joinPage());
    body->addWidget(m_pages);

    m_status = Kit::wrapLabel("", "Note", 9);      // 「連線中…」或錯誤訊息
    m_status->setAlignment(Qt::AlignCenter);
    body->addSpacing(8);
    body->addWidget(m_status);

    m_okBtn = Kit::okCancel(*this, body, 14, 12, "").ok;
    connect(m_okBtn, &QPushButton::clicked, this, &RoomDialog::submit);

    connect(m_room, &RoomClient::joined, this, &QDialog::accept);
    connect(m_room, &RoomClient::joinFailed, this, [this](const QString &key) {
        m_okBtn->setEnabled(true);
        showStatus(TR(key.toUtf8()).replace("%1", typedCode()), true);
    });
    // 按取消或 Esc：如果正在連線就停止，免得之後在背景偷偷加入
    connect(this, &QDialog::rejected, this, [this] { if (!m_room->inRoom()) m_room->leave(); });
    setMode(0);
}

// 建立：顯示代碼＋複製
QWidget *RoomDialog::createPage() {
    auto code = Kit::label(m_newCode, "BigCode", 20, true);
    code->setAlignment(Qt::AlignCenter);
    QFont f = code->font();
    f.setLetterSpacing(QFont::AbsoluteSpacing, 8);
    code->setFont(f);

    auto copy = Kit::button(TR("copy"), "Ghost", 9);
    connect(copy, &QPushButton::clicked, this, [this, copy] {
        QGuiApplication::clipboard()->setText(m_newCode);
        copy->setText(TR("copied"));
        QTimer::singleShot(1500, copy, [copy] { copy->setText(TR("copy")); });
    });

    auto page = new QWidget;
    auto grid = new QGridLayout(page);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setVerticalSpacing(6);
    grid->setHorizontalSpacing(8);
    grid->setColumnStretch(0, 1);
    grid->addWidget(Kit::label(TR("roomShareCode"), "Field", 9), 0, 0, 1, 2);
    grid->addWidget(code, 1, 0);
    grid->addWidget(copy, 1, 1);
    return page;
}

// 加入：4 格代碼
QWidget *RoomDialog::joinPage() {
    auto page = new QWidget;
    auto grid = new QGridLayout(page);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(6);
    grid->addWidget(Kit::label(TR("roomCodeField"), "Field", 9), 0, 0, 1, 4);
    for (int i = 0; i < 4; ++i) {
        auto box = new QLineEdit;
        box->setObjectName("CodeBox");
        box->setMaxLength(1);
        box->setValidator(new QIntValidator(0, 9, box));
        box->setAlignment(Qt::AlignCenter);
        box->setFont(Kit::font(16, true));
        box->setFixedHeight(42);
        box->installEventFilter(this);
        connect(box, &QLineEdit::textEdited, this, [this, i](const QString &text) {
            showStatus("");
            if (text.isEmpty()) return;
            if (i < 3) m_boxes[i + 1]->setFocus();      // 自動跳下一格
            if (typedCode().size() == 4) submit();      // 打完第 4 個數字就連線
        });
        grid->addWidget(box, 1, i);
        m_boxes << box;
    }
    return page;
}

void RoomDialog::setMode(int mode) {
    m_pages->setCurrentIndex(mode);
    m_okBtn->setText(mode == 0 ? TR("roomEnter") : TR("roomJoinBtn"));
    m_okBtn->setEnabled(true);
    showStatus("");
    if (mode == 1) m_boxes[0]->setFocus();
}

void RoomDialog::submit() {
    if (m_pages->currentIndex() == 0) {
        m_okBtn->setEnabled(false);
        m_room->createRoom(m_newCode, m_name);
        return;
    }
    for (auto box : m_boxes)
        if (box->text().isEmpty()) return box->setFocus();   // 還沒打完：跳到第一個空格
    m_okBtn->setEnabled(false);
    showStatus(TR("roomConnecting"));
    m_room->joinRoom(typedCode(), m_name);
}

QString RoomDialog::typedCode() const {
    QString code;
    for (auto box : m_boxes) code += box->text();
    return code;
}

// 錯誤時文字和代碼框都變橘色
void RoomDialog::showStatus(const QString &text, bool error) {
    m_status->setText(text);
    m_status->setVisible(!text.isEmpty());
    Style::setProp(m_status, "error", error);
    for (auto box : m_boxes) Style::setProp(box, "error", error);
    adjustSize();
}

bool RoomDialog::eventFilter(QObject *obj, QEvent *ev) {
    const int i = m_boxes.indexOf(obj);
    if (i > 0 && ev->type() == QEvent::KeyPress && m_boxes[i]->text().isEmpty() &&
        static_cast<QKeyEvent *>(ev)->key() == Qt::Key_Backspace) {
        m_boxes[i - 1]->clear();
        m_boxes[i - 1]->setFocus();      // 空格按退格 → 回到前一格
        return true;
    }
    return QDialog::eventFilter(obj, ev);
}

// ---------- 第一次使用：問暱稱 ----------
QString RoomDialog::askNickname(QWidget *parent, const QString &current) {
    QDialog dlg(parent);
    QVBoxLayout *body = Kit::makeShell(dlg, Kit::Glyph::Users, 300, TR("nickTitle")).body;
    auto edit = new QLineEdit;
    edit->setMaxLength(16);
    body->addWidget(edit);
    body->addSpacing(6);
    body->addWidget(Kit::label(TR("nickNote"), "Note", 9));

    auto ok = Kit::okCancel(dlg, body, 14, 12, TR("next")).ok;
    ok->setEnabled(false);               // 沒填名字不能按
    connect(edit, &QLineEdit::textChanged, ok, [ok](const QString &t) { ok->setEnabled(!t.trimmed().isEmpty()); });
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    edit->setText(current);
    edit->setFocus();
    return dlg.exec() == QDialog::Accepted ? edit->text().trimmed() : QString();
}
