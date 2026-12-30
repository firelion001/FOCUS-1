#include "CountdownTimer.h"

CountdownTimer::CountdownTimer(QObject *parent) : QObject(parent) {
    m_tick.setInterval(200);  // 每 0.2 秒更新一次畫面，秒數跳動才準
    connect(&m_tick, &QTimer::timeout, this, [this] {
        int r = remaining();
        if (r < 0 && !m_overtimeNotified) {   // 第一次變成逾時
            m_overtimeNotified = true;
            emit overtimeStarted();
        }
        emit ticked(r);
    });
}

void CountdownTimer::setTarget(int seconds) {
    // 計時中也能改：拉滑桿調整正在做的任務，剩餘時間會立刻重算
    m_target = qMax(1, seconds);
    if (remaining() >= 0) m_overtimeNotified = false;   // 改長之後又回到倒數
    emit ticked(remaining());
}

int CountdownTimer::elapsed() const {
    qint64 ms = m_accumulatedMs;
    if (m_state == Running) ms += m_clock.elapsed();   // 加上這一段正在跑的時間
    return int(ms / 1000);
}

int CountdownTimer::remaining() const {
    return m_target - elapsed();
}

void CountdownTimer::start() {
    if (m_state == Running) return;
    m_clock.start();
    m_tick.start();
    m_state = Running;
    emit stateChanged(m_state);
    emit ticked(remaining());
}

void CountdownTimer::pause() {
    if (m_state != Running) return;
    m_accumulatedMs += m_clock.elapsed();   // 把這一段存起來
    m_tick.stop();
    m_state = Paused;
    emit stateChanged(m_state);
    emit ticked(remaining());
}

void CountdownTimer::reset() {
    m_tick.stop();
    m_accumulatedMs = 0;
    m_overtimeNotified = false;
    m_state = Idle;
    emit stateChanged(m_state);
    emit ticked(remaining());
}

int CountdownTimer::finish() {
    int actual = elapsed();
    reset();
    return actual;
}
