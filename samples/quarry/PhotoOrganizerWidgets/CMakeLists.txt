cmake_minimum_required(VERSION 3.19)
project(PhotoOrganizerWidgets LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Svg)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON) # forms include the headers of promoted widgets

qt_add_executable(PhotoOrganizerWidgets
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    albumpicker.cpp
    albumpicker.h
    albumpicker.ui
    albumspage.cpp
    albumspage.h
    albumspage.ui
    duplicatespage.cpp
    duplicatespage.h
    duplicatespage.ui
    exif.cpp
    exif.h
    kit.cpp
    kit.h
    library.cpp
    library.h
    librarypage.cpp
    librarypage.h
    librarypage.ui
    photoview.cpp
    photoview.h
    photoviews.cpp
    photoviews.h
    resources.qrc
    sample.cpp
    sample.h
    settingspage.cpp
    settingspage.h
    settingspage.ui
    thumbs.cpp
    thumbs.h
    viewer.cpp
    viewer.h
    viewer.ui
)

target_link_libraries(PhotoOrganizerWidgets
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Svg
)

# The app on Android: its name, package and icon.
set_target_properties(PhotoOrganizerWidgets PROPERTIES
    QT_ANDROID_APP_NAME "Photo Organizer Widgets"
    QT_ANDROID_PACKAGE_NAME org.quarry.photoorganizerwidgets
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

install(TARGETS PhotoOrganizerWidgets
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET PhotoOrganizerWidgets
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
