cmake_minimum_required(VERSION 3.21)
project(Weather VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appWeather main.cpp)

# Before qt_add_qml_module, or Wx isn't a singleton.
set_source_files_properties(Wx.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appWeather
    URI Weather
    VERSION 1.0
    QML_FILES
        Main.qml
        Wx.qml
        api.js
        Panel.qml
        Sparkline.qml
        OverviewPage.qml
        AlertsPage.qml
        RadarPage.qml
        AirportsPage.qml
        HistoryPage.qml
        SettingsPage.qml
)

target_link_libraries(appWeather PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network)
set_target_properties(appWeather PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_APP_NAME "Weather"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# Android: HTTPS needs OpenSSL in the package. Qt Creator's Android settings can download
# the prebuilt libraries (android_openssl); they are picked up from there when present.
if(ANDROID)
    if(DEFINED ANDROID_SDK_ROOT AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
        include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
        add_android_openssl_libraries(appWeather)
    endif()
endif()
