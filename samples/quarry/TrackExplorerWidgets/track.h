// An activity: points with position and, when recorded, height, time, heart rate, cadence and
// power. Its numbers (distance, moving time, climb past a 3 m threshold, splits, heart-rate
// zones), and reading and writing GPX and FIT.
#pragma once
#include <QByteArray>
#include <QList>
#include <QString>

#include <cmath>
#include <optional>

enum class Sport { Other, Run, Ride, Hike, Walk };
Sport guessSport(const QString &text);
QString sportName(Sport s);

struct Point {
    double lat = 0, lon = 0;
    double ele = NAN;   // metres
    double time = NAN;  // seconds since 1970
    int hr = -1, cadence = -1, power = -1;
};

struct Stats {
    double distance = 0, elapsed = 0, moving = 0, climb = 0, descent = 0, maxSpeed = 0;
    double eleMin = NAN, eleMax = NAN, avgHr = NAN, avgPower = NAN, start = NAN;
    int maxHr = -1;
};

struct Split {
    double distance = 0, time = NAN, climb = 0, descent = 0, hr = NAN;
};

struct Track {
    QString name;
    Sport sport = Sport::Other;
    QList<Point> points;

    QList<double> cumulative() const;
    Stats stats() const;
    QList<Split> splits(double every) const;
    QList<double> zones(const QList<int> &bounds) const; // seconds in each zone
    QList<double> speeds(double window) const;           // m/s, smoothed
};

double distance(const Point &a, const Point &b);
std::pair<double, double> climb(const QList<double> &eles, double threshold);
QString clock(double seconds);

// Files.
QList<Track> readGpx(const QByteArray &xml, QString *error);
QByteArray writeGpx(const Track &t);
bool isFit(const QByteArray &bytes);
Track readFit(const QByteArray &bytes, QString *error);
QByteArray writeFit(const Track &t);

// The four sample activities, in real places.
QList<Track> sampleTracks(double now);
