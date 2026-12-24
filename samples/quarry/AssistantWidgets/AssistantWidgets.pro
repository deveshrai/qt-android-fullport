QT += widgets network sql svg

CONFIG += c++20

INCLUDEPATH += . # forms include the headers of promoted widgets

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    agent.cpp \
    assistant.cpp \
    chatpage.cpp \
    composer.cpp \
    kit.cpp \
    llm.cpp \
    main.cpp \
    mainwindow.cpp \
    mcp.cpp \
    messageview.cpp \
    modelcard.cpp \
    modelpage.cpp \
    net.cpp \
    projectpage.cpp \
    sessionspage.cpp \
    store.cpp \
    tools.cpp \
    toolspage.cpp

HEADERS += \
    agent.h \
    assistant.h \
    chatpage.h \
    composer.h \
    kit.h \
    llm.h \
    mainwindow.h \
    mcp.h \
    messageview.h \
    modelcard.h \
    modelpage.h \
    net.h \
    projectpage.h \
    sessionspage.h \
    store.h \
    tools.h \
    toolspage.h

FORMS += \
    chatpage.ui \
    mainwindow.ui \
    modelcard.ui \
    modelpage.ui \
    projectpage.ui \
    sessionspage.ui \
    toolspage.ui

RESOURCES += \
    resources.qrc

# The app on Android: its name, package and icon.
ANDROID_APP_NAME = Assistant Widgets
ANDROID_PACKAGE_NAME = org.quarry.assistantwidgets
ANDROID_APP_ICON = @drawable/quarry_app_icon
ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

include(3rdparty/llama.pri)

# HTTPS on Android needs OpenSSL in the app's package. Quarry adds its own; elsewhere Qt Creator
# downloads it (Preferences > Devices > Android).
OPENSSL_PRI = $$(ANDROID_SDK_ROOT)/android_openssl/openssl.pri
android: exists($$OPENSSL_PRI): include($$OPENSSL_PRI)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
