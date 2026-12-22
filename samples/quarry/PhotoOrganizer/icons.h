// The Lucide icons in any colour: "image://icon/<name>/<rrggbb>[/fill]". They're drawn in
// black strokes: this puts the colour in first (and fills them, for a favourite's heart).
#pragma once

#include <QQuickImageProvider>

class IconProvider : public QQuickImageProvider
{
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
