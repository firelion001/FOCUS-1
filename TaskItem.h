#pragma once
#include "History.h"
#include <QWidget>

class QCheckBox;
class QSlider;
class QSpinBox;
class QLabel;
class QPushButton;

// 右邊清單的一列：拖曳把手 + 勾選框 + 難度標籤 + 滑桿 + 黑底數字框（可直接輸入）
class TaskItem : public QWidget {
    Q_OBJECT
public:
    explicit TaskItem(const History::Record &info);

    History::Record info;             // 名稱、難度、預估…；完成後 info.id 是歷史紀錄的編號
    int minutes() const;
    bool isDone() const;
    void setActive(bool on);          // 正在計時的那一項
    void setDone(bool done, int actualSeconds = -1);   // 完成或取消完成；-1 表示沒有計時
    void retranslate();               // 切換語言時更新文字

signals:
    void selected(TaskItem *self);    // 點這一列
    void minutesChanged(int minutes);
    void doneRequested(TaskItem *self);              // 勾選 → 請主視窗處理完成
    void reopenRequested(TaskItem *self);            // 取消勾選 → 請主視窗處理取消完成
    void deleteRequested(TaskItem *self);            // 按 ✕ 或右鍵「刪除任務」
    void moveRequested(TaskItem *self, int delta);   // 右鍵「上移／下移」：-1 往上、+1 往下

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;      // 拖曳超過一小段距離 → 開始拖曳排序
    void mouseReleaseEvent(QMouseEvent *e) override;   // 沒有拖曳才算「點一下選這項」
    void contextMenuEvent(QContextMenuEvent *e) override;

private:
    QLabel *m_handle, *m_diffTag, *m_dot, *m_result;   // 把手 ⋮⋮、難度、橘色指示燈、完成結果
    QCheckBox *m_check;
    QSlider *m_slider;
    QSpinBox *m_spin;
    QPushButton *m_deleteBtn;
    QPoint m_pressPos;                // 按下滑鼠的位置（判斷是不是在拖曳）
    bool m_pressed = false;
    int m_doneSeconds = -1;           // 完成時的實際秒數（-1 = 未計時）
};
