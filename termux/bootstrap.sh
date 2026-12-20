#!/data/data/com.termux/files/usr/bin/bash
# On-device bootstrap: installs the toolchain into Termux and lays out the Qt SDK,
# shim NDK and Android SDK that Qt Creator (Android build) expects.
# Usage: bootstrap.sh <payload-dir>     (payload made by scripts/stage-device-payload.sh)
set -euo pipefail
PAYLOAD="$(cd "${1:?payload dir}" && pwd)"
. "$PAYLOAD/payload.env"            # API, BT, NDK_VER, QT_VER
BASE="${QTC_ANDROID_BASE:-$HOME/.qtcreator-android}"
PREFIX="${PREFIX:-/data/data/com.termux/files/usr}"

log() { printf '\033[1m[bootstrap]\033[0m %s\n' "$*"; }

if [ -z "${SKIP_PKG:-}" ]; then
  log "Installing Termux toolchain packages"
  apt-get update || true
  apt-get install -y -o Dpkg::Options::=--force-confnew clang lld llvm cmake ninja make git openjdk-17 \
                 aapt2 aapt apksigner aidl android-tools which file rsync patchelf
fi

mkdir -p "$BASE"

log "Installing Qt $QT_VER for Android (arm64, on-device tools)"
QTDIR="$BASE/qt/$QT_VER/android_arm64_v8a"
mkdir -p "$BASE/qt/$QT_VER"
rsync -a --delete "$PAYLOAD/qt/android_arm64_v8a/" "$QTDIR/"
# The tools in this Qt run on the device, so it is its own "host" Qt.
sed -i "s#^HostPrefix=.*#HostPrefix=..#; s#^HostData=.*#HostData=.#; s#^HostBinaries=.*#HostBinaries=bin#; s#^HostLibraryExecutables=.*#HostLibraryExecutables=libexec#" \
  "$QTDIR/bin/target_qt.conf"
# Wrapper scripts generated on macOS hard-code the build machine paths.
for s in qt-cmake qt-cmake-create qt-configure-module; do
  [ -f "$QTDIR/bin/$s" ] && sed -i "s#/Users/[^ \"']*/dist/qt/$QT_VER/android_arm64_v8a#$QTDIR#g; s#/Users/[^ \"']*/Qt/$QT_VER/macos#$QTDIR#g" "$QTDIR/bin/$s"
done
# The Qt tools are bionic executables but need libc++_shared from the NDK at runtime.

log "Building shim NDK $NDK_VER"
NDK="$BASE/ndk/$NDK_VER"
rm -rf "$NDK"; mkdir -p "$NDK"
cp -a "$PAYLOAD/ndk/." "$NDK/"
TC="$NDK/toolchains/llvm/prebuilt/linux-aarch64"
mkdir -p "$TC/bin" "$TC/lib"
mv "$NDK/sysroot" "$TC/sysroot"
# Resource dir = Termux clang's own (headers and compiler-rt match its version) plus the
# NDK's lib/linux/aarch64 (libunwind.a, libatomic.a), which the Android driver links from.
TRES="$($PREFIX/bin/clang -print-resource-dir)"
RES="$TC/lib/clang/$(basename "$TRES")"
mkdir -p "$RES/lib/linux"
for d in include bin share; do [ -e "$TRES/$d" ] && ln -sfn "$TRES/$d" "$RES/$d"; done
for f in "$TRES"/lib/linux/*; do ln -sf "$f" "$RES/lib/linux/"; done
rm -rf "$RES/lib/linux/aarch64"
cp -a "$NDK/clang-runtime/aarch64" "$RES/lib/linux/aarch64"
for t in ld.lld lld llvm-ar llvm-ranlib llvm-strip llvm-objcopy llvm-objdump llvm-nm \
         llvm-readelf llvm-readobj llvm-strings llvm-symbolizer llvm-as llvm-dwarfdump clang-tidy clangd; do
  [ -e "$PREFIX/bin/$t" ] && ln -sf "$PREFIX/bin/$t" "$TC/bin/$t"
done
ln -sf "$PREFIX/bin/ld.lld" "$TC/bin/ld"
# Termux clang defaults to the Termux sysroot; force the NDK sysroot.
for cc in clang clang++; do
  cat > "$TC/bin/$cc" <<EOF
#!$PREFIX/bin/sh
exec "$PREFIX/bin/$cc" --sysroot="$TC/sysroot" -resource-dir="$RES" "\$@"
EOF
  chmod +x "$TC/bin/$cc"
done
# The on-device Qt tools need Qt's libs and the NDK libc++_shared; give each ELF tool a RUNPATH
# instead of a global LD_LIBRARY_PATH (which would break Termux's own binaries).
ln -sf "$TC/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" "$QTDIR/lib/libc++_shared.so"
for f in "$QTDIR"/bin/* "$QTDIR"/libexec/*; do
  [ -f "$f" ] && [ "$(head -c4 "$f" | od -An -c | tr -d ' ')" = "177ELF" ] || continue
  patchelf --set-rpath '$ORIGIN/../lib' "$f"
done

log "Building Android SDK layout ($API, build-tools $BT)"
SDK="$BASE/sdk"
rm -rf "$SDK"
mkdir -p "$SDK/platforms" "$SDK/build-tools/$BT/lib" "$SDK/platform-tools"
cp -a "$PAYLOAD/sdk/platforms/." "$SDK/platforms/"
cp -a "$PAYLOAD/sdk/build-tools/lib/." "$SDK/build-tools/$BT/lib/"
for f in source.properties package.xml core-lambda-stubs.jar; do
  [ -e "$PAYLOAD/sdk/build-tools/$f" ] && cp -a "$PAYLOAD/sdk/build-tools/$f" "$SDK/build-tools/$BT/"
done
cp -a "$PAYLOAD/sdk/licenses" "$SDK/"
for t in aapt aapt2 zipalign aidl; do
  if [ -x "$PREFIX/bin/$t" ]; then ln -sf "$PREFIX/bin/$t" "$SDK/build-tools/$BT/$t"; else log "WARNING: $t not provided by Termux"; fi
done
mkwrap() {  # mkwrap <name> <jar> <main-class>
  printf '#!%s/bin/sh\nexec java -Xmx1g -cp "%s" %s "$@"\n' "$PREFIX" "$SDK/build-tools/$BT/lib/$2" "$3" \
    > "$SDK/build-tools/$BT/$1"
  chmod +x "$SDK/build-tools/$BT/$1"
}
mkwrap d8        d8.jar        com.android.tools.r8.D8
mkwrap apksigner apksigner.jar com.android.apksigner.ApkSignerTool
# AGP validates that every build-tools binary exists, though a normal build only runs
# aapt2/d8/zipalign/apksigner. Link real tools where Termux has them, stub the rest.
for t in dexdump split-select bcc_compat llvm-rs-cc lld; do
  [ -e "$SDK/build-tools/$BT/$t" ] && continue
  if [ -x "$PREFIX/bin/$t" ]; then ln -sf "$PREFIX/bin/$t" "$SDK/build-tools/$BT/$t"; continue; fi
  printf '#!%s/bin/sh\necho "%s is not available on this device" >&2\nexit 1\n' "$PREFIX" "$t" > "$SDK/build-tools/$BT/$t"
  chmod +x "$SDK/build-tools/$BT/$t"
done
[ -e "$SDK/build-tools/$BT/zipalign" ] || { [ -x "$PREFIX/bin/zipalign" ] || log "WARNING: no zipalign"; }
mkdir -p "$SDK/build-tools/$BT/renderscript"
ln -sf "$PREFIX/bin/adb" "$SDK/platform-tools/adb"
cat > "$SDK/platform-tools/source.properties" <<EOF
Pkg.Revision=37.0.0
Pkg.Path=platform-tools
EOF

log "Configuring Gradle for on-device use"
mkdir -p "$HOME/.gradle"
cat > "$HOME/.gradle/gradle.properties" <<EOF
android.aapt2FromMavenOverride=$PREFIX/bin/aapt2
org.gradle.jvmargs=-Xmx1536m -Dfile.encoding=UTF-8
org.gradle.daemon=true
org.gradle.parallel=false
EOF

cat > "$BASE/env.sh" <<EOF
export ANDROID_SDK_ROOT="$SDK"
export ANDROID_NDK_ROOT="$NDK"
export QT_ANDROID="$QTDIR"
export JAVA_HOME="$PREFIX/lib/jvm/java-17-openjdk"
export PATH="\$QT_ANDROID/bin:\$PATH"
EOF
log "Done. Source $BASE/env.sh"
