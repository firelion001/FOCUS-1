#pragma once
#include <QWidget>

class CountdownTimer;
class RingWidget;
class TaskItem;
class MiniTimer;
class QPushButton;
class QVBoxLayout;
class QLabel;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    TaskItem *createTask(const QString &name, int minutes);
    void selectTask(TaskItem *t);
    void startPause();
    void finishCurrent();
    void completeTask(TaskItem *t);
    void selectNextUndone();
    void reopenTask(TaskItem *t);
    void deleteTask(TaskItem *t);
    void addTask();
    void toggleMini();
    void updateButtons();
    void applyTheme(bool dark);   // 深色／淺色模式

    CountdownTimer *m_timer;
    RingWidget *m_ring;
    MiniTimer *m_mini;
    QPushButton *m_pauseBtn;
    QPushButton *m_doneBtn;
    QPushButton *m_themeBtn;
    QLabel *m_logo;
    QVBoxLayout *m_taskLayout;
    TaskItem *m_current = nullptr;
};
