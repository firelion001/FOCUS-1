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

    auto header = new QHBoxLayout;
    header->setSpacing(8);
    header->addStretch();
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
    connect(m_timer, &CountdownTimer::ticked, m_ring, &RingWidget::setRemaining);
    connect(m_timer, &CountdownTimer::ticked, m_mini, &MiniTimer::setRemaining);
    connect(m_timer, &CountdownTimer::stateChanged, this, &MainWindow::updateButtons);
    connect(m_timer, &CountdownTimer::overtimeStarted, this, [this] {
        QApplication::beep();
        QApplication::alert(this);       // 工作列圖示閃爍提醒
    });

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
}

TaskItem *MainWindow::createTask(const QString &name, int minutes, const QString &detail,
                                 int difficulty, int userEstimate, int suggested) {
    auto t = new TaskItem(name, detail, minutes, difficulty, userEstimate, suggested);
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
        m_ring->setEmpty(false);
        m_mini->setTaskName(t->displayName());
    } else {
        showNoTask();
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
    QMessageBox box(this);
    box.setWindowTitle(TR("deleteTask"));
    box.setIcon(QMessageBox::Question);
    box.setText(TR("delConfirm").arg(t->displayName()));
    if (running) box.setInformativeText(TR("delRunning"));
    auto yes = box.addButton(TR("delete"), QMessageBox::DestructiveRole);
    box.addButton(TR("cancel"), QMessageBox::RejectRole);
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
    showNoTask();                       // 清單空了，或全部都完成了
    updateButtons();
}

// 沒有可以做的任務：圓環與小視窗都顯示「無任務」
void MainWindow::showNoTask() {
    m_ring->setEmpty(true);
    m_mini->setNoTask();
}

void MainWindow::addTask() {
    // 新增任務視窗：任務 → 這次要做 → 我預估 → 難度 → 看建議，自己決定用哪個時間
    QDialog dlg(this);
    dlg.setWindowTitle(TR("addTitle"));
    dlg.setStyleSheet(Style::sheet());
    dlg.setMinimumWidth(480);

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
    completer->popup()->setObjectName("CompleterPopup");  // 彈出選單不會繼承對話框樣式，要自己套
    completer->popup()->setStyleSheet(Style::sheet());

    // ---- 這次要做的部分 ----
    auto detailEdit = new QLineEdit;
    detailEdit->setPlaceholderText(TR("detailPh"));

    // ---- 我預估 ----
    auto mySpin = new QSpinBox;
    mySpin->setRange(1, 180);
    mySpin->setValue(25);
    mySpin->setSuffix(TR("minSuffix"));

    // ---- 難度：三個按鈕，一次只能選一個 ----
    auto diffGroup = new QButtonGroup(&dlg);
    auto diffRow = new QHBoxLayout;
    diffRow->setSpacing(0);
    const char *diffKeys[] = {"diffEasy", "diffNormal", "diffHard"};
    for (int d = 1; d <= 3; ++d) {
        auto b = new QPushButton(TR(diffKeys[d - 1]));
        b->setObjectName("Segment");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setProperty("pos", d == 1 ? "first" : d == 3 ? "last" : "mid");
        diffGroup->addButton(b, d);                       // id = 難度
        diffRow->addWidget(b);
    }
    diffGroup->button(2)->setChecked(true);               // 預設普通
    diffRow->addStretch();

    // ---- 建議區塊：建議時間 + 計算過程 + 兩個選擇 ----
    auto box = new QFrame;
    box->setObjectName("SuggestBox");
    auto title = new QLabel;
    title->setObjectName("SuggestTitle");
    auto detailLines = new QLabel;
    detailLines->setProperty("role", "caption");
    detailLines->setWordWrap(true);

    auto useBtn = new QPushButton;                        // 使用建議
    auto keepBtn = new QPushButton;                       // 維持自己的
    for (auto b : {useBtn, keepBtn}) {
        b->setObjectName("Choice");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
    }
    auto choiceGroup = new QButtonGroup(&dlg);
    choiceGroup->addButton(useBtn, 1);
    choiceGroup->addButton(keepBtn, 0);
    useBtn->setChecked(true);                             // 預設使用建議

    auto choiceRow = new QHBoxLayout;
    choiceRow->setSpacing(8);
    choiceRow->addWidget(useBtn);
    choiceRow->addWidget(keepBtn);
    choiceRow->addStretch();

    auto boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(14, 12, 14, 12);
    boxLayout->setSpacing(6);
    boxLayout->addWidget(title);
    boxLayout->addWidget(detailLines);
    boxLayout->addSpacing(4);
    boxLayout->addLayout(choiceRow);

    // 目前的建議（按「新增」時要用）
    auto current = std::make_shared<Suggestion>();
    auto toMin = [](int sec) { return qMax(1, (sec + 30) / 60); };

    // 任一欄位改變就重新計算
    auto recompute = [=] {
        const int d = diffGroup->checkedId();
        *current = Estimator::suggest(nameEdit->text(), mySpin->value() * 60, d);
        const Suggestion &sg = *current;

        QString t = TR("sugTitle").arg(toMin(sg.seconds));
        if (sg.hasRange) t += TR("sugRange").arg(toMin(sg.low)).arg(toMin(sg.high));
        title->setText(t);

        // 計算過程，一行一行列出來，讓使用者知道數字怎麼來的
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

        useBtn->setText(TR("useSuggest").arg(toMin(sg.seconds)));
        keepBtn->setText(TR("keepMine").arg(mySpin->value()));
    };
    connect(nameEdit, &QLineEdit::textChanged, &dlg, recompute);
    connect(mySpin, &QSpinBox::valueChanged, &dlg, recompute);
    connect(diffGroup, &QButtonGroup::idClicked, &dlg, recompute);
    connect(completer, qOverload<const QString &>(&QCompleter::activated), &dlg,
            [detailEdit] { detailEdit->setFocus(); });    // 選了任務 → 跳到「這次要做」
    recompute();

    // ---- 新增／取消 ----
    auto buttons = new QDialogButtonBox;
    auto okBtn = buttons->addButton(TR("add"), QDialogButtonBox::AcceptRole);
    buttons->addButton(TR("cancel"), QDialogButtonBox::RejectRole);
    okBtn->setObjectName("Done");
    okBtn->setEnabled(false);
    connect(nameEdit, &QLineEdit::textChanged, okBtn,
            [okBtn](const QString &t) { okBtn->setEnabled(!t.trimmed().isEmpty()); });
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    auto form = new QFormLayout(&dlg);
    form->setContentsMargins(20, 20, 20, 16);
    form->setSpacing(12);
    form->addRow(TR("taskName"), nameEdit);
    form->addRow(TR("detail"), detailEdit);
    form->addRow(TR("myEstimate"), mySpin);
    form->addRow(TR("difficulty"), diffRow);
    form->addRow(box);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted) return;

    const bool useSuggestion = (choiceGroup->checkedId() == 1);
    const int minutes = useSuggestion ? toMin(current->seconds) : mySpin->value();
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
    m_miniBtn->setText(TR("mini"));
    m_miniBtn->setToolTip(TR("miniTip"));
    m_newBtn->setText(TR("newTask"));
    m_pauseBtn->setToolTip(TR("pauseTip"));
    m_doneBtn->setToolTip(TR("doneTip"));


    m_mini->retranslate();

    // 每一列任務也要更新（提示文字、完成結果）
    for (int i = 0; i < m_taskLayout->count(); ++i)
        if (auto t = qobject_cast<TaskItem *>(m_taskLayout->itemAt(i)->widget()))
            t->retranslate();
}


// 設定視窗（之後要加的設定也放這裡）
void MainWindow::openSettings() {
    QDialog dlg(this);
    dlg.setStyleSheet(Style::sheet() + "QDialog QComboBox { min-width:200px; }");

    auto langLabel = new QLabel;
    auto langBox = new QComboBox;
    // 第一個選項「跟隨系統」後面加上目前偵測到的語言，例如「跟隨系統（English）」
    langBox->addItem(QString());
    langBox->addItem(I18n::nativeName(I18n::Zh));
    langBox->addItem(I18n::nativeName(I18n::En));
    langBox->addItem(I18n::nativeName(I18n::Id));
    langBox->setCurrentIndex(m_langMode);

    // 外觀：跟隨系統／淺色／深色
    auto themeLabel = new QLabel;
    auto themeBox = new QComboBox;
    themeBox->addItems({QString(), QString(), QString()});   // 文字在 refresh() 裡依語言設定
    themeBox->setCurrentIndex(m_themeMode);

    // 示範資料：本學期各科的範例紀錄
    auto demoLabel = new QLabel;
    auto demoCheck = new QCheckBox;
    demoCheck->setChecked(History::hasSampleData());
    auto demoNote = new QLabel;
    demoNote->setProperty("role", "caption");
    demoNote->setWordWrap(true);
    connect(demoCheck, &QCheckBox::toggled, &dlg, [](bool on) {
        if (on) History::loadSampleData();
        else    History::clearSampleData();   // 只刪示範資料，自己的紀錄不受影響
    });

    auto closeBtn = new QPushButton;
    closeBtn->setObjectName("Done");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    // 設定視窗自己的文字，換語言時也要立刻更新
    auto refresh = [&] {
        dlg.setWindowTitle(TR("settingsTitle"));
        langLabel->setText(TR("language"));
        langBox->setItemText(0, QString("%1（%2）").arg(TR("langSystem"),
                                                    I18n::nativeName(I18n::systemLang())));
        themeLabel->setText(TR("appearance"));
        themeBox->setItemText(0, QString("◐ ") + TR("menuSystem"));
        themeBox->setItemText(1, QString("☀ ") + TR("menuLight"));
        themeBox->setItemText(2, QString("☾ ") + TR("menuDark"));
        demoLabel->setText(TR("demoData"));
        demoCheck->setText(TR("demoCheck"));
        demoNote->setText(TR("demoNote"));
        closeBtn->setText(TR("close"));
    };
    refresh();

    // 選了就立刻套用，不用按確定
    connect(langBox, &QComboBox::currentIndexChanged, &dlg, [&](int i) {
        setLanguageMode(i);
        refresh();
    });
    connect(themeBox, &QComboBox::currentIndexChanged, &dlg, [&](int i) {
        setThemeMode(i);
        // 設定視窗本身也要換成新的顏色
        dlg.setStyleSheet(Style::sheet() + "QDialog QComboBox { min-width:200px; }");
    });

    auto form = new QFormLayout(&dlg);
    form->setContentsMargins(24, 24, 24, 20);
    form->setSpacing(14);
    form->addRow(langLabel, langBox);
    form->addRow(themeLabel, themeBox);
    form->addRow(demoLabel, demoCheck);
    form->addRow(QString(), demoNote);
    auto btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    form->addRow(btnRow);

    dlg.exec();
}
