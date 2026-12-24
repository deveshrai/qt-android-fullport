cmake_minimum_required(VERSION 3.21)
project(TeamKanbanWidgets VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.5)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # the forms include kit.h

qt_add_executable(TeamKanbanWidgets
    main.cpp
    boardpage.h boardpage.cpp
    boardspage.h boardspage.cpp newboard.ui
    cardlist.h cardlist.cpp
    cardpanel.h cardpanel.cpp cardpanel.ui
    kanbancolumn.h kanbancolumn.cpp column.ui
    settingspage.h settingspage.cpp settings.ui
    store.h store.cpp
    window.h window.cpp
    workpage.h workpage.cpp
    kit.h kit.cpp
)
target_link_libraries(TeamKanbanWidgets PRIVATE Qt6::Widgets)
set_target_properties(TeamKanbanWidgets PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
