QT += widgets sql

CONFIG += c++17

TARGET = ExpenseTracker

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

