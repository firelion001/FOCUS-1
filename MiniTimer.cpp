#include "MiniTimer.h"
#include "Kit.h"

// 共讀房間的狀態小圓點（實心 = 在線上，空心 = 離線）
class DotsBar : public QWidget {
public:
    QList<Member> members;
    QSize sizeHint() const override { return QSize(qMax(0, int(members.size()) * 11 - 4), 9); }   // 每顆 7，間隔 4
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        for (int i = 0; i < members.size(); ++i) {
            const Member &m = members[i];
            const QColor c = Style::stateColor(m.online, m.state);
            p.setPen(m.online ? QPen(Qt::NoPen) : QPen(c, 1.2));
            p.setBrush(m.online ? QBrush(c) : QBrush(Qt::NoBrush));
            p.drawEllipse(QRectF(i * 11 + 0.75, 1.75, 5.5, 5.5));
        }
    }
};

MiniTimer::MiniTimer() {
    // 無邊框 + 永遠置頂 + 不在工作列多一個圖示
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);   // 視窗透明，只畫圓角卡片，四個角才不會露出直角
    setCursor(Qt::SizeAllCursor);
    installEventFilter(new Kit::DragMover(this));

    m_card = new QWidget;
    m_card->setObjectName("MiniCard");
    m_card->setAttribute(Qt::WA_StyledBackground);
    auto outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(m_card);

    auto makeLabel = [](const char *name, int pt, bool bold = false) {
        auto l = Kit::label("", name, pt, bold);
        QFont f = l->font();
        f.setHintingPreference(QFont::PreferFullHinting);   // 小字更銳利
        l->setFont(f);
        return l;
    };
    m_logo = new QLabel;
    m_logo->setFixedSize(22, 22);
    m_name = makeLabel("Name", 10);
    m_end  = makeLabel("End", 8);
    m_end->hide();
    m_time = makeLabel("Time", 16, true);
    m_dots = new DotsBar;
    m_dots->hide();

    auto textCol = new QVBoxLayout;               // 名稱、預計完成時間、狀態點，由上到下
    textCol->setSpacing(1);
    textCol->addWidget(m_name);
    textCol->addWidget(m_end);
    textCol->addWidget(m_dots);
    auto row = new QHBoxLayout(m_card);
    row->setContentsMargins(10, 8, 12, 8);
    row->setSpacing(10);
    row->addWidget(m_logo);
    row->addLayout(textCol);
    row->addWidget(m_time);

    m_pokeTimer = new QTimer(this);               // 又被戳時會重新計時 3 秒
    m_pokeTimer->setSingleShot(true);
    connect(m_pokeTimer, &QTimer::timeout, this, [this] { m_poke.clear(); updateName(); });

    setTask("");
    applyTheme();
}

void MiniTimer::setTask(const QString &name) {
    m_task = name;
    if (name.isEmpty()) setEndText("", false);
    setRemaining(name.isEmpty() ? 0 : m_remaining);
    updateName();
}

void MiniTimer::updateName() {
    m_name->setText(!m_poke.isEmpty() ? m_poke : m_task.isEmpty() ? TR("noTask") : m_task.toUpper());
    applyColors();
    adjustSize();
}

void MiniTimer::showPoke(const QString &text) {
    m_poke = text;
    m_pokeTimer->start(3000);
    updateName();
}

void MiniTimer::setRemaining(int seconds) {
    m_remaining = seconds;
    m_time->setText(m_task.isEmpty() ? "--:--" : Style::clock(seconds));
    applyColors();
}

void MiniTimer::setPulse(qreal p) {
    m_pulse = p;
    applyColors();
}

void MiniTimer::setEndText(const QString &text, bool over) {
    m_over = over;
    m_end->setText(text);
    m_end->setVisible(!text.isEmpty());
    applyColors();
    adjustSize();
}

void MiniTimer::setMembers(const QList<Member> &members) {
    QStringList names;
    for (const Member &m : members) names << m.name;
    m_dots->members = members;
    m_dots->setToolTip(names.join("\n"));         // 滑鼠移上去看名字
    m_dots->setVisible(!members.isEmpty());
    m_dots->updateGeometry();
    m_dots->update();
    adjustSize();
}

// 依主題、是否逾時、呼吸燈亮度決定顏色
// 逾時時底色不變，只有外框和數字慢慢亮暗，才不會一直搶走注意力
void MiniTimer::applyColors() {
    const Style::Theme &t = Style::current();
    QColor border = t.panelBorder, number = t.lcdText;
    if (!m_task.isEmpty() && m_remaining < 0) {
        border = m_pulse < 0 ? t.accent : Style::mix(t.panelBorder, t.accent, 0.8 * m_pulse);
        number = m_pulse < 0 ? t.accent : Style::mix(t.lcd, t.over, 0.4 + 0.6 * m_pulse);
    }
    if (!m_poke.isEmpty()) border = t.accent;     // 被戳的 3 秒內外框亮起

    m_card->setStyleSheet(Style::fill(QString(R"(
        #MiniCard { background:{panel}; border:1px solid %1; border-radius:10px; }
        QLabel { background:transparent; }
        #Name { color:%2; }
        #End  { color:%3; }
        #Time { background:{lcd}; color:%4; border-radius:4px; padding:2px 8px; }
    )").arg(border.name(), m_poke.isEmpty() ? "{label}" : "{text}", m_over ? "{accent}" : "{textDone}", number.name())));
}

void MiniTimer::applyTheme() {
    updateLogo();
    applyColors();
}

// 例如 150% 縮放的螢幕，22 px 實際需要 33 個像素，不照比例產生就會變糊
void MiniTimer::updateLogo() {
    const qreal dpr = devicePixelRatioF();
    QPixmap pm = QPixmap(Style::logoPath()).scaled(QSize(22, 22) * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);
    m_logo->setPixmap(pm);
}

void MiniTimer::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    updateLogo();
    // 拖到另一個解析度不同的螢幕時也重新產生
    connect(windowHandle(), &QWindow::screenChanged, this, &MiniTimer::updateLogo, Qt::UniqueConnection);
}
