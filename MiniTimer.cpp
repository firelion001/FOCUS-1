#include "MiniTimer.h"
#include "Style.h"
#include "I18n.h"
#include <QLabel>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPixmap>
#include <QWindow>
#include <QScreen>
#include <QPainter>
#include <QTimer>

// 共讀房間的狀態小圓點（實心 = 在線上，空心 = 離線）
class DotsBar : public QWidget {
public:
    explicit DotsBar(QWidget *parent = nullptr) : QWidget(parent) {}
    void setDots(const QList<QColor> &colors, const QList<bool> &online) {
        m_colors = colors;
        m_online = online;
        updateGeometry();
        update();
    }
    QSize sizeHint() const override {
        return QSize(qMax(0, int(m_colors.size()) * (Size + Gap) - Gap), Size + 2);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        for (int i = 0; i < m_colors.size(); ++i) {
            const QRectF r(i * (Size + Gap) + 0.75, 1.75, Size - 1.5, Size - 1.5);
            if (m_online.value(i, true)) {
                p.setPen(Qt::NoPen);
                p.setBrush(m_colors[i]);
            } else {
                p.setPen(QPen(m_colors[i], 1.2));
                p.setBrush(Qt::NoBrush);
            }
            p.drawEllipse(r);
        }
    }
private:
    static constexpr int Size = 7;
    static constexpr int Gap = 4;
    QList<QColor> m_colors;
    QList<bool> m_online;
};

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

    // 透明視窗上用「次像素反鋸齒」會出現藍紅色毛邊、看起來很糊，所以改用一般灰階反鋸齒
    auto crisp = [](QFont f) {
        f.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
        f.setHintingPreference(QFont::PreferFullHinting);
        return f;
    };

    m_name = new QLabel;
    m_name->setFont(crisp(Style::monoFont(10)));

    m_end = new QLabel;
    m_end->setFont(crisp(Style::monoFont(8)));
    m_end->setVisible(false);

    m_time = new QLabel("00:00");
    m_time->setFont(crisp(Style::monoFont(16, true)));

    auto row = new QHBoxLayout(m_card);
    row->setContentsMargins(10, 8, 12, 8);
    row->setSpacing(10);
    row->addWidget(m_logo);
    // 名稱和預計完成時間上下兩行
    auto textCol = new QVBoxLayout;
    textCol->setSpacing(1);
    textCol->addWidget(m_name);
    textCol->addWidget(m_end);
    m_dots = new DotsBar;
    m_dots->setVisible(false);
    textCol->addWidget(m_dots);
    row->addLayout(textCol);
    row->addWidget(m_time);

    applyTheme();
}

void MiniTimer::setTaskName(const QString &name) {
    m_hasTask = true;
    m_taskName = name;
    if (m_pokeText.isEmpty()) m_name->setText(name.toUpper());
    setRemaining(m_remaining);
    adjustSize();
}

void MiniTimer::setNoTask() {
    m_hasTask = false;
    m_taskName.clear();
    if (m_pokeText.isEmpty()) m_name->setText(TR("noTask"));
    m_end->clear();
    m_end->setVisible(false);
    setRemaining(0);
    adjustSize();
}

void MiniTimer::retranslate() {
    if (!m_hasTask) setNoTask();
}

void MiniTimer::setRemaining(int seconds) {
    m_remaining = seconds;
    const bool over = m_hasTask && seconds < 0;
    const int s = qAbs(seconds);
    // 沒有任務時不顯示時間
    m_time->setText(!m_hasTask ? QString("--:--")
                               : QString("%1%2:%3")
                                     .arg(over ? "+" : "")
                                     .arg(s / 60, 2, 10, QChar('0'))
                                     .arg(s % 60, 2, 10, QChar('0')));

    applyColors();
}

void MiniTimer::setPulse(qreal p) {
    m_pulse = p;
    applyColors();
}

// 依目前主題、是否逾時、呼吸燈亮度決定顏色
// 逾時時底色維持深色，只有外框和數字慢慢亮暗，才不會一直搶走注意力
void MiniTimer::applyColors() {
    const Style::Theme &t = Style::current();
    const bool over = m_hasTask && m_remaining < 0;
    const bool breathing = over && m_pulse >= 0;

    QColor border = t.panelBorder;
    QColor number = t.lcdText;
    if (over) {
        border = breathing ? Style::mix(t.panelBorder, t.accent, 0.8 * m_pulse) : t.accent;
        number = breathing ? Style::mix(t.lcd, t.over, 0.4 + 0.6 * m_pulse) : t.accent;
    }
    if (!m_pokeText.isEmpty()) border = t.accent;          // 被戳的 3 秒內外框亮起
    m_card->setStyleSheet(QString("QWidget#MiniCard { background:%1; border:1px solid %2; border-radius:10px; }")
                              .arg(t.panel.name(), border.name()));
    m_name->setStyleSheet(QString("color:%1; background:transparent;")
                              .arg(m_pokeText.isEmpty() ? t.label.name() : t.text.name()));
    m_end->setStyleSheet(QString("color:%1; background:transparent;")
                             .arg(m_endOver ? t.accent.name() : t.textDone.name()));
    m_time->setStyleSheet(QString("background:%1; color:%2; border-radius:4px; padding:2px 8px;")
                              .arg(t.lcd.name(), number.name()));
}

void MiniTimer::setEndText(const QString &text, bool over) {
    if (!m_hasTask || text.isEmpty()) {
        if (m_end->isVisible()) { m_end->setVisible(false); adjustSize(); }
        return;
    }
    const bool changedLayout = !m_end->isVisible();
    m_end->setText(text);
    if (over != m_endOver) {
        m_endOver = over;
        setRemaining(m_remaining);          // 重新上色（逾時變橘色）
    }
    m_end->setVisible(true);
    if (changedLayout || m_end->sizeHint().width() > m_end->width()) adjustSize();
}

void MiniTimer::applyTheme() {
    updateLogo();
    setRemaining(m_remaining);   // 用新主題重新上色
}

// 依螢幕縮放比例產生清楚的 logo
// 例如 Retina / 150% 縮放的螢幕，22 px 實際需要 33～44 個像素，不然會被放大而變糊
void MiniTimer::updateLogo() {
    const qreal dpr = devicePixelRatioF();
    QPixmap pm = QPixmap(Style::logoPath(1024))    // 用 1024 px 的高畫質原圖來縮，細節最完整
                     .scaled(QSize(22, 22) * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);
    m_logo->setPixmap(pm);
}

void MiniTimer::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    updateLogo();
    // 拖到另一個解析度不同的螢幕時也重新產生
    if (windowHandle())
        connect(windowHandle(), &QWindow::screenChanged, this, &MiniTimer::updateLogo,
                Qt::UniqueConnection);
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

// ======================= 共讀房間 =======================

void MiniTimer::setRoomDots(const QList<QColor> &colors, const QList<bool> &online, const QStringList &names) {
    const bool wasVisible = m_dots->isVisible();
    m_dots->setDots(colors, online);
    m_dots->setToolTip(names.join("\n"));     // 滑鼠移上去看名字
    m_dots->setVisible(!colors.isEmpty());
    if (wasVisible != m_dots->isVisible()) adjustSize();
}

void MiniTimer::showPoke(const QString &text) {
    m_pokeText = text;
    m_name->setText(text);
    applyColors();
    adjustSize();
    const int serial = ++m_pokeSerial;
    QTimer::singleShot(3000, this, [this, serial] {
        if (serial != m_pokeSerial) return;     // 期間又被戳了，交給新的計時器
        m_pokeText.clear();
        m_name->setText(m_hasTask ? m_taskName.toUpper() : TR("noTask"));
        applyColors();
        adjustSize();
    });
}
