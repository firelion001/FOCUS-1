#pragma once
#include <QDialog>
#include <QList>

class RoomClient;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

// 建立／加入房間的視窗（窄版）
//   建立：自動產生 4 位數代碼，按「進入房間」開房
//   加入：輸入 4 位數，打完第 4 個數字就自動連線
class RoomDialog : public QDialog {
    Q_OBJECT
public:
    RoomDialog(RoomClient *room, const QString &nickname, QWidget *parent = nullptr);

    // 第一次使用時問暱稱；回傳空字串代表取消
    static QString askNickname(QWidget *parent, const QString &current);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;   // 代碼框按退格鍵跳回前一格

private:
    void setMode(int mode);       // 0 建立、1 加入
    QString typedCode() const;
    void startJoin();
    void showError(const QString &text);

    RoomClient *m_room;
    QString m_name;
    QString m_newCode;            // 建立房間用的代碼
    int m_mode = 0;

    QStackedWidget *m_pages;
    QLabel *m_codeLabel;
    QPushButton *m_copyBtn;
    QList<QLineEdit *> m_boxes;   // 4 格代碼
    QLabel *m_status;
    QPushButton *m_okBtn;
    QList<QPushButton *> m_seg;
};
