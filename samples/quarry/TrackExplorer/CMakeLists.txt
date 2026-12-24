cmake_minimum_required(VERSION 3.21)
project(TrackExplorer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The 3D view draws with QRhi, which Qt ships with its private Gui headers.
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network GuiPrivate ShaderTools)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appTrackExplorer main.cpp)
qt_add_qml_module(appTrackExplorer
    URI TrackExplorer
    VERSION 1.0
    SOURCES track.h track.cpp tiles.h tiles.cpp mapview.h mapview.cpp scene.h scene.cpp sceneview.h sceneview.cpp terrain.h terrain.cpp terrainview.h terrainview.cpp library.h library.cpp
    QML_FILES Main.qml ActivityList.qml MapPage.qml Profile.qml TerrainPage.qml SettingsPage.qml NavBar.qml SectionTabs.qml
)
# The 3D view's shaders, compiled for every graphics API (qsb, from Qt Shader Tools).
qt_add_shaders(appTrackExplorer "shaders"
    PREFIX "/"
    FILES shaders/points.vert shaders/points.frag shaders/mesh.vert shaders/mesh.frag
)
target_link_libraries(appTrackExplorer PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::GuiPrivate)
set_target_properties(appTrackExplorer PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_APP_NAME "Track Explorer"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
