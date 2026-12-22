#!/bin/bash
# scripts/resize-on-device.sh <package> <outprefix> "WxH WxH ..." : start the app in a freeform window on the
# device, resize it to each size (device pixels, top-left at 40,140) and save <outprefix>-WxH.png.
ADB=~/Library/Android/sdk/platform-tools/adb
PKG=$1; OUT=$2; SIZES=$3; ACT=${ACT:-org.qtproject.qt.android.bindings.QtActivity}
t() { ( "$@" & Q=$!; sleep 8; kill $Q 2>/dev/null ) 2>/dev/null; }
t $ADB shell "am force-stop $PKG; am start --windowingMode 5 -n $PKG/$ACT" >/dev/null
sleep 6
TASK=$(t $ADB shell "dumpsys activity activities | grep -m1 'A=.*:$PKG'" | sed -E 's/.*#([0-9]+) .*/\1/')
for s in $SIZES; do
    W=${s%x*}; H=${s#*x}
    t $ADB shell am task resize "$TASK" 40 140 $((40+W)) $((140+H))
    sleep 4
    t $ADB exec-out screencap -d "$SCDISP" -p > "$OUT-$s.full.png"
    sips -c $((H+100)) $((W)) --cropOffset 140 40 "$OUT-$s.full.png" --out "$OUT-$s.png" >/dev/null 2>&1
    rm -f "$OUT-$s.full.png"
    echo "$OUT-$s.png"
done
