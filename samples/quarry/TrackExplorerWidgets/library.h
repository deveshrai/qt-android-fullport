// The activities (GPX and FIT files in the app's data folder, with an index of their
// numbers), the one that's open, and the settings: units, maximum heart rate, map tiles.
#pragma once
#include "track.h"

#include <QObject>
#include <QUrl>
#include <QVariantList>

class Library : public QObject
{
    Q_OBJECT
public:
    explicit Library(QObject *parent = nullptr);

    QVariantList activities() const { return m_index; }
    QVariantMap lastMonth() const;
    int current() const { return m_current; }
    QVariantMap summary() const;
    QVariantList profile() const;
    QVariantList splits() const;
    QVariantList zones() const;
    QVariantList terrain() const;
    QVariantList mapTrack(const QString &colorBy) const; // [[lat, lon, value]]; speed, hr, ele, plain
    int nearest(double fraction) const;                   // the track point at a fraction of the distance

    void open(int index);
    QString importFiles(const QList<QUrl> &files);        // what happened, in words
    QString exportGpx(int index, const QUrl &file);
    void remove(int index);
    QString formatDistance(double metres) const;

    bool miles() const { return m_miles; }
    void setMiles(bool m);
    int maxHr() const { return m_maxHr; }
    void setMaxHr(int hr);
    bool tiles() const { return m_tiles; }
    void setTiles(bool t);

signals:
    void activitiesChanged();
    void currentChanged();
    void settingsChanged();

private:
    QString dir() const;
    Track load(const QString &file) const;
    QVariantMap indexEntry(const QString &file, const Track &t) const;
    void saveIndex();
    void addTrack(const Track &t, bool fit, QStringList *added, QStringList *skipped);
    QString pace(double metresPerSecond, Sport s) const;
    QVariantList m_index; // newest first: {file, name, sport, start, distance, moving, elapsed, climb}
    int m_current = -1;
    Track m_track;
    bool m_miles = false, m_tiles = true;
    int m_maxHr = 190;
};
