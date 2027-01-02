#pragma once
#include "History.h"
#include <QElapsedTimer>
#include <QWidget>

class CountdownTimer;
class RingWidget;
class TaskItem;
class MiniTimer;
class RoomClient;
class RoomWindow;
class QAction;
class QFrame;
class QLabel;
class QPushButton;
class QSystemTrayIcon;
class QTimer;
class QVBoxLayout;

// 主視窗：把計時、清單、小視窗、房間串在一起
// 程式分成三個檔案：MainWindow.cpp（主要流程）、AddTask.cpp（新增任務視窗）、Settings.cpp（設定視窗）
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;   // 任務清單的拖放

private:
    // ---- 建立畫面 ----
    void buildUi();
    void buildTray();                      // 右下角系統匣圖示
    void connectSignals();

    // ---- 任務 ----
    TaskItem *createTask(const History::Record &info);
    void addTask();                        // 新增任務視窗（AddTask.cpp）
    void selectTask(TaskItem *t);
    void selectNextUndone();
    void startPause();
    void finishCurrent();
    void completeTask(TaskItem *t);
    void reopenTask(TaskItem *t);
    void deleteTask(TaskItem *t);

    // ---- 調整順序 ----
    QList<TaskItem *> tasks() const;       // 清單裡所有任務，由上到下
    int  dropIndex(int y) const;           // 滑鼠在這個高度放開，會插到第幾個位置
    void showDropLine(int index);          // 顯示橘色插入線
    void moveTask(TaskItem *t, int index); // 插到第 index 個任務前面

    // ---- 更新畫面 ----
    void syncDisplay();                    // 圓環、小視窗、按鈕：休息中顯示休息時間，否則顯示目前任務
    void updateEndTime();                  // 「預計 12:51 完成」／「已超過 3 分鐘 · 現在 12:54」
    void updatePulse();                    // 逾時就開始呼吸燈，沒逾時就停
    void updateButtons();
    void toggleMini();

    // ---- 休息計時 ----
    static int breakMinutes();             // 設定裡的休息長度（0 = 關閉）
    bool resting() const;
    void offerBreak() { m_breakOffered = true; updateBreakBtn(); }   // 出現「☕ 休息 5 分鐘」
    void startBreak();
    void endBreak(bool timeUp);            // timeUp：時間到（會提醒）；false：自己提早結束
    void updateBreakBtn();

    // ---- 設定 ----
    enum ThemeMode { ThemeSystem, ThemeLight, ThemeDark };
    void openSettings();                   // 設定視窗（Settings.cpp）
    void setThemeMode(int mode);
    void applyTheme();                     // 真正換顏色
    void setLanguageMode(int mode);        // 0 跟隨系統、1 中文、2 English、3 Indonesia
    void retranslate();                    // 把所有文字換成目前語言

    // ---- 共讀房間 ----
    void openRoom();                       // 還沒進房間 → 建立／加入；已經在房間 → 打開房間視窗
    void showRoomWindow();
    void leaveRoom();
    void updateRoomUi();                   // 房間按鈕、小視窗的狀態點
    void pushRoomState();                  // 每秒把自己的狀態送給房間

    // ---- 通知 ----
    void notify(const QString &text);      // 小視窗沒開、主視窗也不在前面時才跳通知
    void restore();                        // 收起小視窗，叫回主視窗

    CountdownTimer *m_timer, *m_break;     // 任務計時、休息計時（分開才不會算進任務時間）
    TaskItem *m_current = nullptr;         // 正在做的任務
    bool m_breakOffered = false;
    int m_themeMode = 0, m_langMode = 0;

    RingWidget *m_ring;
    QLabel *m_endLabel;                    // 圓環下方的預計完成時間
    QPushButton *m_pauseBtn, *m_doneBtn, *m_breakBtn;
    QPushButton *m_roomBtn, *m_historyBtn, *m_settingsBtn, *m_miniBtn, *m_newBtn;
    QWidget *m_listHost;
    QVBoxLayout *m_taskLayout;
    QFrame *m_dropLine;                    // 拖曳時顯示放下位置的橘線

    QTimer *m_clock;                       // 每秒更新預計完成時間（暫停時也要往後推）
    QTimer *m_pulseTimer;                  // 呼吸燈：每 50 毫秒算一次亮度
    QElapsedTimer m_pulseClock;

    MiniTimer *m_mini;
    RoomClient *m_room;
    RoomWindow *m_roomWin = nullptr;
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_trayShow = nullptr, *m_trayQuit = nullptr;
};
