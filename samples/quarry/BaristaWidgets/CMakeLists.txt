cmake_minimum_required(VERSION 3.19)
project(BaristaWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(BaristaWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    coffee.cpp
    coffee.h
    cup.cpp
    cup.h
    drinktile.cpp
    drinktile.h
    kit.cpp
    kit.h
    machine.cpp
    machine.h
    resources.qrc
)

target_link_libraries(BaristaWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
)

# The app on Android: its name and icon.
set_target_properties(BaristaWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Barista Widgets"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS BaristaWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET BaristaWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
