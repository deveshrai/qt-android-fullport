// Thumbnails: "image://thumbs/<turns>/<size>-<modified>/<path>". Made on Qt's thread pool,
// upright (EXIF orientation, then the app's turns), and kept on disk, so a second look is
// a small JPEG read. The grid only asks for the rows near the screen.
#pragma once

#include <QQuickAsyncImageProvider>

class ThumbProvider : public QQuickAsyncImageProvider
{
public:
    static constexpr int Size = 320; // the shorter side
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;
};
