QT += widgets gui-private

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    calculator.cpp \
    expr.cpp \
    graph.cpp \
    graphwidget.cpp \
    kit.cpp \
    main.cpp \
    mainwindow.cpp \
    surface.cpp \
    surfacewidget.cpp

HEADERS += \
    calculator.h \
    expr.h \
    graph.h \
    graphwidget.h \
    kit.h \
    mainwindow.h \
    surface.h \
    surfacewidget.h

FORMS += \
    mainwindow.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Graphing Calculator Widgets
ANDROID_PACKAGE_NAME = org.quarry.graphingcalculatorwidgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
