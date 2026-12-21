#!/bin/bash
# Start/stop the QtIDE_Tablet35 test emulator (arm64, API 35). Only run it while testing.
set -euo pipefail
S="${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}"; ADB="$S/platform-tools/adb"; AVD=QtIDE_Tablet35
case "${1:-}" in
  start)
    nohup "$S/emulator/emulator" -avd "$AVD" -no-snapshot-save -no-boot-anim -gpu host >/dev/null 2>&1 &
    disown
    "$ADB" wait-for-device
    until [ "$("$ADB" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ]; do sleep 2; done
    "$ADB" root >/dev/null; "$ADB" wait-for-device
    # Keep long on-device builds from being killed (Android 12+ phantom process killer).
    "$ADB" shell settings put global settings_enable_monitor_phantom_procs false
    echo "emulator ready" ;;
  stop) "$ADB" emu kill ;;
  *) echo "usage: $0 start|stop"; exit 1 ;;
esac
