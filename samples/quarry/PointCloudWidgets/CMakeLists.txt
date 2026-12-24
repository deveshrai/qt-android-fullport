cmake_minimum_required(VERSION 3.19)
project(PointCloudWidgets LANGUAGES CXX)

set(QT_NO_PRIVATE_MODULE_WARNING ON) # QRhi is in Qt's private Gui module
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Svg GuiPrivate)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(PointCloudWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    cloud.cpp
    cloud.h
    fileio.cpp
    fileio.h
    kit.cpp
    kit.h
    process.cpp
    process.h
    readouts.cpp
    readouts.h
    resources.qrc
    samples.cpp
    samples.h
    scan.cpp
    scan.h
    scene.cpp
    scene.h
    scenewidget.cpp
    scenewidget.h
    settingslider.cpp
    settingslider.h
)

target_link_libraries(PointCloudWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Svg
        Qt::GuiPrivate
)

# The app on Android: its name, package and icon.
set_target_properties(PointCloudWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Point Cloud Studio Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.pointcloudwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# The meshing is heavy arithmetic: optimized even in a Debug build.
target_compile_options(PointCloudWidgets PRIVATE $<$<CONFIG:Debug>:-O2>)

install(TARGETS PointCloudWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET PointCloudWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
