cmake_minimum_required(VERSION 3.16)
project(NozzleDesigner VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The 3D view draws with QRhi, which Qt ships with its private Gui headers (the API is
# stable within Qt 6 but tied to the Qt version, which is what this warning is about).
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Svg GuiPrivate ShaderTools)
qt_standard_project_setup(REQUIRES 6.9)

qt_add_executable(appNozzleDesigner main.cpp)
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(appNozzleDesigner
    URI NozzleDesigner
    VERSION 1.0
    QML_FILES Main.qml ViewArea.qml Section.qml Button2.qml Segments.qml NumberSlider.qml
              Readouts.qml SectionTabs.qml Theme.qml
    SOURCES nozzle.h nozzle.cpp solid.h solid.cpp designer.h designer.cpp plots.h plots.cpp
            geom.h scene.h scene.cpp sceneview.h sceneview.cpp
    RESOURCES icons/app-icon.svg
)

# The 3D view's shaders, compiled for every graphics API (qsb, from Qt Shader Tools).
qt_add_shaders(appNozzleDesigner "shaders"
    PREFIX "/"
    FILES shaders/points.vert shaders/points.frag shaders/mesh.vert shaders/mesh.frag
)

target_link_libraries(appNozzleDesigner PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Svg Qt6::GuiPrivate)
set_target_properties(appNozzleDesigner PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.nozzledesigner
    QT_ANDROID_APP_NAME "Nozzle Designer"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
