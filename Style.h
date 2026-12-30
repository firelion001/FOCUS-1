#pragma once
#include <QColor>
#include <QFont>
#include <QStringList>

// 所有顏色、字型、QSS 集中在這裡，要換風格只改這個檔
namespace Style {
inline const QColor Panel   ("#EDEDEA");
inline const QColor Dial    ("#F4F4F1");
inline const QColor DialLine("#BDBDB7");
inline const QColor Track   ("#D3D3CE");
inline const QColor Accent  ("#E8572A");   // 唯一的強調色
inline const QColor Over    ("#B83A14");   // 逾時的深紅
inline const QColor Lcd     ("#141414");
inline const QColor LcdText ("#F1F1EC");
inline const QColor Label   ("#6B6B66");
inline const QColor Text    ("#2C2C2A");

inline QFont monoFont(int pt, bool bold = false) {
    QFont f;
    f.setFamilies({"JetBrains Mono", "Consolas", "Menlo", "Courier New"});
    f.setStyleHint(QFont::Monospace);
    f.setPointSize(pt);
    f.setBold(bold);
    return f;
}

inline const char *Sheet = R"(
QWidget#Outer { background:#E4E4E1; }
QWidget#Panel { background:#EDEDEA; border:1px solid #B4B2A9; border-radius:16px; }
QLabel { color:#2C2C2A; background:transparent; }
QLabel[role="caption"] { color:#6B6B66; }
QLabel[role="lcd"] {
    background:#141414; color:#F1F1EC; border-radius:4px;
    min-width:48px; max-width:48px; padding:4px 0;
}

QCheckBox { spacing:10px; color:#2C2C2A; background:transparent; }
QCheckBox:checked, QCheckBox:disabled { color:#8A8A84; }
QCheckBox::indicator {
    width:16px; height:16px; border-radius:3px;
    background:#F4F4F1; border:1px solid #9A9A94;
}
QCheckBox::indicator:checked { background:#E8572A; border-color:#E8572A; }

QSpinBox[role="lcd"] {
    background:#141414; color:#F1F1EC; border:1px solid #141414; border-radius:4px;
    padding:4px 0; selection-background-color:#E8572A;
}
QSpinBox[role="lcd"]:focus { border:1px solid #E8572A; }
QSpinBox[role="lcd"]:disabled { background:#6B6B66; color:#D3D3CE; border-color:#6B6B66; }

QDialog { background:#EDEDEA; }
QDialog QLabel { color:#2C2C2A; }
QDialog QLineEdit, QDialog QSpinBox {
    background:#FFFFFF; color:#2C2C2A;              /* 明確指定字色，深色模式才不會白字白底 */
    border:1px solid #9A9A94; border-radius:4px; padding:4px 6px; min-height:24px; min-width:180px;
    selection-background-color:#E8572A; selection-color:#FFFFFF;
}
QDialog QPushButton { max-width:16777215; min-width:72px; }

QSlider { background:transparent; min-height:28px; }
QSlider::groove:horizontal { height:4px; background:#D3D3CE; border-radius:2px; }
QSlider::handle:horizontal {
    width:20px; height:20px; margin:-8px 0; border-radius:10px;
    background:#FFFFFF; border:1px solid #C9C9C4;
}

QPushButton {
    background:#F4F4F1; border:1px solid #9A9A94; border-radius:4px;
    color:#2C2C2A; min-width:48px; max-width:48px; min-height:32px; max-height:32px;
}
QPushButton:hover { background:#FFFFFF; }
QPushButton#Done { background:#E8572A; border:none; color:#FFFFFF; }
QPushButton#Done:hover { background:#F06A3F; }
QPushButton#NewTask, QPushButton#MiniBtn {
    background:transparent; border:none; color:#6B6B66;
    min-width:0; max-width:16777215; min-height:0; max-height:16777215; text-align:left;
}
QPushButton#NewTask:hover, QPushButton#MiniBtn:hover { color:#E8572A; }

QWidget#TaskItem { background:transparent; }
QWidget#TaskItem[active="true"] { background:rgba(232, 87, 42, 0.08); border-radius:8px; }
QScrollArea, QScrollArea > QWidget > QWidget { background:transparent; border:none; }
)";
}
