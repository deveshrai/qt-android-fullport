// Point cloud files in: PLY (text and binary, with colours), XYZ / TXT / CSV / PTS / ASC,
// OBJ, PCD (text and binary), LAS (uncompressed). Meshes out: STL, OBJ and PLY; points out: PLY.
#pragma once

#include "cloud.h"

#include <QByteArray>
#include <QString>

namespace FileIO {
// `name` gives the kind, by its extension.
bool load(const QByteArray &bytes, const QString &name, Cloud &out, QString *error);
QByteArray stl(const Mesh &m);
QByteArray obj(const Mesh &m);
QByteArray ply(const Mesh &m);
QByteArray ply(const Cloud &c);
}
