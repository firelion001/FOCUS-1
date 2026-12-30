#include "RoomWindow.h"
#include "RoomClient.h"
#include "Kit.h"
#include <QDateTime>
#include <QApplication>

static constexpr int PokeCooldownMs = 30000;   // 同一個人 30 秒內只能戳一次

// 狀態對應的顏色：專注綠、逾時橘、暫停灰、離線空心
static QColor stateColor(const Member &m) {
    const Style::Theme &t = Style::current();
    if (!m.online) return t.textDone;
    if (m.state == "over") return t.accent;
    if (m.state == "focus") return Style::focusGreen();
    return t.controlBorder;
}

static QString clockText(int seconds) {
    const int s = qAbs(seconds);
    return QString("%1%2:%3").arg(seconds < 0 ? "+" : "")
        .arg(s / 60, 2, 10, QChar('0')).arg(s % 60, 2, 10, QChar('0'));
}

RoomWindow::RoomWindow(RoomClient *room, QWidget *parent) : QDialog(parent), m_room(room) {
    Kit::Shell sh = Kit::makeShell(*this, Kit::Glyph::Users, 320);
    setModal(false);
    m_title = sh.title;
    m_icon = sh.icon;
    QVBoxLayout *body = sh.body;

    m_sub = Kit::label(QString(), "Note", 9);
    m_stats = Kit::label(QString(), "Note", 9);
    body->addWidget(m_sub);
    body->addSpacing(4);
    body->addWidget(m_stats);
    body->addSpacing(8);

    m_listHost = new QWidget;
    m_list = new QVBoxLayout(m_listHost);
    m_list->setContentsMargins(0, 0, 0, 0);
    m_list->setSpacing(0);
    body->addWidget(m_listHost);

    body->addSpacing(12);
    body->addWidget(Kit::line());
    body->addSpacing(12);
    m_hideBtn = Kit::button(QString(), "Ghost");
    m_leaveBtn = Kit::button(QString(), "Danger");
    connect(m_hideBtn, &QPushButton::clicked, this, &QWidget::hide);
    connect(m_leaveBtn, &QPushButton::clicked, this, &RoomWindow::leaveRequested);
    auto btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    btnRow->addStretch();
    btnRow->addWidget(m_hideBtn);
    btnRow->addWidget(m_leaveBtn);
    body->addLayout(btnRow);

    connect(m_room, &RoomClient::membersChanged, this, &RoomWindow::rebuild);
    retranslate();
}

void RoomWindow::applyTheme() {
    setStyleSheet(Kit::sheet());
    m_icon->setPixmap(Kit::circleIcon(Kit::Glyph::Users));
    rebuild();
}

void RoomWindow::retranslate() {
    m_title->setText(TR("roomTitle"));
    m_hideBtn->setText(TR("roomHide"));
    m_leaveBtn->setText(TR("roomLeave"));
    rebuild();
}

void RoomWindow::rebuild() {
    // 滑鼠按著不放時先不要重畫（不然按到一半按鈕被換掉，會按不到）；下一秒再更新
    if (QApplication::mouseButtons() != Qt::NoButton) return;

    // 清掉舊的每一列
    while (QLayoutItem *item = m_list->takeAt(0)) {
        if (QWidget *w = item->widget()) w->deleteLater();
        delete item;
    }

    const QList<Member> members = m_room->sortedMembers();
    int focus = 0, over = 0, paused = 0;
    for (const Member &m : members) {
        if (!m.online) continue;
        if (m.state == "focus") ++focus;
        else if (m.state == "over") ++over;
        else if (m.state == "pause" || m.state == "break") ++paused;   // 休息也算在暫停
    }
    m_sub->setText(TR("roomSub").arg(m_room->code()).arg(members.size()).arg(RoomClient::MaxMembers));
    m_stats->setText(TR("roomStats").arg(focus).arg(over).arg(paused));

    const Style::Theme &t = Style::current();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    bool first = true;
    for (const Member &m : members) {
        const bool isMe = (m.id == m_room->myId());

        auto row = new QWidget;
        auto h = new QHBoxLayout(row);
        h->setContentsMargins(0, 7, 0, 7);
        h->setSpacing(10);
        if (!first)   // 每一列上面一條細線
            row->setStyleSheet(QString("QWidget#RoomRow { border-top:1px solid %1; }").arg(t.panelBorder.name()));
        row->setObjectName("RoomRow");
        row->setAttribute(Qt::WA_StyledBackground);
        first = false;

        // 狀態點：離線是空心圈
        auto dot = new QLabel;
        dot->setFixedSize(10, 10);
        const QColor c = stateColor(m);
        dot->setStyleSheet(m.online
            ? QString("background:%1; border-radius:5px;").arg(c.name())
            : QString("background:transparent; border:1.5px solid %1; border-radius:5px;").arg(c.name()));
        h->addWidget(dot);

        // 名字（自己後面加「我」）＋ 任務名稱
        auto nameCol = new QVBoxLayout;
        nameCol->setSpacing(1);
        auto name = Kit::label(m.name + (isMe ? "  " + TR("me") : QString()), nullptr, 10);
        if (!m.online) name->setStyleSheet(QString("color:%1;").arg(t.textDone.name()));
        nameCol->addWidget(name);
        if (m.online && !m.task.isEmpty()) {
            auto task = Kit::label(m.task, "Note", 8);
            nameCol->addWidget(task);
        }
        h->addLayout(nameCol, 1);

        // 右邊：剩餘時間／暫停／離線
        QString status;
        QColor statusColor = t.text;
        if (!m.online)                { status = TR("offline");     statusColor = t.textDone; }
        else if (m.state == "pause")  { status = "❚❚";              statusColor = t.textDone; }
        else if (m.state == "break")  { status = "☕ " + clockText(m.remaining); statusColor = t.textDone; }
        else if (m.state == "idle")   { status = TR("idle");        statusColor = t.textDone; }
        else                          { status = clockText(m.remaining);
                                        if (m.state == "over") statusColor = t.accent; }
        auto statusLabel = Kit::label(status, nullptr, 11, m.state == "over");
        statusLabel->setStyleSheet(QString("color:%1;").arg(statusColor.name()));
        h->addWidget(statusLabel);

        // 戳一下：自己和離線的人沒有；對方逾時時按鈕變橘色
        if (isMe || !m.online) {
            auto spacer = new QWidget;
            spacer->setFixedSize(34, 26);
            h->addWidget(spacer);
        } else {
            auto poke = Kit::button(QString(), "Chip", 10);
            poke->setFixedSize(34, 26);
            poke->setProperty("hot", m.state == "over");
            const bool cooling = now - m_lastPoke.value(m.id, 0) < PokeCooldownMs;
            poke->setText(cooling ? "✓" : "👋");
            poke->setEnabled(!cooling);
            poke->setToolTip(cooling ? TR("pokeSent") : TR("pokeTip"));
            const QString id = m.id;
            connect(poke, &QPushButton::clicked, this, [this, id] {
                m_room->poke(id);
                m_lastPoke[id] = QDateTime::currentMSecsSinceEpoch();
                rebuild();
            });
            h->addWidget(poke);
        }
        m_list->addWidget(row);
    }
    adjustSize();
}
