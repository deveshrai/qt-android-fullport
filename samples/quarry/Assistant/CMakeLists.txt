cmake_minimum_required(VERSION 3.21)
project(Assistant VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network Sql)
qt_standard_project_setup(REQUIRES 6.8)

# llama.cpp (3rdparty/llama.cpp, MIT): runs the models in the app, on the CPU.
add_subdirectory(3rdparty/llama.cpp EXCLUDE_FROM_ALL)

set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_executable(appAssistant main.cpp)
qt_add_qml_module(appAssistant
    URI Assistant
    VERSION 1.0
    QML_FILES Main.qml Theme.qml ChatView.qml MessageView.qml Sessions.qml Panel.qml NavBar.qml SectionTabs.qml
              Segments.qml PillButton.qml Toggle.qml Field.qml Heading.qml Icon.qml
    SOURCES assistant.h assistant.cpp agent.h agent.cpp llm.h llm.cpp tools.h tools.cpp mcp.h mcp.cpp
            net.h net.cpp store.h store.cpp
    RESOURCES icons/app-icon.svg icons/arrow-up.svg icons/corner-down-right.svg icons/folder-code.svg
              icons/folder-open.svg icons/plug.svg icons/plus.svg icons/sparkles.svg icons/square-pen.svg icons/square.svg
)
target_link_libraries(appAssistant PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Sql llama)
set_target_properties(appAssistant PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.assistant
    QT_ANDROID_APP_NAME "Assistant"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
