cmake_minimum_required(VERSION 3.21)
project(IotDashboard VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appIotDashboard main.cpp)
qt_add_qml_module(appIotDashboard
    URI IotDashboard
    VERSION 1.0
    SOURCES mqttclient.h mqttclient.cpp demohome.h demohome.cpp hub.h hub.cpp
    QML_FILES Main.qml TileView.qml TileSheet.qml DashboardPage.qml ExplorerPage.qml AlertsPage.qml SettingsPage.qml NavBar.qml
)
target_link_libraries(appIotDashboard PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network)
set_target_properties(appIotDashboard PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_APP_NAME "IoT Dashboard"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
