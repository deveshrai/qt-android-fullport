#!/bin/sh
# qshot.sh <app executable> <output prefix> [sizes]: screenshots of a desktop Qt app at
# several window sizes (default phone, foldable, desktop), without showing anything.
# QSHOT_STATES="nav.currentRow=1;nav.currentRow=2" also visits pages (see qshot.cpp).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
QT=${QT_DESKTOP:-$HOME/Qt/6.12.0/macos}
LIB="$HERE/build/libqshot.dylib"
if [ ! -f "$LIB" ] || [ "$HERE/qshot.cpp" -nt "$LIB" ]; then
    mkdir -p "$HERE/build"
    clang++ -std=c++17 -dynamiclib -fPIC -o "$LIB" "$HERE/qshot.cpp" \
        -F"$QT/lib" -framework QtCore -framework QtGui -framework QtWidgets \
        -I"$QT/lib/QtCore.framework/Headers" -I"$QT/lib/QtGui.framework/Headers" \
        -I"$QT/lib/QtWidgets.framework/Headers" -Wl,-rpath,"$QT/lib"
fi
QSHOT_OUT="$2" QSHOT_SIZES="${3:-400x860,900x700,1280x800}" QT_QPA_PLATFORM=offscreen \
    DYLD_INSERT_LIBRARIES="$LIB" "$1"
