#!/bin/bash
# Assemble the payload that termux/bootstrap.sh installs on the device:
#   dist/payload/qt/android_arm64_v8a   Qt for Android incl. on-device tools (milestone 1)
#   dist/payload/ndk/                   arch-independent NDK parts + arm64 sysroot, toolchain
#                                       files patched to accept an Android (linux-aarch64) host
#   dist/payload/sdk/                   android.jar platform, build-tools jars, licenses
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
QT_VER=6.12.0
SDK="${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}"
NDK="${ANDROID_NDK_ROOT:-$SDK/ndk/27.3.13750724}"
API="${PAYLOAD_API:-android-37.0}"
BT="${PAYLOAD_BUILD_TOOLS:-37.0.0}"
OUT="$ROOT/dist/payload"

rm -rf "$OUT"; mkdir -p "$OUT/qt" "$OUT/ndk" "$OUT/sdk/platforms" "$OUT/sdk/build-tools/lib"

echo "== Qt"
rsync -a --exclude sbom "$ROOT/dist/qt/$QT_VER/android_arm64_v8a" "$OUT/qt/"

echo "== NDK ($NDK)"
cp -a "$NDK/source.properties" "$NDK/meta" "$NDK/build" "$OUT/ndk/"
SYSROOT="$NDK/toolchains/llvm/prebuilt/darwin-x86_64/sysroot"
mkdir -p "$OUT/ndk/sysroot/usr/lib"
cp -a "$SYSROOT/usr/include" "$OUT/ndk/sysroot/usr/"
cp -a "$SYSROOT/usr/lib/aarch64-linux-android" "$OUT/ndk/sysroot/usr/lib/"
# Runtime libs the NDK driver links from <resource-dir>/lib/linux/aarch64 (libunwind, libatomic).
mkdir -p "$OUT/ndk/clang-runtime"
cp -a "$NDK"/toolchains/llvm/prebuilt/darwin-x86_64/lib/clang/*/lib/linux/aarch64 "$OUT/ndk/clang-runtime/"
# NDK toolchain files only know linux-x86_64/darwin/windows hosts; add the Android host.
for f in "$OUT/ndk/build/cmake/android.toolchain.cmake" "$OUT/ndk/build/cmake/android-legacy.toolchain.cmake"; do
  python3 - "$f" <<'EOF'
import sys
p=sys.argv[1]; s=open(p).read()
old='if(CMAKE_HOST_SYSTEM_NAME STREQUAL Linux)\n  set(ANDROID_HOST_TAG linux-x86_64)'
assert old in s, p
s=s.replace(old,'''# qt-android-fullport: building on an arm64 Android device (Termux).
if(CMAKE_HOST_SYSTEM_NAME STREQUAL Android OR
   (CMAKE_HOST_SYSTEM_NAME STREQUAL Linux AND CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "aarch64|arm64"))
  set(ANDROID_HOST_TAG linux-aarch64)
  set(CMAKE_ANDROID_NDK_TOOLCHAIN_HOST_TAG linux-aarch64)
  # The compilers are wrapper scripts, so CMake cannot sniff the ELF format from them.
  set(CMAKE_EXECUTABLE_FORMAT ELF)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL Linux)
  set(ANDROID_HOST_TAG linux-x86_64)''',1)
open(p,'w').write(s)
EOF
done

# CMake's built-in Android support (ANDROID_USE_LEGACY_TOOLCHAIN_FILE=OFF, which Qt Creator passes)
# derives --target for desktop hosts only; on an Android host always use the legacy toolchain file.
python3 - "$OUT/ndk/build/cmake/android.toolchain.cmake" <<'EOF'
import sys
p = sys.argv[1]; s = open(p).read()
old = 'if(_USE_LEGACY_TOOLCHAIN_FILE)\n  include('
assert old in s, p
new = ('# qt-android-fullport: CMake\'s own Android support does not handle an Android host.\n'
       'if(CMAKE_HOST_SYSTEM_NAME STREQUAL Android)\n'
       '  set(_USE_LEGACY_TOOLCHAIN_FILE true)\n'
       'endif()\n')
if new not in s:
    s = s.replace(old, new + old, 1)
open(p, 'w').write(s)
EOF

echo "== SDK ($API, build-tools $BT)"
P="$SDK/platforms/$API"
mkdir -p "$OUT/sdk/platforms/$API"
for f in android.jar core-for-system-modules.jar framework.aidl source.properties package.xml \
         sdk.properties build.prop optional data; do
  [ -e "$P/$f" ] && cp -a "$P/$f" "$OUT/sdk/platforms/$API/"
done
B="$SDK/build-tools/$BT"
cp -a "$B/lib/d8.jar" "$B/lib/apksigner.jar" "$OUT/sdk/build-tools/lib/"
cp -a "$B/source.properties" "$B/package.xml" "$OUT/sdk/build-tools/" 2>/dev/null || cp -a "$B/source.properties" "$OUT/sdk/build-tools/"
[ -e "$B/core-lambda-stubs.jar" ] && cp -a "$B/core-lambda-stubs.jar" "$OUT/sdk/build-tools/"
cp -a "$SDK/licenses" "$OUT/sdk/"
printf 'API=%s\nBT=%s\nNDK_VER=%s\nQT_VER=%s\n' "$API" "$BT" "$(basename "$NDK")" "$QT_VER" > "$OUT/payload.env"

du -sh "$OUT"/* | sed "s#$OUT/##"
