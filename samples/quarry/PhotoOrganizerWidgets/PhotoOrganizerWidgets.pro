QT += widgets svg

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    albumpicker.cpp \
    albumspage.cpp \
    duplicatespage.cpp \
    exif.cpp \
    kit.cpp \
    library.cpp \
    librarypage.cpp \
    main.cpp \
    mainwindow.cpp \
    photoview.cpp \
    photoviews.cpp \
    sample.cpp \
    settingspage.cpp \
    thumbs.cpp \
    viewer.cpp

HEADERS += \
    albumpicker.h \
    albumspage.h \
    duplicatespage.h \
    exif.h \
    kit.h \
    library.h \
    librarypage.h \
    mainwindow.h \
    photoview.h \
    photoviews.h \
    sample.h \
    settingspage.h \
    thumbs.h \
    viewer.h

FORMS += \
    albumpicker.ui \
    albumspage.ui \
    duplicatespage.ui \
    librarypage.ui \
    mainwindow.ui \
    settingspage.ui \
    viewer.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Photo Organizer Widgets
ANDROID_PACKAGE_NAME = org.quarry.photoorganizerwidgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
