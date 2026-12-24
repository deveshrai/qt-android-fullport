// Sample content, made by the app itself so it can be shared freely: three short albums of
// generated music (WAV files with tags and a cover picture each) and a podcast whose feed
// and episodes are files.
#pragma once

#include <QDate>
#include <QString>

namespace Sample {

// Writes the sample albums into `dir` (an Artist/Album/ folder each). False if it can't.
bool writeMusic(const QString &dir);
// Writes the sample podcast into `dir`: its episodes, artwork and feed. The feed's path, or
// empty if it can't.
QString writePodcast(const QString &dir, QDate today);

} // namespace Sample
