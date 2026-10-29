cmake_minimum_required(VERSION 3.16)

project(tpomovil_ui VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

add_executable(tpomovil_ui
    src/main.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    src/serialcontroller.h
    src/serialcontroller.cpp
    src/circulargauge.h
    src/circulargauge.cpp
    src/gearindicator.h
    src/gearindicator.cpp
)

target_link_libraries(tpomovil_ui PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)
