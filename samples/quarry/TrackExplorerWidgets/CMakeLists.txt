cmake_minimum_required(VERSION 3.19)
project(TrackExplorerWidgets LANGUAGES CXX)

set(QT_NO_PRIVATE_MODULE_WARNING ON) # QRhi is in Qt's private Gui module
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network GuiPrivate)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(TrackExplorerWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    activitylist.cpp
    activitylist.h
    activitylist.ui
    kit.cpp
    kit.h
    library.cpp
    library.h
    mappage.cpp
    mappage.h
    mappage.ui
    mapview.cpp
    mapview.h
    profileview.cpp
    profileview.h
    resources.qrc
    scene.cpp
    scene.h
    scenewidget.cpp
    scenewidget.h
    settingspage.cpp
    settingspage.h
    settingspage.ui
    terrain.cpp
    terrain.h
    terrainpage.cpp
    terrainpage.h
    terrainpage.ui
    tiles.cpp
    tiles.h
    track.cpp
    track.h
)

target_link_libraries(TrackExplorerWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
        Qt::GuiPrivate
)

install(TARGETS TrackExplorerWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET TrackExplorerWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
