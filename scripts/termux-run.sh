#!/bin/bash
# Run a bash command line inside Termux's environment on the (rooted) test emulator.
# Usage: scripts/termux-run.sh 'pkg install -y clang'
set -euo pipefail
ADB="${ADB:-$HOME/Library/Android/sdk/platform-tools/adb}"
T=/data/data/com.termux/files
TUID=$("$ADB" shell stat -c %u "$T" | tr -d '\r')
CMD=$(printf '%s' "$1" | base64 | tr -d '\n')
exec "$ADB" shell "su $TUID $T/usr/bin/env -i HOME=$T/home PREFIX=$T/usr TMPDIR=$T/usr/tmp \
  LANG=en_US.UTF-8 TERM=xterm-256color PATH=$T/usr/bin LD_PRELOAD=$T/usr/lib/libtermux-exec.so \
  $T/usr/bin/bash -lc 'eval \"\$(echo $CMD | base64 -d)\"'"
