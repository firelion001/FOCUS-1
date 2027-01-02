cmake_minimum_required(VERSION 3.16)
project(FOCUS1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Network)

set(SOURCES
    main.cpp
    MainWindow.h MainWindow.cpp AddTask.cpp Settings.cpp
    CountdownTimer.h CountdownTimer.cpp
    RingWidget.h RingWidget.cpp
    TaskItem.h TaskItem.cpp
    MiniTimer.h MiniTimer.cpp
    Style.h
    I18n.h
    History.h History.cpp
    SampleData.cpp
    HistoryDialog.h HistoryDialog.cpp
    Estimator.h Estimator.cpp
    RoomClient.h RoomClient.cpp
    RoomDialog.h RoomDialog.cpp
    RoomWindow.h RoomWindow.cpp
    Kit.h
    resources.qrc
)
# Windows：讓 .exe 檔本身也有 logo 圖示
if(WIN32)
    list(APPEND SOURCES app.rc)
endif()

add_executable(FOCUS1 WIN32 ${SOURCES})
target_link_libraries(FOCUS1 PRIVATE Qt6::Widgets Qt6::Sql Qt6::Network)
if(WIN32)
    target_link_libraries(FOCUS1 PRIVATE dwmapi)   # 標題列顏色
endif()
