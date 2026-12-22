#include "podcasts.h"

#include <QDateTime>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QObject>
#include <QSaveFile>
#include <QUrl>
#include <QXmlStreamReader>

#include <algorithm>

int Show::left() const
{
    return int(std::count_if(episodes.begin(), episodes.end(), [](const Episode &e) { return !e.played && e.position < 1; }));
}

namespace Podcasts {

namespace {

// "01:02:03", "62:03", "3723" → seconds.
double duration(const QString &s)
{
    double total = 0;
    for (const QString &p : s.trimmed().split(':')) total = total * 60 + p.trimmed().toDouble();
    return total;
}

// RFC 2822 dates ("Tue, 08 Dec 2026 08:00:00 +0000", "… GMT").
qint64 rfc2822(QString s)
{
    s = s.trimmed();
    QDateTime d = QDateTime::fromString(s, Qt::RFC2822Date);
    if (!d.isValid()) {
        // Named zones Qt doesn't read: GMT, UT, EST…
        static const QList<QPair<QString, QString>> zones = {{"GMT", "+0000"}, {"UT", "+0000"}, {"UTC", "+0000"}, {"EST", "-0500"},
                                                             {"EDT", "-0400"}, {"CST", "-0600"}, {"CDT", "-0500"}, {"PST", "-0800"}, {"PDT", "-0700"}};
        for (const auto &[name, offset] : zones)
            if (s.endsWith(' ' + name)) { d = QDateTime::fromString(s.left(s.size() - name.size()) + offset, Qt::RFC2822Date); break; }
    }
    return d.isValid() ? d.toSecsSinceEpoch() : 0;
}

bool isItunes(const QXmlStreamReader &x) { return x.namespaceUri().contains(QLatin1String("itunes")); }

} // namespace

QString plain(const QString &html)
{
    QString out;
    bool inTag = false;
    for (QChar c : html) {
        if (c == '<') inTag = true;
        else if (c == '>' && inTag) { inTag = false; out += ' '; }
        else if (!inTag) out += c;
    }
    out.replace(QLatin1String("&nbsp;"), QLatin1String(" ")).replace(QLatin1String("&amp;"), QLatin1String("&"))
        .replace(QLatin1String("&lt;"), QLatin1String("<")).replace(QLatin1String("&gt;"), QLatin1String(">"))
        .replace(QLatin1String("&quot;"), QLatin1String("\"")).replace(QLatin1String("&#39;"), QLatin1String("'"))
        .replace(QLatin1String("&#8217;"), QStringLiteral("’"));
    return out.simplified();
}

Show parse(const QString &feed, const QByteArray &xml, QString *error)
{
    Show show;
    show.feed = feed;
    QXmlStreamReader x(xml);
    bool inChannel = false, inItem = false, inImage = false;
    QString itunesSummary, description, managingEditor;
    Episode e;
    QString itemDescription, itemSummary;
    while (!x.atEnd()) {
        x.readNext();
        if (x.isStartElement()) {
            const QStringView n = x.name();
            if (n == u"channel") { inChannel = true; continue; }
            if (!inChannel) continue;
            if (n == u"item") { inItem = true; e = Episode(); itemDescription.clear(); itemSummary.clear(); continue; }
            if (inItem) {
                if (n == u"enclosure") e.url = x.attributes().value("url").toString();
                else if (n == u"title" && !isItunes(x)) e.title = plain(x.readElementText());
                else if (n == u"guid") e.guid = x.readElementText().trimmed();
                else if (n == u"pubDate") e.published = rfc2822(x.readElementText());
                else if (n == u"duration" && isItunes(x)) e.seconds = duration(x.readElementText());
                else if (n == u"summary" && isItunes(x)) itemSummary = x.readElementText();
                else if (n == u"description") itemDescription = x.readElementText();
                continue;
            }
            if (n == u"image" && isItunes(x)) show.imageUrl = x.attributes().value("href").toString();
            else if (n == u"image") inImage = true;
            else if (n == u"url" && inImage && show.imageUrl.isEmpty()) show.imageUrl = x.readElementText().trimmed();
            else if (n == u"title" && !inImage && !isItunes(x)) show.title = plain(x.readElementText());
            else if (n == u"author" && isItunes(x)) show.author = x.readElementText().trimmed();
            else if (n == u"managingEditor") managingEditor = x.readElementText().trimmed();
            else if (n == u"summary" && isItunes(x)) itunesSummary = x.readElementText();
            else if (n == u"description") description = x.readElementText();
        } else if (x.isEndElement()) {
            if (x.name() == u"item" && inItem) {
                inItem = false;
                if (e.url.isEmpty()) continue;
                if (e.guid.isEmpty()) e.guid = e.url;
                e.summary = plain(itemSummary.isEmpty() ? itemDescription : itemSummary);
                show.episodes.append(e);
            } else if (x.name() == u"image") {
                inImage = false;
            }
        }
    }
    if (x.hasError() && show.title.isEmpty()) {
        *error = QObject::tr("That isn't a podcast feed (%1)").arg(x.errorString());
        return {};
    }
    if (show.title.isEmpty()) {
        *error = QObject::tr("That feed has no title: is it a podcast?");
        return {};
    }
    if (show.author.isEmpty()) show.author = managingEditor;
    show.description = plain(itunesSummary.isEmpty() ? description : itunesSummary);
    std::stable_sort(show.episodes.begin(), show.episodes.end(), [](const Episode &a, const Episode &b) { return a.published > b.published; });
    return show;
}

Show merge(const Show &old, Show fresh)
{
    for (Episode &e : fresh.episodes) {
        for (const Episode &o : old.episodes) {
            if (o.guid != e.guid) continue;
            e.position = o.position;
            e.played = o.played;
            if (!o.file.isEmpty() && QFileInfo::exists(o.file)) e.file = o.file;
            break;
        }
    }
    if (!old.imageFile.isEmpty() && QFileInfo::exists(old.imageFile)) fresh.imageFile = old.imageFile;
    return fresh;
}

QString fileKey(const QString &address)
{
    quint64 h = 0xcbf29ce484222325ull;
    for (char b : address.toUtf8()) h = (h ^ uchar(b)) * 0x100000001b3ull;
    return QStringLiteral("%1").arg(h, 16, 16, QLatin1Char('0'));
}

QString extension(const QString &url)
{
    const QString path = url.section('?', 0, 0).section('#', 0, 0).toLower();
    for (const char *ext : {"m4a", "mp4", "aac", "ogg", "oga", "opus", "flac", "wav"})
        if (path.endsWith('.' + QLatin1String(ext))) return QLatin1String(ext);
    return QStringLiteral("mp3");
}

QString localPath(const QString &address)
{
    if (address.startsWith(QLatin1String("file:"))) return QUrl(address).toLocalFile();
    return address.contains(QLatin1String("://")) ? QString() : address;
}

QList<Show> load(const QString &file)
{
    QFile f(file);
    QList<Show> out;
    if (!f.open(QIODevice::ReadOnly)) return out;
    for (const QJsonValue sv : QJsonDocument::fromJson(f.readAll()).array()) {
        const QJsonObject o = sv.toObject();
        Show s;
        s.feed = o["feed"].toString();
        s.title = o["title"].toString();
        s.author = o["author"].toString();
        s.description = o["description"].toString();
        s.imageUrl = o["image_url"].toString();
        s.imageFile = o["image_file"].toString();
        for (const QJsonValue ev : o["episodes"].toArray()) {
            const QJsonObject eo = ev.toObject();
            Episode e;
            e.guid = eo["guid"].toString();
            e.title = eo["title"].toString();
            e.summary = eo["summary"].toString();
            e.url = eo["url"].toString();
            e.published = eo["published"].toInteger();
            e.seconds = eo["seconds"].toDouble();
            e.position = eo["position"].toDouble();
            e.played = eo["played"].toBool();
            e.file = eo["file"].toString();
            s.episodes.append(e);
        }
        out.append(s);
    }
    return out;
}

void save(const QString &file, const QList<Show> &shows)
{
    QJsonArray a;
    for (const Show &s : shows) {
        QJsonArray eps;
        for (const Episode &e : s.episodes)
            eps.append(QJsonObject{{"guid", e.guid}, {"title", e.title}, {"summary", e.summary}, {"url", e.url},
                                   {"published", e.published}, {"seconds", e.seconds}, {"position", e.position},
                                   {"played", e.played}, {"file", e.file}});
        a.append(QJsonObject{{"feed", s.feed}, {"title", s.title}, {"author", s.author}, {"description", s.description},
                             {"image_url", s.imageUrl}, {"image_file", s.imageFile}, {"episodes", eps}});
    }
    QSaveFile f(file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(a).toJson());
        f.commit();
    }
}

} // namespace Podcasts
