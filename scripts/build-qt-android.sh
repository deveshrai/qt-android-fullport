#!/bin/bash
# Milestone 1: cross-build Qt for android-arm64 from macOS, including the build tools
# (moc, rcc, uic, qmlcachegen, androiddeployqt …) compiled to run ON the device.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
QT_VER=6.12.0
NDK="${ANDROID_NDK_ROOT:-$HOME/Library/Android/sdk/ndk/27.3.13750724}"
SDK="${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}"
HOST_QT="$HOME/Qt/$QT_VER/macos"
export PATH="$HOME/Qt/Tools/CMake/CMake.app/Contents/bin:$HOME/Qt/Tools/Ninja:$PATH"
# Android Gradle needs a JDK on the host too (for the Qt Java parts).
export JAVA_HOME="${JAVA_HOME:-/Applications/Android Studio.app/Contents/jbr/Contents/Home}"

SRC="$ROOT/sources/qt"
BLD="$ROOT/build/qt-android"
OUT="$ROOT/dist/qt/$QT_VER/android_arm64_v8a"
MODULES="qtbase,qttasktree,qtshadertools,qtdeclarative,qtsvg,qttools,qt5compat,qtimageformats,qtmultimedia"

# Apply our Qt patches, each once: the sources keep a list of those they have. (Trying them in
# reverse to find out doesn't work, as later ones change the same lines again.)
APPLIED="$SRC/.quarry-patches"
touch "$APPLIED"
for p in "$ROOT"/patches/qtbase/*.patch; do
  grep -qxF "$(basename "$p")" "$APPLIED" && continue
  patch -d "$SRC" -p1 -N -s < "$p"
  basename "$p" >> "$APPLIED"
done

mkdir -p "$BLD" && cd "$BLD"
"$SRC/configure" \
  -prefix "$OUT" \
  -platform android-clang \
  -android-ndk "$NDK" -android-sdk "$SDK" \
  -android-abis arm64-v8a \
  -qt-host-path "$HOST_QT" \
  -submodules "$MODULES" -skip qtquick3d,qtquicktimeline,qtactiveqt \
  -release -no-warnings-are-errors \
  -openssl-runtime \
  -nomake tests -nomake examples \
  -- -DOPENSSL_ROOT_DIR="$ROOT/dist/openssl" -DOPENSSL_INCLUDE_DIR="$ROOT/dist/openssl/include" \
     -DFEATURE_openssl=ON -DFEATURE_openssl_runtime=ON -DFEATURE_ssl=ON \
     -DQT_FORCE_BUILD_TOOLS=ON -DQT_ALLOW_DOWNLOAD=ON -DQT_ANDROID_NATIVE_APPS=qmlls -DFEATURE_androiddeployqt=ON \
     -DFEATURE_designer=ON -DFEATURE_assistant=ON -DFEATURE_linguist=ON \
     -DFEATURE_ffmpeg=OFF -DQT_DEFAULT_MEDIA_BACKEND=android  # Qt Multimedia on Android's own media player, no FFmpeg
cmake --build . --parallel
cmake --install .
echo "Qt for Android installed to $OUT"
