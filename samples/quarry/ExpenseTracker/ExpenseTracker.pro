QT += widgets sql

CONFIG += c++17

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    charts.cpp \
    main.cpp \
    mainwindow.cpp \
    money.cpp \
    navbar.cpp \
    store.cpp \
    transactiondialog.cpp

HEADERS += \
    charts.h \
    mainwindow.h \
    money.h \
    navbar.h \
    store.h \
    transactiondialog.h

FORMS += \
    mainwindow.ui \
    transactiondialog.ui

# The app on Android: its name and icon.
ANDROID_APP_NAME = Expense Tracker
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
