// 設定視窗：一般／外觀／資料。選了就立刻套用，不用按確定
#include "MainWindow.h"
#include "History.h"
#include "Kit.h"

// 重新開啟程式，新的介面大小在啟動時套用
static void restartApp() {
    // 新程式會繼承這次的環境變數，要先拿掉舊的縮放比例，不然新的大小不會生效
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.remove("QT_SCALE_FACTOR");
    QProcess proc;
    proc.setProgram(QCoreApplication::applicationFilePath());
    proc.setProcessEnvironment(env);
    proc.startDetached();
    qApp->quit();
}

void MainWindow::openSettings() {
    QDialog dlg(this);
    Kit::Shell sh = Kit::makeShell(dlg, Kit::Glyph::Gear, 400, "");
    QVBoxLayout *body = sh.body;
    QSettings settings;

    // 在這個視窗裡就能換語言，所以記住「哪個元件用哪個翻譯」，換語言時一次更新
    QList<std::function<void()>> translations;
    auto translate = [&](auto *widget, const char *key) {
        translations << [=] { widget->setText(TR(key)); };
        return widget;
    };
    auto section = [&](const char *key, bool first = false) {      // 橘色小標題，上面有分隔線
        if (!first) {
            body->addSpacing(16);
            body->addWidget(Kit::line());
            body->addSpacing(16);
        }
        body->addWidget(translate(Kit::label("", "Section", 9, true), key));
        body->addSpacing(10);
    };
    auto row = [&](const char *key, QWidget *control, int spaceAbove = 10) {   // 左邊名稱、右邊控制項
        body->addSpacing(spaceAbove);
        auto h = new QHBoxLayout;
        h->addWidget(translate(Kit::label("", "", 11), key));
        h->addStretch();
        h->addWidget(control);
        body->addLayout(h);
    };
    auto combo = [](const QStringList &items, int index) {
        auto box = new QComboBox;
        box->setMinimumWidth(200);
        box->setSizeAdjustPolicy(QComboBox::AdjustToContents);     // 寬度跟著文字，不會被切掉
        box->addItems(items);
        box->setCurrentIndex(index);
        return box;
    };

    // ======== 一般 ========
    translate(sh.title, "settingsTitle");
    section("general", true);

    auto langBox = combo({"", I18n::nativeName(I18n::Zh), I18n::nativeName(I18n::En), I18n::nativeName(I18n::Id)}, m_langMode);
    row("languageField", langBox, 0);

    // 介面大小：在 Windows 的縮放之外再放大（例如 5K 螢幕設 100% 時字太小）
    const int savedScale = qBound(0, settings.value("uiScale", 0).toInt(), 3);
    auto sizeBox = combo({"", "125%", "150%", "200%"}, savedScale);
    row("uiSize", sizeBox);
    auto restartRow = new QWidget;                                 // 改了大小才出現「重新開啟後生效」
    auto restartLayout = new QHBoxLayout(restartRow);
    auto restartBtn = translate(Kit::button("", "Link", 9), "restartNow");
    restartLayout->setContentsMargins(0, 6, 0, 0);
    restartLayout->addWidget(translate(Kit::wrapLabel("", "Note", 9), "restartNote"), 1);
    restartLayout->addWidget(restartBtn, 0, Qt::AlignTop);
    restartRow->hide();
    body->addWidget(restartRow);
    connect(restartBtn, &QPushButton::clicked, &dlg, restartApp);
    connect(sizeBox, &QComboBox::currentIndexChanged, &dlg, [&](int i) {
        settings.setValue("uiScale", i);
        restartRow->setVisible(i != savedScale);
        dlg.adjustSize();
    });

    auto nickEdit = new QLineEdit(settings.value("nickname").toString());   // 共讀房間裡別人看到的名字
    nickEdit->setObjectName("Setting");
    nickEdit->setMaxLength(16);
    nickEdit->setFixedWidth(200);
    row("nickField", nickEdit);
    connect(nickEdit, &QLineEdit::editingFinished, &dlg, [&] {
        const QString name = nickEdit->text().trimmed();
        if (!name.isEmpty()) settings.setValue("nickname", name);
    });

    auto notifyToggle = new Kit::Toggle(settings.value("notify", true).toBool());
    row("notifyField", notifyToggle);
    connect(notifyToggle, &QAbstractButton::toggled, &dlg, [&](bool on) { settings.setValue("notify", on); });

    const QList<int> breaks = {0, 5, 10, 15};                      // 休息時間（分鐘），0 = 關閉
    auto breakBox = combo({"", "", "", ""}, qMax(0, breaks.indexOf(breakMinutes())));
    row("breakField", breakBox);
    connect(breakBox, &QComboBox::currentIndexChanged, &dlg, [&](int i) {
        settings.setValue("breakMinutes", breaks[i]);
        updateBreakBtn();
    });

    // ======== 外觀 ========
    section("appearanceSec");
    auto theme = Kit::segments(body, {"", "", ""}, 0, m_themeMode);
    translate(theme->button(ThemeSystem), "themeSystemShort");
    translate(theme->button(ThemeLight), "menuLight");
    translate(theme->button(ThemeDark), "menuDark");
    connect(theme, &QButtonGroup::idClicked, &dlg, [&](int mode) {
        setThemeMode(mode);
        dlg.setStyleSheet(Kit::sheet());                           // 設定視窗本身也換色
        sh.icon->setPixmap(Kit::circleIcon(Kit::Glyph::Gear));
    });

    // ======== 資料 ========
    section("dataSec");
    auto demoToggle = new Kit::Toggle(History::hasSampleData());
    row("demoField", demoToggle, 0);
    body->addSpacing(4);
    body->addWidget(translate(Kit::wrapLabel("", "Note", 9), "demoNoteShort"));
    connect(demoToggle, &QAbstractButton::toggled, &dlg, [](bool on) {
        if (on) History::loadSampleData();
        else    History::clearSampleData();
    });

    auto clearBtn = translate(Kit::button("", "Danger", 9), "clearBtn");
    row("clearAll", clearBtn, 12);
    connect(clearBtn, &QPushButton::clicked, &dlg, [&] {
        if (!Kit::confirm(&dlg, TR("clearAll"), "", TR("clearNote"), TR("clear"))) return;
        History::clearAll();
        demoToggle->setChecked(false);
    });

    // ======== 底部：版本＋完成 ========
    auto doneBtn = translate(Kit::button("", "Primary"), "done");
    doneBtn->setDefault(true);
    connect(doneBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    Kit::footer(body, 18, 14, {doneBtn}, translate(Kit::label("", "Footer", 9), "version"));

    // ======== 語言 ========
    auto retranslateDialog = [&] {
        for (const auto &apply : translations) apply();
        langBox->setItemText(0, QString("%1（%2）").arg(TR("langSystem"), I18n::nativeName(I18n::systemLang())));
        sizeBox->setItemText(0, TR("sizeStandard"));
        for (int i = 0; i < breaks.size(); ++i)
            breakBox->setItemText(i, breaks[i] == 0 ? TR("breakOff") : TR("minUnit").arg(breaks[i]));
    };
    retranslateDialog();
    connect(langBox, &QComboBox::currentIndexChanged, &dlg, [&](int mode) { setLanguageMode(mode); retranslateDialog(); });

    dlg.exec();
}
