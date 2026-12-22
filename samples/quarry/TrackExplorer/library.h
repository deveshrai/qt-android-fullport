// The activities (GPX and FIT files in the app's data folder, with an index of their
// numbers), the one that's open, and the settings: units, maximum heart rate, map tiles.
#pragma once
#include "track.h"

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class Library : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList activities READ activities NOTIFY activitiesChanged)
    Q_PROPERTY(QVariantMap lastMonth READ lastMonth NOTIFY activitiesChanged)
    Q_PROPERTY(int current READ current NOTIFY currentChanged)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY currentChanged)  // the open activity's numbers, as text
    Q_PROPERTY(QVariantList profile READ profile NOTIFY currentChanged) // [{d, ele, hr, time, speed}] about 400 points
    Q_PROPERTY(QVariantList splits READ splits NOTIFY currentChanged)
    Q_PROPERTY(QVariantList zones READ zones NOTIFY currentChanged)
    Q_PROPERTY(QVariantList terrain READ terrain NOTIFY currentChanged)
    Q_PROPERTY(bool miles READ miles WRITE setMiles NOTIFY settingsChanged)
    Q_PROPERTY(int maxHr READ maxHr WRITE setMaxHr NOTIFY settingsChanged)
    Q_PROPERTY(bool tiles READ tiles WRITE setTiles NOTIFY settingsChanged)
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
    Q_INVOKABLE QVariantList mapTrack(const QString &colourBy) const; // [[lat, lon, value]]; speed, hr, ele, plain
    Q_INVOKABLE int nearest(double fraction) const;                   // the track point at a fraction of the distance

    Q_INVOKABLE void open(int index);
    Q_INVOKABLE QString importFiles(const QList<QUrl> &files);        // what happened, in words
    Q_INVOKABLE QString exportGpx(int index, const QUrl &file);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE QString formatDistance(double metres) const;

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
