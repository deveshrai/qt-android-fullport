cmake_minimum_required(VERSION 3.19)
project(ExpenseTracker LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql)

qt_standard_project_setup()
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(ExpenseTracker
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    charts.cpp
    charts.h
    money.cpp
    money.h
    navbar.cpp
    navbar.h
    store.cpp
    store.h
    transactiondialog.cpp
    transactiondialog.h
    transactiondialog.ui
)

target_link_libraries(ExpenseTracker
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
)

# The app on Android: its name and icon.
set_target_properties(ExpenseTracker PROPERTIES
    QT_ANDROID_APP_NAME "Expense Tracker"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS ExpenseTracker
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ExpenseTracker
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
