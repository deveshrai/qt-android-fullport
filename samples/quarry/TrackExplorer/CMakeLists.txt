cmake_minimum_required(VERSION 3.21)
project(TrackExplorer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appTrackExplorer main.cpp)
qt_add_qml_module(appTrackExplorer
    URI TrackExplorer
    VERSION 1.0
    SOURCES track.h track.cpp tiles.h tiles.cpp mapview.h mapview.cpp terrainview.h terrainview.cpp library.h library.cpp
    QML_FILES Main.qml ActivityList.qml MapPage.qml Profile.qml TerrainPage.qml SettingsPage.qml NavBar.qml SectionTabs.qml
)
target_link_libraries(appTrackExplorer PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network)
set_target_properties(appTrackExplorer PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
