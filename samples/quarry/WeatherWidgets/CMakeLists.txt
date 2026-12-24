cmake_minimum_required(VERSION 3.19)
project(WeatherWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(WeatherWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    airportspage.cpp
    airportspage.h
    alertspage.cpp
    alertspage.h
    charts.cpp
    charts.h
    historypage.cpp
    historypage.h
    kit.cpp
    kit.h
    overviewpage.cpp
    overviewpage.h
    placespane.cpp
    placespane.h
    radarpage.cpp
    radarpage.h
    resources.qrc
    service.cpp
    service.h
    settings.ui
    settingspage.cpp
    settingspage.h
    wx.cpp
    wx.h
)

target_link_libraries(WeatherWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

# The app on Android: its name and icon.
set_target_properties(WeatherWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Weather Widgets"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
if(ANDROID AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    add_android_openssl_libraries(WeatherWidgets)
endif()

install(TARGETS WeatherWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET WeatherWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
