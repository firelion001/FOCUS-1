#pragma once
#include <QWidget>

class CountdownTimer;
class RingWidget;
class QSpinBox;
class QPushButton;
class QLabel;

// 把「計時邏輯」和「畫面」接在一起
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void onStartPause();
    void onFinish();
    void updateButtons();

    CountdownTimer *m_timer;
    RingWidget *m_ring;
    QSpinBox *m_minutes;
    QPushButton *m_startBtn;
    QPushButton *m_finishBtn;
    QPushButton *m_resetBtn;
    QLabel *m_result;
};
