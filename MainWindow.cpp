#include "MainWindow.h"
#include "CountdownTimer.h"
#include "RingWidget.h"
#include "TaskItem.h"
#include "MiniTimer.h"
#include "Style.h"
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
#include <QActionGroup>
#include <QIcon>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#endif
#include <QPixmap>
#include <QStyleHints>
#include <QGuiApplication>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    setWindowTitle("FOCUS-1");
    setObjectName("Outer");
    setAttribute(Qt::WA_StyledBackground);
    resize(820, 480);

    m_timer = new CountdownTimer(this);
    m_mini = new MiniTimer;            // 獨立的頂層視窗

    // ================= 外框面板 =================
    auto panel = new QWidget;
    panel->setObjectName("Panel");
    panel->setAttribute(Qt::WA_StyledBackground);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);
    outer->addWidget(panel);

    // ---- 最上排：只放右邊的「主題」和「小視窗 ④」（logo 和名稱已經在視窗標題列）----
    auto miniBtn = new QPushButton("⧉ 小視窗");
    miniBtn->setObjectName("MiniBtn");
    miniBtn->setFont(Style::monoFont(10));
    miniBtn->setCursor(Qt::PointingHandCursor);
    miniBtn->setToolTip("開啟置頂小視窗（雙擊小視窗可回到這裡）");

    // 主題按鈕：點下去出現選單，三選一
    m_themeBtn = new QPushButton;
    m_themeBtn->setObjectName("ThemeBtn");
    m_themeBtn->setFont(Style::monoFont(10));
    m_themeBtn->setCursor(Qt::PointingHandCursor);
    auto themeMenu = new QMenu(m_themeBtn);
    auto group = new QActionGroup(themeMenu);   // 同一時間只能勾一個
    const QStringList names = {"跟隨系統", "淺色", "深色"};
    for (int i = 0; i < names.size(); ++i) {
        QAction *a = themeMenu->addAction(names[i]);
        a->setCheckable(true);
        a->setData(i);                          // 0 = 跟隨系統、1 = 淺色、2 = 深色
        group->addAction(a);
        m_themeActions << a;
    }
    connect(group, &QActionGroup::triggered, this,
            [this](QAction *a) { setThemeMode(a->data().toInt()); });
    m_themeBtn->setMenu(themeMenu);

    auto header = new QHBoxLayout;
    header->setSpacing(8);
    header->addStretch();
    header->addWidget(m_themeBtn);
    header->addSpacing(12);
    header->addWidget(miniBtn);

    // ---- 左邊：圓環 ① ＋ 兩個按鈕 ③ ----
    m_ring = new RingWidget;

    m_pauseBtn = new QPushButton("▶");
    m_pauseBtn->setFont(Style::monoFont(12));
    m_pauseBtn->setToolTip("開始／暫停");
    m_doneBtn = new QPushButton("✓");
    m_doneBtn->setObjectName("Done");
    m_doneBtn->setFont(Style::monoFont(13, true));
    m_doneBtn->setToolTip("完成並記錄時間");

    auto btns = new QHBoxLayout;
    btns->setSpacing(10);
    btns->addStretch();
    btns->addWidget(m_pauseBtn);
    btns->addWidget(m_doneBtn);
    btns->addStretch();

    auto left = new QVBoxLayout;
    left->setSpacing(16);
    left->addWidget(m_ring, 1);
    left->addLayout(btns);

    // ---- 右邊：任務清單 ② ＋ NEW TASK ----
    auto listHost = new QWidget;
    m_taskLayout = new QVBoxLayout(listHost);
    m_taskLayout->setContentsMargins(0, 0, 0, 0);
    m_taskLayout->setSpacing(14);
    m_taskLayout->addStretch();

    auto scroll = new QScrollArea;
    scroll->setWidget(listHost);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto newBtn = new QPushButton("+ 新增任務");
    newBtn->setObjectName("NewTask");
    newBtn->setFont(Style::monoFont(10));
    newBtn->setCursor(Qt::PointingHandCursor);

    auto right = new QVBoxLayout;
    right->addWidget(scroll, 1);
    right->addWidget(newBtn);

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
    connect(m_timer, &CountdownTimer::ticked, m_ring, &RingWidget::setRemaining);
    connect(m_timer, &CountdownTimer::ticked, m_mini, &MiniTimer::setRemaining);
    connect(m_timer, &CountdownTimer::stateChanged, this, &MainWindow::updateButtons);
    connect(m_timer, &CountdownTimer::overtimeStarted, this, [this] {
        QApplication::beep();
        QApplication::alert(this);       // 工作列圖示閃爍提醒
    });

    connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::startPause);
    connect(m_doneBtn,  &QPushButton::clicked, this, &MainWindow::finishCurrent);
    connect(newBtn,     &QPushButton::clicked, this, &MainWindow::addTask);
    connect(miniBtn,    &QPushButton::clicked, this, &MainWindow::toggleMini);
    connect(m_mini, &MiniTimer::restoreRequested, this, [this] {
        m_mini->hide();
        showNormal();
        raise();
        activateWindow();
    });

    // ================= 主題：讀取上次的設定（預設跟隨系統）=================
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // 電腦切換深淺色時，如果目前是「跟隨系統」就跟著換
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_themeMode == ThemeSystem) applyTheme(systemIsDark());
    });
#endif
    setThemeMode(QSettings().value("themeMode", ThemeSystem).toInt());

    // ================= 範例任務 =================
    selectTask(createTask("機統習題 Ch4", 45));
    createTask("Qt 專題 UI", 40);
    createTask("洗衣服", 15);
    updateButtons();
}

TaskItem *MainWindow::createTask(const QString &name, int minutes) {
    auto t = new TaskItem(name, minutes);
    m_taskLayout->insertWidget(m_taskLayout->count() - 1, t);   // 插在 stretch 前面

    connect(t, &TaskItem::selected, this, &MainWindow::selectTask);
    connect(t, &TaskItem::doneRequested, this, &MainWindow::completeTask);
    connect(t, &TaskItem::reopenRequested, this, &MainWindow::reopenTask);
    connect(t, &TaskItem::deleteRequested, this, &MainWindow::deleteTask);
    connect(t, &TaskItem::minutesChanged, this, [this, t](int m) {
        if (t != m_current) return;
        m_timer->setTarget(m * 60);     // 正在計時的那項改時間 → 立刻生效
        m_ring->setTotal(m * 60);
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
        m_ring->setTotal(t->minutes() * 60);
        m_mini->setTaskName(t->name());
    }
    updateButtons();
}

void MainWindow::startPause() {
    if (!m_current) return;
    if (m_timer->state() == CountdownTimer::Running) m_timer->pause();
    else                                            m_timer->start();
}

void MainWindow::finishCurrent() {
    if (!m_current || m_timer->state() == CountdownTimer::Idle) return;

    const int estimate = m_timer->target();
    const int actual = m_timer->finish();
    m_current->markDone(actual);
    // TODO：把 estimate、actual 寫進 SQLite，給智慧預估使用
    qDebug() << m_current->name() << "estimate" << estimate << "s, actual" << actual << "s";

    m_current = nullptr;
    selectNextUndone();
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
    // TODO：接上 SQLite 後，這裡要把剛剛寫入的那筆時間紀錄刪掉
    if (!m_current) selectTask(t);       // 目前沒有在做的任務 → 直接選它
}

// 刪除任務（會先跳出確認視窗）
void MainWindow::deleteTask(TaskItem *t) {
    const bool running = (t == m_current && m_timer->state() != CountdownTimer::Idle);
    QMessageBox box(this);
    box.setWindowTitle("刪除任務");
    box.setIcon(QMessageBox::Question);
    box.setText(QString("確定要刪除「%1」嗎？").arg(t->name()));
    if (running) box.setInformativeText("這個任務正在計時，刪除後計時會停止，時間不會被記錄。");
    auto yes = box.addButton("刪除", QMessageBox::DestructiveRole);
    box.addButton("取消", QMessageBox::RejectRole);
    yes->setObjectName("Done");          // 套用橘色按鈕樣式
    box.setStyleSheet(Style::sheet() + "QMessageBox QPushButton { max-width:16777215; min-width:72px; }");
    box.exec();
    if (box.clickedButton() != yes) return;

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

// 自動跳到下一個還沒完成的任務
void MainWindow::selectNextUndone() {
    for (int i = 0; i < m_taskLayout->count(); ++i) {
        auto next = qobject_cast<TaskItem *>(m_taskLayout->itemAt(i)->widget());
        if (next && !next->isDone()) { selectTask(next); return; }
    }
    updateButtons();
}

void MainWindow::addTask() {
    // 自己做一個中文的新增視窗：任務名稱 + 預估分鐘
    QDialog dlg(this);
    dlg.setWindowTitle("新增任務");
    dlg.setStyleSheet(Style::sheet());

    auto nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText("例如：機統習題 Ch5");

    auto minSpin = new QSpinBox;
    minSpin->setRange(1, 180);
    minSpin->setValue(25);              // 之後改成帶入智慧預估的建議時間
    minSpin->setSuffix(" 分鐘");

    auto buttons = new QDialogButtonBox;
    auto okBtn = buttons->addButton("新增", QDialogButtonBox::AcceptRole);
    buttons->addButton("取消", QDialogButtonBox::RejectRole);
    okBtn->setObjectName("Done");       // 套用橘色按鈕樣式
    okBtn->setEnabled(false);
    connect(nameEdit, &QLineEdit::textChanged, okBtn,
            [okBtn](const QString &t) { okBtn->setEnabled(!t.trimmed().isEmpty()); });
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    auto form = new QFormLayout(&dlg);
    form->setContentsMargins(20, 20, 20, 16);
    form->setSpacing(12);
    form->addRow("任務名稱：", nameEdit);
    form->addRow("預估時間：", minSpin);
    form->addRow(buttons);

    if (dlg.exec() == QDialog::Accepted)
        createTask(nameEdit->text().trimmed(), minSpin->value());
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
    m_themeActions[m_themeMode]->setChecked(true);

    const QStringList labels = {"◐ 跟隨系統 ▾", "☀ 淺色 ▾", "☾ 深色 ▾"};
    m_themeBtn->setText(labels[m_themeMode]);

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
