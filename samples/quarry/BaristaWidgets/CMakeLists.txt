cmake_minimum_required(VERSION 3.21)
project(BaristaWidgets VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.5)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # the forms include kit.h

qt_add_executable(BaristaWidgets
    main.cpp
    coffee.h coffee.cpp
    cup.h cup.cpp
    drinktile.h drinktile.cpp
    machine.h machine.cpp
    options.ui
    window.h window.cpp
    kit.h kit.cpp
)
target_link_libraries(BaristaWidgets PRIVATE Qt6::Widgets)
set_target_properties(BaristaWidgets PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
