#pragma once
#include <QWidget>

class QCheckBox;
class QSlider;
class QSpinBox;
class QLabel;
class QPushButton;

// 右邊清單的一列：勾選框 + 名稱 + 指示燈 + 滑桿 + 黑底數字框（可直接輸入）
class TaskItem : public QWidget {
    Q_OBJECT
public:
    TaskItem(const QString &name, const QString &detail, int minutes,
             int difficulty = 2, int userEstimate = 0, int suggested = 0, QWidget *parent = nullptr);

    QString name() const   { return m_name; }      // 任務（類別），例如「機統習題」
    QString detail() const { return m_detail; }    // 這次的部分，例如「Ch5 習題 1–10」
    QString displayName() const;                   // 畫面上顯示：「機統習題 · Ch5 習題 1–10」
    int difficulty() const   { return m_difficulty; }    // 1 簡單、2 普通、3 困難
    int userEstimate() const { return m_userEstimate; }  // 使用者自己估的秒數
    int suggested() const    { return m_suggested; }     // 系統建議的秒數
    int minutes() const;
    bool isDone() const;

    void setActive(bool on);          // 正在計時的那一項
    void markDone(int actualSeconds); // 完成並劃線；actualSeconds < 0 表示沒有計時
    void reopen();                    // 取消完成：回到未完成狀態
    void retranslate();               // 切換語言時更新文字
    void setRecordId(int id) { m_recordId = id; }   // 對應歷史紀錄裡的那一筆
    int  recordId() const    { return m_recordId; }

signals:
    void selected(TaskItem *self);    // 點這一列 → 開始計時這項
    void minutesChanged(int minutes);
    void doneRequested(TaskItem *self);   // 勾選框框 → 請主視窗處理完成
    void reopenRequested(TaskItem *self); // 取消勾選 → 請主視窗處理取消完成
    void deleteRequested(TaskItem *self); // 按 ✕ 或右鍵「刪除任務」

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;   // 右鍵選單

private:
    QString m_name;
    QString m_detail;
    int m_difficulty = 2;
    int m_userEstimate = 0;
    int m_suggested = 0;
    QLabel *m_diffTag;                // 名稱旁邊的難度小標籤
    QCheckBox *m_check;
    QSlider *m_slider;
    QSpinBox *m_spin;                 // 黑底數字框：可以直接打數字
    QLabel *m_dot;
    QPushButton *m_deleteBtn;
    QLabel *m_result;
    int m_doneSeconds = -1;           // 完成時記下的實際秒數（-1 = 未計時）
    int m_recordId = -1;              // -1 = 沒有寫入歷史紀錄
    void updateResult();
};
