cmake_minimum_required(VERSION 3.21)
project(TeamKanban VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appTeamKanban main.cpp)

# Must come before qt_add_qml_module, or Theme isn't registered as a singleton.
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appTeamKanban
    URI TeamKanban
    VERSION 1.0
    QML_FILES
        Main.qml
        BoardsPage.qml
        BoardPage.qml
        KanbanColumn.qml
        CardItem.qml
        CardPanel.qml
        WorkPage.qml
        SettingsPage.qml
        Chip.qml
        Theme.qml
        NavBar.qml
    SOURCES
        store.h store.cpp
)

target_link_libraries(appTeamKanban PRIVATE Qt6::Quick Qt6::QuickControls2)
set_target_properties(appTeamKanban PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_APP_NAME "Team Kanban"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
