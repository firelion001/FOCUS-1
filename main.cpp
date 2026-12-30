#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // 固定用淺色的 Fusion 風格：不管電腦是深色或淺色模式，畫面都一樣
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette pal;
    pal.setColor(QPalette::Window,          QColor("#EDEDEA"));
    pal.setColor(QPalette::WindowText,      QColor("#2C2C2A"));
    pal.setColor(QPalette::Base,            QColor("#FFFFFF"));
    pal.setColor(QPalette::Text,            QColor("#2C2C2A"));
    pal.setColor(QPalette::PlaceholderText, QColor("#9A9A94"));
    pal.setColor(QPalette::Button,          QColor("#F4F4F1"));
    pal.setColor(QPalette::ButtonText,      QColor("#2C2C2A"));
    pal.setColor(QPalette::Highlight,       QColor("#E8572A"));
    pal.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    app.setPalette(pal);

    MainWindow w;
    w.show();
    return app.exec();
}
