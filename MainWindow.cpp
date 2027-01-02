#include "MainWindow.h"
#include "CountdownTimer.h"
#include "RingWidget.h"
#include "TaskItem.h"
#include "MiniTimer.h"
#include "HistoryDialog.h"
#include "RoomClient.h"
#include "RoomDialog.h"
#include "RoomWindow.h"
#include "Kit.h"
#include <cmath>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX            // 不要讓 windows.h 定義 min、max，會跟 std::min 撞名
#endif
#include <windows.h>
#include <dwmapi.h>         // 改標題列顏色
#endif

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    m_timer = new CountdownTimer(this);
    m_break = new CountdownTimer(this);
    m_mini = new MiniTimer;              // 獨立的視窗
    m_room = new RoomClient(this);

    buildUi();
    buildTray();
    connectSignals();

    // 讀取上次的設定（預設跟隨電腦）
    setLanguageMode(QSettings().value("languageMode", 0).toInt());
    setThemeMode(QSettings().value("themeMode", 0).toInt());

    // 範例任務：名稱、這次要做、難度、預估秒數
    selectTask(createTask({"機統習題", "Ch4", 3, 45 * 60}));
    createTask({"Qt 專題", "UI", 2, 40 * 60});
    createTask({"洗衣服", "", 1, 15 * 60});
}

// ======================= 建立畫面 =======================

void MainWindow::buildUi() {
    setWindowTitle("FOCUS-1");
    setObjectName("Outer");
    setAttribute(Qt::WA_StyledBackground);
    resize(820, 480);
    // 一開始把鍵盤焦點放在視窗本身，不然會停在「房間」按鈕，按空白鍵就跳出房間視窗
    setFocusPolicy(Qt::StrongFocus);
    setFocus();

    // 文字都在 retranslate() 裡設定，切換語言時才能一起更新
    auto makeButton = [](const char *name) {
        auto b = new QPushButton;
        b->setObjectName(name);
        b->setFont(Style::monoFont(10));
        b->setCursor(Qt::PointingHandCursor);
        return b;
    };

    // ---- 最上排 ----
    m_roomBtn     = makeButton("MiniBtn");
    m_historyBtn  = makeButton("MiniBtn");
    m_settingsBtn = makeButton("MiniBtn");
    m_miniBtn     = makeButton("MiniBtn");
    auto header = new QHBoxLayout;
    header->setSpacing(8);
    header->addStretch();
    header->addWidget(m_roomBtn);
    header->addWidget(m_historyBtn);
    header->addSpacing(12);
    header->addWidget(m_settingsBtn);
    header->addSpacing(12);
    header->addWidget(m_miniBtn);

    // ---- 左邊：圓環、預計完成時間、▶ ✓、休息 ----
    m_ring = new RingWidget;
    m_endLabel = new QLabel;
    m_endLabel->setObjectName("EndTime");
    m_endLabel->setFont(Style::monoFont(10));
    m_endLabel->setAlignment(Qt::AlignCenter);
    m_pauseBtn = new QPushButton("▶");
    m_pauseBtn->setFont(Style::monoFont(12));
    m_doneBtn = new QPushButton("✓");
    m_doneBtn->setObjectName("Done");
    m_doneBtn->setFont(Style::monoFont(13, true));
    m_breakBtn = makeButton("BreakBtn");
    QSizePolicy keep = m_breakBtn->sizePolicy();
    keep.setRetainSizeWhenHidden(true);          // 隱藏時保留位置，圓環大小才不會跳動
    m_breakBtn->setSizePolicy(keep);
    // 不接受鍵盤焦點：不然點過一次之後，按空白鍵會變成暫停或完成
    for (auto b : {m_pauseBtn, m_doneBtn, m_breakBtn}) b->setFocusPolicy(Qt::NoFocus);

    auto btns = new QHBoxLayout;
    btns->setSpacing(10);
    btns->addStretch();
    btns->addWidget(m_pauseBtn);
    btns->addWidget(m_doneBtn);
    btns->addStretch();
    auto left = new QVBoxLayout;
    left->setSpacing(16);
    left->addWidget(m_ring, 1);
    left->addWidget(m_endLabel);
    left->addLayout(btns);
    left->addWidget(m_breakBtn, 0, Qt::AlignHCenter);

    // ---- 右邊：任務清單、新增任務 ----
    m_listHost = new QWidget;
    m_listHost->setAcceptDrops(true);            // 拖曳排序：接受放下，在 eventFilter() 處理
    m_listHost->installEventFilter(this);
    m_taskLayout = new QVBoxLayout(m_listHost);
    m_taskLayout->setContentsMargins(0, 0, 0, 0);
    m_taskLayout->setSpacing(14);
    m_taskLayout->addStretch();
    m_dropLine = new QFrame(m_listHost);         // 直接疊在清單上，不放進 layout，任務才不會跳動
    m_dropLine->setObjectName("DropLine");
    m_dropLine->hide();
    auto scroll = new QScrollArea;
    scroll->setWidget(m_listHost);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_newBtn = makeButton("NewTask");
    auto right = new QVBoxLayout;
    right->addWidget(scroll, 1);
    right->addWidget(m_newBtn);

    // ---- 組合 ----
    auto body = new QHBoxLayout;
    body->setSpacing(40);
    body->addLayout(left, 5);
    body->addLayout(right, 6);
    auto panel = new QWidget;
    panel->setObjectName("Panel");
    panel->setAttribute(Qt::WA_StyledBackground);
    auto panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(28, 20, 28, 24);
    panelLayout->setSpacing(12);
    panelLayout->addLayout(header);
    panelLayout->addLayout(body, 1);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);
    outer->addWidget(panel);
}

// 右下角系統匣圖示：用來跳 Windows 通知，右鍵可以叫出主視窗或結束
void MainWindow::buildTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;
    m_tray = new QSystemTrayIcon(QIcon(Style::logoPath()), this);
    auto menu = new QMenu(this);
    m_trayShow = menu->addAction("", this, &MainWindow::restore);
    m_trayQuit = menu->addAction("", qApp, &QCoreApplication::quit);
    m_tray->setContextMenu(menu);
    m_tray->setToolTip("FOCUS-1");
    connect(m_tray, &QSystemTrayIcon::messageClicked, this, &MainWindow::restore);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick) restore();
    });
    m_tray->show();
}

void MainWindow::connectSignals() {
    // ---- 按鈕 ----
    connect(m_pauseBtn,    &QPushButton::clicked, this, &MainWindow::startPause);
    connect(m_doneBtn,     &QPushButton::clicked, this, &MainWindow::finishCurrent);
    connect(m_breakBtn,    &QPushButton::clicked, this, [this] { resting() ? endBreak(false) : startBreak(); });
    connect(m_newBtn,      &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_roomBtn,     &QPushButton::clicked, this, &MainWindow::openRoom);
    connect(m_historyBtn,  &QPushButton::clicked, this, [this] { HistoryDialog(this).exec(); });
    connect(m_settingsBtn, &QPushButton::clicked, this, &MainWindow::openSettings);
    connect(m_miniBtn,     &QPushButton::clicked, this, &MainWindow::toggleMini);
    connect(m_mini, &MiniTimer::restoreRequested, this, &MainWindow::restore);

    // ---- 快捷鍵：Ctrl+N 新增任務；Ctrl+Enter 完成（主鍵盤和數字鍵盤的 Enter 都可以）----
    auto shortcut = [this](Qt::Key key, void (MainWindow::*slot)()) {
        auto s = new QShortcut(QKeySequence(Qt::CTRL | key), this);
        s->setAutoRepeat(false);                 // 按住不放只算一次
        connect(s, &QShortcut::activated, this, slot);
    };
    shortcut(Qt::Key_N, &MainWindow::addTask);
    shortcut(Qt::Key_Return, &MainWindow::finishCurrent);
    shortcut(Qt::Key_Enter, &MainWindow::finishCurrent);

    // ---- 計時：每次更新 → 圓環和小視窗一起更新 ----
    connect(m_timer, &CountdownTimer::ticked, this, &MainWindow::syncDisplay);
    connect(m_break, &CountdownTimer::ticked, this, &MainWindow::syncDisplay);
    connect(m_timer, &CountdownTimer::stateChanged, this, &MainWindow::updateButtons);
    connect(m_break, &CountdownTimer::overtimeStarted, this, [this] { endBreak(true); });
    connect(m_timer, &CountdownTimer::overtimeStarted, this, [this] {
        QApplication::beep();
        QApplication::alert(this);               // 工作列圖示閃爍提醒
        notify(TR("overNotify").arg(m_current->info.displayName()));
    });

    // 暫停時計時器不會發訊號，但「現在時間」一直在走 → 另外每秒更新一次
    m_clock = new QTimer(this);
    connect(m_clock, &QTimer::timeout, this, &MainWindow::updateEndTime);
    connect(m_clock, &QTimer::timeout, this, &MainWindow::pushRoomState);
    m_clock->start(1000);

    // 逾時呼吸燈：每 3 秒亮暗一次，用 cos 讓亮度 0 → 1 → 0 平滑變化
    m_pulseTimer = new QTimer(this);
    m_pulseTimer->setInterval(50);               // 每秒 20 次就夠順，不會太耗電
    connect(m_pulseTimer, &QTimer::timeout, this, [this] {
        const qreal p = 0.5 - 0.5 * std::cos(m_pulseClock.elapsed() / 3000.0 * 6.283185307);
        m_ring->setPulse(p);
        m_mini->setPulse(p);
    });

    // ---- 共讀房間 ----
    connect(m_room, &RoomClient::membersChanged, this, &MainWindow::updateRoomUi);
    connect(m_room, &RoomClient::poked, this, [this](const QString &from) {
        const QString text = TR("pokedBy").arg(from);
        m_mini->showPoke(text);                  // 小視窗外框亮起 3 秒
        QApplication::alert(this);
        notify(text);
    });
    connect(m_room, &RoomClient::roomClosed, this, [this] {
        if (m_roomWin) m_roomWin->hide();
        updateRoomUi();
        if (m_mini->isVisible()) m_mini->showPoke(TR("roomClosed"));
        notify(TR("roomClosed"));
    });

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // 電腦切換深淺色時，如果目前是「跟隨系統」就跟著換
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &MainWindow::applyTheme);
#endif
}

// ======================= 任務 =======================

TaskItem *MainWindow::createTask(const History::Record &info) {
    auto t = new TaskItem(info);
    m_taskLayout->insertWidget(m_taskLayout->count() - 1, t);   // 最後一個是排版用的彈簧，插在它前面
    connect(t, &TaskItem::selected, this, &MainWindow::selectTask);
    connect(t, &TaskItem::doneRequested, this, &MainWindow::completeTask);
    connect(t, &TaskItem::reopenRequested, this, &MainWindow::reopenTask);
    connect(t, &TaskItem::deleteRequested, this, &MainWindow::deleteTask);
    connect(t, &TaskItem::moveRequested, this, [this](TaskItem *item, int delta) {
        // 往下移一格 = 插到「下下一個」前面
        moveTask(item, tasks().indexOf(item) + (delta > 0 ? 2 : -1));
    });
    connect(t, &TaskItem::minutesChanged, this, [this, t](int minutes) {
        if (t == m_current) m_timer->setTarget(minutes * 60);   // 正在計時的那項改時間 → 立刻生效
    });
    return t;
}

// 換任務就重新計時；t 是空的表示沒有任務
void MainWindow::selectTask(TaskItem *t) {
    if (t && t == m_current) return;
    if (m_current) m_current->setActive(false);
    m_current = t;
    m_timer->reset();
    if (t) {
        t->setActive(true);
        m_timer->setTarget(t->minutes() * 60);
    }
    syncDisplay();
}

// 自動跳到下一個還沒完成的任務
void MainWindow::selectNextUndone() {
    for (TaskItem *t : tasks())
        if (!t->isDone()) return selectTask(t);
    selectTask(nullptr);
}

void MainWindow::startPause() {
    if (!m_current) return;
    if (resting()) endBreak(false);      // 休息中按 ▶ = 提早結束休息
    m_breakOffered = false;              // 已經開始做事了，收起休息按鈕
    updateBreakBtn();
    if (m_timer->state() == CountdownTimer::Running) m_timer->pause();
    else                                             m_timer->start();
}

void MainWindow::finishCurrent() {
    if (!m_current || m_timer->state() == CountdownTimer::Idle) return;
    TaskItem *t = m_current;
    t->info.estimate = m_timer->target();            // 最後採用的預估
    t->info.actual = m_timer->finish();
    t->setDone(true, t->info.actual);
    t->info.id = History::add(t->info);              // 寫進歷史紀錄，智慧預估也從那裡讀資料
    selectNextUndone();
    offerBreak();
}

// 按任務前面的框框完成
void MainWindow::completeTask(TaskItem *t) {
    // 正在計時（或暫停中）的那項 → 跟按 ✓ 一樣，記錄實際時間
    if (t == m_current && m_timer->state() != CountdownTimer::Idle) return finishCurrent();
    t->setDone(true);                                // 還沒開始計時就勾掉 → 不記錄時間
    if (t == m_current) selectNextUndone();
}

// 誤按完成 → 取消完成，並刪掉剛剛寫進歷史紀錄的那一筆
void MainWindow::reopenTask(TaskItem *t) {
    t->setDone(false);
    if (t->info.id >= 0) History::remove({t->info.id});
    t->info.id = -1;
    if (!m_current) selectTask(t);
}

void MainWindow::deleteTask(TaskItem *t) {
    const bool running = (t == m_current && m_timer->state() != CountdownTimer::Idle);
    if (!Kit::confirm(this, TR("deleteTask"), TR("quoteName").arg(t->info.displayName()),
                      running ? TR("delRunning") : TR("delNote"), TR("delete")))
        return;
    m_taskLayout->removeWidget(t);
    t->deleteLater();
    if (t == m_current) selectNextUndone();
}

// ======================= 調整順序 =======================

QList<TaskItem *> MainWindow::tasks() const {
    QList<TaskItem *> list;
    for (int i = 0; i < m_taskLayout->count(); ++i)
        if (auto t = qobject_cast<TaskItem *>(m_taskLayout->itemAt(i)->widget())) list << t;
    return list;
}

// 看滑鼠在哪一個任務的上半部：上半部就插在它前面，都不是就放到最後
int MainWindow::dropIndex(int y) const {
    const QList<TaskItem *> list = tasks();
    for (int i = 0; i < list.size(); ++i)
        if (y < list[i]->geometry().center().y()) return i;
    return list.size();
}

void MainWindow::showDropLine(int index) {
    const QList<TaskItem *> list = tasks();
    if (list.isEmpty()) return;
    const int y = index < list.size() ? list[index]->geometry().top() - 7 : list.last()->geometry().bottom() + 7;
    m_dropLine->setGeometry(4, y - 1, m_listHost->width() - 8, 3);
    m_dropLine->raise();
    m_dropLine->show();
}

void MainWindow::moveTask(TaskItem *t, int index) {
    const QList<TaskItem *> list = tasks();
    index = qBound(0, index, int(list.size()));
    if (index > list.indexOf(t)) --index;            // 先拿掉自己，後面的位置會往前一格
    m_taskLayout->removeWidget(t);
    m_taskLayout->insertWidget(index, t);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *ev) {
    const auto type = ev->type();
    if (type == QEvent::DragLeave) m_dropLine->hide();
    if (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop)
        return QWidget::eventFilter(obj, ev);

    auto e = static_cast<QDropEvent *>(ev);          // 拖進來和移動的事件都是 QDropEvent 的子類別
    auto t = qobject_cast<TaskItem *>(e->source());  // 被拖的那一列
    if (!e->mimeData()->hasFormat("application/x-focus1-task")) return false;   // 從別處拖來的東西不收
    const int index = dropIndex(e->position().toPoint().y());
    if (type == QEvent::DragMove) showDropLine(index);
    if (type == QEvent::Drop) {
        m_dropLine->hide();
        if (t) moveTask(t, index);
    }
    e->acceptProposedAction();
    return true;
}

// ======================= 更新畫面 =======================

void MainWindow::syncDisplay() {
    const CountdownTimer *timer = resting() ? m_break : m_timer;
    const int remaining = resting() ? qMax(0, m_break->remaining()) : m_timer->remaining();
    m_ring->setBreak(resting());
    m_ring->setEmpty(!resting() && !m_current);
    m_ring->setTotal(timer->target());
    m_ring->setRemaining(remaining);
    m_mini->setTask(resting() ? TR("resting") : m_current ? m_current->info.displayName() : "");
    m_mini->setRemaining(remaining);
    updateEndTime();
    updateButtons();
}

// 預計完成時間：現在 + 剩下的時間；逾時就顯示超過多久和現在幾點
void MainWindow::updateEndTime() {
    const QTime now = QTime::currentTime();
    const int remaining = m_timer->remaining();
    const bool over = !resting() && m_current && remaining < 0;
    const int minutes = -remaining / 60;
    QString text;
    if (resting())        text = TR("restUntil").arg(now.addSecs(qMax(0, m_break->remaining())).toString("HH:mm"));
    else if (!m_current)  text = "";
    else if (!over)       text = TR("endAt").arg(now.addSecs(remaining).toString("HH:mm"));
    else if (minutes > 0) text = TR("overBy").arg(minutes).arg(now.toString("HH:mm"));
    else                  text = TR("overJust").arg(now.toString("HH:mm"));

    m_endLabel->setText(text);
    m_endLabel->setVisible(!text.isEmpty());
    Style::setProp(m_endLabel, "over", over);
    m_mini->setEndText(text, over);
    updatePulse();
}

void MainWindow::updatePulse() {
    const bool over = !resting() && m_current && m_timer->remaining() < 0;
    if (over == m_pulseTimer->isActive()) return;
    if (over) {
        m_pulseClock.start();                        // 從最暗開始慢慢亮起來
        m_pulseTimer->start();
    } else {
        m_pulseTimer->stop();
        m_ring->setPulse(-1);                        // 回到一般顯示
        m_mini->setPulse(-1);
    }
}

void MainWindow::updateButtons() {
    m_pauseBtn->setText(m_timer->state() == CountdownTimer::Running ? "❚❚" : "▶");
    m_pauseBtn->setEnabled(m_current);
    m_doneBtn->setEnabled(m_current && m_timer->state() != CountdownTimer::Idle);
}

void MainWindow::toggleMini() {
    if (m_mini->isVisible()) return m_mini->hide();
    const QRect screen = QApplication::primaryScreen()->availableGeometry();
    m_mini->adjustSize();
    m_mini->move(screen.right() - m_mini->width() - 24, screen.top() + 24);   // 螢幕右上角
    m_mini->show();
    showMinimized();                                 // 主視窗縮小，只留小視窗
}

// ======================= 休息計時 =======================

int MainWindow::breakMinutes() { return QSettings().value("breakMinutes", 5).toInt(); }
bool MainWindow::resting() const { return m_break->state() != CountdownTimer::Idle; }

void MainWindow::startBreak() {
    m_timer->pause();
    m_breakOffered = false;
    m_break->setTarget(breakMinutes() * 60);
    m_break->start();
    updateBreakBtn();
}

void MainWindow::endBreak(bool timeUp) {
    m_break->reset();                                // 畫面換回下一個任務，等使用者自己按 ▶
    updateBreakBtn();
    if (!timeUp) return;
    QApplication::beep();
    QApplication::alert(this);
    if (m_mini->isVisible()) m_mini->showPoke(TR("breakOver"));
    notify(TR("breakOver"));
}

void MainWindow::updateBreakBtn() {
    m_breakBtn->setText(resting() ? TR("breakEnd") : TR("breakStart").arg(breakMinutes()));
    m_breakBtn->setVisible(resting() || (m_breakOffered && breakMinutes() > 0));
}

// ======================= 主題與語言 =======================

void MainWindow::setThemeMode(int mode) {
    m_themeMode = qBound(0, mode, 2);
    QSettings().setValue("themeMode", m_themeMode);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // 告訴系統這個程式要用哪種配色，macOS 的標題列也會跟著變；Unknown = 跟隨系統
    const Qt::ColorScheme schemes[] = {Qt::ColorScheme::Unknown, Qt::ColorScheme::Light, Qt::ColorScheme::Dark};
    QGuiApplication::styleHints()->setColorScheme(schemes[m_themeMode]);
#endif
    applyTheme();
}

// 換顏色表 → 重新套 QSS 與調色盤 → 換圖示 → 換標題列顏色
void MainWindow::applyTheme() {
    bool dark = (m_themeMode == ThemeDark);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)          // Qt 6.5 以上才讀得到電腦的深淺色
    if (m_themeMode == ThemeSystem) dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#endif
    Style::setDark(dark);
    qApp->setPalette(Style::palette());
    setStyleSheet(Style::sheet());
    m_mini->applyTheme();
    if (m_roomWin) m_roomWin->refresh();

    const QIcon icon(Style::logoPath());
    qApp->setWindowIcon(icon);
    if (m_tray) m_tray->setIcon(icon);

#ifdef Q_OS_WIN
    // 讓標題列的顏色跟 app 背景一樣（Windows 10 可以變深色，Windows 11 可以指定任意顏色）
    const Style::Theme &t = Style::current();
    auto setColor = [this](DWORD attribute, const QColor &c) {
        const COLORREF color = RGB(c.red(), c.green(), c.blue());
        DwmSetWindowAttribute(HWND(winId()), attribute, &color, sizeof(color));
    };
    const BOOL useDark = dark;
    DwmSetWindowAttribute(HWND(winId()), 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &useDark, sizeof(useDark));
    setColor(35 /* DWMWA_CAPTION_COLOR */, t.outer);
    setColor(36 /* DWMWA_TEXT_COLOR */, t.text);
    setColor(34 /* DWMWA_BORDER_COLOR */, t.outer);
#endif
}

void MainWindow::setLanguageMode(int mode) {
    m_langMode = qBound(0, mode, 3);
    QSettings().setValue("languageMode", m_langMode);
    I18n::current() = (m_langMode == 0) ? I18n::systemLang() : I18n::Lang(m_langMode - 1);
    retranslate();
}

void MainWindow::retranslate() {
    m_historyBtn->setText(TR("history"));
    m_settingsBtn->setText(TR("settings"));
    m_miniBtn->setText(TR("mini"));
    m_newBtn->setText(TR("newTask"));
    m_roomBtn->setToolTip(TR("roomTip"));
    m_miniBtn->setToolTip(TR("miniTip"));
    m_newBtn->setToolTip("Ctrl+N");
    m_pauseBtn->setToolTip(TR("pauseTip"));
    m_doneBtn->setToolTip(TR("doneTip") + "  (Ctrl+Enter)");
    if (m_tray) {
        m_trayShow->setText(TR("trayShow"));
        m_trayQuit->setText(TR("trayQuit"));
    }
    if (m_roomWin) m_roomWin->refresh();
    for (TaskItem *t : tasks()) t->retranslate();
    updateRoomUi();
    updateBreakBtn();
    syncDisplay();
}

// ======================= 共讀房間 =======================

void MainWindow::openRoom() {
    if (m_room->inRoom()) return showRoomWindow();
    QString nick = QSettings().value("nickname").toString();
    if (nick.isEmpty()) {                            // 第一次使用：先問暱稱，之後記住
        nick = RoomDialog::askNickname(this, "");
        if (nick.isEmpty()) return;
        QSettings().setValue("nickname", nick);
    }
    pushRoomState();                                 // 先準備好自己的狀態，進房間後大家馬上看得到
    if (RoomDialog(m_room, nick, this).exec() == QDialog::Accepted) showRoomWindow();
}

void MainWindow::showRoomWindow() {
    if (!m_roomWin) {
        m_roomWin = new RoomWindow(m_room, this);
        connect(m_roomWin, &RoomWindow::leaveRequested, this, &MainWindow::leaveRoom);
        // 第一次打開放在主視窗右邊，可以並排；超出螢幕就往左移
        m_roomWin->adjustSize();
        const int maxX = screen()->availableGeometry().right() - m_roomWin->width() - 12;
        m_roomWin->move(qMin(frameGeometry().right() + 12, maxX), frameGeometry().top());
    }
    m_roomWin->show();
    m_roomWin->raise();
    m_roomWin->activateWindow();
}

void MainWindow::leaveRoom() {
    if (!Kit::confirm(m_roomWin, TR("roomLeave"), TR("quoteName").arg(m_room->code()),
                      m_room->isHost() ? TR("leaveHostNote") : TR("leaveGuestNote"), TR("leave"), Kit::Glyph::Exit))
        return;
    m_room->leave();
    m_roomWin->hide();
    updateRoomUi();
}

void MainWindow::updateRoomUi() {
    const bool in = m_room->inRoom();
    m_roomBtn->setText(in ? "👥 " + m_room->code() : TR("room"));
    Style::setProp(m_roomBtn, "inRoom", in);         // 在房間裡 → 按鈕變橘底
    m_mini->setMembers(m_room->sortedMembers());     // 小視窗的狀態點，順序跟房間視窗一樣
}

void MainWindow::pushRoomState() {
    if (resting()) return m_room->setMyState("break", TR("resting"), qMax(0, m_break->remaining()));
    if (!m_current) return m_room->setMyState("idle", "", 0);
    const auto st = m_timer->state();
    const int remaining = m_timer->remaining();
    m_room->setMyState(st == CountdownTimer::Idle ? "idle" : remaining < 0 ? "over"
                       : st == CountdownTimer::Running ? "focus" : "pause",
                       m_current->info.displayName(), remaining);
}

// ======================= 通知 =======================

void MainWindow::notify(const QString &text) {
    if (!m_tray || !QSettings().value("notify", true).toBool()) return;
    if (m_mini->isVisible()) return;                 // 小視窗開著 → 小視窗自己會提醒，不重複
    if (isActiveWindow() && !isMinimized()) return;  // 正在看主視窗 → 不用通知
    m_tray->showMessage("FOCUS-1", text, QIcon(Style::logoPath()), 5000);
}

void MainWindow::restore() {
    m_mini->hide();
    showNormal();
    raise();
    activateWindow();
}
