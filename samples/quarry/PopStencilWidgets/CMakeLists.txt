cmake_minimum_required(VERSION 3.19)
project(PopStencilWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(PopStencilWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    kit.cpp
    kit.h
    pop.cpp
    pop.h
    preview.cpp
    preview.h
    resources.qrc
    segmenter.cpp
    segmenter.h
    studio.cpp
    studio.h
    trace.cpp
    trace.h
)

target_link_libraries(PopStencilWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

# The app on Android: its name, package and icon.
set_target_properties(PopStencilWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Pop Stencil Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.popstencilwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# ggml, the tensor library of llama.cpp (3rdparty/ggml, MIT): runs the subject finder on the
# CPU. Only its CPU backend is built, without OpenMP, so it builds the same everywhere.
enable_language(C)
set(GGML_METAL OFF CACHE BOOL "" FORCE)
set(GGML_BLAS OFF CACHE BOOL "" FORCE)
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
set(GGML_CCACHE OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GGML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF)
add_subdirectory(3rdparty/ggml EXCLUDE_FROM_ALL)
# Always optimized: unoptimized, the subject takes many seconds to find.
foreach(t ggml ggml-base ggml-cpu)
    target_compile_options(${t} PRIVATE $<$<CONFIG:Debug>:-O3>)
endforeach()
target_link_libraries(PopStencilWidgets PRIVATE ggml)

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
if(ANDROID AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    add_android_openssl_libraries(PopStencilWidgets)
endif()

install(TARGETS PopStencilWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET PopStencilWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
