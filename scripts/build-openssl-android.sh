#!/bin/bash
# OpenSSL 3 for Android arm64, shared, named the way Qt for Android loads it at runtime
# (libssl_3.so / libcrypto_3.so). Output: dist/openssl/{include,lib}.
# Used for Qt's -openssl-runtime build (headers) and shipped in QtIDE and in apps it builds.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VER=3.6.3
NDK="${ANDROID_NDK_ROOT:-$HOME/Library/Android/sdk/ndk/27.3.13750724}"
API=28
SRC="$ROOT/build/openssl-$VER"
OUT="$ROOT/dist/openssl"

if [ ! -d "$SRC" ]; then
  mkdir -p "$ROOT/build"
  tarball="$ROOT/sources/openssl-$VER.tar.gz"
  [ -f "$tarball" ] || curl -fL --retry 3 -o "$tarball" \
    "https://github.com/openssl/openssl/releases/download/openssl-$VER/openssl-$VER.tar.gz"
  tar -xzf "$tarball" -C "$ROOT/build"
fi

cd "$SRC"
export ANDROID_NDK_ROOT="$NDK"
export PATH="$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin:$PATH"
[ -f Makefile ] || ./Configure android-arm64 -D__ANDROID_API__=$API shared no-tests no-module \
  no-docs --prefix="$OUT" --libdir=lib
make -j8 build_libs
rm -rf "$OUT"; mkdir -p "$OUT/lib"
cp -a include "$OUT/"
# OpenSSL 3.6 ignores SHLIB_EXT; rename and fix SONAME/NEEDED so Qt finds libssl_3/libcrypto_3.
PATCHELF="$ROOT/build/venv/bin/patchelf"
cp libcrypto.so "$OUT/lib/libcrypto_3.so"
cp libssl.so "$OUT/lib/libssl_3.so"
"$PATCHELF" --set-soname libcrypto_3.so "$OUT/lib/libcrypto_3.so"
"$PATCHELF" --set-soname libssl_3.so "$OUT/lib/libssl_3.so"
for old in $(llvm-readelf -d "$OUT/lib/libssl_3.so" | grep -oE 'libcrypto[^]]*'); do
  "$PATCHELF" --replace-needed "$old" libcrypto_3.so "$OUT/lib/libssl_3.so"
done
llvm-strip --strip-unneeded "$OUT"/lib/*.so
for l in "$OUT"/lib/*.so; do
  echo "$(basename "$l"): $(llvm-readelf -d "$l" | grep -E 'SONAME|NEEDED' | tr -s ' ' | cut -d' ' -f3- | tr '\n' ' ')"
done
