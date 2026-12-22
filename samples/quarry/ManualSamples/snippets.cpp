#include "snippets.h"

#include <QFile>
#include <QStringList>

QString snippet(const QString &anchor)
{
    static const QStringList lines = [] {
        QFile f(QStringLiteral(":/src/samples.cpp"));
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).split(QLatin1Char('\n')) : QStringList();
    }();
    const QString begin = QStringLiteral("// ANCHOR: ") + anchor, end = QStringLiteral("// ANCHOR_END: ") + anchor;
    const qsizetype from = lines.indexOf(begin), to = lines.indexOf(end);
    if (from < 0 || to <= from)
        return QStringLiteral("// (sample “%1” not found)").arg(anchor);
    return lines.mid(from + 1, to - from - 1).join(QLatin1Char('\n'));
}
