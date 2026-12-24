cmake_minimum_required(VERSION 3.19)
project(MusicPlayerWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Multimedia Network Svg)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(MusicPlayerWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    albumspage.cpp
    albumspage.h
    albumspage.ui
    controls.cpp
    controls.h
    covers.cpp
    covers.h
    itemviews.cpp
    itemviews.h
    kit.cpp
    kit.h
    library.cpp
    library.h
    miniplayer.cpp
    miniplayer.h
    miniplayer.ui
    music.cpp
    music.h
    nowplaying.cpp
    nowplaying.h
    nowplaying.ui
    podcasts.cpp
    podcasts.h
    podcastspage.cpp
    podcastspage.h
    podcastspage.ui
    resources.qrc
    sample.cpp
    sample.h
    settingspage.cpp
    settingspage.h
    settingspage.ui
    songspage.cpp
    songspage.h
    songspage.ui
    tags.cpp
    tags.h
)

target_link_libraries(MusicPlayerWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Multimedia
        Qt::Network
        Qt::Svg
)

# The app on Android: its name, package and icon.
set_target_properties(MusicPlayerWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Music Player Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.musicplayerwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
if(ANDROID AND EXISTS "${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    include("${ANDROID_SDK_ROOT}/android_openssl/android_openssl.cmake")
    add_android_openssl_libraries(MusicPlayerWidgets)
endif()

install(TARGETS MusicPlayerWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET MusicPlayerWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
