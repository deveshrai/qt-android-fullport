#!/bin/bash
# Milestone 2: cross-build Qt Creator for android-arm64 against dist/qt (milestone 1).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
QT_VER=6.12.0
NDK="${ANDROID_NDK_ROOT:-$HOME/Library/Android/sdk/ndk/27.3.13750724}"
SDK="${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}"
export PATH="$HOME/Qt/Tools/CMake/CMake.app/Contents/bin:$HOME/Qt/Tools/Ninja:$PATH"
export JAVA_HOME="${JAVA_HOME:-/Applications/Android Studio.app/Contents/jbr/Contents/Home}"

QT="$ROOT/dist/qt/$QT_VER/android_arm64_v8a"
SRC="$ROOT/sources/qtc"
BLD="$ROOT/build/qtc-android"
OUT="$ROOT/dist/qtcreator"

# Plugins that make sense on a tablet building Qt Android apps.
PLUGINS="Core;TextEditor;ProjectExplorer;CppEditor;CMakeProjectManager;QmakeProjectManager"
PLUGINS+=";QtSupport;Android;Debugger;LanguageClient;ClangCodeModel;QmlJSEditor;QmlJSTools"
PLUGINS+=";ResourceEditor;VcsBase;Git;DiffEditor;Terminal;Help;Welcome;ImageViewer;Todo"
PLUGINS+=";GenericProjectManager;CompilationDatabaseProjectManager;Beautifier;Macros"
PLUGINS+=";ExtensionManager;Lua;FakeVim;EmacsKeys;BinEditor;SerialTerminal;Gradle;CodePaster;Designer"

# Apply our Qt Creator patches, unless the sources have changes already: those are the patches, or
# work on them, and patch would put some parts in twice.
if git -C "$SRC" diff --quiet HEAD; then
  for p in "$ROOT"/patches/qtcreator/*.patch; do patch -d "$SRC" -p1 -N -s < "$p"; done
else
  echo "sources/qtc is patched or changed already: left as it is. After getting a newer patch, run" \
       "'git -C sources/qtc reset --hard && git -C sources/qtc clean -fd' first."
fi

"$QT/bin/qt-cmake" -S "$SRC" -B "$BLD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Android \
  -DCMAKE_INSTALL_PREFIX="$OUT" \
  -DANDROID_SDK_ROOT="$SDK" -DANDROID_NDK_ROOT="$NDK" \
  -DQT_HOST_PATH="$HOME/Qt/$QT_VER/macos" \
  -DBUILD_PLUGINS="$PLUGINS" \
  -DCMAKE_MODULE_PATH="$ROOT/branding/quarry" -DSHOW_BUILD_DATE=ON \
  -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" -DCMAKE_MODULE_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
  -DQUARRY_UITEST="${QUARRY_UITEST:-OFF}" \
  -DBUILD_EXECUTABLES="qtcreator;qtcreator_process_stub;sdktool" \
  -DWITH_DOCS=OFF -DBUILD_DEVELOPER_DOCS=OFF -DWITH_TESTS=OFF \
  -DBUILD_DESIGNSTUDIO=OFF -DBUILD_WITH_PCH=OFF \
  -DQTC_USE_INTERNAL_TASKTREE=OFF -DBUILD_EXECUTABLE_CMDBRIDGE=OFF -DWITH_QMLDESIGNER=OFF
cmake --build "$BLD" --parallel -- ${NINJA_ARGS:-}
cmake --install "$BLD"
echo "Qt Creator (android) installed to $OUT"
