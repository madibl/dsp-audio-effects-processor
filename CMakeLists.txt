cmake_minimum_required(VERSION 3.10) # use cmake version 3.10 or higher

project(audio_pipeline)
set(CMAKE_CXX_STANDARD 17) # require C++17 standard
set(CMAKE_CXX_STANDARD_REQUIRED ON) # prevent from using older standard

set(CMAKE_AUTOMOC ON)

add_executable(audio_pipeline src/main.cpp)
target_include_directories(audio_pipeline PRIVATE dependencies)
find_package(Threads REQUIRED)
target_link_libraries(audio_pipeline PRIVATE Threads::Threads)

find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    add_executable(dsp_gui
        src/gui/main_gui.cpp
        src/gui/MainWindow.cpp
        src/gui/MainWindow.h
    )
    target_include_directories(dsp_gui PRIVATE dependencies src)
    target_link_libraries(dsp_gui PRIVATE Qt6::Widgets Threads::Threads)
else()
    message(STATUS "Qt6 not found; dsp_gui target is unavailable")
endif()