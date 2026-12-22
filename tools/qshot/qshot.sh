#!/bin/sh
# qshot.sh <app executable> <output prefix> [sizes] [app arguments...]: screenshots of a desktop Qt app at
# several window sizes (default phone, foldable, desktop), without showing anything.
# QSHOT_STATES="nav.currentRow=1;nav.currentRow=2" also visits pages (see qshot.cpp).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
# The real home: callers may point HOME elsewhere to keep the app's test data apart.
REALHOME=$(eval echo "~$(id -un)")
QT=${QT_DESKTOP:-$REALHOME/Qt/6.12.0/macos}
LIB="$HERE/build/libqshot.dylib"
if [ ! -f "$LIB" ] || [ "$HERE/qshot.cpp" -nt "$LIB" ]; then
    mkdir -p "$HERE/build"
    clang++ -std=c++17 -dynamiclib -fPIC -o "$LIB" "$HERE/qshot.cpp" \
        -F"$QT/lib" -framework QtCore -framework QtGui -framework QtWidgets -framework QtQuick \
        -I"$QT/lib/QtCore.framework/Headers" -I"$QT/lib/QtGui.framework/Headers" \
        -I"$QT/lib/QtWidgets.framework/Headers" -I"$QT/lib/QtQuick.framework/Headers" \
        -I"$QT/lib/QtQml.framework/Headers" -I"$QT/include" -F"$QT/lib" -Wl,-rpath,"$QT/lib"
fi
APP=$1 OUT=$2 SIZES=${3:-400x860,900x700,1280x800}
shift 3 2>/dev/null || shift $#
QSHOT_REALHOME="$REALHOME" QSHOT_OUT="$OUT" QSHOT_SIZES="$SIZES" QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}" QT_QUICK_BACKEND="${QT_QUICK_BACKEND-software}" \
    DYLD_INSERT_LIBRARIES="$LIB" "$APP" "$@"
