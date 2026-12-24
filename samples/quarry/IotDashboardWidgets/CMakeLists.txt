cmake_minimum_required(VERSION 3.21)
project(IotDashboardWidgets VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup(REQUIRES 6.5)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # the forms include kit.h and swatches.h

qt_add_executable(IotDashboardWidgets
    main.cpp
    alertspage.h alertspage.cpp
    dashboardpage.h dashboardpage.cpp
    demohome.h demohome.cpp
    explorerpage.h explorerpage.cpp
    hub.h hub.cpp
    mqttclient.h mqttclient.cpp
    settingspage.h settingspage.cpp settings.ui
    swatches.h swatches.cpp
    tiledialog.h tiledialog.cpp tile.ui
    tileview.h tileview.cpp
    window.h window.cpp
    kit.h kit.cpp
)
target_link_libraries(IotDashboardWidgets PRIVATE Qt6::Widgets Qt6::Network)
set_target_properties(IotDashboardWidgets PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
