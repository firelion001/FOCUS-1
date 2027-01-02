#pragma once
#include "Style.h"
#include "I18n.h"
#include <functional>

// 各個視窗共用的外觀元件：無邊框圓角卡片、橘色圓圈圖示、統一的按鈕與欄位
namespace Kit {

// 透明視窗上關掉「次像素反鋸齒」，字才不會有彩色毛邊
inline QFont font(int pt, bool bold = false) {
    QFont f = Style::monoFont(pt, bold);
    f.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
    return f;
}

// ---------- 左上角的橘色圓圈圖示（用程式畫，任何解析度都清楚）----------
enum class Glyph { Plus, Gear, Trash, Users, Exit };

inline QPixmap circleIcon(Glyph g) {
    const Style::Theme &t = Style::current();
    const qreal dpr = qMax<qreal>(1.0, qGuiApp->devicePixelRatio());   // 用最高的縮放比例畫，5K 也銳利
    QPixmap pm(QSize(36, 36) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(t.overBg);
    p.drawEllipse(QRectF(0, 0, 36, 36));
    p.setBrush(Qt::NoBrush);

    auto pen = [&](qreal width, Qt::PenCapStyle cap = Qt::RoundCap) {
        p.setPen(QPen(t.accent, width, Qt::SolidLine, cap, Qt::RoundJoin));
    };
    auto line = [&](qreal x1, qreal y1, qreal x2, qreal y2) { p.drawLine(QPointF(x1, y1), QPointF(x2, y2)); };
    pen(1.7);

    switch (g) {
    case Glyph::Plus:
        pen(2.0);
        line(18, 11.5, 18, 24.5);
        line(11.5, 18, 24.5, 18);
        break;
    case Glyph::Gear:
        p.drawEllipse(QPointF(18, 18), 5.6, 5.6);              // 外圈
        p.drawEllipse(QPointF(18, 18), 2.2, 2.2);              // 中心孔
        pen(2.6, Qt::FlatCap);
        p.translate(18, 18);
        for (int i = 0; i < 8; ++i) {                          // 8 個齒
            line(0, -6.2, 0, -8.6);
            p.rotate(45);
        }
        break;
    case Glyph::Users:                                         // 兩個人
        p.drawEllipse(QPointF(15.5, 14), 3.2, 3.2);
        p.drawArc(QRectF(9.5, 19, 12, 10), 0, 180 * 16);
        p.drawEllipse(QPointF(22.5, 15), 2.6, 2.6);
        p.drawArc(QRectF(19, 19.5, 9, 8), 0, 180 * 16);
        break;
    case Glyph::Exit:                                          // 門＋箭頭
        p.drawRoundedRect(QRectF(11, 11, 9, 14), 1.2, 1.2);
        line(17, 18, 26, 18);
        line(23, 15, 26, 18);
        line(23, 21, 26, 18);
        break;
    case Glyph::Trash:
        line(11, 12.5, 25, 12.5);                              // 蓋子
        p.drawPolyline(QPolygonF{{15.5, 12.5}, {15.5, 10}, {20.5, 10}, {20.5, 12.5}});   // 提把
        p.drawRoundedRect(QRectF(12.8, 14.5, 10.4, 11.5), 1.5, 1.5);                     // 桶身
        line(16.3, 17.5, 16.3, 23);
        line(19.7, 17.5, 19.7, 23);
        break;
    }
    return pm;
}

// ---------- 視窗的 QSS ----------
// 每個按鈕規則都把寬高上下限寫清楚，才不會被主視窗的 QPushButton 規則（固定 48px）影響
inline QString sheet() {
    return Style::fill(R"(
QDialog { background:transparent; }
QFrame#KitCard { background:{panel}; border:1px solid {panelBorder}; border-radius:14px; }
QLabel { color:{text}; background:transparent; border:none; }
QLabel#Field, QLabel#Note { color:{label}; }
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
QLabel#Note[error="true"] { color:{accent}; }

QPushButton#Link { background:transparent; border:none; color:{label}; padding:0; }
QPushButton#Link:hover { color:{accent}; }

QPushButton#Ghost, QPushButton#Primary { border-radius:6px; padding:0 18px; min-height:32px; max-height:32px; }
QPushButton#Ghost { background:transparent; color:{text}; border:1px solid {controlBorder}; }
QPushButton#Ghost:hover { background:{controlHover}; }
QPushButton#Primary { background:{accent}; color:#FFFFFF; border:none; }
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
)");
}

// ---------- 無邊框視窗：按住空白處可以拖曳 ----------
class DragMover : public QObject {
public:
    explicit DragMover(QWidget *win) : QObject(win), m_win(win) {}
protected:
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() == QEvent::MouseButtonPress || e->type() == QEvent::MouseMove) {
            auto me = static_cast<QMouseEvent *>(e);
            const QPoint mouse = me->globalPosition().toPoint();
            if (e->type() == QEvent::MouseButtonPress) m_offset = mouse - m_win->pos();   // 記住滑鼠離左上角多遠
            else if (me->buttons() & Qt::LeftButton)   m_win->move(mouse - m_offset);
        }
        return QObject::eventFilter(o, e);
    }
private:
    QWidget *m_win;
    QPoint m_offset;
};

// ---------- 開關（toggle）----------
class Toggle : public QAbstractButton {
public:
    explicit Toggle(bool on) {
        setCheckable(true);
        setChecked(on);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(40, 22);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        const Style::Theme &t = Style::current();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(isChecked() ? t.accent : t.controlBorder);
        p.drawRoundedRect(QRectF(1, 1, 38, 20), 10, 10);
        p.setBrush(Qt::white);
        p.drawEllipse(QRectF(isChecked() ? 21 : 3, 3, 16, 16));
    }
};

// ---------- 小工具：一行做出設定好的元件 ----------
inline QLabel *label(const QString &text, const char *objectName, int pt, bool bold = false) {
    auto l = new QLabel(text);
    l->setObjectName(objectName);
    l->setFont(Kit::font(pt, bold));
    return l;
}

inline QLabel *wrapLabel(const QString &text, const char *objectName, int pt) {   // 太長會自動換行
    auto l = label(text, objectName, pt);
    l->setWordWrap(true);
    return l;
}

inline QPushButton *button(const QString &text, const char *objectName, int pt = 10) {
    auto b = new QPushButton(text);
    b->setObjectName(objectName);
    b->setFont(Kit::font(pt));
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

inline QFrame *line() {
    auto f = new QFrame;
    f->setObjectName("KitLine");
    f->setFixedHeight(1);
    return f;
}

// 連在一起的分段按鈕（難度、主題、建立／加入），只能選一個；id 從 firstId 開始
inline QButtonGroup *segments(QVBoxLayout *body, const QStringList &texts, int firstId, int selected) {
    auto group = new QButtonGroup(body);
    auto row = new QHBoxLayout;
    row->setSpacing(0);
    for (int i = 0; i < texts.size(); ++i) {
        auto b = button(texts[i], "Seg");
        b->setCheckable(true);
        b->setProperty("pos", i == 0 ? "first" : i == texts.size() - 1 ? "last" : "mid");
        group->addButton(b, firstId + i);
        row->addWidget(b, 1);
    }
    group->button(selected)->setChecked(true);
    body->addLayout(row);
    return group;
}

// 視窗底部：分隔線，左邊可放說明文字，右邊放按鈕
inline void footer(QVBoxLayout *body, int above, int below, const QList<QPushButton *> &buttons, QWidget *left = nullptr) {
    body->addSpacing(above);
    body->addWidget(line());
    body->addSpacing(below);
    auto row = new QHBoxLayout;
    row->setSpacing(8);
    if (left) row->addWidget(left);
    row->addStretch();
    for (auto b : buttons) row->addWidget(b);
    body->addLayout(row);
}

// 「取消」＋「確定」兩顆按鈕的底部
struct OkCancel { QPushButton *cancel, *ok; };
inline OkCancel okCancel(QDialog &dlg, QVBoxLayout *body, int above, int below, const QString &okText) {
    OkCancel b{button(TR("cancel"), "Ghost"), button(okText, "Primary")};
    b.ok->setDefault(true);
    QObject::connect(b.cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    footer(body, above, below, {b.cancel, b.ok});
    return b;
}

// ---------- 視窗外殼：無邊框 + 圓角卡片 + 圖示 + 標題 ----------
struct Shell {
    QVBoxLayout *body;   // 標題下面的內容放這裡
    QLabel *icon, *title;
};

inline Shell makeShell(QDialog &dlg, Glyph glyph, int width, const QString &title) {
    dlg.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);   // 不要系統標題列
    dlg.setAttribute(Qt::WA_TranslucentBackground);              // 四角透明，只畫圓角卡片
    dlg.setFixedWidth(width);
    dlg.setFont(Kit::font(10));
    dlg.setStyleSheet(Kit::sheet());

    auto card = new QFrame;
    card->setObjectName("KitCard");
    card->installEventFilter(new DragMover(&dlg));
    auto outer = new QVBoxLayout(&dlg);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(card);

    Shell s{new QVBoxLayout(card), new QLabel, label(title, "KitTitle", 12, true)};
    s.icon->setFixedSize(36, 36);
    s.icon->setPixmap(circleIcon(glyph));

    auto head = new QHBoxLayout;
    head->setSpacing(12);
    head->addWidget(s.icon);
    head->addWidget(s.title);
    head->addStretch();

    s.body->setContentsMargins(22, 20, 22, 18);
    s.body->setSpacing(0);
    s.body->addLayout(head);
    s.body->addSpacing(18);
    return s;
}

// ---------- 確認視窗（刪除任務、刪除紀錄、清除紀錄、離開房間共用）----------
// 按 Enter 或 Esc 都是「取消」，要用滑鼠按確定才會執行，避免誤刪
inline bool confirm(QWidget *parent, const QString &title, const QString &name,
                    const QString &note, const QString &okText, Glyph glyph = Glyph::Trash) {
    QDialog dlg(parent);
    QVBoxLayout *body = makeShell(dlg, glyph, 360, title).body;
    if (!name.isEmpty()) {
        body->addWidget(wrapLabel(name, "", 11));
        body->addSpacing(4);
    }
    body->addWidget(wrapLabel(note, "Note", 9));
    auto b = okCancel(dlg, body, 16, 14, okText);
    b.cancel->setDefault(true);
    QObject::connect(b.ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    return dlg.exec() == QDialog::Accepted;
}

} // namespace Kit
