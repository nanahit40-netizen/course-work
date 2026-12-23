cmake_minimum_required(VERSION 3.16)
project(TodoList LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(todo
    main.cpp
    task.cpp
    todolist.cpp
    tasklist.cpp
    doneburst.cpp
    streakplant.cpp
    weekchart.cpp
    quotes.cpp
    mainwindow.cpp
    task.h
    todolist.h
    tasklist.h
    doneburst.h
    streakplant.h
    weekchart.h
    quotes.h
    mainwindow.h
)

target_link_libraries(todo PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
