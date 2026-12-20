#!/data/data/com.termux/files/usr/bin/bash
# On-device bootstrap: installs the toolchain into Termux and lays out the Qt SDK,
# shim NDK and Android SDK that Qt Creator (Android build) expects.
# Usage: bootstrap.sh <payload-dir>
#   payload-dir: unpacked from the IDE APK assets, contains qt/, ndk-sysroot/, sdk-jars/
set -euo pipefail
PAYLOAD="${1:?payload dir}"
BASE="$HOME/.qtcreator-android"
QT_VER=6.12.0
NDK_VER=27.3.13750724
API=35
BT=35.0.0

log() { printf '\033[1m[bootstrap]\033[0m %s\n' "$*"; }

log "Installing Termux toolchain packages"
pkg update -y
pkg install -y clang lld llvm cmake ninja make git openjdk-17 gradle \
               aapt2 aapt zipalign apksigner aidl android-tools which file

mkdir -p "$BASE"

log "Installing Qt $QT_VER for Android (arm64, on-device tools)"
mkdir -p "$BASE/qt/$QT_VER"
rm -rf "$BASE/qt/$QT_VER/android_arm64_v8a"
cp -a "$PAYLOAD/qt/android_arm64_v8a" "$BASE/qt/$QT_VER/"
# Qt's target_qt.conf points HostPrefix at the macOS host Qt; on device the
# host tools ARE the target tools, so point it back at itself.
QTDIR="$BASE/qt/$QT_VER/android_arm64_v8a"
sed -i "s#^HostPrefix=.*#HostPrefix=..#; s#^HostData=.*#HostData=.#" "$QTDIR/bin/target_qt.conf"

log "Building shim NDK $NDK_VER"
NDK="$BASE/ndk/$NDK_VER"
rm -rf "$NDK"; mkdir -p "$NDK"
cp -a "$PAYLOAD/ndk/." "$NDK/"   # source.properties, meta/, build/, sysroot/ (arch-independent parts)
TC="$NDK/toolchains/llvm/prebuilt/linux-aarch64"
mkdir -p "$TC/bin"
ln -sfn "$NDK/sysroot" "$TC/sysroot"
for t in clang clang++ ld.lld lld llvm-ar llvm-ranlib llvm-strip llvm-objcopy \
         llvm-objdump llvm-nm llvm-readelf llvm-readobj llvm-strings llvm-symbolizer; do
  ln -sf "$PREFIX/bin/$t" "$TC/bin/$t"
done
ln -sf "$PREFIX/bin/ld.lld" "$TC/bin/ld"
# Clang resource dir (builtins/compiler-rt) for android targets comes from the NDK payload.
cp -a "$PAYLOAD/ndk-clang-resource/." "$TC/lib/clang/" 2>/dev/null || true
# Termux clang defaults to the Termux sysroot; the wrapper forces the NDK sysroot when
# --target=*-linux-android* is given (as the NDK cmake toolchain always does).
for cc in clang clang++; do
  rm -f "$TC/bin/$cc"
  cat > "$TC/bin/$cc" <<EOF
#!$PREFIX/bin/sh
exec "$PREFIX/bin/$cc" --sysroot="$NDK/sysroot" -resource-dir="$TC/lib/clang/current" "\$@"
EOF
  chmod +x "$TC/bin/$cc"
done

log "Building Android SDK layout"
SDK="$BASE/sdk"
mkdir -p "$SDK/platforms" "$SDK/build-tools/$BT/lib" "$SDK/platform-tools" "$SDK/licenses"
cp -a "$PAYLOAD/sdk/platforms/android-$API" "$SDK/platforms/"
cp -a "$PAYLOAD/sdk/build-tools/lib/." "$SDK/build-tools/$BT/lib/"     # d8.jar, apksigner.jar
cp -a "$PAYLOAD/sdk/build-tools/source.properties" "$SDK/build-tools/$BT/"
cp -a "$PAYLOAD/sdk/licenses/." "$SDK/licenses/"
for t in aapt aapt2 zipalign aidl; do ln -sf "$PREFIX/bin/$t" "$SDK/build-tools/$BT/$t"; done
mkwrap() {  # mkwrap <name> <jar> <main-class>
  printf '#!%s/bin/sh\nexec java -Xmx1g -cp "%s" %s "$@"\n' "$PREFIX" "$SDK/build-tools/$BT/lib/$2" "$3" \
    > "$SDK/build-tools/$BT/$1"
  chmod +x "$SDK/build-tools/$BT/$1"
}
mkwrap d8        d8.jar        com.android.tools.r8.D8
mkwrap apksigner apksigner.jar com.android.apksigner.ApkSignerTool
ln -sf "$PREFIX/bin/adb" "$SDK/platform-tools/adb"

log "Configuring Gradle for on-device use"
mkdir -p "$HOME/.gradle"
cat > "$HOME/.gradle/gradle.properties" <<EOF
android.aapt2FromMavenOverride=$PREFIX/bin/aapt2
org.gradle.jvmargs=-Xmx1536m -Dfile.encoding=UTF-8
org.gradle.daemon=true
org.gradle.parallel=false
android.builder.sdkDownload=false
EOF

log "Done. SDK=$SDK NDK=$NDK QT=$QTDIR"
