cmake_minimum_required(VERSION 3.16)
project(Plotter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Test)
qt_standard_project_setup()

add_library(plotter_ui STATIC
    src/InputTab.cpp   src/InputTab.h
    src/ChartTab.cpp   src/ChartTab.h
    src/MainWindow.cpp src/MainWindow.h)
target_include_directories(plotter_ui PUBLIC src)
target_link_libraries(plotter_ui PUBLIC Qt6::Widgets Qt6::Charts)

qt_add_executable(plotter MACOSX_BUNDLE src/main.cpp)
set_target_properties(plotter PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Plotter"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.example.plotter")
target_link_libraries(plotter PRIVATE plotter_ui)

enable_testing()
qt_add_executable(tst_plotter tests/tst_plotter.cpp)
target_link_libraries(tst_plotter PRIVATE plotter_ui Qt6::Test)
add_test(NAME tst_plotter COMMAND tst_plotter)
