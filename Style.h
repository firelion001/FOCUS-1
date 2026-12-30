#pragma once
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>

// 所有顏色、字型、QSS 集中在這裡
// 淺色／深色各一組 Theme，切換時整個程式重新套用 sheet() 與 palette()
namespace Style {

struct Theme {
    bool   dark;
    QColor outer, panel, panelBorder;          // 視窗底、面板、面板邊框
    QColor dial, dialLine, track;              // 圓環：底盤、底盤邊、灰色軌道
    QColor accent, over, overBg;               // 橘色強調、逾時深紅、逾時底色
    QColor lcd, lcdText, lcdBorder;            // 黑色小螢幕
    QColor label, text, textDone;              // 次要字、主要字、完成後的灰字
    QColor control, controlBorder, controlHover, input;   // 按鈕、勾選框、輸入框
    QColor handle, handleBorder;               // 滑桿圓形把手
};

inline Theme light() {
    return { false,
             QColor("#E4E4E1"), QColor("#EDEDEA"), QColor("#B4B2A9"),
             QColor("#F4F4F1"), QColor("#BDBDB7"), QColor("#D3D3CE"),
             QColor("#E8572A"), QColor("#B83A14"), QColor("#FBEDE7"),
             QColor("#141414"), QColor("#F1F1EC"), QColor("#141414"),
             QColor("#6B6B66"), QColor("#2C2C2A"), QColor("#8A8A84"),
             QColor("#F4F4F1"), QColor("#9A9A94"), QColor("#FFFFFF"), QColor("#FFFFFF"),
             QColor("#FFFFFF"), QColor("#C9C9C4") };
}

inline Theme dark() {
    return { true,
             QColor("#0E0E0E"), QColor("#1C1C1B"), QColor("#3A3A38"),
             QColor("#262624"), QColor("#444441"), QColor("#3A3A38"),
             QColor("#E8572A"), QColor("#FF7A4D"), QColor("#3A1F16"),
             QColor("#0A0A0A"), QColor("#F1F1EC"), QColor("#444441"),
             QColor("#9A9A94"), QColor("#E4E4E1"), QColor("#6B6B66"),
             QColor("#262624"), QColor("#5F5E5A"), QColor("#30302E"), QColor("#262624"),
             QColor("#E4E4E1"), QColor("#888780") };
}

// 目前使用中的主題（整個程式共用一份）
inline Theme &current() { static Theme t = light(); return t; }
inline void setDark(bool on) { current() = on ? dark() : light(); }
inline bool isDark() { return current().dark; }

inline QFont monoFont(int pt, bool bold = false) {
    QFont f;
    // 英數用等寬字，中文自動接到各系統的清晰黑體（高解析度螢幕上也很銳利）
    f.setFamilies({"JetBrains Mono", "Consolas", "Menlo", "Microsoft JhengHei UI", "PingFang TC",
                   "Noto Sans CJK TC", "Courier New"});
    f.setStyleHint(QFont::Monospace);
    f.setPointSize(pt);
    f.setBold(bold);
    return f;
}

// 共讀房間裡「專注中」的綠色（淺色模式用深一點的綠才看得清楚）
inline QColor focusGreen() { return isDark() ? QColor("#4CAF7A") : QColor("#2F8F5B"); }

// 兩個顏色之間取中間色：t = 0 是 a，t = 1 是 b（逾時呼吸燈用）
inline QColor mix(const QColor &a, const QColor &b, qreal t) {
    t = qBound<qreal>(0.0, t, 1.0);
    return QColor::fromRgbF(a.redF()   + (b.redF()   - a.redF())   * t,
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF()  + (b.blueF()  - a.blueF())  * t);
}

// 系統調色盤：對話框、選取文字、提示框等沒寫到 QSS 的地方用這個
inline QPalette palette() {
    const Theme &t = current();
    QPalette p;
    p.setColor(QPalette::Window,          t.panel);
    p.setColor(QPalette::WindowText,      t.text);
    p.setColor(QPalette::Base,            t.input);
    p.setColor(QPalette::AlternateBase,   t.control);
    p.setColor(QPalette::Text,            t.text);
    p.setColor(QPalette::PlaceholderText, t.label);
    p.setColor(QPalette::Button,          t.control);
    p.setColor(QPalette::ButtonText,      t.text);
    p.setColor(QPalette::ToolTipBase,     t.panel);
    p.setColor(QPalette::ToolTipText,     t.text);
    p.setColor(QPalette::Highlight,       t.accent);
    p.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    return p;
}

// QSS 範本：{名稱} 會換成目前主題的顏色
inline QString sheet() {
    const Theme &t = current();
    QString s = R"(
QWidget#Outer { background:{outer}; }
QWidget#Panel { background:{panel}; border:1px solid {panelBorder}; border-radius:16px; }
QLabel { color:{text}; background:transparent; }
QLabel[role="caption"] { color:{label}; }
QToolTip { background:{panel}; color:{text}; border:1px solid {panelBorder}; }

QSpinBox[role="lcd"] {
    background:{lcd}; color:{lcdText}; border:1px solid {lcdBorder}; border-radius:4px;
    padding:4px 0; selection-background-color:{accent};
}
QSpinBox[role="lcd"]:focus { border:1px solid {accent}; }
QSpinBox[role="lcd"]:disabled { background:{control}; color:{label}; border-color:{controlBorder}; }

QDialog { background:{panel}; }
QDialog QLabel { color:{text}; }
QDialog QLineEdit, QDialog QSpinBox, QDialog QComboBox {
    background:{input}; color:{text};
    border:1px solid {controlBorder}; border-radius:4px; padding:4px 6px; min-height:24px; min-width:180px;
    selection-background-color:{accent}; selection-color:#FFFFFF;
}
QDialog QPushButton { max-width:4000px; min-width:72px; }
QListView#CompleterPopup {
    background:{panel}; color:{text}; border:1px solid {panelBorder}; padding:4px; outline:0;
}
QListView#CompleterPopup::item { padding:6px 8px; border-radius:4px; }
QListView#CompleterPopup::item:selected, QListView#CompleterPopup::item:hover { background:{accent}; color:#FFFFFF; }
QComboBox QAbstractItemView { background:{panel}; color:{text}; selection-background-color:{accent}; selection-color:#FFFFFF; border:1px solid {panelBorder}; }

QCheckBox { spacing:10px; color:{text}; background:transparent; }
QCheckBox:checked, QCheckBox:disabled { color:{textDone}; }
QCheckBox::indicator {
    width:16px; height:16px; border-radius:3px;
    background:{control}; border:1px solid {controlBorder};
}
QCheckBox::indicator:checked { background:{accent}; border-color:{accent}; }

QSlider { background:transparent; min-height:28px; }
QSlider::groove:horizontal { height:4px; background:{track}; border-radius:2px; }
QSlider::handle:horizontal {
    width:20px; height:20px; margin:-8px 0; border-radius:10px;
    background:{handle}; border:1px solid {handleBorder};
}
QSlider::handle:horizontal:disabled { background:{track}; }

QPushButton {
    background:{control}; border:1px solid {controlBorder}; border-radius:4px;
    color:{text}; min-width:48px; max-width:48px; min-height:32px; max-height:32px;
}
QPushButton:hover { background:{controlHover}; }
QPushButton:disabled { color:{textDone}; }
QPushButton#Done { background:{accent}; border:none; color:#FFFFFF; }
QPushButton#Done:hover { background:#F06A3F; }
QPushButton#Done:disabled { background:{track}; color:{textDone}; }
QPushButton#NewTask, QPushButton#MiniBtn, QPushButton#ThemeBtn {
    background:transparent; border:none; color:{label};
    min-width:0; max-width:4000px; min-height:0; max-height:4000px; text-align:left;
}
QPushButton#NewTask:hover, QPushButton#MiniBtn:hover, QPushButton#ThemeBtn:hover { color:{accent}; }
QPushButton#MiniBtn[inRoom="true"] { background:{accent}; color:#FFFFFF; border-color:{accent}; }
QPushButton#ThemeBtn::menu-indicator { width:0; image:none; }
QMenu::indicator:checked { width:8px; height:8px; border-radius:4px; background:{accent}; margin-left:6px; }

QPushButton#DeleteBtn {
    background:transparent; border:none; color:{label}; font-size:12px;
    min-width:20px; max-width:20px; min-height:20px; max-height:20px; border-radius:10px;
}
QPushButton#DeleteBtn:hover { color:#FFFFFF; background:{accent}; }

QMenu { background:{panel}; color:{text}; border:1px solid {panelBorder}; padding:4px; }
QMenu::item { padding:6px 20px; border-radius:4px; }
QMenu::item:selected { background:{accent}; color:#FFFFFF; }
QMenu::separator { height:1px; background:{panelBorder}; margin:4px 8px; }

QTreeWidget {
    background:{input}; color:{text}; border:1px solid {panelBorder}; border-radius:8px;
    padding:4px; outline:0;
}
QTreeWidget::item { padding:5px 2px; border:none; }
QTreeWidget::item:hover { background:{control}; }
QTreeWidget::item:selected { background:{overBg}; color:{text}; }
QHeaderView::section {
    background:{panel}; color:{label}; border:none; border-bottom:1px solid {panelBorder};
    padding:6px 4px;
}

QLabel[role="tag"], QLabel[role="tagHard"] {
    border-radius:4px; padding:1px 6px;
}
QLabel[role="tag"]     { background:{track}; color:{label}; }
QLabel[role="tagHard"] { background:rgba(232, 87, 42, 0.18); color:{accent}; }

QDialog QPushButton#Segment {
    min-width:64px; max-width:4000px; min-height:30px; max-height:30px;
    background:{control}; color:{text}; border:1px solid {controlBorder}; border-radius:0;
}
QDialog QPushButton#Segment[pos="first"] { border-top-left-radius:6px; border-bottom-left-radius:6px; }
QDialog QPushButton#Segment[pos="mid"]   { border-left:none; }
QDialog QPushButton#Segment[pos="last"]  { border-left:none; border-top-right-radius:6px; border-bottom-right-radius:6px; }
QDialog QPushButton#Segment:checked      { background:{accent}; color:#FFFFFF; border-color:{accent}; }

QFrame#SuggestBox { background:{control}; border:1px solid {panelBorder}; border-radius:10px; }
QLabel#SuggestTitle { color:{accent}; font-size:16px; font-weight:bold; }
QDialog QPushButton#Choice {
    min-width:110px; max-width:4000px; min-height:30px; max-height:30px; padding:0 12px;
    background:transparent; color:{text}; border:1px solid {controlBorder}; border-radius:6px;
}
QDialog QPushButton#Choice:checked { background:{accent}; color:#FFFFFF; border-color:{accent}; }

QWidget#TaskItem { background:transparent; }
QPushButton#BreakBtn {
    background:transparent; color:{text}; border:1px solid {controlBorder}; border-radius:14px;
    min-width:0; max-width:4000px; min-height:26px; max-height:26px; padding:0 14px;
}
QPushButton#BreakBtn:hover { color:{accent}; border-color:{accent}; }
QLabel#EndTime { color:{label}; }
QLabel#EndTime[over="true"] { color:{accent}; }
QFrame#DropLine { background:{accent}; border:none; border-radius:1px; }
QWidget#TaskItem[active="true"] { background:rgba(232, 87, 42, 0.12); border-radius:8px; }
QScrollArea, QScrollArea > QWidget > QWidget { background:transparent; border:none; }
QScrollBar:vertical { background:transparent; width:8px; }
QScrollBar::handle:vertical { background:{controlBorder}; border-radius:4px; min-height:24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
)";
    const QList<QPair<QString, QColor>> tokens = {
        {"outer", t.outer}, {"panel", t.panel}, {"panelBorder", t.panelBorder},
        {"track", t.track}, {"accent", t.accent},
        {"lcd", t.lcd}, {"lcdText", t.lcdText}, {"lcdBorder", t.lcdBorder},
        {"label", t.label}, {"text", t.text}, {"textDone", t.textDone},
        {"control", t.control}, {"controlBorder", t.controlBorder},
        {"controlHover", t.controlHover}, {"input", t.input},
        {"handle", t.handle}, {"handleBorder", t.handleBorder},
        {"overBg", t.overBg},
    };
    for (const auto &kv : tokens)
        s.replace("{" + kv.first + "}", kv.second.name());
    return s;
}

// 主題對應的 logo（放在 resources.qrc，1024×1024 高畫質版，需要多大由程式縮放）
inline QString logoPath(int /*size*/ = 1024) {
    return isDark() ? ":/icons/logo_dark.png" : ":/icons/logo_light.png";
}

} // namespace Style
