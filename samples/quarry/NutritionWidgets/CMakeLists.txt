cmake_minimum_required(VERSION 3.19)
project(NutritionWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(NutritionWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    ai.ui
    charts.cpp
    charts.h
    factslabel.cpp
    factslabel.h
    foodspage.cpp
    foodspage.h
    goals.ui
    goalspage.cpp
    goalspage.h
    historypage.cpp
    historypage.h
    kit.cpp
    kit.h
    nutrition.cpp
    nutrition.h
    planpage.cpp
    planpage.h
    resources.qrc
    todaypage.cpp
    todaypage.h
)

target_link_libraries(NutritionWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

# The app on Android: its name and icon.
set_target_properties(NutritionWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Nutrition Widgets"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
if(ANDROID AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    add_android_openssl_libraries(NutritionWidgets)
endif()

install(TARGETS NutritionWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET NutritionWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
