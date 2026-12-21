#!/data/data/io.qtide/files/usr/bin/bash
# Build one Qt example on the device with QtIDE's toolchain (run inside the app's environment,
# e.g. via scripts/qtide-shell.sh). Prints one result line:
#   RESULT <name> <OK|SKIP|CONFIGURE_FAIL|BUILD_FAIL> <seconds> <apk-or-reason>
# Usage: build-sample.sh <name> <source-dir> <build-root>
set -uo pipefail
NAME="$1"; SRC="$2"; ROOT="$3"
B="$ROOT/build/$NAME"; LOG="$ROOT/logs/$NAME.log"
mkdir -p "$B" "$ROOT/logs" "$ROOT/apks"
start=$(date +%s)
result() { echo "RESULT $NAME $1 $(( $(date +%s) - start )) $2"; exit 0; }

KS="$HOME/.android/qtide-samples.keystore"
if [ ! -f "$KS" ]; then
  mkdir -p "$HOME/.android"
  keytool -genkeypair -keystore "$KS" -storepass android -keypass android -alias samples \
    -dname "CN=QtIDE samples" -keyalg RSA -validity 10000 >/dev/null 2>&1
fi

{
  echo "== configure"
  cmake -S "$SRC" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$QT_ANDROID/lib/cmake/Qt6/qt.toolchain.cmake" \
    -DQT_HOST_PATH="$QT_ANDROID" -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
    -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
    -DQT_USE_TARGET_ANDROID_BUILD_DIR=ON \
    -DQT_CHAINLOAD_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake"
} > "$LOG" 2>&1
if [ $? -ne 0 ]; then
  # A missing Qt module is a "not shipped" skip, not a failure of the toolchain.
  missing=$(grep -oE 'Failed to find required Qt component "[A-Za-z0-9]+"|Could not find a package configuration file provided by "Qt6[A-Za-z0-9]+"' "$LOG" | head -1 | grep -oE '"[^"]+"' | tr -d '"')
  [ -n "$missing" ] && result SKIP "needs:$missing"
  grep -qiE 'requires? (a )?(desktop|DBus|X11|Wayland)|not supported on Android|cannot be built on Android|NOT ANDROID|Platform is not supported' "$LOG" && result SKIP "not-for-android"
  result CONFIGURE_FAIL "$LOG"
fi

echo "== build" >> "$LOG"
if ! cmake --build "$B" -j"${JOBS:-4}" >> "$LOG" 2>&1; then
  # Optional Qt features that standard Qt builds leave off are skips, not toolchain failures.
  grep -q "'QSctpSocket' file not found" "$LOG" && result SKIP "qt-feature:sctp"
  # Direct3D / Metal examples (Qt adds them only for WIN32 / APPLE).
  grep -qE "'(d3d11|d3d12|Metal/Metal)\.h' file not found|'QtCore/qt_windows.h' file not found" "$LOG" && result SKIP "not-for-android"
  # Examples that fail the same way against the official Qt 6.12.0 SDK on desktop.
  grep -q "no matching constructor for initialization of 'QQmlSA::FixSuggestion'" "$LOG" && result SKIP "upstream:example-outdated"
  result BUILD_FAIL "$LOG"
fi

apks=$(find "$B" -path '*outputs/apk/release/*-unsigned.apk' | sort)
[ -n "$apks" ] || { grep -q 'qt_add_executable\|qt_add_qml_module' "$SRC/CMakeLists.txt" || result SKIP "no-app"; result BUILD_FAIL "no apk produced"; }
out=""
for apk in $apks; do
  dir=$(basename "$(cd "$(dirname "$apk")/../../../.." && pwd)")   # android-build[-<target>]
  app=${dir#android-build}; app=${app#-}
  dst="$ROOT/apks/$NAME${app:+-$app}.apk"
  zipalign -f -p 4 "$apk" "$B/aligned.apk" >> "$LOG" 2>&1 &&
  "$ANDROID_SDK_ROOT/build-tools/37.0.0/apksigner" sign --ks "$KS" --ks-pass pass:android --out "$dst" "$B/aligned.apk" >> "$LOG" 2>&1 ||
    result BUILD_FAIL "signing failed"
  out="$out${out:+,}$dst"
done
rm -rf "$B"   # keep device storage in check; logs and APKs stay
result OK "$out"
