cmake_minimum_required(VERSION 3.21)
project(PopStencil VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.8)

# ggml, the tensor library of llama.cpp (3rdparty/ggml, MIT): runs the subject finder on
# the CPU. Only its CPU backend is built, without OpenMP, so it builds the same everywhere.
set(GGML_METAL OFF CACHE BOOL "" FORCE)
set(GGML_BLAS OFF CACHE BOOL "" FORCE)
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
set(GGML_CCACHE OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF)
add_subdirectory(3rdparty/ggml EXCLUDE_FROM_ALL)
# ggml is always built optimised: unoptimised, the subject takes many seconds to find.
foreach(t ggml ggml-base ggml-cpu)
    target_compile_options(${t} PRIVATE $<$<CONFIG:Debug>:-O3>)
endforeach()

qt_add_executable(appPopStencil main.cpp)
qt_add_qml_module(appPopStencil
    URI PopStencil
    VERSION 1.0
    QML_FILES Main.qml Controls.qml Preview.qml Logo.qml PopButton.qml Segmented.qml
              SectionTabs.qml PaletteChip.qml PopSlider.qml PopToggle.qml
    SOURCES studio.h studio.cpp segmenter.h segmenter.cpp pop.h pop.cpp trace.h trace.cpp
    RESOURCES sample/flower.jpg
)
target_link_libraries(appPopStencil PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network ggml)
set_target_properties(appPopStencil PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.popstencil
    QT_ANDROID_APP_NAME "Pop Stencil"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
