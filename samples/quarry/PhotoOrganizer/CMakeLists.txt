cmake_minimum_required(VERSION 3.16)
project(PhotoOrganizer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Svg)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appPhotoOrganizer main.cpp)
qt_add_qml_module(appPhotoOrganizer
    URI PhotoOrganizer
    VERSION 1.0
    QML_FILES Main.qml NavBar.qml ActionButton.qml Icon.qml LibraryPage.qml AlbumsPage.qml
              DuplicatesPage.qml SettingsPage.qml Viewer.qml AlbumPicker.qml
    SOURCES exif.h exif.cpp sample.h sample.cpp library.h library.cpp thumbs.h thumbs.cpp icons.h icons.cpp
    RESOURCES
        icons/app-icon.svg icons/arrow-left.svg icons/book-image.svg icons/check.svg
        icons/chevron-left.svg icons/chevron-right.svg icons/copy.svg icons/download.svg
        icons/external-link.svg icons/folder-open.svg icons/folder-plus.svg icons/heart.svg
        icons/images.svg icons/info.svg icons/plus.svg icons/refresh-cw.svg icons/rotate-cw.svg
        icons/search-check.svg icons/settings.svg icons/sparkles.svg icons/square-check.svg
        icons/trash-2.svg icons/x.svg
)
target_link_libraries(appPhotoOrganizer PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Svg)
set_target_properties(appPhotoOrganizer PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.photoorganizer
    QT_ANDROID_APP_NAME "Photo Organizer"
    QT_ANDROID_APP_ICON "@drawable/quarry_app_icon"
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)
