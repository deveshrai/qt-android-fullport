cmake_minimum_required(VERSION 3.21)
project(WeatherWidgets VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup(REQUIRES 6.5)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # the form includes kit.h

qt_add_executable(WeatherWidgets
    main.cpp
    airportspage.h airportspage.cpp
    alertspage.h alertspage.cpp
    charts.h charts.cpp
    historypage.h historypage.cpp
    overviewpage.h overviewpage.cpp
    placespane.h placespane.cpp
    radarpage.h radarpage.cpp
    service.h service.cpp
    settingspage.h settingspage.cpp settings.ui
    window.h window.cpp
    wx.h wx.cpp
    kit.h kit.cpp
)
target_link_libraries(WeatherWidgets PRIVATE Qt6::Widgets Qt6::Network)
set_target_properties(WeatherWidgets PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)

# Android: HTTPS needs OpenSSL in the package. Qt Creator's Android settings can download
# the prebuilt libraries (android_openssl); they are picked up from there when present.
if(ANDROID)
    if(DEFINED ANDROID_SDK_ROOT AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
        include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
        add_android_openssl_libraries(WeatherWidgets)
    endif()
endif()
