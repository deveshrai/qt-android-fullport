cmake_minimum_required(VERSION 3.19)
project(TimeInvoices LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql PrintSupport)

qt_standard_project_setup()
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(TimeInvoices
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    clientspage.cpp
    dashboardpage.cpp
    dialogs.cpp
    dialogs.h
    invoicepdf.cpp
    invoicepdf.h
    invoicespage.cpp
    money.cpp
    money.h
    navbar.cpp
    navbar.h
    pages.h
    sample.cpp
    settingspage.cpp
    store.cpp
    store.h
    timepage.cpp
    widgets.cpp
    widgets.h
)

target_link_libraries(TimeInvoices
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
        Qt::PrintSupport
)

# The app on Android: its name and icon.
set_target_properties(TimeInvoices PROPERTIES
    QT_ANDROID_APP_NAME "Time and Invoices"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS TimeInvoices
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET TimeInvoices
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
