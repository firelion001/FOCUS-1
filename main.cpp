#include <QApplication>
#include <QStyleFactory>
#include <QSettings>
#include "MainWindow.h"
#include "History.h"

int main(int argc, char *argv[]) {
    // 介面大小（設定裡選的）：要在建立 QApplication 之前設定才有效
    QCoreApplication::setOrganizationName("Group4");
    QCoreApplication::setApplicationName("FOCUS-1");
    static const char *Factors[] = {"1", "1.25", "1.5", "2"};
    const int uiScale = QSettings().value("uiScale", 0).toInt();
    if (uiScale > 0 && uiScale < 4 && qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR"))
        qputenv("QT_SCALE_FACTOR", Factors[uiScale]);

    // 高解析度螢幕（4K、5K）：照實際縮放比例（例如 125%、150%）繪製，不四捨五入，畫面才不會糊
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QApplication app(argc, argv);
    app.setOrganizationName("Group4");          // QSettings 用來記住主題設定
    app.setApplicationName("FOCUS-1");

    // 用 Fusion 風格：不受系統主題影響，顏色完全由我們的 Style.h 控制
    app.setStyle(QStyleFactory::create("Fusion"));

    History::open();      // 開啟（或第一次建立）歷史紀錄資料庫

    MainWindow w;
    w.show();
    return app.exec();
}
