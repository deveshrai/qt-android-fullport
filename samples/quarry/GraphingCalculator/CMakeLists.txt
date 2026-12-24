cmake_minimum_required(VERSION 3.16)

project(GraphingCalculator VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The 3D surface draws with QRhi, which Qt ships with its private Gui headers (the API is
# stable within Qt 6 but tied to the Qt version, which is what this warning is about).
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS Quick GuiPrivate ShaderTools)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appGraphingCalculator
    main.cpp
)

qt_add_qml_module(appGraphingCalculator
    URI GraphingCalculator
    VERSION 1.0
    QML_FILES
        Main.qml
        Card.qml
        FnField.qml
        Key.qml
        Segmented.qml
    SOURCES
        expr.h expr.cpp
        calculator.h calculator.cpp
        graph.h graph.cpp
        plotitem.h plotitem.cpp
        surface.h surface.cpp
        surfaceview.h surfaceview.cpp
    RESOURCES
        icons/app-icon.svg
)

# The 3D surface's shaders, compiled for every graphics API (qsb, from Qt Shader Tools).
qt_add_shaders(appGraphingCalculator "shaders"
    PREFIX "/"
    FILES
        shaders/surface.vert
        shaders/surface.frag
)

set_target_properties(appGraphingCalculator PROPERTIES
    QT_ANDROID_PACKAGE_NAME org.quarry.graphingcalculator
    QT_ANDROID_APP_NAME "Graphing Calculator"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

target_link_libraries(appGraphingCalculator
    PRIVATE Qt6::Quick Qt6::GuiPrivate # GuiPrivate: the QRhi API, for the 3D surface
)

include(GNUInstallDirs)
install(TARGETS appGraphingCalculator
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
