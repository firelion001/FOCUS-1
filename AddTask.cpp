// 新增任務視窗：任務 → 這次要做 → 我預估 → 難度 → 看建議，自己決定用哪個時間
#include "MainWindow.h"
#include "TaskItem.h"
#include "Estimator.h"
#include "Kit.h"
#include <cmath>

// 選擇卡片：上面小字說明、下面大字數值，選中時橘框
class ChoiceCard : public QFrame {
public:
    explicit ChoiceCard(const QString &caption) : value(Kit::wrapLabel("", "", 13)) {
        setObjectName("Choice");
        setAttribute(Qt::WA_StyledBackground);
        setCursor(Qt::PointingHandCursor);
        value->setFont(Kit::font(13, true));
        auto v = new QVBoxLayout(this);
        v->setContentsMargins(12, 9, 12, 9);
        v->setSpacing(2);
        v->addWidget(Kit::wrapLabel(caption, "Note", 9));
        v->addWidget(value);
    }
    QLabel *value;
    std::function<void()> onClick;
protected:
    void mousePressEvent(QMouseEvent *) override { onClick(); }
};

// 自動完成：做過的任務，最近的在前。選單顯示「機統習題    6 次」，選了只填入「機統習題」
static QCompleter *makeCompleter(QObject *parent) {
    auto model = new QStandardItemModel(parent);
    for (const auto &nc : History::taskNames()) {
        auto item = new QStandardItem(nc.name + "    " + TR("timesDone").arg(nc.count));
        item->setData(nc.name, Qt::UserRole);
        model->appendRow(item);
    }
    auto completer = new QCompleter(model, parent);
    completer->setCompletionRole(Qt::UserRole);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);          // 打中間的字也找得到
    completer->setMaxVisibleItems(6);
    completer->popup()->setObjectName("CompleterPopup");  // 彈出選單是獨立視窗，樣式要自己套
    completer->popup()->setStyleSheet(Kit::sheet());
    completer->popup()->setFont(Kit::font(10));
    return completer;
}

static int toMinutes(int seconds) { return qMax(1, (seconds + 30) / 60); }

// 「怎麼算的」那幾行說明
static QString explain(const Suggestion &s, int myMinutes, int difficulty) {
    QStringList lines;
    lines << TR("lineUser").arg(myMinutes).arg(I18n::difficulty(difficulty))
                           .arg(QString::number(s.multiplier, 'f', 2)).arg(toMinutes(s.adjustedUser))
             + (s.multiplierLearned ? TR("learned") : "");
    if (s.samples > 0) {
        const int percent = int(std::lround(s.weight * 100));
        lines << TR("lineHistory").arg(s.samples).arg(s.basedOn)
                                  .arg(I18n::difficulty(difficulty)).arg(toMinutes(s.historySeconds));
        lines << TR("lineWeight").arg(percent).arg(100 - percent);
    } else {
        lines << TR("lineNoHistory");
    }
    return lines.join("\n");
}

void MainWindow::addTask() {
    QDialog dlg(this);
    QVBoxLayout *body = Kit::makeShell(dlg, Kit::Glyph::Plus, 420, TR("addTitle")).body;
    auto addTitle = [&](const char *key) {                // 欄位標題放在欄位上面
        body->addWidget(Kit::label(TR(key), "Field", 9));
        body->addSpacing(5);
    };
    auto addEdit = [&](const char *title, const char *placeholder) {
        addTitle(title);
        auto edit = new QLineEdit;
        edit->setPlaceholderText(TR(placeholder));
        body->addWidget(edit);
        body->addSpacing(14);
        return edit;
    };

    // ---- 任務、這次要做 ----
    auto nameEdit = addEdit("taskField", "namePh");
    auto detailEdit = addEdit("detailField", "detailPh");
    auto completer = makeCompleter(&dlg);
    nameEdit->setCompleter(completer);
    connect(completer, qOverload<const QString &>(&QCompleter::activated), &dlg,
            [=] { detailEdit->setFocus(); });             // 選了任務 → 跳到「這次要做」

    // ---- 我預估：黑底數字框＋快速按鈕 ----
    addTitle("myEstField");
    auto spin = new QSpinBox;
    spin->setObjectName("Lcd");
    spin->setRange(1, 180);
    spin->setValue(25);
    spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    spin->setAlignment(Qt::AlignCenter);
    spin->setFont(Kit::font(12, true));
    auto estRow = new QHBoxLayout;
    estRow->setSpacing(6);
    estRow->addWidget(spin);
    estRow->addWidget(Kit::label(TR("minWord"), "Note", 10));
    estRow->addStretch();
    QList<QPushButton *> chips;
    for (int minutes : {15, 25, 45, 60}) {
        chips << Kit::button(QString::number(minutes), "Chip", 9);
        chips.last()->setCheckable(true);
        estRow->addWidget(chips.last());
    }
    body->addLayout(estRow);
    body->addSpacing(14);

    // ---- 難度 ----
    addTitle("diffField");
    auto difficulty = Kit::segments(body, {TR("diffEasy"), TR("diffNormal"), TR("diffHard")}, 1, 2);
    body->addSpacing(14);

    // ---- 智慧建議 ----
    auto box = new QFrame;
    box->setObjectName("SuggestBox");
    auto boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(14, 12, 14, 14);
    boxLayout->setSpacing(0);
    auto howBtn = Kit::button(TR("howCalc") + "  ▾", "Link", 9);
    auto boxHead = new QHBoxLayout;
    boxHead->addWidget(Kit::label(TR("smartSuggest"), "Note", 9));
    boxHead->addStretch();
    boxHead->addWidget(howBtn);
    auto bigNumber = Kit::label("", "BigNumber", 18, true);
    auto range = Kit::label("", "Note", 10);
    auto numRow = new QHBoxLayout;
    numRow->setSpacing(6);
    numRow->addWidget(bigNumber, 0, Qt::AlignBottom);
    numRow->addWidget(range, 0, Qt::AlignBottom);
    numRow->addStretch();
    auto how = Kit::wrapLabel("", "Note", 9);             // 計算過程：預設收起來
    how->hide();
    auto useCard = new ChoiceCard(TR("useSuggestShort"));
    auto keepCard = new ChoiceCard(TR("keepMineShort"));
    auto cards = new QHBoxLayout;
    cards->setSpacing(8);
    cards->addWidget(useCard, 1);
    cards->addWidget(keepCard, 1);

    boxLayout->addLayout(boxHead);
    boxLayout->addSpacing(2);
    boxLayout->addLayout(numRow);
    boxLayout->addSpacing(8);
    boxLayout->addWidget(how);
    boxLayout->addSpacing(4);
    boxLayout->addLayout(cards);
    body->addWidget(box);

    auto ok = Kit::okCancel(dlg, body, 18, 14, TR("add")).ok;
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);

    // ---- 互動（下面的 [&] 可以直接改這兩個變數，因為視窗關掉之前它們都在）----
    Suggestion suggestion;
    bool useSuggestion = true;

    auto choose = [&](bool use) {
        useSuggestion = use;
        Style::setProp(useCard, "selected", use);
        Style::setProp(keepCard, "selected", !use);
    };
    useCard->onClick  = [&] { choose(true); };
    keepCard->onClick = [&] { choose(false); };
    choose(true);

    connect(howBtn, &QPushButton::clicked, &dlg, [&] {
        how->setVisible(!how->isVisible());
        howBtn->setText(TR("howCalc") + (how->isVisible() ? "  ▴" : "  ▾"));
        dlg.adjustSize();                                 // 展開／收起後，視窗高度跟著變
    });

    // 任一欄位改變就重新計算、更新畫面
    auto update = [&] {
        const int mine = spin->value(), d = difficulty->checkedId();
        suggestion = Estimator::suggest(nameEdit->text(), mine * 60, d);
        const QString suggested = TR("minUnit").arg(toMinutes(suggestion.seconds));
        bigNumber->setText(suggested);
        range->setText(suggestion.hasRange ? TR("rangeShort").arg(toMinutes(suggestion.low)).arg(toMinutes(suggestion.high)) : "");
        how->setText(explain(suggestion, mine, d));
        useCard->value->setText(suggested);
        keepCard->value->setText(TR("minUnit").arg(mine));
        for (auto chip : chips) chip->setChecked(chip->text().toInt() == mine);
        ok->setEnabled(!nameEdit->text().trimmed().isEmpty());   // 還沒填任務名稱 → 不能按
    };
    connect(nameEdit, &QLineEdit::textChanged, &dlg, update);
    connect(spin, &QSpinBox::valueChanged, &dlg, update);
    connect(difficulty, &QButtonGroup::idClicked, &dlg, update);
    for (auto chip : chips)
        connect(chip, &QPushButton::clicked, &dlg, [&, chip] { spin->setValue(chip->text().toInt()); update(); });
    update();

    nameEdit->setFocus();
    if (dlg.exec() != QDialog::Accepted) return;

    const int minutes = useSuggestion ? toMinutes(suggestion.seconds) : spin->value();
    TaskItem *t = createTask({nameEdit->text().trimmed(), detailEdit->text().trimmed(), difficulty->checkedId(),
                              minutes * 60, spin->value() * 60, suggestion.seconds});
    if (!m_current) selectTask(t);                        // 原本是「無任務」→ 直接選新任務
}
