QT += widgets sql network
CONFIG   += c++17

SOURCES += main.cpp MainWindow.cpp AddTask.cpp Settings.cpp CountdownTimer.cpp RingWidget.cpp TaskItem.cpp MiniTimer.cpp History.cpp SampleData.cpp HistoryDialog.cpp Estimator.cpp RoomClient.cpp RoomDialog.cpp RoomWindow.cpp
HEADERS += MainWindow.h CountdownTimer.h RingWidget.h TaskItem.h MiniTimer.h Style.h I18n.h History.h HistoryDialog.h Estimator.h Kit.h RoomClient.h RoomDialog.h RoomWindow.h
RESOURCES += resources.qrc
RC_ICONS = icons/app.ico      # Windows：.exe 圖示
win32: LIBS += -ldwmapi     # Windows：標題列顏色
