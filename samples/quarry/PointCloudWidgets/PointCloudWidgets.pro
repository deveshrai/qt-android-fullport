QT += widgets svg gui-private

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    cloud.cpp \
    fileio.cpp \
    kit.cpp \
    main.cpp \
    mainwindow.cpp \
    process.cpp \
    readouts.cpp \
    samples.cpp \
    scan.cpp \
    scene.cpp \
    scenewidget.cpp \
    settingslider.cpp

HEADERS += \
    cloud.h \
    fileio.h \
    kit.h \
    mainwindow.h \
    process.h \
    readouts.h \
    samples.h \
    scan.h \
    scene.h \
    scenewidget.h \
    settingslider.h

FORMS += \
    mainwindow.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Point Cloud Studio Widgets
ANDROID_PACKAGE_NAME = org.quarry.pointcloudwidgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# The meshing is heavy arithmetic: optimized even in a Debug build.
QMAKE_CXXFLAGS_DEBUG += -O2

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
