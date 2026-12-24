cmake_minimum_required(VERSION 3.19)
project(AssistantWidgets LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network Sql Svg)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(AssistantWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    agent.cpp
    agent.h
    assistant.cpp
    assistant.h
    chatpage.cpp
    chatpage.h
    chatpage.ui
    composer.cpp
    composer.h
    kit.cpp
    kit.h
    llm.cpp
    llm.h
    mcp.cpp
    mcp.h
    messageview.cpp
    messageview.h
    modelcard.cpp
    modelcard.h
    modelcard.ui
    modelpage.cpp
    modelpage.h
    modelpage.ui
    net.cpp
    net.h
    projectpage.cpp
    projectpage.h
    projectpage.ui
    resources.qrc
    sessionspage.cpp
    sessionspage.h
    sessionspage.ui
    store.cpp
    store.h
    tools.cpp
    tools.h
    toolspage.cpp
    toolspage.h
    toolspage.ui
)

target_link_libraries(AssistantWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
        Qt::Sql
        Qt::Svg
)

# The app on Android: its name, package and icon.
set_target_properties(AssistantWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Assistant Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.assistantwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# llama.cpp (3rdparty/llama.cpp, MIT): runs the models in the app, on the CPU.
enable_language(C)
add_subdirectory(3rdparty/llama.cpp EXCLUDE_FROM_ALL)
target_link_libraries(AssistantWidgets PRIVATE llama)

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
if(ANDROID AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    add_android_openssl_libraries(AssistantWidgets)
endif()

install(TARGETS AssistantWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET AssistantWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
