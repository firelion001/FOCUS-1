#pragma once
#include "Style.h"
#include "I18n.h"
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QAbstractButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QMouseEvent>
#include <QGuiApplication>
#include <QStyle>
#include <functional>

// 新增、設定、刪除確認三個視窗共用的外觀元件
// 無邊框圓角卡片 + 左上角橘色圓圈圖示 + 統一的按鈕與欄位樣式
namespace Kit {

// ---------- 字型：透明視窗上關掉「次像素反鋸齒」，字才不會有彩色毛邊 ----------
inline QFont font(int pt, bool bold = false) {
    QFont f = Style::monoFont(pt, bold);
    f.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
    return f;
}

// 用電腦上「最高」的縮放比例來畫圖示：5K / Retina 螢幕上也會很銳利
inline qreal bestDpr() { return qMax<qreal>(1.0, qGuiApp->devicePixelRatio()); }

// ---------- 左上角的橘色圓圈圖示（全部用程式畫，任何解析度都清楚）----------
enum class Glyph { Plus, Gear, Trash, Users, Exit, Hand };

inline QPixmap circleIcon(Glyph g, qreal dpr = bestDpr()) {
    const Style::Theme &t = Style::current();
    QPixmap pm(QSize(36, 36) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(t.overBg);
    p.drawEllipse(QRectF(0, 0, 36, 36));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(t.accent, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    switch (g) {
    case Glyph::Plus:
        p.setPen(QPen(t.accent, 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(18, 11.5), QPointF(18, 24.5));
        p.drawLine(QPointF(11.5, 18), QPointF(24.5, 18));
        break;
    case Glyph::Gear: {
        p.drawEllipse(QPointF(18, 18), 5.6, 5.6);              // 外圈
        p.drawEllipse(QPointF(18, 18), 2.2, 2.2);              // 中心孔
        p.setPen(QPen(t.accent, 2.6, Qt::SolidLine, Qt::FlatCap));
        p.translate(18, 18);
        for (int i = 0; i < 8; ++i) {                          // 8 個齒
            p.drawLine(QPointF(0, -6.2), QPointF(0, -8.6));
            p.rotate(45);
        }
        break;
    }
    case Glyph::Users: {                                       // 兩個人：共讀房間
        p.drawEllipse(QPointF(15.5, 14), 3.2, 3.2);
        p.drawArc(QRectF(9.5, 19, 12, 10), 0 * 16, 180 * 16);
        p.drawEllipse(QPointF(22.5, 15), 2.6, 2.6);
        p.drawArc(QRectF(19, 19.5, 9, 8), 0 * 16, 180 * 16);
        break;
    }
    case Glyph::Exit: {                                        // 門＋箭頭：離開房間
        p.drawRoundedRect(QRectF(11, 11, 9, 14), 1.2, 1.2);
        p.drawLine(QPointF(17, 18), QPointF(26, 18));
        p.drawLine(QPointF(23, 15), QPointF(26, 18));
        p.drawLine(QPointF(23, 21), QPointF(26, 18));
        break;
    }
    case Glyph::Hand: {                                        // 鈴鐺：被提醒
        QPainterPath bell;
        bell.moveTo(12, 23);
        bell.cubicTo(13.5, 21, 13, 14, 18, 13);
        bell.cubicTo(23, 14, 22.5, 21, 24, 23);
        bell.closeSubpath();
        p.drawPath(bell);
        p.drawLine(QPointF(16.5, 25.5), QPointF(19.5, 25.5));
        p.drawLine(QPointF(18, 11), QPointF(18, 13));
        break;
    }
    case Glyph::Trash: {
        p.drawLine(QPointF(11, 12.5), QPointF(25, 12.5));      // 蓋子
        const QPointF handle[] = {{15.5, 12.5}, {15.5, 10}, {20.5, 10}, {20.5, 12.5}};
        p.drawPolyline(handle, 4);                             // 提把
        p.drawRoundedRect(QRectF(12.8, 14.5, 10.4, 11.5), 1.5, 1.5);   // 桶身
        p.drawLine(QPointF(16.3, 17.5), QPointF(16.3, 23));
        p.drawLine(QPointF(19.7, 17.5), QPointF(19.7, 23));
        break;
    }
    }
    return pm;
}

// ---------- 共用 QSS：{名稱} 會換成目前主題的顏色 ----------
// 每個按鈕規則都把寬高上下限寫清楚，才不會被主視窗的 QPushButton 規則（固定 48px）影響
inline QString sheet() {
    const Style::Theme &t = Style::current();
    QString s = R"(
QDialog { background:transparent; }
QFrame#KitCard { background:{panel}; border:1px solid {panelBorder}; border-radius:14px; }
QLabel { color:{text}; background:transparent; border:none; }
QLabel#Field, QLabel#Note, QLabel#ChoiceCap { color:{label}; }
QLabel#Section, QLabel#BigNumber { color:{accent}; }
QLabel#Footer { color:{textDone}; }
QFrame#KitLine { background:{panelBorder}; border:none; min-height:1px; max-height:1px; }

QLineEdit, QComboBox {
    background:{input}; color:{text}; border:1px solid {controlBorder}; border-radius:6px;
    padding:5px 9px; min-height:22px; min-width:0;
    selection-background-color:{accent}; selection-color:#FFFFFF;
}
QLineEdit:focus, QComboBox:focus, QComboBox:on { border-color:{accent}; }
QComboBox, QLineEdit#Setting { min-width:178px; }
QComboBox::drop-down { border:none; width:22px; }
QComboBox QAbstractItemView {
    background:{panel}; color:{text}; border:1px solid {panelBorder}; outline:0;
    selection-background-color:{accent}; selection-color:#FFFFFF;
}
QSpinBox#Lcd {
    background:{lcd}; color:{lcdText}; border:1px solid {lcdBorder}; border-radius:6px;
    padding:4px 0; min-width:58px; max-width:58px; min-height:24px;
    selection-background-color:{accent};
}
QSpinBox#Lcd:focus { border-color:{accent}; }
QListView#CompleterPopup { background:{panel}; color:{text}; border:1px solid {panelBorder}; padding:4px; outline:0; }
QListView#CompleterPopup::item { padding:6px 8px; border-radius:4px; }
QListView#CompleterPopup::item:selected, QListView#CompleterPopup::item:hover { background:{accent}; color:#FFFFFF; }

QPushButton { min-width:0; max-width:4000px; min-height:0; max-height:4000px; }
QPushButton#Seg {
    background:{control}; color:{text}; border:1px solid {controlBorder}; border-radius:0;
    padding:0 10px; min-height:32px; max-height:32px;
}
QPushButton#Seg[pos="first"] { border-top-left-radius:6px; border-bottom-left-radius:6px; }
QPushButton#Seg[pos="mid"]   { border-left:none; }
QPushButton#Seg[pos="last"]  { border-left:none; border-top-right-radius:6px; border-bottom-right-radius:6px; }
QPushButton#Seg:hover:!checked { background:{controlHover}; }
QPushButton#Seg:checked { background:{accent}; color:#FFFFFF; border-color:{accent}; }

QPushButton#Chip {
    background:transparent; color:{text}; border:1px solid {controlBorder}; border-radius:13px;
    padding:0 11px; min-height:26px; max-height:26px;
}
QPushButton#Chip:hover, QPushButton#Chip:checked, QPushButton#Chip[hot="true"] { color:{accent}; border-color:{accent}; }
QPushButton#Chip:disabled { color:{textDone}; border-color:{panelBorder}; }

QLineEdit#CodeBox {
    background:{lcd}; color:{lcdText}; border:1px solid {lcdBorder}; border-radius:6px;
    padding:0; min-height:0; selection-background-color:{accent};
}
QLineEdit#CodeBox:focus, QLineEdit#CodeBox[error="true"] { border-color:{accent}; }
QLabel#BigCode { background:{lcd}; color:{lcdText}; border:1px solid {lcdBorder}; border-radius:6px; padding:6px 0; }
QLabel#Error { color:{accent}; }

QPushButton#Link { background:transparent; border:none; color:{label}; padding:0; }
QPushButton#Link:hover { color:{accent}; }

QPushButton#Ghost {
    background:transparent; color:{text}; border:1px solid {controlBorder}; border-radius:6px;
    padding:0 18px; min-height:32px; max-height:32px;
}
QPushButton#Ghost:hover { background:{controlHover}; }
QPushButton#Primary {
    background:{accent}; color:#FFFFFF; border:none; border-radius:6px;
    padding:0 18px; min-height:32px; max-height:32px;
}
QPushButton#Primary:hover { background:#F06A3F; }
QPushButton#Primary:disabled { background:{track}; color:{textDone}; }
QPushButton#Danger {
    background:transparent; color:{accent}; border:1px solid {accent}; border-radius:6px;
    padding:0 12px; min-height:28px; max-height:28px;
}
QPushButton#Danger:hover { background:{overBg}; }

QFrame#SuggestBox { background:{control}; border:1px solid {panelBorder}; border-radius:10px; }
QFrame#Choice { background:transparent; border:1px solid {controlBorder}; border-radius:8px; }
QFrame#Choice[selected="true"] { background:{overBg}; border:1px solid {accent}; }
)";
    const QList<QPair<QString, QColor>> tokens = {
        {"panelBorder", t.panelBorder}, {"panel", t.panel}, {"text", t.text}, {"label", t.label},
        {"accent", t.accent}, {"textDone", t.textDone}, {"input", t.input},
        {"controlBorder", t.controlBorder}, {"controlHover", t.controlHover}, {"control", t.control},
        {"lcdBorder", t.lcdBorder}, {"lcdText", t.lcdText}, {"lcd", t.lcd},
        {"track", t.track}, {"overBg", t.overBg},
    };
    for (const auto &kv : tokens) s.replace("{" + kv.first + "}", kv.second.name());
    return s;
}

// ---------- 無邊框視窗：按住卡片空白處可以拖曳 ----------
class DragMover : public QObject {
public:
    explicit DragMover(QWidget *win) : QObject(win), m_win(win) {}
protected:
    bool eventFilter(QObject *o, QEvent *e) override {
        auto me = static_cast<QMouseEvent *>(e);
        switch (e->type()) {
        case QEvent::MouseButtonPress:
            if (me->button() == Qt::LeftButton) {
                m_dragging = true;
                m_offset = me->globalPosition().toPoint() - m_win->frameGeometry().topLeft();
            }
            break;
        case QEvent::MouseMove:
            if (m_dragging && (me->buttons() & Qt::LeftButton))
                m_win->move(me->globalPosition().toPoint() - m_offset);
            break;
        case QEvent::MouseButtonRelease:
            m_dragging = false;
            break;
        default:
            break;
        }
        return QObject::eventFilter(o, e);
    }
private:
    QWidget *m_win;
    QPoint m_offset;
    bool m_dragging = false;
};

// ---------- 開關（toggle）：比勾選框更像設定頁 ----------
class Toggle : public QAbstractButton {
public:
    explicit Toggle(QWidget *parent = nullptr) : QAbstractButton(parent) {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(40, 22);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        const Style::Theme &t = Style::current();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r(1, 1, width() - 2, height() - 2);
        p.setPen(Qt::NoPen);
        p.setBrush(isChecked() ? t.accent : t.controlBorder);
        p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
        const qreal d = r.height() - 4;
        const qreal x = isChecked() ? r.right() - 2 - d : r.left() + 2;
        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(QRectF(x, r.top() + 2, d, d));
    }
};

// ---------- 選擇卡片：上面小字說明、下面大字數值，選中時橘框 ----------
class ChoiceCard : public QFrame {
public:
    explicit ChoiceCard(QWidget *parent = nullptr) : QFrame(parent) {
        setObjectName("Choice");
        setAttribute(Qt::WA_StyledBackground);
        setCursor(Qt::PointingHandCursor);
        m_cap = new QLabel;
        m_cap->setObjectName("ChoiceCap");
        m_cap->setFont(Kit::font(9));
        m_value = new QLabel;
        m_value->setFont(Kit::font(13, true));
        // 文字太長時自動換行，卡片高度跟著變，不會被切掉
        m_cap->setWordWrap(true);
        m_value->setWordWrap(true);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        auto v = new QVBoxLayout(this);
        v->setContentsMargins(12, 9, 12, 9);
        v->setSpacing(2);
        v->addWidget(m_cap);
        v->addWidget(m_value);
    }
    void setCaption(const QString &s) { m_cap->setText(s); }
    void setValue(const QString &s)   { m_value->setText(s); }
    void setSelected(bool on) {
        setProperty("selected", on);
        style()->unpolish(this);
        style()->polish(this);
    }
    std::function<void()> onClick;
protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && onClick) onClick();
    }
private:
    QLabel *m_cap;
    QLabel *m_value;
};

// ---------- 小工具 ----------
inline QFrame *line() {
    auto f = new QFrame;
    f->setObjectName("KitLine");
    f->setFixedHeight(1);
    return f;
}

inline QLabel *label(const QString &text, const char *objectName, int pt, bool bold = false) {
    auto l = new QLabel(text);
    if (objectName) l->setObjectName(objectName);
    l->setFont(Kit::font(pt, bold));
    return l;
}

inline QPushButton *button(const QString &text, const char *objectName, int pt = 10) {
    auto b = new QPushButton(text);
    b->setObjectName(objectName);
    b->setFont(Kit::font(pt));
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

// ---------- 視窗外殼：無邊框 + 圓角卡片 + 圖示 + 標題 ----------
struct Shell {
    QFrame *card;
    QVBoxLayout *body;   // 標題下面的內容放這裡
    QLabel *icon;
    QLabel *title;
};

inline Shell makeShell(QDialog &dlg, Glyph glyph, int width) {
    dlg.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);   // 不要系統標題列
    dlg.setAttribute(Qt::WA_TranslucentBackground);              // 四角透明，只畫圓角卡片
    dlg.setFixedWidth(width);
    dlg.setFont(Kit::font(10));

    Shell s;
    s.card = new QFrame;
    s.card->setObjectName("KitCard");
    auto outer = new QVBoxLayout(&dlg);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(s.card);

    s.icon = new QLabel;
    s.icon->setFixedSize(36, 36);
    s.icon->setPixmap(Kit::circleIcon(glyph));
    s.title = Kit::label(QString(), "KitTitle", 12, true);

    auto head = new QHBoxLayout;
    head->setSpacing(12);
    head->addWidget(s.icon);
    head->addWidget(s.title);
    head->addStretch();

    s.body = new QVBoxLayout(s.card);
    s.body->setContentsMargins(22, 20, 22, 18);
    s.body->setSpacing(0);
    s.body->addLayout(head);
    s.body->addSpacing(18);

    s.card->installEventFilter(new DragMover(&dlg));
    dlg.setStyleSheet(Kit::sheet());
    return s;
}

// ---------- 確認視窗（刪除任務、清除紀錄共用）----------
// 按 Enter 或 Esc 都是「取消」，要用滑鼠按確定才會執行，避免誤刪
inline bool confirm(QWidget *parent, const QString &title, const QString &name,
                    const QString &note, const QString &okText, Glyph glyph = Glyph::Trash) {
    QDialog dlg(parent);
    Shell sh = makeShell(dlg, glyph, 360);
    sh.title->setText(title);

    if (!name.isEmpty()) {
        auto n = Kit::label(name, nullptr, 11);
        n->setWordWrap(true);
        sh.body->addWidget(n);
        sh.body->addSpacing(4);
    }
    auto noteLabel = Kit::label(note, "Note", 9);
    noteLabel->setWordWrap(true);
    sh.body->addWidget(noteLabel);
    sh.body->addSpacing(16);
    sh.body->addWidget(Kit::line());
    sh.body->addSpacing(14);

    auto cancelBtn = Kit::button(TR("cancel"), "Ghost");
    auto okBtn = Kit::button(okText, "Primary");
    cancelBtn->setDefault(true);
    QObject::connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    QObject::connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto row = new QHBoxLayout;
    row->setSpacing(8);
    row->addStretch();
    row->addWidget(cancelBtn);
    row->addWidget(okBtn);
    sh.body->addLayout(row);

    return dlg.exec() == QDialog::Accepted;
}

} // namespace Kit
