#include <QApplication>
#include <QStyleFactory>
#include <QIcon>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("Group4");          // QSettings 用來記住深色模式
    app.setApplicationName("FOCUS-1");
    app.setWindowIcon(QIcon(":/icons/logo_light.png"));   // 視窗左上角與工作列的圖示

    // 用 Fusion 風格：不受系統主題影響，顏色完全由我們的 Style.h 控制
    app.setStyle(QStyleFactory::create("Fusion"));

    MainWindow w;
    w.show();
    return app.exec();
}
