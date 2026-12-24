cmake_minimum_required(VERSION 3.16)
project(PointCloud VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The 3D view draws with QRhi, which Qt ships with its private Gui headers (the API is
# stable within Qt 6 but tied to the Qt version, which is what this warning is about).
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Svg GuiPrivate ShaderTools)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appPointCloud main.cpp)
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(appPointCloud
    URI PointCloud
    VERSION 1.0
    QML_FILES Main.qml ViewArea.qml Section.qml Button2.qml Segments.qml NumberSlider.qml
              Readouts.qml SectionTabs.qml Theme.qml
    SOURCES cloud.h cloud.cpp process.h process.cpp samples.h samples.cpp fileio.h fileio.cpp
            scene.h scene.cpp sceneview.h sceneview.cpp scan.h scan.cpp
    RESOURCES icons/app-icon.svg
)

# The 3D view's shaders, compiled for every graphics API (qsb, from Qt Shader Tools).
qt_add_shaders(appPointCloud "shaders"
    PREFIX "/"
    FILES shaders/points.vert shaders/points.frag shaders/mesh.vert shaders/mesh.frag
)

# The meshing is heavy arithmetic: optimised even in a Debug build.
target_compile_options(appPointCloud PRIVATE $<$<CONFIG:Debug>:-O2>)
target_link_libraries(appPointCloud PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Svg Qt6::GuiPrivate)
set_target_properties(appPointCloud PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.pointcloud
    QT_ANDROID_APP_NAME "Point Cloud Studio"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
