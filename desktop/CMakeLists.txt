cmake_minimum_required(VERSION 3.21)

project(ReadItDesktop VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.6 REQUIRED COMPONENTS Widgets TextToSpeech)

qt_standard_project_setup()

qt_add_executable(ReadItDesktop
  main.cpp
  mainwindow.cpp
  mainwindow.h
)

target_link_libraries(ReadItDesktop PRIVATE
  Qt6::Widgets
  Qt6::TextToSpeech
)
