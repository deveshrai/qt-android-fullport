QT += widgets

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    boardpage.cpp \
    boardspage.cpp \
    cardlist.cpp \
    cardpanel.cpp \
    kanbancolumn.cpp \
    kit.cpp \
    main.cpp \
    mainwindow.cpp \
    settingspage.cpp \
    store.cpp \
    workpage.cpp

HEADERS += \
    boardpage.h \
    boardspage.h \
    cardlist.h \
    cardpanel.h \
    kanbancolumn.h \
    kit.h \
    mainwindow.h \
    settingspage.h \
    store.h \
    workpage.h

FORMS += \
    cardpanel.ui \
    column.ui \
    mainwindow.ui \
    newboard.ui \
    settings.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name and icon.
ANDROID_APP_NAME = Team Kanban Widgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
