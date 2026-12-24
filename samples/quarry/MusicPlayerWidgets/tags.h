// What an audio file says about itself: its tags (title, artist, album…), how long it
// plays and the picture inside it. Read from the file's own bytes: ID3 (MP3, and WAV's id3
// chunk), MP4 atoms (M4A), FLAC and Ogg (Vorbis, Opus) comments, and RIFF INFO (WAV).
#pragma once

#include <QByteArray>
#include <QString>

namespace Tags {

struct Info
{
    QString title, artist, album, albumArtist, genre;
    int year = 0, track = 0, disc = 0; // 0: not given
    double seconds = 0;
    QByteArray cover;                  // an embedded picture's bytes (JPEG or PNG), if any
};

// Whether a file's name says it's audio this app plays.
bool isAudio(const QString &fileName);
// Reads a file's tags; `withCover` also reads its picture. False if it can't be read.
bool read(const QString &path, Info *info, bool withCover = false);

} // namespace Tags
