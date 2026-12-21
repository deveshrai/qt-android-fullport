cmake_minimum_required(VERSION 3.21)
project(JsPad VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOUIC ON)
# The generated ui_*.h include the promoted widgets' headers (codeeditor.h) from here.
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Qml)
qt_standard_project_setup()

qt_add_executable(JsPad
    main.cpp
    mainwindow.h mainwindow.cpp mainwindow.ui
    codeeditor.h codeeditor.cpp
    jshighlighter.h jshighlighter.cpp
    jsrunner.h jsrunner.cpp
    examples.h
)

# The editor's font travels with the app, so the code looks the same everywhere.
qt_add_resources(JsPad "fonts"
    PREFIX "/"
    FILES fonts/JetBrainsMonoNL-Regular.ttf
)

target_link_libraries(JsPad PRIVATE Qt6::Widgets Qt6::Qml)

set_target_properties(JsPad PROPERTIES
    MACOSX_BUNDLE ON
    WIN32_EXECUTABLE ON
)
