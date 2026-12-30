QT       += core gui widgets
CONFIG   += c++17

SOURCES += main.cpp MainWindow.cpp CountdownTimer.cpp RingWidget.cpp TaskItem.cpp MiniTimer.cpp
HEADERS += MainWindow.h CountdownTimer.h RingWidget.h TaskItem.h MiniTimer.h Style.h
RESOURCES += resources.qrc
RC_ICONS = icons/app.ico      # Windows：.exe 圖示
