#include "sample.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QTimeZone>
#include <QUrl>

#include <cmath>

namespace Sample {

namespace {

constexpr int kRate = 16000;

struct Song { const char *title; int seconds, root; QList<int> pattern; };
struct SampleAlbum { const char *album, *artist; int year; QRgb color; QList<Song> songs; };

const QList<SampleAlbum> &albums()
{
    static const QList<SampleAlbum> a = {
        {"Night Drive", "Aurora Lane", 2024, 0x6366f1,
         {{"Midnight Signal", 28, 57, {0, 7, 12, 7, 3, 10, 15, 10}}, {"Neon Rain", 24, 55, {0, 3, 7, 10, 12, 10, 7, 3}},
          {"Overpass", 26, 53, {0, 5, 9, 12, 9, 5, 0, -3}}, {"Last Exit", 22, 50, {0, 7, 10, 15, 14, 10, 7, 5}}}},
        {"Paper Boats", "The Linden Trio", 2023, 0x0ea5e9,
         {{"Harbour Lights", 26, 60, {0, 4, 7, 12, 7, 4, 2, 4}}, {"Gulls", 20, 62, {0, 2, 4, 7, 9, 7, 4, 2}},
          {"Slow Current", 30, 57, {0, 4, 7, 11, 12, 11, 7, 4}}}},
        {"Low Tide", "Mara Okafor", 2025, 0x14b8a6,
         {{"Salt", 24, 52, {0, 3, 7, 3, 5, 8, 12, 8}}, {"Driftwood", 28, 55, {0, 5, 7, 12, 7, 5, 3, 5}},
          {"Morning Fog", 26, 50, {0, 7, 12, 14, 12, 7, 3, 7}}}},
    };
    return a;
}

double note(int n) { return 440.0 * std::pow(2.0, (n - 69) / 12.0); }

// A gentle tune: the pattern as soft plucked notes over a quiet drone.
QList<qint16> tune(int seconds, int root, const QList<int> &pattern)
{
    const int n = kRate * seconds, step = kRate * 3 / 8;
    QList<qint16> out(n);
    constexpr double tau = 2 * M_PI;
    for (int i = 0; i < n; ++i) {
        const double t = double(i) / kRate;
        const int k = i / step;
        const double within = double(i % step) / kRate;
        const double f = note(root + 12 + pattern[k % pattern.size()]);
        const double env = std::exp(-within * 5.0) * std::min(within * 200.0, 1.0);
        const double pluck = std::sin(tau * f * t) * 0.6 + std::sin(tau * f * 2 * t) * 0.15;
        const double bass = std::sin(tau * note(root - 12 + ((k / 8) % 2 == 1 ? 5 : 0)) * t) * 0.18;
        const double fade = std::min(t / 1.5, 1.0) * std::clamp((seconds - t) / 2.0, 0.0, 1.0);
        out[i] = qint16(std::clamp((pluck * env + bass) * fade * 0.5, -1.0, 1.0) * 30000);
    }
    return out;
}

void put32(QByteArray &b, quint32 v) { for (int k = 0; k < 4; ++k) b.append(char(v >> (8 * k))); }
void put16(QByteArray &b, quint16 v) { b.append(char(v)); b.append(char(v >> 8)); }

// A WAV file with RIFF INFO tags.
QByteArray wav(const QList<qint16> &samples, const QList<QPair<QByteArray, QString>> &tags)
{
    QByteArray info("INFO");
    for (const auto &[id, value] : tags) {
        QByteArray v = value.toUtf8();
        v.append('\0');
        info += id;
        put32(info, quint32(v.size()));
        if (v.size() % 2) v.append('\0');
        info += v;
    }
    const quint32 dataLen = quint32(samples.size() * 2);
    QByteArray b("RIFF");
    put32(b, 4 + 24 + 8 + quint32(info.size()) + 8 + dataLen);
    b += "WAVEfmt ";
    put32(b, 16);
    put16(b, 1);
    put16(b, 1);
    put32(b, kRate);
    put32(b, kRate * 2);
    put16(b, 2);
    put16(b, 16);
    b += "LIST";
    put32(b, quint32(info.size()));
    b += info;
    b += "data";
    put32(b, dataLen);
    for (qint16 s : samples) put16(b, quint16(s));
    return b;
}

// A cover: a gradient with circles, in the album's colour.
bool cover(const QString &path, QRgb color, int seed)
{
    const int size = 480;
    QImage img(size, size, QImage::Format_RGB32);
    const QColor c(color);
    for (int y = 0; y < size; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < size; ++x) {
            const double fx = double(x) / size, fy = double(y) / size;
            double k = 1.0 - (fx + fy) * 0.35;
            for (int i = 0; i < 3; ++i) {
                const double cx = 0.3 + 0.2 * ((seed + i) % 3), cy = 0.35 + 0.15 * i, rad = 0.16 + 0.07 * i;
                const double d = std::hypot(fx - cx, fy - cy);
                if (std::abs(d - rad) < 0.008) k += 0.5;
                else if (d < rad) k += 0.08;
            }
            auto ch = [k](int v) { return std::clamp(int(v * k), 0, 255); };
            line[x] = qRgb(ch(c.red()), ch(c.green()), ch(c.blue()));
        }
    }
    return img.save(path);
}

bool write(const QString &path, const QByteArray &bytes)
{
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}

} // namespace

bool writeMusic(const QString &dir)
{
    int ai = 0;
    for (const SampleAlbum &a : albums()) {
        const QString folder = dir + QStringLiteral("/%1/%2").arg(QLatin1String(a.artist), QLatin1String(a.album));
        if (!QDir().mkpath(folder) || !cover(folder + QStringLiteral("/cover.png"), a.color, ai++)) return false;
        for (int i = 0; i < a.songs.size(); ++i) {
            const Song &s = a.songs[i];
            const QString file = folder + QStringLiteral("/%1 %2.wav").arg(i + 1, 2, 10, QLatin1Char('0')).arg(QLatin1String(s.title));
            if (QFile::exists(file)) continue;
            const QByteArray bytes = wav(tune(s.seconds, s.root, s.pattern),
                                         {{"INAM", QLatin1String(s.title)}, {"IART", QLatin1String(a.artist)}, {"IPRD", QLatin1String(a.album)},
                                          {"IPRT", QString::number(i + 1)}, {"ICRD", QString::number(a.year)}, {"IGNR", QStringLiteral("Ambient")}});
            if (!write(file, bytes)) return false;
        }
    }
    return true;
}

QString writePodcast(const QString &dir, QDate today)
{
    if (!QDir().mkpath(dir) || !cover(dir + QStringLiteral("/artwork.png"), 0xf43f5e, 7)) return {};
    struct Ep { const char *title, *about; int daysAgo, seconds, root; };
    const Ep episodes[] = {
        {"Ep. 3: Shipping small", "Why the smallest useful release beats the big launch, and how to plan one you can ship this week.", 0, 34, 57},
        {"Ep. 2: Naming things", "The second hardest problem in computing, with examples from real code and a checklist for your next variable.", 7, 30, 60},
        {"Ep. 1: Hello, world", "Who we are, why we started a show about making software slowly, and what's coming up.", 14, 26, 55},
    };
    QString items;
    for (int i = 0; i < 3; ++i) {
        const Ep &e = episodes[i];
        const QString file = dir + QStringLiteral("/episode-%1.wav").arg(3 - i);
        if (!QFile::exists(file) && !write(file, wav(tune(e.seconds, e.root, {0, 4, 7, 4}), {{"INAM", QLatin1String(e.title)}, {"IART", QStringLiteral("Small Batch")}})))
            return {};
        const QDateTime when(today.addDays(-e.daysAgo), QTime(8, 0), QTimeZone::UTC);
        items += QStringLiteral("  <item>\n    <title>%1</title>\n    <guid>small-batch-%2</guid>\n    <pubDate>%3</pubDate>\n"
                                "    <itunes:duration>%4</itunes:duration>\n    <description>%5</description>\n"
                                "    <enclosure url=\"%6\" type=\"audio/wav\"/>\n  </item>\n")
                     .arg(QLatin1String(e.title)).arg(3 - i).arg(when.toString(Qt::RFC2822Date)).arg(e.seconds)
                     .arg(QLatin1String(e.about), QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded));
    }
    const QString feed = QStringLiteral(
                             "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<rss version=\"2.0\" xmlns:itunes=\"http://www.itunes.com/dtds/podcast-1.0.dtd\">\n<channel>\n"
                             "  <title>Small Batch</title>\n  <itunes:author>Dana &amp; Lee</itunes:author>\n"
                             "  <description>A weekly show about making software slowly, and well. A sample feed: its episodes are files the app made.</description>\n"
                             "  <itunes:image href=\"%1\"/>\n%2</channel>\n</rss>\n")
                             .arg(QUrl::fromLocalFile(dir + QStringLiteral("/artwork.png")).toString(QUrl::FullyEncoded), items);
    const QString path = dir + QStringLiteral("/feed.xml");
    return write(path, feed.toUtf8()) ? path : QString();
}

} // namespace Sample
