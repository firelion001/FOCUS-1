cmake_minimum_required(VERSION 3.16)
project(BasicTimer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(BasicTimer
    main.cpp
    MainWindow.h MainWindow.cpp
    CountdownTimer.h CountdownTimer.cpp
    RingWidget.h RingWidget.cpp
)
target_link_libraries(BasicTimer PRIVATE Qt6::Widgets)
