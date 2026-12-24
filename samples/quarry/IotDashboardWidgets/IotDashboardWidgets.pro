QT += widgets network

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    alertspage.cpp \
    dashboardpage.cpp \
    demohome.cpp \
    explorerpage.cpp \
    hub.cpp \
    kit.cpp \
    main.cpp \
    mainwindow.cpp \
    mqttclient.cpp \
    settingspage.cpp \
    swatches.cpp \
    tiledialog.cpp \
    tileview.cpp

HEADERS += \
    alertspage.h \
    dashboardpage.h \
    demohome.h \
    explorerpage.h \
    hub.h \
    kit.h \
    mainwindow.h \
    mqttclient.h \
    settingspage.h \
    swatches.h \
    tiledialog.h \
    tileview.h

FORMS += \
    mainwindow.ui \
    settings.ui \
    tile.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name and icon.
ANDROID_APP_NAME = IoT Dashboard Widgets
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
