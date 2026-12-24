cmake_minimum_required(VERSION 3.21)
project(MusicPlayer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Multimedia Network)
qt_standard_project_setup(REQUIRES 6.8)

set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_executable(appMusicPlayer main.cpp)
qt_add_qml_module(appMusicPlayer
    URI MusicPlayer
    VERSION 1.0
    QML_FILES Main.qml Theme.qml AlbumsPage.qml SongsPage.qml PodcastsPage.qml SettingsPage.qml MiniPlayer.qml
              NowPlaying.qml PageHeader.qml TrackRow.qml EpisodeRow.qml Cover.qml SeekBar.qml RoundButton2.qml
              PillButton.qml Icon.qml NavBar.qml
    SOURCES music.h music.cpp library.h library.cpp podcasts.h podcasts.cpp tags.h tags.cpp sample.h sample.cpp
    RESOURCES icons/arrow-left.svg icons/chevron-down.svg icons/disc-3.svg icons/download.svg icons/folder-open.svg
              icons/list-music.svg icons/moon.svg icons/music.svg icons/pause.svg icons/play.svg icons/pause-dark.svg
              icons/play-dark.svg icons/plus.svg icons/podcast.svg icons/refresh-cw.svg icons/repeat-1.svg icons/repeat.svg
              icons/rotate-ccw.svg icons/rotate-cw.svg icons/settings.svg icons/shuffle.svg icons/skip-back.svg
              icons/skip-forward.svg icons/sparkles.svg icons/trash-2.svg icons/volume-2.svg icons/x.svg
)
target_link_libraries(appMusicPlayer PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Network)
set_target_properties(appMusicPlayer PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.musicplayer
    QT_ANDROID_APP_NAME "Music Player"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
