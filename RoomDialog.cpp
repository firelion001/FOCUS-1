#include "RoomDialog.h"
#include "RoomClient.h"
#include "Kit.h"
#include <QStackedWidget>
#include <QLineEdit>
#include <QButtonGroup>
#include <QClipboard>
#include <QIntValidator>
#include <QKeyEvent>
#include <QTimer>

RoomDialog::RoomDialog(RoomClient *room, const QString &nickname, QWidget *parent)
    : QDialog(parent), m_room(room), m_name(nickname), m_newCode(RoomClient::randomCode()) {
    Kit::Shell sh = Kit::makeShell(*this, Kit::Glyph::Users, 300);
    sh.title->setText(TR("roomTitle"));
    QVBoxLayout *body = sh.body;

    // ---- 建立／加入：三段式按鈕（這裡是兩段）----
    auto group = new QButtonGroup(this);
    auto segRow = new QHBoxLayout;
    segRow->setSpacing(0);
    const char *keys[] = {"roomCreate", "roomJoin"};
    for (int i = 0; i < 2; ++i) {
        auto b = Kit::button(TR(keys[i]), "Seg");
        b->setCheckable(true);
        b->setProperty("pos", i == 0 ? "first" : "last");
        group->addButton(b, i);
        segRow->addWidget(b, 1);
        m_seg << b;
    }
    body->addLayout(segRow);
    body->addSpacing(14);

    m_pages = new QStackedWidget;

    // ---- 建立：顯示代碼＋複製 ----
    auto createPage = new QWidget;
    auto cv = new QVBoxLayout(createPage);
    cv->setContentsMargins(0, 0, 0, 0);
    cv->setSpacing(6);
    cv->addWidget(Kit::label(TR("roomShareCode"), "Field", 9));
    m_codeLabel = Kit::label(m_newCode, "BigCode", 20, true);
    m_codeLabel->setAlignment(Qt::AlignCenter);
    QFont codeFont = m_codeLabel->font();
    codeFont.setLetterSpacing(QFont::AbsoluteSpacing, 8);
    m_codeLabel->setFont(codeFont);
    m_copyBtn = Kit::button(TR("copy"), "Ghost", 9);
    connect(m_copyBtn, &QPushButton::clicked, this, [this] {
        QGuiApplication::clipboard()->setText(m_newCode);
        m_copyBtn->setText(TR("copied"));
        QTimer::singleShot(1500, this, [this] { m_copyBtn->setText(TR("copy")); });
    });
    auto codeRow = new QHBoxLayout;
    codeRow->setSpacing(8);
    codeRow->addWidget(m_codeLabel, 1);
    codeRow->addWidget(m_copyBtn);
    cv->addLayout(codeRow);
    m_pages->addWidget(createPage);

    // ---- 加入：4 格代碼 ----
    auto joinPage = new QWidget;
    auto jv = new QVBoxLayout(joinPage);
    jv->setContentsMargins(0, 0, 0, 0);
    jv->setSpacing(6);
    jv->addWidget(Kit::label(TR("roomCodeField"), "Field", 9));
    auto boxRow = new QHBoxLayout;
    boxRow->setSpacing(6);
    for (int i = 0; i < 4; ++i) {
        auto box = new QLineEdit;
        box->setObjectName("CodeBox");
        box->setMaxLength(1);
        box->setValidator(new QIntValidator(0, 9, box));
        box->setAlignment(Qt::AlignCenter);
        box->setFont(Kit::font(16, true));
        box->setFixedHeight(42);
        box->installEventFilter(this);
        connect(box, &QLineEdit::textEdited, this, [this, i](const QString &t) {
            showError(QString());
            if (t.isEmpty()) return;
            if (i < 3) m_boxes[i + 1]->setFocus();      // 自動跳下一格
            if (typedCode().size() == 4) startJoin();   // 打完第 4 個數字就連線
        });
        boxRow->addWidget(box, 1);
        m_boxes << box;
    }
    jv->addLayout(boxRow);
    m_pages->addWidget(joinPage);
    body->addWidget(m_pages);

    // 狀態／錯誤訊息
    m_status = Kit::label(QString(), "Note", 9);
    m_status->setWordWrap(true);
    m_status->setAlignment(Qt::AlignCenter);
    m_status->setVisible(false);
    body->addSpacing(8);
    body->addWidget(m_status);

    // ---- 取消／確定 ----
    body->addSpacing(14);
    body->addWidget(Kit::line());
    body->addSpacing(12);
    auto cancelBtn = Kit::button(TR("cancel"), "Ghost");
    m_okBtn = Kit::button(QString(), "Primary");
    m_okBtn->setDefault(true);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    // 按取消或 Esc：如果正在連線就停止，免得之後在背景偷偷加入
    connect(this, &QDialog::rejected, this, [this] {
        if (!m_room->inRoom()) m_room->leave();
    });
    connect(m_okBtn, &QPushButton::clicked, this, [this] {
        if (m_mode == 0) {
            m_okBtn->setEnabled(false);
            m_room->createRoom(m_newCode, m_name);
        } else {
            startJoin();
        }
    });
    auto btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(m_okBtn);
    body->addLayout(btnRow);

    // ---- 連線結果 ----
    connect(m_room, &RoomClient::joined, this, &QDialog::accept);
    connect(m_room, &RoomClient::joinFailed, this, [this](const QString &key) {
        m_okBtn->setEnabled(true);
        showError(key == "roomErrNotFound" ? TR(key.toUtf8().constData()).arg(typedCode())
                                           : TR(key.toUtf8().constData()));
        for (auto b : m_boxes) {
            b->setProperty("error", true);
            b->style()->unpolish(b);
            b->style()->polish(b);
        }
    });

    connect(group, &QButtonGroup::idClicked, this, &RoomDialog::setMode);
    m_seg[0]->setChecked(true);
    setMode(0);
}

void RoomDialog::setMode(int mode) {
    m_mode = mode;
    m_pages->setCurrentIndex(mode);
    m_okBtn->setText(mode == 0 ? TR("roomEnter") : TR("roomJoinBtn"));
    m_okBtn->setEnabled(true);
    showError(QString());
    if (mode == 1) m_boxes[0]->setFocus();
}

QString RoomDialog::typedCode() const {
    QString code;
    for (auto b : m_boxes) code += b->text();
    return code;
}

void RoomDialog::startJoin() {
    if (typedCode().size() != 4) {
        // 還沒打完：跳到第一個空格
        for (auto b : m_boxes)
            if (b->text().isEmpty()) { b->setFocus(); break; }
        return;
    }
    for (auto b : m_boxes) {
        b->setProperty("error", false);
        b->style()->unpolish(b);
        b->style()->polish(b);
    }
    m_status->setObjectName("Note");
    m_status->setText(TR("roomConnecting"));
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
    m_status->setVisible(true);
    m_okBtn->setEnabled(false);
    m_room->joinRoom(typedCode(), m_name);
}

void RoomDialog::showError(const QString &text) {
    m_status->setObjectName("Error");
    m_status->setText(text);
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
    m_status->setVisible(!text.isEmpty());
    adjustSize();
}

bool RoomDialog::eventFilter(QObject *obj, QEvent *ev) {
    if (ev->type() == QEvent::KeyPress) {
        auto key = static_cast<QKeyEvent *>(ev);
        const int i = m_boxes.indexOf(qobject_cast<QLineEdit *>(obj));
        if (i > 0 && key->key() == Qt::Key_Backspace && m_boxes[i]->text().isEmpty()) {
            m_boxes[i - 1]->clear();
            m_boxes[i - 1]->setFocus();      // 空格按退格 → 回到前一格
            return true;
        }
    }
    return QDialog::eventFilter(obj, ev);
}

// ---------- 第一次使用：問暱稱 ----------
QString RoomDialog::askNickname(QWidget *parent, const QString &current) {
    QDialog dlg(parent);
    Kit::Shell sh = Kit::makeShell(dlg, Kit::Glyph::Users, 300);
    sh.title->setText(TR("nickTitle"));
    auto edit = new QLineEdit(current);
    edit->setMaxLength(16);
    sh.body->addWidget(edit);
    sh.body->addSpacing(6);
    sh.body->addWidget(Kit::label(TR("nickNote"), "Note", 9));
    sh.body->addSpacing(14);
    sh.body->addWidget(Kit::line());
    sh.body->addSpacing(12);
    auto cancelBtn = Kit::button(TR("cancel"), "Ghost");
    auto okBtn = Kit::button(TR("next"), "Primary");
    okBtn->setDefault(true);
    okBtn->setEnabled(!current.trimmed().isEmpty());
    QObject::connect(edit, &QLineEdit::textChanged, okBtn,
                     [okBtn](const QString &t) { okBtn->setEnabled(!t.trimmed().isEmpty()); });
    QObject::connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    QObject::connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto row = new QHBoxLayout;
    row->setSpacing(8);
    row->addStretch();
    row->addWidget(cancelBtn);
    row->addWidget(okBtn);
    sh.body->addLayout(row);
    edit->setFocus();
    return dlg.exec() == QDialog::Accepted ? edit->text().trimmed() : QString();
}
