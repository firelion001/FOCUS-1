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

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    TaskItem *createTask(const QString &name, int minutes, const QString &detail = QString(),
                         int difficulty = 2, int userEstimate = 0, int suggested = 0);
    void selectTask(TaskItem *t);
    void startPause();
    void finishCurrent();
    void completeTask(TaskItem *t);
    void selectNextUndone();
    void showNoTask();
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

    // ---- 語言 ----
    enum LangMode { LangSystem = 0, LangZh = 1, LangEn = 2, LangId = 3 };
    void setLanguageMode(int mode);  // 跟隨系統／中文／English／Indonesia
    void retranslate();              // 把所有文字換成目前語言
    void openSettings();             // 設定視窗

    CountdownTimer *m_timer;
    RingWidget *m_ring;
    MiniTimer *m_mini;
    QPushButton *m_pauseBtn;
    QPushButton *m_doneBtn;
    QPushButton *m_settingsBtn;
    QPushButton *m_historyBtn;
    QPushButton *m_miniBtn;
    QPushButton *m_newBtn;
    int m_themeMode = ThemeSystem;
    int m_langMode = LangSystem;
    QVBoxLayout *m_taskLayout;
    TaskItem *m_current = nullptr;
};
