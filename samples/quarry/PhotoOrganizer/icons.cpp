#include "icons.h"

#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QString name = id.section(QLatin1Char('/'), 0, 0);
    QString colour = id.section(QLatin1Char('/'), 1, 1); // rrggbb: a # would start the URL's fragment
    if (!colour.isEmpty())
        colour.prepend(QLatin1Char('#'));
    const bool filled = id.section(QLatin1Char('/'), 2, 2) == QLatin1String("fill");
    QFile f(QStringLiteral(":/qt/qml/PhotoOrganizer/icons/%1.svg").arg(name));
    QByteArray svg = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    if (!colour.isEmpty()) {
        svg.replace("#000000", colour.toLatin1());
        svg.replace("currentColor", colour.toLatin1());
        if (filled)
            svg.replace("fill=\"none\"", "fill=\"" + colour.toLatin1() + "\"");
    }
    QSvgRenderer renderer(svg);
    const QSize s = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(48, 48);
    QImage img(s, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    renderer.render(&p);
    if (size)
        *size = s;
    return img;
}
