cmake_minimum_required(VERSION 3.21)
project(NotesVault VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(NotesVault
    main.cpp
    mainwindow.h mainwindow.cpp
    navbar.h navbar.cpp
    vault.h vault.cpp
    markdown.h markdown.cpp
    samples.h
)
target_link_libraries(NotesVault PRIVATE Qt6::Widgets)
set_target_properties(NotesVault PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
