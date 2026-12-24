QT += widgets multimedia network svg

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    albumspage.cpp \
    controls.cpp \
    covers.cpp \
    itemviews.cpp \
    kit.cpp \
    library.cpp \
    main.cpp \
    mainwindow.cpp \
    miniplayer.cpp \
    music.cpp \
    nowplaying.cpp \
    podcasts.cpp \
    podcastspage.cpp \
    sample.cpp \
    settingspage.cpp \
    songspage.cpp \
    tags.cpp

HEADERS += \
    albumspage.h \
    controls.h \
    covers.h \
    itemviews.h \
    kit.h \
    library.h \
    mainwindow.h \
    miniplayer.h \
    music.h \
    nowplaying.h \
    podcasts.h \
    podcastspage.h \
    sample.h \
    settingspage.h \
    songspage.h \
    tags.h

FORMS += \
    albumspage.ui \
    mainwindow.ui \
    miniplayer.ui \
    nowplaying.ui \
    podcastspage.ui \
    settingspage.ui \
    songspage.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Music Player Widgets
ANDROID_PACKAGE_NAME = org.quarry.musicplayerwidgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
OPENSSL_PRI = $$(ANDROID_SDK_ROOT)/android_openssl/openssl.pri
android: exists($$OPENSSL_PRI): include($$OPENSSL_PRI)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
