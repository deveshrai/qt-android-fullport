cmake_minimum_required(VERSION 3.19)
project(GraphingCalculatorWidgets LANGUAGES CXX)

set(QT_NO_PRIVATE_MODULE_WARNING ON) # QRhi is in Qt's private Gui module
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets GuiPrivate)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(GraphingCalculatorWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    calculator.cpp
    calculator.h
    expr.cpp
    expr.h
    graph.cpp
    graph.h
    graphwidget.cpp
    graphwidget.h
    kit.cpp
    kit.h
    resources.qrc
    surface.cpp
    surface.h
    surfacewidget.cpp
    surfacewidget.h
)

target_link_libraries(GraphingCalculatorWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::GuiPrivate
)

# The app on Android: its name, package and icon.
set_target_properties(GraphingCalculatorWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Graphing Calculator Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.graphingcalculatorwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS GraphingCalculatorWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET GraphingCalculatorWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
