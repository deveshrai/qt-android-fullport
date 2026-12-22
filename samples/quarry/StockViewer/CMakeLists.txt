cmake_minimum_required(VERSION 3.21)
project(StockViewer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup()

qt_add_executable(StockViewer main.cpp stockdata.h stockdata.cpp pricechart.h pricechart.cpp window.h window.cpp)
target_link_libraries(StockViewer PRIVATE Qt6::Widgets Qt6::Network)
set_target_properties(StockViewer PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
