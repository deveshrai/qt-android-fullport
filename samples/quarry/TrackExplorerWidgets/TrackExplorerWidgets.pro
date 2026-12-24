QT += widgets network gui-private

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    activitylist.cpp \
    kit.cpp \
    library.cpp \
    main.cpp \
    mainwindow.cpp \
    mappage.cpp \
    mapview.cpp \
    profileview.cpp \
    scene.cpp \
    scenewidget.cpp \
    settingspage.cpp \
    terrain.cpp \
    terrainpage.cpp \
    tiles.cpp \
    track.cpp

HEADERS += \
    activitylist.h \
    kit.h \
    library.h \
    mainwindow.h \
    mappage.h \
    mapview.h \
    profileview.h \
    scene.h \
    scenewidget.h \
    settingspage.h \
    terrain.h \
    terrainpage.h \
    tiles.h \
    track.h

FORMS += \
    activitylist.ui \
    mainwindow.ui \
    mappage.ui \
    settingspage.ui \
    terrainpage.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Track Explorer Widgets
ANDROID_PACKAGE_NAME = org.quarry.trackexplorerwidgets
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
