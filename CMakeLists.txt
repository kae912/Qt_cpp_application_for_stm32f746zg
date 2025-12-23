cmake_minimum_required(VERSION 3.16)

project(USART_Transmitter_Qt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets SerialPort)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    commanddialog.cpp
    commanddialog.h
    utils.h
)

qt_standard_project_setup()

add_executable(USART_Transmitter_Qt ${PROJECT_SOURCES})

target_link_libraries(USART_Transmitter_Qt PRIVATE Qt6::Widgets Qt6::SerialPort)

# Раскомментируйте, если используете .ui файлы (здесь мы создаем интерфейс кодом)
# set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
