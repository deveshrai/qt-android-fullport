cmake_minimum_required(VERSION 3.19)
project(ManualSamples LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(ManualSamples
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    resources.qrc
    samples.cpp
    samples.h
    snippets.cpp
    snippets.h
)

target_link_libraries(ManualSamples
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
)

# The app on Android: its name, package and icon.
set_target_properties(ManualSamples PROPERTIES
    QT_ANDROID_APP_NAME "Manual Samples"
    QT_ANDROID_PACKAGE_NAME org.quarry.manualsamples
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS ManualSamples
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ManualSamples
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
