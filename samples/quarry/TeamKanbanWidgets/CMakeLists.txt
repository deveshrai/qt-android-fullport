cmake_minimum_required(VERSION 3.19)
project(TeamKanbanWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(TeamKanbanWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    boardpage.cpp
    boardpage.h
    boardspage.cpp
    boardspage.h
    cardlist.cpp
    cardlist.h
    cardpanel.cpp
    cardpanel.h
    cardpanel.ui
    column.ui
    kanbancolumn.cpp
    kanbancolumn.h
    kit.cpp
    kit.h
    newboard.ui
    resources.qrc
    settings.ui
    settingspage.cpp
    settingspage.h
    store.cpp
    store.h
    workpage.cpp
    workpage.h
)

target_link_libraries(TeamKanbanWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
)

# The app on Android: its name and icon.
set_target_properties(TeamKanbanWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Team Kanban Widgets"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS TeamKanbanWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET TeamKanbanWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
