#pragma once
#include <QWidget>
#include <QList>

class CountdownTimer;
class RingWidget;
class TaskItem;
class MiniTimer;
class QPushButton;
class QVBoxLayout;
class QLabel;
class QAction;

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
    // ---- 主題 ----
    enum ThemeMode { ThemeSystem = 0, ThemeLight = 1, ThemeDark = 2 };
    void setThemeMode(int mode);     // 跟隨系統／淺色／深色
    void applyTheme(bool dark);      // 真正換顏色
    void updateTitleBar();           // 標題列顏色跟 app 一樣（Windows）
    bool systemIsDark() const;

    CountdownTimer *m_timer;
    RingWidget *m_ring;
    MiniTimer *m_mini;
    QPushButton *m_pauseBtn;
    QPushButton *m_doneBtn;
    QPushButton *m_themeBtn;
    QList<QAction *> m_themeActions;
    int m_themeMode = ThemeSystem;
    QVBoxLayout *m_taskLayout;
    TaskItem *m_current = nullptr;
};
