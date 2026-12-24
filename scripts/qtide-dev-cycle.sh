#!/bin/bash
# Dev loop: repackage QtIDE, reinstall on the test device, launch, wait, report.
# Usage: scripts/qtide-dev-cycle.sh [wait-seconds] [screenshot.png]
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ADB="${ADB:-$HOME/Library/Android/sdk/platform-tools/adb}"
WAIT="${1:-120}"; SHOT="${2:-$ROOT/build/qtide-screen.png}"
rm -rf "$ROOT/build/ide-apk/android-build"
"$ROOT/build/venv/bin/python3" "$ROOT/scripts/package-ide-apk.py" > "$ROOT/build/package.log" 2>&1 || { tail -20 "$ROOT/build/package.log"; exit 1; }
"$ADB" install --no-incremental -r -g "$ROOT/dist/Quarry-$(cat "$ROOT/VERSION")-dev.apk" | tail -1
"$ADB" logcat -c -b all
"$ADB" shell am start -n io.qtide/org.qtproject.qt.android.bindings.QtActivity >/dev/null
sleep "$WAIT"
PID=$("$ADB" shell pidof io.qtide | tr -d '\r')
echo "pid=${PID:-<dead>}"
"$ADB" exec-out screencap -p > "$SHOT"
if [ -n "$PID" ]; then
  "$ADB" logcat -d --pid="$PID" | grep -vE "nativeloader|ziparchive|GraphicsEnvironment|EGL_emulation|HWUI|Gralloc|ApplicationLoaders|CompatChange|Compiler allocated" | tail -40
fi
"$ADB" logcat -d -b crash | grep -E "Fatal signal|Cause:|#[0-9]+ pc" | head -20 | sed 's#/data/app/[^ ]*/lib/arm64/##'
"$ADB" shell run-as io.qtide ls files/.qtide 2>&1 | head
