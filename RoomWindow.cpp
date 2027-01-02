#include "RoomWindow.h"
#include "RoomClient.h"

static constexpr int PokeCooldownSecs = 30;   // 同一個人 30 秒內只能戳一次

RoomWindow::RoomWindow(RoomClient *room, QWidget *parent)
    : QDialog(parent), m_room(room), m_shell(Kit::makeShell(*this, Kit::Glyph::Users, 320, "")) {
    QVBoxLayout *body = m_shell.body;
    m_sub = Kit::label("", "Note", 9);
    m_stats = Kit::label("", "Note", 9);
    m_list = new QVBoxLayout;
    m_list->setSpacing(0);
    body->addWidget(m_sub);
    body->addSpacing(4);
    body->addWidget(m_stats);
    body->addSpacing(8);
    body->addLayout(m_list);

    m_hideBtn = Kit::button("", "Ghost");
    m_leaveBtn = Kit::button("", "Danger");
    connect(m_hideBtn, &QPushButton::clicked, this, &QWidget::hide);
    connect(m_leaveBtn, &QPushButton::clicked, this, &RoomWindow::leaveRequested);
    Kit::footer(body, 12, 12, {m_hideBtn, m_leaveBtn});

    connect(m_room, &RoomClient::membersChanged, this, &RoomWindow::rebuild);
    refresh();
}

void RoomWindow::refresh() {
    setStyleSheet(Kit::sheet());
    m_shell.icon->setPixmap(Kit::circleIcon(Kit::Glyph::Users));
    m_shell.title->setText(TR("roomTitle"));
    m_hideBtn->setText(TR("roomHide"));
    m_leaveBtn->setText(TR("roomLeave"));
    rebuild();
}

void RoomWindow::rebuild() {
    // 滑鼠按著不放時先不要重畫（不然按到一半按鈕被換掉，會按不到）；下一秒再更新
    if (QApplication::mouseButtons() != Qt::NoButton) return;

    while (QLayoutItem *item = m_list->takeAt(0)) {      // 清掉舊的每一列
        item->widget()->deleteLater();
        delete item;
    }

    const QList<Member> members = m_room->sortedMembers();
    QHash<QString, int> count;                           // 每種狀態有幾個人（離線的不算）
    for (const Member &m : members) {
        if (m.online) ++count[m.state];
        m_list->addWidget(makeRow(m, m_list->count() == 0));
    }
    m_sub->setText(TR("roomSub").arg(m_room->code()).arg(members.size()).arg(RoomClient::MaxMembers));
    m_stats->setText(TR("roomStats").arg(count["focus"]).arg(count["over"]).arg(count["pause"] + count["break"]));
    adjustSize();
}

// 一個人一列：狀態點、名字和任務、剩餘時間、戳一下按鈕
QWidget *RoomWindow::makeRow(const Member &m, bool first) {
    const Style::Theme &t = Style::current();
    const bool isMe = (m.id == m_room->myId());

    auto row = new QWidget;
    row->setObjectName("RoomRow");
    row->setAttribute(Qt::WA_StyledBackground);
    if (!first) row->setStyleSheet(Style::fill("#RoomRow { border-top:1px solid {panelBorder}; }"));
    auto h = new QHBoxLayout(row);
    h->setContentsMargins(0, 7, 0, 7);
    h->setSpacing(10);

    auto dot = new QLabel;                               // 離線是空心圈
    dot->setFixedSize(10, 10);
    dot->setStyleSheet(QString(m.online ? "background:%1; border-radius:5px;"
                                        : "background:transparent; border:1.5px solid %1; border-radius:5px;")
                           .arg(Style::stateColor(m.online, m.state).name()));
    h->addWidget(dot);

    auto nameCol = new QVBoxLayout;
    nameCol->setSpacing(1);
    auto name = Kit::label(m.name + (isMe ? "  " + TR("me") : ""), m.online ? "" : "Footer", 10);
    nameCol->addWidget(name);
    if (m.online && !m.task.isEmpty()) nameCol->addWidget(Kit::label(m.task, "Note", 8));
    h->addLayout(nameCol, 1);

    QString status = Style::clock(m.remaining);
    QColor color = t.textDone;
    if (!m.online)               status = TR("offline");
    else if (m.state == "pause") status = "❚❚";
    else if (m.state == "break") status = "☕ " + status;
    else if (m.state == "idle")  status = TR("idle");
    else                         color = (m.state == "over") ? t.accent : t.text;
    auto statusLabel = Kit::label(status, "", 11, m.state == "over");
    statusLabel->setStyleSheet("color:" + color.name());
    h->addWidget(statusLabel);

    if (isMe || !m.online) {
        h->addSpacerItem(new QSpacerItem(44, 26));       // 沒有按鈕，留一樣大的空白才會對齊
        return row;
    }
    const bool cooling = m_lastPoke.contains(m.id) && m_lastPoke[m.id].secsTo(QDateTime::currentDateTime()) < PokeCooldownSecs;
    auto poke = Kit::button(cooling ? "✓" : "👋", "Chip");
    poke->setFixedSize(34, 26);
    poke->setProperty("hot", m.state == "over");         // 對方逾時 → 按鈕變橘色
    poke->setEnabled(!cooling);
    poke->setToolTip(cooling ? TR("pokeSent") : TR("pokeTip"));
    connect(poke, &QPushButton::clicked, this, [this, id = m.id] {
        m_room->poke(id);
        m_lastPoke[id] = QDateTime::currentDateTime();
        rebuild();
    });
    h->addWidget(poke);
    return row;
}
