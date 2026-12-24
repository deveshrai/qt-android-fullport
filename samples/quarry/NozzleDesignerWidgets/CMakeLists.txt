cmake_minimum_required(VERSION 3.19)
project(NozzleDesignerWidgets LANGUAGES CXX)

set(QT_NO_PRIVATE_MODULE_WARNING ON) # QRhi is in Qt's private Gui module
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Svg GuiPrivate)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(NozzleDesignerWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    designer.cpp
    designer.h
    geom.h
    kit.cpp
    kit.h
    nozzle.cpp
    nozzle.h
    plots.cpp
    plots.h
    readouts.cpp
    readouts.h
    resources.qrc
    scene.cpp
    scene.h
    scenewidget.cpp
    scenewidget.h
    settingslider.cpp
    settingslider.h
    solid.cpp
    solid.h
)

target_link_libraries(NozzleDesignerWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Svg
        Qt::GuiPrivate
)

# The app on Android: its name, package and icon.
set_target_properties(NozzleDesignerWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Nozzle Designer Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.nozzledesignerwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS NozzleDesignerWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET NozzleDesignerWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
