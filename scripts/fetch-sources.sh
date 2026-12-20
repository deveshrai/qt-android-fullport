#!/bin/bash
# Download and unpack Qt and Qt Creator sources into sources/.
set -euo pipefail
cd "$(dirname "$0")/../sources"
QT_VER=6.12.0; QTC_VER=20.0.2
fetch() {
  [ -f "$2" ] && return 0
  curl -fL --retry 3 -o "$2.part" "$1"
  mv -f "$2.part" "$2"
}
fetch "${QT_MIRROR:-https://qt.mirror.constant.com}/official_releases/qt/${QT_VER%.*}/$QT_VER/single/qt-everywhere-src-$QT_VER.tar.xz" qt-src.tar.xz
fetch "${QT_MIRROR:-https://qt.mirror.constant.com}/official_releases/qtcreator/${QTC_VER%.*}/$QTC_VER/qt-creator-opensource-src-$QTC_VER.tar.xz" qtc-src.tar.xz
[ -d qt ]  || { mkdir qt  && tar -xJf qt-src.tar.xz  -C qt  --strip-components=1; }
[ -d qtc ] || { mkdir qtc && tar -xJf qtc-src.tar.xz -C qtc --strip-components=1; }
echo "sources ready"
