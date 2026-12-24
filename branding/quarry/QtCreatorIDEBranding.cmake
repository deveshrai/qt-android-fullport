# Quarry's name, version and logo, in place of Qt Creator's cmake/QtCreatorIDEBranding.cmake
# (scripts/build-qtcreator-android.sh puts this folder first in CMAKE_MODULE_PATH).
#
# Quarry is a changed Qt Creator, so it goes by its own name: the GPL covers the code, not The
# Qt Company's trademarks. The identifiers below the name stay as they are, because settings,
# plugins and session files are found by them.
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../VERSION" QUARRY_VERSION LIMIT_COUNT 1)

set(IDE_VERSION "20.0.2")                             # Qt Creator's version: plugins check it
set(IDE_VERSION_COMPAT "20.0.0")
set(IDE_VERSION_DISPLAY "${QUARRY_VERSION}")

set(IDE_SETTINGSVARIANT "QtProject")
set(IDE_DISPLAY_NAME "Quarry")
set(IDE_ID "qtcreator")
set(IDE_CASED_ID "QtCreator")
set(IDE_BUNDLE_IDENTIFIER "org.qt-project.${IDE_ID}")
set(IDE_APP_ID "org.qt-project.${IDE_ID}")            # names Linux desktop files; unused here
set(IDE_PUBLISHER "Quarry contributors")
set(IDE_AUTHOR "The Qt Company Ltd. and other contributors")
set(IDE_COPYRIGHT "Copyright (C) 2026 Quarry contributors. Copyright (C) ${IDE_AUTHOR}.")

set(PROJECT_USER_FILE_EXTENSION .user)
set(IDE_DOC_FILE "qtcreator/qtcreator.qdocconf")
set(IDE_DOC_FILE_ONLINE "qtcreator/qtcreator-online.qdocconf")

set(IDE_ICON_PATH "")
set(IDE_LOGO_PATH "${CMAKE_CURRENT_LIST_DIR}")
