cmake_minimum_required(VERSION 3.19)
project(StockDashboardWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(StockDashboardWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    kit.cpp
    kit.h
    pricechart.cpp
    pricechart.h
    resources.qrc
    stockdata.cpp
    stockdata.h
    watchlist.cpp
    watchlist.h
)

target_link_libraries(StockDashboardWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

install(TARGETS StockDashboardWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET StockDashboardWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
