#include "MainWindow.h"
#include "CountdownTimer.h"
#include "RingWidget.h"
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QApplication>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    setWindowTitle("FOCUS-1 計時器");
    setStyleSheet(R"(
        QWidget { background:#E4E4E1; color:#2C2C2A; font-size:14px; }
        QPushButton { background:#F4F4F1; border:1px solid #9A9A94; border-radius:5px;
                      min-width:72px; min-height:32px; }
        QPushButton:hover { background:#FFFFFF; }
        QPushButton:disabled { color:#B4B2A9; border-color:#C9C9C4; }
        QPushButton#Finish { background:#E8572A; color:white; border:none; }
        QSpinBox { background:#141414; color:#F1F1EC; border-radius:4px; padding:4px; }
    )");

    m_timer = new CountdownTimer(this);
    m_ring = new RingWidget;

    // 設定預估分鐘
    m_minutes = new QSpinBox;
    m_minutes->setRange(1, 180);
    m_minutes->setValue(25);
    m_minutes->setSuffix(" 分鐘");

    m_startBtn  = new QPushButton("開始");
    m_finishBtn = new QPushButton("完成");
    m_finishBtn->setObjectName("Finish");
    m_resetBtn  = new QPushButton("重設");

    m_result = new QLabel("設定時間後按「開始」");
    m_result->setAlignment(Qt::AlignCenter);

    auto setRow = new QHBoxLayout;
    setRow->addStretch();
    setRow->addWidget(new QLabel("預估："));
    setRow->addWidget(m_minutes);
    setRow->addStretch();

    auto btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(m_startBtn);
    btnRow->addWidget(m_finishBtn);
    btnRow->addWidget(m_resetBtn);
    btnRow->addStretch();

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);
    layout->addLayout(setRow);
    layout->addWidget(m_ring, 1);
    layout->addLayout(btnRow);
    layout->addWidget(m_result);

    // ---- 訊號與槽 ----
    // 改分鐘數 → 告訴計時邏輯和畫面
    connect(m_minutes, &QSpinBox::valueChanged, this, [this](int m) {
        m_timer->setTarget(m * 60);
        m_ring->setTotal(m * 60);
    });
    // 計時邏輯每次更新 → 畫面重畫
    connect(m_timer, &CountdownTimer::ticked, m_ring, &RingWidget::setRemaining);
    // 剛好逾時 → 提醒一次
    connect(m_timer, &CountdownTimer::overtimeStarted, this, [this] {
        QApplication::beep();
        QApplication::alert(this);          // 工作列圖示閃爍
        m_result->setText("已超過預估時間，開始正數計時");
    });
    connect(m_timer, &CountdownTimer::stateChanged, this, &MainWindow::updateButtons);

    connect(m_startBtn,  &QPushButton::clicked, this, &MainWindow::onStartPause);
    connect(m_finishBtn, &QPushButton::clicked, this, &MainWindow::onFinish);
    connect(m_resetBtn,  &QPushButton::clicked, this, [this] {
        m_timer->reset();
        m_result->setText("已重設");
    });

    m_timer->setTarget(m_minutes->value() * 60);
    m_ring->setTotal(m_minutes->value() * 60);
    updateButtons();
    resize(360, 480);
}

void MainWindow::onStartPause() {
    if (m_timer->state() == CountdownTimer::Running) {
        m_timer->pause();
        m_result->setText("已暫停");
    } else {
        m_timer->start();
        m_result->setText("計時中…");
    }
}

void MainWindow::onFinish() {
    int estimate = m_timer->target();
    int actual = m_timer->finish();
    int diff = actual - estimate;

    // 之後在這裡把 estimate、actual 寫進 SQLite，給智慧預估使用
    auto fmt = [](int s) {
        return QString("%1:%2").arg(qAbs(s) / 60, 2, 10, QChar('0'))
                               .arg(qAbs(s) % 60, 2, 10, QChar('0'));
    };
    m_result->setText(QString("預估 %1，實際 %2（%3%4）")
                          .arg(fmt(estimate), fmt(actual),
                               diff >= 0 ? "+" : "-", fmt(diff)));
}

void MainWindow::updateButtons() {
    auto st = m_timer->state();
    m_startBtn->setText(st == CountdownTimer::Running ? "暫停"
                        : st == CountdownTimer::Paused ? "繼續" : "開始");
    m_finishBtn->setEnabled(st != CountdownTimer::Idle);
    m_resetBtn->setEnabled(st != CountdownTimer::Idle);
    m_minutes->setEnabled(st == CountdownTimer::Idle);   // 計時中不能改時間
}
