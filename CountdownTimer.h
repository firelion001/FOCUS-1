#pragma once
#include <QObject>
#include <QTimer>
#include <QElapsedTimer>

// 計時邏輯（不含畫面）
// 負責：倒數、暫停/繼續、逾時後改為正數、完成時回報實際花費時間
class CountdownTimer : public QObject {
    Q_OBJECT
public:
    enum State { Idle, Running, Paused };

    explicit CountdownTimer(QObject *parent = nullptr);

    void setTarget(int seconds);     // 設定預估秒數（只在 Idle 時有效）
    void start();                    // 開始或繼續
    void pause();                    // 暫停
    void reset();                    // 歸零，回到 Idle
    int  finish();                   // 完成：回傳實際花費秒數，並歸零

    int  target() const { return m_target; }
    int  elapsed() const;            // 已經過的秒數（不含暫停時間）
    int  remaining() const;          // 剩餘秒數，< 0 代表逾時
    bool isOvertime() const { return remaining() < 0; }
    State state() const { return m_state; }

signals:
    void ticked(int remaining);      // 每次畫面需要更新時發出
    void overtimeStarted();          // 剛好倒數到 0 的那一刻發出一次
    void stateChanged(CountdownTimer::State state);

private:
    QTimer m_tick;                   // 只負責「提醒更新畫面」
    QElapsedTimer m_clock;           // 真正量時間，不會累積誤差
    qint64 m_accumulatedMs = 0;      // 暫停前已累積的毫秒
    int m_target = 25 * 60;
    State m_state = Idle;
    bool m_overtimeNotified = false;
};
