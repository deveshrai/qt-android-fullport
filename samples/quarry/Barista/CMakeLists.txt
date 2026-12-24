cmake_minimum_required(VERSION 3.21)
project(Barista VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appBarista main.cpp)

# Before qt_add_qml_module, or Coffee isn't a singleton.
set_source_files_properties(Coffee.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appBarista
    URI Barista
    VERSION 1.0
    QML_FILES
        Main.qml
        Machine.qml
        Cup.qml
        DrinkTile.qml
        Gauge.qml
        Segmented.qml
        Coffee.qml
)

target_link_libraries(appBarista PRIVATE Qt6::Quick Qt6::QuickControls2)
set_target_properties(appBarista PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_APP_NAME "Barista"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
