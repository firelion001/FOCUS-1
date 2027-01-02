#include "HistoryDialog.h"
#include "History.h"
#include "Kit.h"

// 每一列記住自己是什麼：紀錄列存 id，日期列存日期
static constexpr int RoleId  = Qt::UserRole;       // 紀錄的 id（日期列沒有）
static constexpr int RoleDay = Qt::UserRole + 1;   // 日期列的日期

// 依目前介面語言決定日期、星期的寫法
static QLocale uiLocale() {
    switch (I18n::current()) {
    case I18n::Zh: return QLocale(QLocale::Chinese, QLocale::Taiwan);
    case I18n::Id: return QLocale(QLocale::Indonesian, QLocale::Indonesia);
    default:       return QLocale(QLocale::English, QLocale::UnitedStates);
    }
}

// 秒數 → 「1 小時 05 分」這種文字
static QString durationText(int seconds) {
    const int h = seconds / 3600, m = (seconds % 3600) / 60;
    if (h > 0) return TR("durHM").arg(h).arg(m, 2, 10, QChar('0'));
    if (m > 0) return TR("durM").arg(m);
    return TR("durS").arg(seconds);      // 不到 1 分鐘就顯示秒
}

HistoryDialog::HistoryDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(TR("historyTitle"));
    setStyleSheet(Style::sheet());
    resize(620, 520);

    m_tree = new QTreeWidget;
    m_tree->setHeaderLabels({TR("colTask"), TR("colDiff"), TR("colActual"), TR("colEstimate"), TR("colTime")});
    m_tree->setUniformRowHeights(true);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);   // 選起來可以按 Delete 刪除
    m_tree->setToolTip(TR("historyTip"));

    // 右鍵選單：在紀錄上 → 刪除這筆；在日期上 → 刪除整天
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, &HistoryDialog::showMenu);
    // 鍵盤 Delete 鍵：刪除目前選取的那一列
    auto del = new QShortcut(QKeySequence::Delete, m_tree);
    connect(del, &QShortcut::activated, this, [this] {
        if (auto item = m_tree->currentItem()) deleteItem(item);
    });
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 5; ++c)
        m_tree->header()->setSectionResizeMode(c, QHeaderView::ResizeToContents);

    m_summary = new QLabel;
    m_summary->setProperty("role", "caption");

    auto closeBtn = new QPushButton(TR("close"));
    closeBtn->setObjectName("Done");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    auto bottom = new QHBoxLayout;
    bottom->addWidget(m_summary);
    bottom->addStretch();
    bottom->addWidget(closeBtn);

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 16);
    layout->setSpacing(12);
    layout->addWidget(m_tree, 1);
    layout->addLayout(bottom);

    reload();
}

void HistoryDialog::reload() {
    // 記住目前展開了哪幾天，刪除後重新整理才不會全部收起來
    QSet<QDate> expanded;
    const bool firstTime = (m_tree->topLevelItemCount() == 0);
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto top = m_tree->topLevelItem(i);
        if (top->isExpanded()) expanded.insert(top->data(0, RoleDay).toDate());
    }

    m_tree->clear();
    const QList<History::Record> records = History::all();

    if (records.isEmpty()) {
        auto empty = new QTreeWidgetItem(m_tree, {TR("noHistory")});
        empty->setForeground(0, Style::current().label);
        m_summary->clear();
        return;
    }

    // 依日期分組（QMap 會自動照日期排序）
    QMap<QDate, QList<History::Record>> byDay;
    for (const auto &r : records)
        byDay[r.finishedAt.date()] << r;

    const QLocale loc = uiLocale();
    QFont dayFont = m_tree->font();
    dayFont.setBold(true);

    int grandTotal = 0;
    while (!byDay.isEmpty()) {
        const QDate day = byDay.lastKey();               // 最新的一天先放
        const QList<History::Record> list = byDay.take(day);
        auto dayItem = new QTreeWidgetItem(m_tree);

        int dayTotal = 0;
        for (const auto &r : list) {
            dayTotal += r.actual;
            auto item = new QTreeWidgetItem(dayItem, {r.displayName(), I18n::difficulty(r.difficulty), durationText(r.actual),
                                                      durationText(r.estimate), r.finishedAt.toString("HH:mm")});
            item->setData(0, RoleId, r.id);
            if (r.actual > r.estimate) item->setForeground(2, Style::current().accent);   // 超過預估標成橘色
        }
        grandTotal += dayTotal;

        // 每天一列：日期（星期）＋ 當天總共多久＋ 幾個任務
        const bool today = (day == QDate::currentDate());
        dayItem->setData(0, RoleDay, day);
        dayItem->setText(0, loc.toString(day, "yyyy/MM/dd (ddd)") + (today ? "  " + TR("today") : ""));
        dayItem->setText(2, durationText(dayTotal));
        dayItem->setText(3, TR("taskCount").arg(list.size()));
        for (int c = 0; c < 5; ++c) dayItem->setFont(c, dayFont);
        dayItem->setForeground(2, Style::current().accent);

        // 第一次打開：只展開今天和最近一天；之後重新整理：維持原本展開的狀態
        const bool latest = (m_tree->topLevelItemCount() == 1);
        dayItem->setExpanded(firstTime ? today || latest : expanded.contains(day));
    }

    m_summary->setText(TR("historySummary").arg(m_tree->topLevelItemCount()).arg(durationText(grandTotal)));
}

// ======================= 刪除 =======================

void HistoryDialog::showMenu(const QPoint &pos) {
    QTreeWidgetItem *item = m_tree->itemAt(pos);
    if (!item) return;
    const bool isDay = item->data(0, RoleDay).isValid();
    if (!isDay && !item->data(0, RoleId).isValid()) return;   // 「還沒有紀錄」那一列
    m_tree->setCurrentItem(item);

    QMenu menu(this);
    const QString text = isDay ? TR("delDay").arg(item->childCount()) : TR("delRecord");
    menu.addAction(text, this, [this, item] { deleteItem(item); });
    menu.exec(m_tree->viewport()->mapToGlobal(pos));
}

void HistoryDialog::deleteItem(QTreeWidgetItem *item) {
    QList<int> ids;
    QString name, note, title;

    if (item->data(0, RoleDay).isValid()) {
        // 整天：收集底下每一筆的 id
        for (int i = 0; i < item->childCount(); ++i)
            ids << item->child(i)->data(0, RoleId).toInt();
        title = TR("delDayTitle");
        name = item->text(0).trimmed();
        note = TR("delDayNote").arg(ids.size());
    } else if (item->data(0, RoleId).isValid()) {
        // 單筆：顯示「任務 · 部分（完成時間）」讓使用者確認刪的是哪一筆
        ids << item->data(0, RoleId).toInt();
        title = TR("delRecordTitle");
        name = QString("%1  ·  %2  ·  %3").arg(item->text(0), item->text(2), item->text(4));
        note = TR("delRecordNote");
    }
    if (ids.isEmpty()) return;
    if (!Kit::confirm(this, title, name, note, TR("delete"))) return;

    History::remove(ids);
    reload();
}
