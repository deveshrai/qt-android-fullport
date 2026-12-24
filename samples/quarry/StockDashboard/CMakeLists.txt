cmake_minimum_required(VERSION 3.21)
project(StockDashboard VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appStockDashboard main.cpp stockdata.h stockdata.cpp)
qt_add_qml_module(appStockDashboard
    URI StockDashboard
    VERSION 1.0
    QML_FILES Main.qml Card.qml StatTile.qml WatchRow.qml PriceChart.qml
)
target_link_libraries(appStockDashboard PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network)
set_target_properties(appStockDashboard PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_APP_NAME "Stock Dashboard"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
