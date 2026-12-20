#!/bin/bash
# Run a bash command line on the device as io.qtide (run-as: the app's own SELinux context),
# with the environment QtIDE gives every process it starts (src/app/qtide_android.cpp).
# Usage: scripts/qtide-shell.sh 'cmake --version'
set -euo pipefail
ADB="${ADB:-$HOME/Library/Android/sdk/platform-tools/adb}"
F=/data/data/io.qtide/files
U=$F/usr
Q=$F/opt/qt/6.12.0/android_arm64_v8a
CMD=$(printf '%s' "$1" | base64 | tr -d '\n')
exec "$ADB" shell "run-as io.qtide $U/bin/env -i \
  PREFIX=$U HOME=$F/home TMPDIR=$U/tmp PATH=$U/bin:$Q/bin:/system/bin:/system/xbin \
  SHELL=$U/bin/bash TERM=xterm-256color LANG=en_US.UTF-8 JAVA_HOME=$U/lib/jvm/java-17-openjdk \
  GRADLE_USER_HOME=$F/home/.gradle ANDROID_SDK_ROOT=$F/opt/sdk ANDROID_HOME=$F/opt/sdk \
  ANDROID_NDK_ROOT=$F/opt/ndk/27.3.13750724 QT_ANDROID=$Q OPENSSL_ROOT_DIR=$Q/openssl SSL_CERT_FILE=$U/etc/tls/cert.pem \
  GIT_SSL_CAINFO=$U/etc/tls/cert.pem CURL_CA_BUNDLE=$U/etc/tls/cert.pem \
  ANDROID_DATA=/data ANDROID_ROOT=/system LD_PRELOAD=$U/lib/libtermux-exec-ld-preload.so \
  $U/bin/bash -lc 'cd \$HOME; eval \"\$(echo $CMD | base64 -d)\"'"
