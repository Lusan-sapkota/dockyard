cmake_minimum_required(VERSION 3.21)
project(Dockyard VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Concurrent Gui Widgets Network Qml Quick QuickControls2 Svg Test)
qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(src)
enable_testing()
add_subdirectory(tests)
