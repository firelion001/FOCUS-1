#include "MainWindow.h"
#include "CountdownTimer.h"
#include "RingWidget.h"
#include "TaskItem.h"
#include "MiniTimer.h"
#include "Style.h"
#include "I18n.h"
#include "History.h"
#include "HistoryDialog.h"
#include "Estimator.h"
#include "Kit.h"
#include "RoomClient.h"
#include "RoomDialog.h"
#include "RoomWindow.h"
#include <QSystemTrayIcon>
#include <QMenu>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QApplication>
#include <QScreen>
#include <QDebug>
#include <QSettings>
#include <QMessageBox>
#include <QMenu>
#include <QIcon>
#include <QComboBox>
#include <QCheckBox>
#include <QButtonGroup>
#include <QFrame>
#include <QCompleter>
#include <QStandardItemModel>
#include <QAbstractItemView>
#include <QSignalBlocker>
#include <QShortcut>
#include <QSizePolicy>
#include <QTimer>
#include <QTime>
#include <QElapsedTimer>
#include <cmath>
#include <QStyle>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardItem>
#include <memory>
#include <cmath>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#endif
#include <QPixmap>
#include <QPainter>
#include <QStyleHints>
#include <QGuiApplication>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    setWindowTitle("FOCUS-1");
    setObjectName("Outer");
    setAttribute(Qt::WA_StyledBackground);
    resize(820, 480);

    m_timer = new CountdownTimer(this);
    m_break = new CountdownTimer(this);
    m_mini = new MiniTimer;            // 獨立的頂層視窗

    // ================= 外框面板 =================
    auto panel = new QWidget;
    panel->setObjectName("Panel");
    panel->setAttribute(Qt::WA_StyledBackground);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);
    outer->addWidget(panel);

    // ---- 最上排：右邊放「歷史紀錄」「設定」「小視窗 ④」（logo 和名稱已經在視窗標題列）----
    // 文字都在 retranslate() 裡設定，切換語言時才能一起更新
    m_miniBtn = new QPushButton;
    m_miniBtn->setObjectName("MiniBtn");
    m_miniBtn->setFont(Style::monoFont(10));
    m_miniBtn->setCursor(Qt::PointingHandCursor);

    m_historyBtn = new QPushButton;
    m_historyBtn->setObjectName("MiniBtn");       // 跟小視窗按鈕同樣式
    m_historyBtn->setFont(Style::monoFont(10));
    m_historyBtn->setCursor(Qt::PointingHandCursor);

    m_settingsBtn = new QPushButton;
    m_settingsBtn->setObjectName("MiniBtn");      // 跟小視窗按鈕同樣式
    m_settingsBtn->setFont(Style::monoFont(10));
    m_settingsBtn->setCursor(Qt::PointingHandCursor);

    m_roomBtn = new QPushButton;
    m_roomBtn->setObjectName("MiniBtn");          // 跟小視窗按鈕同樣式；在房間裡時變橘底
    m_roomBtn->setFont(Style::monoFont(10));
    m_roomBtn->setCursor(Qt::PointingHandCursor);

    // 共讀房間（區域網路）
    m_room = new RoomClient(this);

    // 右下角系統匣圖示：用來跳 Windows 通知，右鍵可以叫出主視窗或結束
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_tray = new QSystemTrayIcon(this);
        auto menu = new QMenu(this);
        m_trayShow = menu->addAction(QString());
        m_trayQuit = menu->addAction(QString());
        connect(m_trayShow, &QAction::triggered, this, &MainWindow::restoreFromTray);
        connect(m_trayQuit, &QAction::triggered, qApp, &QCoreApplication::quit);
        m_tray->setContextMenu(menu);
        m_tray->setToolTip("FOCUS-1");
        connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
            if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick) restoreFromTray();
        });
        connect(m_tray, &QSystemTrayIcon::messageClicked, this, &MainWindow::restoreFromTray);
        m_tray->setIcon(QIcon(Style::logoPath(256)));
        m_tray->show();
    }

    auto header = new QHBoxLayout;
    header->setSpacing(8);
    header->addStretch();
    header->addWidget(m_roomBtn);
    header->addWidget(m_historyBtn);
    header->addSpacing(12);
    header->addWidget(m_settingsBtn);
    header->addSpacing(12);
    header->addWidget(m_miniBtn);

    // ---- 左邊：圓環 ① ＋ 兩個按鈕 ③ ----
    m_ring = new RingWidget;

    m_pauseBtn = new QPushButton("▶");
    m_pauseBtn->setFont(Style::monoFont(12));
    m_doneBtn = new QPushButton("✓");
    m_doneBtn->setObjectName("Done");
    m_doneBtn->setFont(Style::monoFont(13, true));

    // 這兩顆不接受鍵盤焦點：不然點過一次之後，按空白鍵會變成暫停或完成
    m_pauseBtn->setFocusPolicy(Qt::NoFocus);
    m_doneBtn->setFocusPolicy(Qt::NoFocus);

    // 休息按鈕：完成任務後才出現；隱藏時保留位置，圓環大小才不會跳動
    m_breakBtn = new QPushButton;
    m_breakBtn->setObjectName("BreakBtn");
    m_breakBtn->setFont(Style::monoFont(10));
    m_breakBtn->setCursor(Qt::PointingHandCursor);
    m_breakBtn->setFocusPolicy(Qt::NoFocus);
    QSizePolicy keep = m_breakBtn->sizePolicy();
    keep.setRetainSizeWhenHidden(true);
    m_breakBtn->setSizePolicy(keep);
    m_breakBtn->hide();

    auto btns = new QHBoxLayout;
    btns->setSpacing(10);
    btns->addStretch();
    btns->addWidget(m_pauseBtn);
    btns->addWidget(m_doneBtn);
    btns->addStretch();

    // 圓環下方一行小字：預計幾點完成（逾時改成橘色的「已超過…」）
    m_endLabel = new QLabel;
    m_endLabel->setObjectName("EndTime");
    m_endLabel->setFont(Style::monoFont(10));
    m_endLabel->setAlignment(Qt::AlignCenter);

    auto left = new QVBoxLayout;
    left->setSpacing(16);
    left->addWidget(m_ring, 1);
    left->addWidget(m_endLabel);
    left->addLayout(btns);
    left->addWidget(m_breakBtn, 0, Qt::AlignHCenter);

    // ---- 右邊：任務清單 ② ＋ NEW TASK ----
    auto listHost = new QWidget;
    m_listHost = listHost;
    m_taskLayout = new QVBoxLayout(listHost);
    m_taskLayout->setContentsMargins(0, 0, 0, 0);
    m_taskLayout->setSpacing(14);
    m_taskLayout->addStretch();

    // 拖曳排序：清單接受放下，橘色插入線直接疊在清單上（不放進 layout，任務才不會跳動）
    listHost->setAcceptDrops(true);
    listHost->installEventFilter(this);
    m_dropLine = new QFrame(listHost);
    m_dropLine->setObjectName("DropLine");
    m_dropLine->hide();

    auto scroll = new QScrollArea;
    scroll->setWidget(listHost);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_newBtn = new QPushButton;
    m_newBtn->setObjectName("NewTask");
    m_newBtn->setFont(Style::monoFont(10));
    m_newBtn->setCursor(Qt::PointingHandCursor);

    auto right = new QVBoxLayout;
    right->addWidget(scroll, 1);
    right->addWidget(m_newBtn);

    // ---- 組合 ----
    auto body = new QHBoxLayout;
    body->setSpacing(40);
    body->addLayout(left, 5);
    body->addLayout(right, 6);

    auto panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(28, 20, 28, 24);
    panelLayout->setSpacing(12);
    panelLayout->addLayout(header);
    panelLayout->addLayout(body, 1);

    // ================= 訊號與槽 =================
    // 計時邏輯每次更新 → 圓環和小視窗一起更新
    // （休息中畫面顯示的是休息時間，這時任務計時器的更新要略過）
    connect(m_timer, &CountdownTimer::ticked, this, [this](int remaining) {
        if (resting()) return;
        m_ring->setRemaining(remaining);
        m_mini->setRemaining(remaining);
        updateEndTime();
    });
    connect(m_break, &CountdownTimer::ticked, this, [this](int remaining) {
        if (!resting()) return;
        m_ring->setRemaining(qMax(0, remaining));
        m_mini->setRemaining(qMax(0, remaining));
    });
    connect(m_break, &CountdownTimer::overtimeStarted, this, [this] { endBreak(true); });
    // 暫停或還沒開始時計時器不會發訊號，但「現在時間」一直在走 → 另外每秒更新一次
    m_clock = new QTimer(this);
    m_clock->setInterval(1000);
    connect(m_clock, &QTimer::timeout, this, &MainWindow::updateEndTime);
    m_clock->start();

    // 逾時呼吸燈：主畫面圓環＋數字、小視窗外框＋數字，同一個節奏（每 3 秒亮暗一次）
    m_pulseTimer = new QTimer(this);
    m_pulseTimer->setInterval(50);       // 每秒 20 次就夠順，不會太耗電
    connect(m_pulseTimer, &QTimer::timeout, this, [this] {
        constexpr double Period = 3000.0;                       // 一次亮暗 3 秒
        constexpr double TwoPi = 6.283185307179586;
        const double phase = double(m_pulseClock.elapsed()) / Period;
        const qreal p = 0.5 - 0.5 * std::cos(phase * TwoPi);  // 0 → 1 → 0，平滑變化
        m_ring->setPulse(p);
        m_mini->setPulse(p);
    });
    connect(m_timer, &CountdownTimer::stateChanged, this, &MainWindow::updateButtons);
    connect(m_timer, &CountdownTimer::overtimeStarted, this, [this] {
        QApplication::beep();
        QApplication::alert(this);       // 工作列圖示閃爍提醒
        if (m_current) notify(TR("overNotify").arg(m_current->displayName()));
    });

    // ---- 共讀房間 ----
    connect(m_clock, &QTimer::timeout, this, &MainWindow::pushRoomState);   // 每秒回報自己的狀態
    connect(m_roomBtn, &QPushButton::clicked, this, &MainWindow::openRoom);
    connect(m_room, &RoomClient::membersChanged, this, &MainWindow::updateRoomUi);
    connect(m_room, &RoomClient::poked, this, [this](const QString &from) {
        const QString text = TR("pokedBy").arg(from);
        m_mini->showPoke(text);          // 小視窗外框亮起 3 秒
        QApplication::alert(this);
        notify(text);
    });
    connect(m_room, &RoomClient::roomClosed, this, [this] {
        if (m_roomWin) m_roomWin->hide();
        updateRoomUi();
        notify(TR("roomClosed"));
        if (m_mini->isVisible()) m_mini->showPoke(TR("roomClosed"));
    });

    connect(m_breakBtn, &QPushButton::clicked, this, [this] {
        if (resting()) endBreak(false);
        else startBreak();
    });

    // ---- 鍵盤快捷鍵 ----
    // Ctrl+N 新增任務；Ctrl+Enter 完成目前任務（主鍵盤和數字鍵盤的 Enter 都可以）
    auto newKey = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_N), this);
    newKey->setAutoRepeat(false);
    connect(newKey, &QShortcut::activated, this, &MainWindow::addTask);
    for (Qt::Key key : {Qt::Key_Return, Qt::Key_Enter}) {
        auto doneKey = new QShortcut(QKeySequence(Qt::CTRL | key), this);
        doneKey->setAutoRepeat(false);
        connect(doneKey, &QShortcut::activated, this, &MainWindow::finishCurrent);
    }

    connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::startPause);
    connect(m_doneBtn,  &QPushButton::clicked, this, &MainWindow::finishCurrent);
    connect(m_newBtn,      &QPushButton::clicked, this, &MainWindow::addTask);
    connect(m_miniBtn,     &QPushButton::clicked, this, &MainWindow::toggleMini);
    connect(m_settingsBtn, &QPushButton::clicked, this, &MainWindow::openSettings);
    connect(m_historyBtn,  &QPushButton::clicked, this, [this] { HistoryDialog dlg(this); dlg.exec(); });
    connect(m_mini, &MiniTimer::restoreRequested, this, [this] {
        m_mini->hide();
        showNormal();
        raise();
        activateWindow();
    });

    // ================= 語言：讀取上次的設定（預設跟隨電腦的語言）=================
    setLanguageMode(QSettings().value("languageMode", LangSystem).toInt());

    // ================= 主題：讀取上次的設定（預設跟隨系統）=================
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // 電腦切換深淺色時，如果目前是「跟隨系統」就跟著換
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_themeMode == ThemeSystem) applyTheme(systemIsDark());
    });
#endif
    setThemeMode(QSettings().value("themeMode", ThemeSystem).toInt());

    // ================= 範例任務 =================
    selectTask(createTask("機統習題", 45, "Ch4", 3));
    createTask("Qt 專題", 40, "UI", 2);
    createTask("洗衣服", 15, QString(), 1);
    updateButtons();

    // 一開始把鍵盤焦點放在視窗本身，不然會停在「房間」按鈕，按空白鍵就跳出房間視窗
    setFocusPolicy(Qt::StrongFocus);
    setFocus();
}

TaskItem *MainWindow::createTask(const QString &name, int minutes, const QString &detail,
                                 int difficulty, int userEstimate, int suggested) {
    auto t = new TaskItem(name, detail, minutes, difficulty, userEstimate, suggested);
    m_taskLayout->insertWidget(m_taskLayout->count() - 1, t);   // 插在 stretch 前面

    connect(t, &TaskItem::selected, this, &MainWindow::selectTask);
    connect(t, &TaskItem::doneRequested, this, &MainWindow::completeTask);
    connect(t, &TaskItem::reopenRequested, this, &MainWindow::reopenTask);
    connect(t, &TaskItem::deleteRequested, this, &MainWindow::deleteTask);
    connect(t, &TaskItem::moveRequested, this, [this](TaskItem *item, int delta) {
        const int from = tasks().indexOf(item);
        // 往下移一格 = 插到「下下一個」前面（moveTask 會扣掉自己原本的位置）
        moveTask(item, delta > 0 ? from + 2 : from - 1);
    });
    connect(t, &TaskItem::minutesChanged, this, [this, t](int m) {
        if (t != m_current) return;
        m_timer->setTarget(m * 60);     // 正在計時的那項改時間 → 立刻生效
        if (!resting()) m_ring->setTotal(m * 60);
    });
    return t;
}

void MainWindow::selectTask(TaskItem *t) {
    if (t == m_current) return;
    if (m_current) m_current->setActive(false);

    m_current = t;
    m_timer->reset();                   // 換任務就重新計時
    if (t) {
        t->setActive(true);
        m_timer->setTarget(t->minutes() * 60);
    }
    syncDisplay();
    updateButtons();
}

void MainWindow::startPause() {
    if (!m_current) return;
    if (resting()) endBreak(false);      // 休息中按 ▶ = 提早結束休息，直接開始下一個任務
    m_breakOffered = false;              // 已經開始做事了，收起休息按鈕
    updateBreakBtn();
    if (m_timer->state() == CountdownTimer::Running) m_timer->pause();
    else                                            m_timer->start();
}

void MainWindow::finishCurrent() {
    if (!m_current || m_timer->state() == CountdownTimer::Idle) return;

    const int estimate = m_timer->target();
    const int actual = m_timer->finish();
    m_current->markDone(actual);
    // 寫進歷史紀錄（SQLite），之後智慧預估也從這裡讀資料
    History::Record rec;
    rec.name = m_current->name();
    rec.detail = m_current->detail();
    rec.estimate = estimate;                       // 最後採用的預估
    rec.actual = actual;
    rec.difficulty = m_current->difficulty();
    rec.userEstimate = m_current->userEstimate();  // 自己原本估的（之後可比較誰比較準）
    rec.suggested = m_current->suggested();        // 系統當時的建議
    m_current->setRecordId(History::add(rec));

    m_current = nullptr;
    selectNextUndone();
    offerBreak();
}

// 按任務前面的框框完成
void MainWindow::completeTask(TaskItem *t) {
    // 情況 1：就是正在計時（或暫停中）的那項 → 跟按 ✓ 一樣，記錄實際時間
    if (t == m_current && m_timer->state() != CountdownTimer::Idle) {
        finishCurrent();
        return;
    }
    // 情況 2：還沒開始計時就勾掉 → 直接完成，不記錄時間
    t->markDone(-1);
    if (t == m_current) {
        m_timer->reset();
        m_current = nullptr;
        selectNextUndone();
    }
}

// 誤按完成 → 取消完成，回到未完成狀態
void MainWindow::reopenTask(TaskItem *t) {
    t->reopen();
    // 誤按完成 → 把剛剛寫進歷史紀錄的那一筆刪掉，紀錄才不會多算
    History::remove(t->recordId());
    t->setRecordId(-1);
    if (!m_current) selectTask(t);       // 目前沒有在做的任務 → 直接選它
}

// 刪除任務（會先跳出確認視窗）
void MainWindow::deleteTask(TaskItem *t) {
    const bool running = (t == m_current && m_timer->state() != CountdownTimer::Idle);
    if (!Kit::confirm(this, TR("deleteTask"), TR("quoteName").arg(t->displayName()),
                      running ? TR("delRunning") : TR("delNote"), TR("delete")))
        return;

    const bool wasCurrent = (t == m_current);
    if (wasCurrent) {
        m_timer->reset();
        m_current = nullptr;
    }
    m_taskLayout->removeWidget(t);
    t->deleteLater();
    if (wasCurrent) selectNextUndone();
    else updateButtons();
}

// ======================= 調整順序 =======================

QList<TaskItem *> MainWindow::tasks() const {
    QList<TaskItem *> list;
    for (int i = 0; i < m_taskLayout->count(); ++i)
        if (auto t = qobject_cast<TaskItem *>(m_taskLayout->itemAt(i)->widget()))
            list << t;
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
    const int gap = m_taskLayout->spacing();
    const int y = index < list.size() ? list[index]->geometry().top() - gap / 2
                                      : list.last()->geometry().bottom() + gap / 2;
    m_dropLine->setGeometry(4, y - 1, m_listHost->width() - 8, 3);
    m_dropLine->raise();
    m_dropLine->show();
}

// index 是「插到第幾個任務前面」（0 = 最上面、tasks().size() = 最下面）
void MainWindow::moveTask(TaskItem *t, int index) {
    const QList<TaskItem *> list = tasks();
    const int from = list.indexOf(t);
    if (from < 0) return;
    index = qBound(0, index, int(list.size()));
    if (index > from) --index;            // 先拿掉自己，後面的位置會往前一格
    if (index == from) return;
    m_taskLayout->removeWidget(t);
    m_taskLayout->insertWidget(index, t); // 任務都在 stretch 前面，所以位置剛好對得上
}

bool MainWindow::eventFilter(QObject *obj, QEvent *ev) {
    if (obj != m_listHost) return QWidget::eventFilter(obj, ev);

    switch (ev->type()) {
    case QEvent::DragEnter: {
        auto e = static_cast<QDragEnterEvent *>(ev);
        if (!e->mimeData()->hasFormat("application/x-focus1-task")) return false;
        e->acceptProposedAction();
        return true;
    }
    case QEvent::DragMove: {
        auto e = static_cast<QDragMoveEvent *>(ev);
        showDropLine(dropIndex(e->position().toPoint().y()));
        e->acceptProposedAction();
        return true;
    }
    case QEvent::DragLeave:
        m_dropLine->hide();
        return true;
    case QEvent::Drop: {
        auto e = static_cast<QDropEvent *>(ev);
        m_dropLine->hide();
        auto t = qobject_cast<TaskItem *>(e->source());   // 被拖的那一列
        if (!t) return false;
        moveTask(t, dropIndex(e->position().toPoint().y()));
        e->acceptProposedAction();
        return true;
    }
    default:
        return QWidget::eventFilter(obj, ev);
    }
}

// 自動跳到下一個還沒完成的任務
void MainWindow::selectNextUndone() {
    for (int i = 0; i < m_taskLayout->count(); ++i) {
        auto next = qobject_cast<TaskItem *>(m_taskLayout->itemAt(i)->widget());
        if (next && !next->isDone()) { selectTask(next); return; }
    }
    syncDisplay();                      // 清單空了，或全部都完成了
    updateButtons();
}

// 沒有可以做的任務：圓環與小視窗都顯示「無任務」
void MainWindow::showNoTask() {
    m_ring->setEmpty(true);
    m_mini->setNoTask();
    updateEndTime();
}

// 預計完成時間：現在 + 剩下的時間；逾時就顯示超過多久和現在幾點
void MainWindow::updateEndTime() {
    QString text;
    bool over = false;
    if (resting()) {
        text = TR("restUntil").arg(QTime::currentTime().addSecs(qMax(0, m_break->remaining())).toString("HH:mm"));
    } else if (m_current) {
        const int remaining = m_timer->remaining();
        const QTime now = QTime::currentTime();
        if (remaining >= 0) {
            text = TR("endAt").arg(now.addSecs(remaining).toString("HH:mm"));
        } else {
            over = true;
            const int overMin = -remaining / 60;
            text = overMin > 0 ? TR("overBy").arg(overMin).arg(now.toString("HH:mm"))
                               : TR("overJust").arg(now.toString("HH:mm"));
        }
    }
    m_endLabel->setText(text);
    m_endLabel->setVisible(!text.isEmpty());
    if (m_endLabel->property("over").toBool() != over) {   // 顏色有變才重新套 QSS
        m_endLabel->setProperty("over", over);
        m_endLabel->style()->unpolish(m_endLabel);
        m_endLabel->style()->polish(m_endLabel);
    }
    m_mini->setEndText(text, over);
    updatePulse();
}

void MainWindow::updatePulse() {
    const bool over = m_current && m_timer->remaining() < 0;
    if (over && !m_pulseTimer->isActive()) {
        m_pulseClock.start();           // 從最暗開始慢慢亮起來
        m_pulseTimer->start();
    } else if (!over && m_pulseTimer->isActive()) {
        m_pulseTimer->stop();
        m_ring->setPulse(-1);            // 回到一般顯示
        m_mini->setPulse(-1);
    }
}

void MainWindow::addTask() {
    // 新增任務視窗：任務 → 這次要做 → 我預估 → 難度 → 看建議，自己決定用哪個時間
    QDialog dlg(this);
    Kit::Shell sh = Kit::makeShell(dlg, Kit::Glyph::Plus, 420);
    sh.title->setText(TR("addTitle"));
    QVBoxLayout *body = sh.body;

    // 欄位標題放在欄位上面（中英文長度不同也不會跑版）
    auto addField = [body](const char *key, QWidget *w, QLayout *l = nullptr) {
        body->addWidget(Kit::label(TR(key), "Field", 9));
        body->addSpacing(5);
        if (w) body->addWidget(w);
        if (l) body->addLayout(l);
        body->addSpacing(14);
    };

    // ---- 任務名稱 + 自動完成（做過的任務，最近的在前）----
    auto nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText(TR("namePh"));
    auto model = new QStandardItemModel(&dlg);
    for (const auto &nc : History::taskNames()) {
        // 選單顯示「機統習題    6 次」，選了之後只填入「機統習題」
        auto item = new QStandardItem(nc.name + "    " + TR("timesDone").arg(nc.count));
        item->setData(nc.name, Qt::UserRole);
        model->appendRow(item);
    }
    auto completer = new QCompleter(model, &dlg);
    completer->setCompletionRole(Qt::UserRole);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);          // 打中間的字也找得到
    completer->setMaxVisibleItems(6);
    nameEdit->setCompleter(completer);
    completer->popup()->setObjectName("CompleterPopup");  // 彈出選單是獨立視窗，樣式要自己套
    completer->popup()->setStyleSheet(Kit::sheet());
    completer->popup()->setFont(Kit::font(10));
    addField("taskField", nameEdit);

    // ---- 這次要做的部分 ----
    auto detailEdit = new QLineEdit;
    detailEdit->setPlaceholderText(TR("detailPh"));
    addField("detailField", detailEdit);

    // ---- 我預估：黑底數字框（可以打字）＋ 快速按鈕 ----
    auto mySpin = new QSpinBox;
    mySpin->setObjectName("Lcd");
    mySpin->setRange(1, 180);
    mySpin->setValue(25);
    mySpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    mySpin->setAlignment(Qt::AlignCenter);
    mySpin->setFont(Kit::font(12, true));
    auto estRow = new QHBoxLayout;
    estRow->setSpacing(6);
    estRow->addWidget(mySpin);
    estRow->addWidget(Kit::label(TR("minWord"), "Note", 10));
    estRow->addStretch();
    QList<QPushButton *> chips;
    for (int m : {15, 25, 45, 60}) {
        auto chip = Kit::button(QString::number(m), "Chip", 9);
        chip->setCheckable(true);
        chip->setProperty("minutes", m);
        estRow->addWidget(chip);
        chips << chip;
    }
    // 數字框等於哪個快速值，就把那顆標成橘色
    auto updateChips = [chips, mySpin] {
        for (auto c : chips) c->setChecked(c->property("minutes").toInt() == mySpin->value());
    };
    for (auto c : chips)
        connect(c, &QPushButton::clicked, &dlg, [c, mySpin, updateChips] {
            mySpin->setValue(c->property("minutes").toInt());
            updateChips();
        });
    connect(mySpin, &QSpinBox::valueChanged, &dlg, updateChips);
    updateChips();
    addField("myEstField", nullptr, estRow);

    // ---- 難度：三段式按鈕 ----
    auto diffGroup = new QButtonGroup(&dlg);
    auto diffRow = new QHBoxLayout;
    diffRow->setSpacing(0);
    const char *diffKeys[] = {"diffEasy", "diffNormal", "diffHard"};
    for (int d = 1; d <= 3; ++d) {
        auto b = Kit::button(TR(diffKeys[d - 1]), "Seg");
        b->setCheckable(true);
        b->setProperty("pos", d == 1 ? "first" : d == 3 ? "last" : "mid");
        diffGroup->addButton(b, d);                       // id = 難度
        diffRow->addWidget(b, 1);
    }
    diffGroup->button(2)->setChecked(true);               // 預設普通
    addField("diffField", nullptr, diffRow);

    // ---- 智慧建議區塊 ----
    auto box = new QFrame;
    box->setObjectName("SuggestBox");
    auto boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(14, 12, 14, 14);
    boxLayout->setSpacing(0);

    auto howBtn = Kit::button(QString(), "Link", 9);
    auto boxHead = new QHBoxLayout;
    boxHead->addWidget(Kit::label(TR("smartSuggest"), "Note", 9));
    boxHead->addStretch();
    boxHead->addWidget(howBtn);

    auto bigNumber = Kit::label(QString(), "BigNumber", 18, true);
    auto rangeLabel = Kit::label(QString(), "Note", 10);
    auto numRow = new QHBoxLayout;
    numRow->setSpacing(6);
    numRow->addWidget(bigNumber, 0, Qt::AlignBottom);
    numRow->addWidget(rangeLabel, 0, Qt::AlignBottom);
    numRow->addStretch();

    // 計算過程：預設收起來，按「怎麼算的」才展開
    auto detailLines = Kit::label(QString(), "Note", 9);
    detailLines->setWordWrap(true);
    detailLines->setVisible(false);

    auto useCard = new Kit::ChoiceCard;
    auto keepCard = new Kit::ChoiceCard;
    useCard->setCaption(TR("useSuggestShort"));
    keepCard->setCaption(TR("keepMineShort"));
    auto choice = std::make_shared<int>(1);               // 1 = 使用建議、0 = 維持自己的
    useCard->setSelected(true);
    keepCard->setSelected(false);
    useCard->onClick  = [=] { *choice = 1; useCard->setSelected(true);  keepCard->setSelected(false); };
    keepCard->onClick = [=] { *choice = 0; useCard->setSelected(false); keepCard->setSelected(true); };
    auto choiceRow = new QHBoxLayout;
    choiceRow->setSpacing(8);
    choiceRow->addWidget(useCard, 1);
    choiceRow->addWidget(keepCard, 1);

    boxLayout->addLayout(boxHead);
    boxLayout->addSpacing(2);
    boxLayout->addLayout(numRow);
    boxLayout->addSpacing(8);
    boxLayout->addWidget(detailLines);
    boxLayout->addSpacing(4);
    boxLayout->addLayout(choiceRow);
    body->addWidget(box);

    auto updateHowText = [howBtn, detailLines] {
        howBtn->setText(TR("howCalc") + (detailLines->isVisible() ? "  ▴" : "  ▾"));
    };
    connect(howBtn, &QPushButton::clicked, &dlg, [&dlg, detailLines, updateHowText] {
        detailLines->setVisible(!detailLines->isVisible());
        updateHowText();
        dlg.adjustSize();                                 // 展開／收起後，視窗高度跟著變
    });
    updateHowText();

    // 目前的建議（按「新增」時要用）
    auto current = std::make_shared<Suggestion>();
    auto toMin = [](int sec) { return qMax(1, (sec + 30) / 60); };

    // 任一欄位改變就重新計算
    auto recompute = [=] {
        const int d = diffGroup->checkedId();
        *current = Estimator::suggest(nameEdit->text(), mySpin->value() * 60, d);
        const Suggestion &sg = *current;

        bigNumber->setText(TR("minUnit").arg(toMin(sg.seconds)));
        rangeLabel->setText(sg.hasRange ? TR("rangeShort").arg(toMin(sg.low)).arg(toMin(sg.high))
                                        : QString());

        QStringList lines;
        lines << TR("lineUser").arg(mySpin->value())
                               .arg(TR(diffKeys[d - 1]))
                               .arg(QString::number(sg.multiplier, 'f', 2))
                               .arg(toMin(sg.adjustedUser))
                 + (sg.multiplierLearned ? TR("learned") : QString());
        if (sg.samples > 0) {
            const int wPct = int(std::lround(sg.weight * 100));
            lines << TR("lineHistory").arg(sg.samples).arg(sg.basedOn)
                                      .arg(TR(diffKeys[d - 1])).arg(toMin(sg.historySeconds));
            lines << TR("lineWeight").arg(wPct).arg(100 - wPct);
        } else {
            lines << TR("lineNoHistory");
        }
        detailLines->setText(lines.join("\n"));

        useCard->setValue(TR("minUnit").arg(toMin(sg.seconds)));
        keepCard->setValue(TR("minUnit").arg(mySpin->value()));
    };
    connect(nameEdit, &QLineEdit::textChanged, &dlg, recompute);
    connect(mySpin, &QSpinBox::valueChanged, &dlg, recompute);
    connect(diffGroup, &QButtonGroup::idClicked, &dlg, recompute);
    connect(completer, qOverload<const QString &>(&QCompleter::activated), &dlg,
            [detailEdit] { detailEdit->setFocus(); });    // 選了任務 → 跳到「這次要做」
    recompute();

    // ---- 取消／新增 ----
    body->addSpacing(18);
    body->addWidget(Kit::line());
    body->addSpacing(14);
    auto cancelBtn = Kit::button(TR("cancel"), "Ghost");
    auto okBtn = Kit::button(TR("add"), "Primary");
    okBtn->setDefault(true);
    okBtn->setEnabled(false);                             // 還沒填任務名稱 → 不能按
    connect(nameEdit, &QLineEdit::textChanged, okBtn,
            [okBtn](const QString &t) { okBtn->setEnabled(!t.trimmed().isEmpty()); });
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(okBtn);
    body->addLayout(btnRow);

    nameEdit->setFocus();
    if (dlg.exec() != QDialog::Accepted) return;

    const int minutes = (*choice == 1) ? toMin(current->seconds) : mySpin->value();
    TaskItem *t = createTask(nameEdit->text().trimmed(), minutes, detailEdit->text().trimmed(),
                             diffGroup->checkedId(), mySpin->value() * 60, current->seconds);
    if (!m_current) selectTask(t);      // 原本是「無任務」→ 直接選新任務
}

void MainWindow::toggleMini() {
    if (m_mini->isVisible()) { m_mini->hide(); return; }
    // 放在螢幕右上角
    const QRect screen = QApplication::primaryScreen()->availableGeometry();
    m_mini->adjustSize();
    m_mini->move(screen.right() - m_mini->width() - 24, screen.top() + 24);
    m_mini->show();
    showMinimized();                      // 主視窗縮小，只留小視窗
}

void MainWindow::updateButtons() {
    const auto st = m_timer->state();
    m_pauseBtn->setText(st == CountdownTimer::Running ? "❚❚" : "▶");
    m_pauseBtn->setEnabled(m_current != nullptr);
    m_doneBtn->setEnabled(m_current != nullptr && st != CountdownTimer::Idle);
}

// 電腦目前是不是深色模式（Qt 6.5 以上才讀得到，舊版一律當作淺色）
bool MainWindow::systemIsDark() const {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    return false;
#endif
}

// 選擇主題模式：0 跟隨系統、1 淺色、2 深色
void MainWindow::setThemeMode(int mode) {
    m_themeMode = qBound(0, mode, 2);
    QSettings().setValue("themeMode", m_themeMode);

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // Qt 6.8+：告訴系統這個程式要用哪種配色，macOS 的標題列也會跟著變深／淺
    // 跟隨系統時要先設回 Unknown，才讀得到電腦真正的設定
    const Qt::ColorScheme schemes[] = {Qt::ColorScheme::Unknown,
                                       Qt::ColorScheme::Light, Qt::ColorScheme::Dark};
    QGuiApplication::styleHints()->setColorScheme(schemes[m_themeMode]);
#endif

    applyTheme(m_themeMode == ThemeSystem ? systemIsDark() : m_themeMode == ThemeDark);
}

// 套用深淺色：換顏色表 → 重新套 QSS 與調色盤 → 重畫自繪元件 → 換圖示 → 換標題列顏色
void MainWindow::applyTheme(bool dark) {
    Style::setDark(dark);
    qApp->setPalette(Style::palette());
    setStyleSheet(Style::sheet());
    m_ring->update();
    m_mini->applyTheme();
    if (m_roomWin) m_roomWin->applyTheme();
    if (m_tray) m_tray->setIcon(QIcon(Style::logoPath(256)));

    // 視窗標題列（app bar）與工作列的 logo 也跟著換深色版／淺色版
    const QIcon icon(Style::logoPath(256));
    setWindowIcon(icon);
    qApp->setWindowIcon(icon);

    updateTitleBar();
}

// 讓標題列的顏色跟 app 背景一樣
void MainWindow::updateTitleBar() {
#ifdef Q_OS_WIN
    // Windows 10 (20H1) 以上：深色標題列；Windows 11 以上：可以指定任意顏色
    const Style::Theme &t = Style::current();
    HWND hwnd = reinterpret_cast<HWND>(winId());
    const BOOL dark = t.dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));

    auto toColorRef = [](const QColor &c) { return RGB(c.red(), c.green(), c.blue()); };
    const COLORREF caption = toColorRef(t.outer);     // 標題列底色 = 視窗外框底色
    const COLORREF text    = toColorRef(t.text);      // 標題文字顏色
    const COLORREF border  = toColorRef(t.outer);     // 視窗邊框
    DwmSetWindowAttribute(hwnd, 35 /* DWMWA_CAPTION_COLOR */, &caption, sizeof(caption));
    DwmSetWindowAttribute(hwnd, 36 /* DWMWA_TEXT_COLOR */,    &text,    sizeof(text));
    DwmSetWindowAttribute(hwnd, 34 /* DWMWA_BORDER_COLOR */,  &border,  sizeof(border));
#endif
    // macOS／Linux：標題列由系統畫，Qt 6.8 以上會跟著上面設定的深淺色走
}

// ======================= 語言 =======================

// 0 = 跟隨系統、1 = 中文、2 = English、3 = Indonesia
void MainWindow::setLanguageMode(int mode) {
    m_langMode = qBound(0, mode, 3);
    QSettings().setValue("languageMode", m_langMode);
    I18n::current() = (m_langMode == LangSystem) ? I18n::systemLang()
                                                 : I18n::Lang(m_langMode - 1);
    retranslate();
}

// 把畫面上所有文字換成目前語言
void MainWindow::retranslate() {
    m_settingsBtn->setText(TR("settings"));
    m_historyBtn->setText(TR("history"));
    m_roomBtn->setToolTip(TR("roomTip"));
    if (m_trayShow) m_trayShow->setText(TR("trayShow"));
    if (m_trayQuit) m_trayQuit->setText(TR("trayQuit"));
    if (m_roomWin) m_roomWin->retranslate();
    updateRoomUi();
    m_miniBtn->setText(TR("mini"));
    m_miniBtn->setToolTip(TR("miniTip"));
    m_newBtn->setText(TR("newTask"));
    m_pauseBtn->setToolTip(TR("pauseTip"));
    m_doneBtn->setToolTip(TR("doneTip") + "  (Ctrl+Enter)");
    m_newBtn->setToolTip("Ctrl+N");
    updateBreakBtn();


    m_mini->retranslate();
    if (resting()) m_mini->setTaskName(TR("resting"));
    updateEndTime();

    // 每一列任務也要更新（提示文字、完成結果）
    for (int i = 0; i < m_taskLayout->count(); ++i)
        if (auto t = qobject_cast<TaskItem *>(m_taskLayout->itemAt(i)->widget()))
            t->retranslate();
}


// 設定視窗：一般（語言、介面大小）／外觀（深淺色）／資料（示範資料、清除紀錄）
void MainWindow::openSettings() {
    QDialog dlg(this);
    Kit::Shell sh = Kit::makeShell(dlg, Kit::Glyph::Gear, 400);
    QVBoxLayout *body = sh.body;

    auto section = [body](QLabel *l) {
        body->addWidget(l);
        body->addSpacing(10);
    };
    auto row = [body](QLabel *l, QWidget *w) {
        auto r = new QHBoxLayout;
        r->addWidget(l);
        r->addStretch();
        r->addWidget(w);
        body->addLayout(r);
    };
    auto divider = [body] {
        body->addSpacing(16);
        body->addWidget(Kit::line());
        body->addSpacing(16);
    };

    // ======== 一般 ========
    auto generalSec = Kit::label(QString(), "Section", 9, true);
    section(generalSec);

    auto langLabel = Kit::label(QString(), nullptr, 11);
    auto langBox = new QComboBox;
    langBox->setMinimumWidth(200);
    langBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);   // 寬度跟著文字，不會被切掉
    langBox->addItem(QString());                          // 跟隨系統（文字在 refresh 裡設定）
    langBox->addItem(I18n::nativeName(I18n::Zh));
    langBox->addItem(I18n::nativeName(I18n::En));
    langBox->addItem(I18n::nativeName(I18n::Id));
    langBox->setCurrentIndex(m_langMode);
    row(langLabel, langBox);
    body->addSpacing(10);

    // 介面大小：在 Windows 的縮放之外再放大（例如 5K 螢幕設 100% 時字太小）
    auto sizeLabel = Kit::label(QString(), nullptr, 11);
    auto sizeBox = new QComboBox;
    sizeBox->setMinimumWidth(200);
    sizeBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    sizeBox->addItems({QString(), "125%", "150%", "200%"});
    const int savedScale = QSettings().value("uiScale", 0).toInt();
    sizeBox->setCurrentIndex(qBound(0, savedScale, 3));
    row(sizeLabel, sizeBox);

    auto restartNote = Kit::label(QString(), "Note", 9);
    auto restartBtn = Kit::button(QString(), "Link", 9);
    auto restartRow = new QWidget;
    auto rr = new QHBoxLayout(restartRow);
    rr->setContentsMargins(0, 6, 0, 0);
    restartNote->setWordWrap(true);                       // 太長就換行，不會被切掉
    rr->addWidget(restartNote, 1);
    rr->addWidget(restartBtn, 0, Qt::AlignTop);
    restartRow->setVisible(false);                        // 改了大小才出現
    body->addWidget(restartRow);
    connect(sizeBox, &QComboBox::currentIndexChanged, &dlg, [&dlg, restartRow, savedScale](int i) {
        QSettings().setValue("uiScale", i);
        restartRow->setVisible(i != savedScale);          // 改回原本的就不用重開
        dlg.adjustSize();
    });
    connect(restartBtn, &QPushButton::clicked, &dlg, [] {
        // 重新開啟程式，新的介面大小在啟動時套用
        // 注意：這次啟動時設過的 QT_SCALE_FACTOR 會被新程式繼承，
        // 新程式就會以為是使用者自己設的而不換成新的大小 → 先把它從環境變數拿掉
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.remove("QT_SCALE_FACTOR");
        QProcess proc;
        proc.setProgram(QCoreApplication::applicationFilePath());
        proc.setProcessEnvironment(env);
        proc.startDetached();
        qApp->quit();
    });

    body->addSpacing(10);

    // 房間暱稱：共讀房間裡別人看到的名字
    auto nickLabel = Kit::label(QString(), nullptr, 11);
    auto nickEdit = new QLineEdit(QSettings().value("nickname").toString());
    nickEdit->setMaxLength(16);
    nickEdit->setObjectName("Setting");
    nickEdit->setFixedWidth(200);
    connect(nickEdit, &QLineEdit::editingFinished, &dlg, [nickEdit] {
        if (!nickEdit->text().trimmed().isEmpty())
            QSettings().setValue("nickname", nickEdit->text().trimmed());
    });
    row(nickLabel, nickEdit);
    body->addSpacing(10);

    // Windows 通知：逾時、被戳、房間關閉時跳右下角通知
    auto notifyLabel = Kit::label(QString(), nullptr, 11);
    auto notifyToggle = new Kit::Toggle;
    notifyToggle->setChecked(QSettings().value("notify", true).toBool());
    connect(notifyToggle, &QAbstractButton::toggled, &dlg, [](bool on) { QSettings().setValue("notify", on); });
    row(notifyLabel, notifyToggle);
    body->addSpacing(10);

    // 休息時間：完成任務後要不要提供休息、休息多久
    auto breakLabel = Kit::label(QString(), nullptr, 11);
    auto breakBox = new QComboBox;
    breakBox->setMinimumWidth(200);
    for (int m : {0, 5, 10, 15}) breakBox->addItem(QString(), m);
    breakBox->setCurrentIndex(qMax(0, breakBox->findData(breakMinutes())));
    row(breakLabel, breakBox);
    connect(breakBox, &QComboBox::currentIndexChanged, &dlg, [this, breakBox] {
        QSettings().setValue("breakMinutes", breakBox->currentData().toInt());
        updateBreakBtn();
    });

    divider();

    // ======== 外觀 ========
    auto appearanceSec = Kit::label(QString(), "Section", 9, true);
    section(appearanceSec);
    auto themeGroup = new QButtonGroup(&dlg);
    auto themeRow = new QHBoxLayout;
    themeRow->setSpacing(0);
    QList<QPushButton *> themeBtns;
    for (int i = 0; i < 3; ++i) {
        auto b = Kit::button(QString(), "Seg");
        b->setCheckable(true);
        b->setProperty("pos", i == 0 ? "first" : i == 2 ? "last" : "mid");
        themeGroup->addButton(b, i);                      // id = 0 系統、1 淺色、2 深色
        themeRow->addWidget(b, 1);
        themeBtns << b;
    }
    themeGroup->button(m_themeMode)->setChecked(true);
    body->addLayout(themeRow);

    divider();

    // ======== 資料 ========
    auto dataSec = Kit::label(QString(), "Section", 9, true);
    section(dataSec);
    auto demoLabel = Kit::label(QString(), nullptr, 11);
    auto demoToggle = new Kit::Toggle;
    demoToggle->setChecked(History::hasSampleData());
    row(demoLabel, demoToggle);
    body->addSpacing(4);
    auto demoNote = Kit::label(QString(), "Note", 9);
    demoNote->setWordWrap(true);
    body->addWidget(demoNote);
    connect(demoToggle, &QAbstractButton::toggled, &dlg, [](bool on) {
        if (on) History::loadSampleData();
        else    History::clearSampleData();               // 只刪示範資料，自己的紀錄不受影響
    });
    body->addSpacing(12);

    auto clearLabel = Kit::label(QString(), nullptr, 11);
    auto clearBtn = Kit::button(QString(), "Danger", 9);
    row(clearLabel, clearBtn);
    connect(clearBtn, &QPushButton::clicked, &dlg, [&dlg, demoToggle] {
        if (!Kit::confirm(&dlg, TR("clearAll"), QString(), TR("clearNote"), TR("clear"))) return;
        History::clearAll();
        QSignalBlocker block(demoToggle);                 // 只改開關的樣子，不要再觸發載入/刪除
        demoToggle->setChecked(false);
        demoToggle->update();
    });

    // ======== 底部：版本＋完成 ========
    body->addSpacing(18);
    body->addWidget(Kit::line());
    body->addSpacing(14);
    auto footer = Kit::label(QString(), "Footer", 9);
    auto doneBtn = Kit::button(QString(), "Primary");
    doneBtn->setDefault(true);
    connect(doneBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto bottom = new QHBoxLayout;
    bottom->addWidget(footer);
    bottom->addStretch();
    bottom->addWidget(doneBtn);
    body->addLayout(bottom);

    // 所有會隨語言改變的文字，換語言時立刻更新
    auto refresh = [&] {
        sh.title->setText(TR("settingsTitle"));
        generalSec->setText(TR("general"));
        langLabel->setText(TR("languageField"));
        langBox->setItemText(0, QString("%1（%2）").arg(TR("langSystem"),
                                                    I18n::nativeName(I18n::systemLang())));
        sizeLabel->setText(TR("uiSize"));
        nickLabel->setText(TR("nickField"));
        notifyLabel->setText(TR("notifyField"));
        breakLabel->setText(TR("breakField"));
        for (int i = 0; i < breakBox->count(); ++i) {
            const int m = breakBox->itemData(i).toInt();
            breakBox->setItemText(i, m == 0 ? TR("breakOff") : TR("minUnit").arg(m));
        }
        sizeBox->setItemText(0, TR("sizeStandard"));
        restartNote->setText(TR("restartNote"));
        restartBtn->setText(TR("restartNow"));
        appearanceSec->setText(TR("appearanceSec"));
        themeBtns[0]->setText(TR("themeSystemShort"));
        themeBtns[1]->setText(TR("menuLight"));
        themeBtns[2]->setText(TR("menuDark"));
        dataSec->setText(TR("dataSec"));
        demoLabel->setText(TR("demoField"));
        demoNote->setText(TR("demoNoteShort"));
        clearLabel->setText(TR("clearAll"));
        clearBtn->setText(TR("clearBtn"));
        footer->setText(TR("version"));
        doneBtn->setText(TR("done"));
    };
    refresh();

    // 選了就立刻套用，不用按確定
    connect(langBox, &QComboBox::currentIndexChanged, &dlg, [&](int i) {
        setLanguageMode(i);
        refresh();
    });
    connect(themeGroup, &QButtonGroup::idClicked, &dlg, [&](int i) {
        setThemeMode(i);
        // 設定視窗本身也換成新的顏色與圖示
        dlg.setStyleSheet(Kit::sheet());
        sh.icon->setPixmap(Kit::circleIcon(Kit::Glyph::Gear));
        demoToggle->update();
    });

    dlg.exec();
}

// ======================= 休息計時 =======================

int MainWindow::breakMinutes() {
    return QSettings().value("breakMinutes", 5).toInt();
}

bool MainWindow::resting() const {
    return m_break->state() != CountdownTimer::Idle;
}

// 不跳視窗打斷，只在按鈕下面出現一顆「☕ 休息 5 分鐘」；不想休息直接按 ▶ 就好
void MainWindow::offerBreak() {
    m_breakOffered = true;
    updateBreakBtn();
}

void MainWindow::startBreak() {
    if (m_timer->state() == CountdownTimer::Running) m_timer->pause();
    m_breakOffered = false;
    m_break->setTarget(breakMinutes() * 60);
    m_break->start();
    syncDisplay();
    updateButtons();
    updateBreakBtn();
}

void MainWindow::endBreak(bool timeUp) {
    m_break->reset();
    syncDisplay();                       // 換回下一個任務，等使用者自己按 ▶
    updateButtons();
    updateBreakBtn();
    if (timeUp) {
        QApplication::beep();
        QApplication::alert(this);
        if (m_mini->isVisible()) m_mini->showPoke(TR("breakOver"));
        notify(TR("breakOver"));
    }
}

void MainWindow::updateBreakBtn() {
    m_breakBtn->setText(resting() ? TR("breakEnd") : TR("breakStart").arg(breakMinutes()));
    m_breakBtn->setVisible(resting() || (m_breakOffered && breakMinutes() > 0));
}

void MainWindow::syncDisplay() {
    m_ring->setBreak(resting());
    if (resting()) {
        m_ring->setEmpty(false);
        m_ring->setTotal(m_break->target());
        m_ring->setRemaining(qMax(0, m_break->remaining()));
        m_mini->setTaskName(TR("resting"));
        m_mini->setRemaining(qMax(0, m_break->remaining()));
    } else if (m_current) {
        m_ring->setEmpty(false);
        m_ring->setTotal(m_timer->target());
        m_ring->setRemaining(m_timer->remaining());
        m_mini->setTaskName(m_current->displayName());
        m_mini->setRemaining(m_timer->remaining());
    } else {
        showNoTask();
    }
    updateEndTime();
}

// ======================= 共讀房間 =======================

void MainWindow::openRoom() {
    if (m_room->inRoom()) {
        showRoomWindow();
        return;
    }
    // 第一次使用：先問暱稱，之後記住
    QString nick = QSettings().value("nickname").toString();
    if (nick.isEmpty()) {
        nick = RoomDialog::askNickname(this, QString());
        if (nick.isEmpty()) return;
        QSettings().setValue("nickname", nick);
    }
    pushRoomState();                         // 先準備好自己的狀態，進房間後大家馬上看得到
    RoomDialog dlg(m_room, nick, this);
    if (dlg.exec() == QDialog::Accepted) {
        pushRoomState();
        showRoomWindow();
    }
    updateRoomUi();
}

void MainWindow::showRoomWindow() {
    if (!m_roomWin) {
        m_roomWin = new RoomWindow(m_room, this);
        connect(m_roomWin, &RoomWindow::leaveRequested, this, &MainWindow::leaveRoom);
        // 第一次打開放在主視窗右邊，可以並排
        m_roomWin->adjustSize();
        QPoint pos = frameGeometry().topRight() + QPoint(12, 0);
        const QRect screen = this->screen()->availableGeometry();
        if (pos.x() + m_roomWin->width() > screen.right())
            pos.setX(screen.right() - m_roomWin->width() - 12);
        m_roomWin->move(pos);
    }
    m_roomWin->show();
    m_roomWin->raise();
    m_roomWin->activateWindow();
}

void MainWindow::leaveRoom() {
    QWidget *parent = (m_roomWin && m_roomWin->isVisible()) ? static_cast<QWidget *>(m_roomWin) : this;
    if (!Kit::confirm(parent, TR("roomLeave"), TR("quoteName").arg(m_room->code()),
                      m_room->isHost() ? TR("leaveHostNote") : TR("leaveGuestNote"),
                      TR("leave"), Kit::Glyph::Exit))
        return;
    m_room->leave();
    if (m_roomWin) m_roomWin->hide();
    updateRoomUi();
}

void MainWindow::updateRoomUi() {
    const bool in = m_room->inRoom();
    m_roomBtn->setText(in ? "👥 " + m_room->code() : TR("room"));
    if (m_roomBtn->property("inRoom").toBool() != in) {       // 在房間裡 → 按鈕變橘底
        m_roomBtn->setProperty("inRoom", in);
        m_roomBtn->style()->unpolish(m_roomBtn);
        m_roomBtn->style()->polish(m_roomBtn);
    }

    // 小視窗的狀態點：順序跟房間視窗一樣
    QList<QColor> colors;
    QList<bool> online;
    QStringList names;
    if (in) {
        const Style::Theme &t = Style::current();
        for (const Member &m : m_room->sortedMembers()) {
            QColor c = t.controlBorder;
            if (!m.online) c = t.textDone;
            else if (m.state == "over") c = t.accent;
            else if (m.state == "focus") c = Style::focusGreen();
            colors << c;
            online << m.online;
            names << m.name;
        }
    }
    m_mini->setRoomDots(colors, online, names);
}

// 自己的狀態：專注／暫停／逾時／未開始
void MainWindow::pushRoomState() {
    QString state = "idle";
    int remaining = 0;
    if (resting()) {
        m_room->setMyState("break", TR("resting"), qMax(0, m_break->remaining()));
        return;
    }
    if (m_current) {
        remaining = m_timer->remaining();
        const auto st = m_timer->state();
        if (st != CountdownTimer::Idle && remaining < 0) state = "over";
        else if (st == CountdownTimer::Running) state = "focus";
        else if (st == CountdownTimer::Paused) state = "pause";
    }
    m_room->setMyState(state, m_current ? m_current->displayName() : QString(), remaining);
}

// ======================= Windows 通知 =======================

void MainWindow::notify(const QString &text) {
    if (!m_tray || !QSettings().value("notify", true).toBool()) return;
    if (m_mini->isVisible()) return;                     // 小視窗開著 → 小視窗自己會提醒，不重複
    if (isActiveWindow() && !isMinimized()) return;      // 正在看主視窗 → 不用通知
    m_tray->showMessage("FOCUS-1", text, QIcon(Style::logoPath(256)), 5000);
}

void MainWindow::restoreFromTray() {
    if (m_mini->isVisible()) m_mini->hide();
    showNormal();
    raise();
    activateWindow();
}
