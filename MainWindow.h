#pragma once
#include <QWidget>
#include <QList>
#include <QElapsedTimer>

class CountdownTimer;
class RingWidget;
class TaskItem;
class MiniTimer;
class QPushButton;
class QVBoxLayout;
class QLabel;
class QFrame;
class QTimer;
class RoomClient;
class RoomWindow;
class QSystemTrayIcon;
class QAction;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;   // 任務清單的拖放

private:
    // ---- 調整順序 ----
    QList<TaskItem *> tasks() const;       // 清單裡所有任務，由上到下
    int  dropIndex(int y) const;           // 滑鼠在這個高度放開，會插到第幾個位置
    void showDropLine(int index);          // 顯示橘色插入線
    void moveTask(TaskItem *t, int index); // 把任務移到第 index 個位置
    TaskItem *createTask(const QString &name, int minutes, const QString &detail = QString(),
                         int difficulty = 2, int userEstimate = 0, int suggested = 0);
    void selectTask(TaskItem *t);
    void startPause();
    void finishCurrent();
    void completeTask(TaskItem *t);
    void selectNextUndone();
    void showNoTask();

    // ---- 休息計時 ----
    static int breakMinutes();             // 設定裡的休息長度（0 = 關閉）
    bool resting() const;
    void offerBreak();                     // 完成任務後，圓環下方出現「☕ 休息 5 分鐘」
    void startBreak();
    void endBreak(bool timeUp);            // timeUp：時間到（會提醒）；false：自己提早結束
    void updateBreakBtn();
    void syncDisplay();                    // 圓環與小視窗：休息中顯示休息時間，否則顯示目前任務
    void updatePulse();                    // 逾時就開始呼吸燈，沒逾時就停
    void updateEndTime();                  // 「預計 12:51 完成」／「已超過 3 分鐘 · 現在 12:54」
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

    // ---- 共讀房間 ----
    void openRoom();                 // 按「👥 房間」：還沒進房間 → 建立／加入；已經在房間 → 打開房間視窗
    void showRoomWindow();
    void leaveRoom();                // 確認後離開
    void updateRoomUi();             // 房間按鈕文字、小視窗的狀態點
    void pushRoomState();            // 每秒把自己的狀態送給房間

    // ---- Windows 通知 ----
    void notify(const QString &text);   // 小視窗沒開、主視窗也不在前面時才跳通知
    void restoreFromTray();

    CountdownTimer *m_timer;
    CountdownTimer *m_break;           // 休息專用的計時器，跟任務分開，休息時間不會算進任務
    QPushButton *m_breakBtn;           // 「☕ 休息 5 分鐘」／「結束休息」
    bool m_breakOffered = false;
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
    QWidget *m_listHost;
    QLabel *m_endLabel;                // 圓環下方的預計完成時間
    QTimer *m_pulseTimer;              // 逾時呼吸燈：每 50 毫秒算一次亮度
    QElapsedTimer m_pulseClock;
    QTimer *m_clock;                   // 每秒更新預計完成時間（暫停時也要往後推）
    QFrame *m_dropLine;
    RoomClient *m_room;
    RoomWindow *m_roomWin = nullptr;
    QPushButton *m_roomBtn;
    QSystemTrayIcon *m_tray = nullptr;   // 右下角系統匣圖示（用來跳 Windows 通知）
    QAction *m_trayShow = nullptr;
    QAction *m_trayQuit = nullptr;                // 拖曳時顯示放下位置的橘線
    TaskItem *m_current = nullptr;
};
