#pragma once
#include <QWidget>

class QCheckBox;
class QSlider;
class QSpinBox;
class QLabel;

// 右邊清單的一列：勾選框 + 名稱 + 指示燈 + 滑桿 + 黑底數字框（可直接輸入）
class TaskItem : public QWidget {
    Q_OBJECT
public:
    explicit TaskItem(const QString &name, int minutes, QWidget *parent = nullptr);

    QString name() const { return m_name; }
    int minutes() const;
    bool isDone() const;

    void setActive(bool on);          // 正在計時的那一項
    void markDone(int actualSeconds); // 完成並劃線；actualSeconds < 0 表示沒有計時

signals:
    void selected(TaskItem *self);    // 點這一列 → 開始計時這項
    void minutesChanged(int minutes);
    void doneRequested(TaskItem *self); // 按了前面的框框，請主視窗處理完成

protected:
    void mousePressEvent(QMouseEvent *e) override;

private:
    QString m_name;
    QCheckBox *m_check;
    QSlider *m_slider;
    QSpinBox *m_spin;                 // 黑底數字框：可以直接打數字
    QLabel *m_dot;
    QLabel *m_result;
};
