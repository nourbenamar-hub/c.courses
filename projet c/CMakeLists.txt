cmake_minimum_required(VERSION 3.16)
project(BlocNotes LANGUAGES C CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(BlocNotes
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    document.c
    document.h
)

target_link_libraries(BlocNotes PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
