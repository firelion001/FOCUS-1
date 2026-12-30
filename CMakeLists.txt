cmake_minimum_required(VERSION 3.16)
project(FOCUS1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(FOCUS1
    main.cpp
    MainWindow.h MainWindow.cpp
    CountdownTimer.h CountdownTimer.cpp
    RingWidget.h RingWidget.cpp
    TaskItem.h TaskItem.cpp
    MiniTimer.h MiniTimer.cpp
    Style.h
)
target_link_libraries(FOCUS1 PRIVATE Qt6::Widgets)
