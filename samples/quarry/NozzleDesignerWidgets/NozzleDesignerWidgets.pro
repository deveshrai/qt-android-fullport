QT += widgets svg gui-private

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    designer.cpp \
    kit.cpp \
    main.cpp \
    mainwindow.cpp \
    nozzle.cpp \
    plots.cpp \
    readouts.cpp \
    scene.cpp \
    scenewidget.cpp \
    settingslider.cpp \
    solid.cpp

HEADERS += \
    designer.h \
    geom.h \
    kit.h \
    mainwindow.h \
    nozzle.h \
    plots.h \
    readouts.h \
    scene.h \
    scenewidget.h \
    settingslider.h \
    solid.h

FORMS += \
    mainwindow.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Nozzle Designer Widgets
ANDROID_PACKAGE_NAME = org.quarry.nozzledesignerwidgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
