cmake_minimum_required(VERSION 3.21)
project(TimeInvoices VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql PrintSupport)
qt_standard_project_setup()

qt_add_executable(TimeInvoices
    main.cpp
    money.h money.cpp
    store.h store.cpp
    sample.cpp
    invoicepdf.h invoicepdf.cpp
    widgets.h widgets.cpp
    dialogs.h dialogs.cpp
    pages.h dashboardpage.cpp timepage.cpp invoicespage.cpp clientspage.cpp settingspage.cpp
    mainwindow.h mainwindow.cpp
    navbar.h navbar.cpp
)
target_link_libraries(TimeInvoices PRIVATE Qt6::Widgets Qt6::Sql Qt6::PrintSupport)
set_target_properties(TimeInvoices PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
