#pragma once
#include <QDialog>

class QTreeWidget;
class QLabel;

// 歷史紀錄視窗：以「天」分組，每天底下列出做了哪些任務、各花多久，標題列顯示當天總時數
class HistoryDialog : public QDialog {
    Q_OBJECT
public:
    explicit HistoryDialog(QWidget *parent = nullptr);

    static QString durationText(int seconds);   // 秒數 → 「1 小時 05 分」這種文字

private:
    void reload();

    QTreeWidget *m_tree;
    QLabel *m_summary;
};
