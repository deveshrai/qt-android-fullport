#include "hub.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QSettings>
#include <QTimer>
#include <QUrl>

#include <cmath>

static const QString kKey = QStringLiteral("dashboard");

// The tiles the demo home starts with.
static QList<QVariantMap> demoTiles()
{
    auto t = [](const char *kind, const char *title, const char *topic, const char *field, const char *unit, double low, double high,
                const char *color) {
        return QVariantMap{{QStringLiteral("kind"), QString::fromUtf8(kind)}, {QStringLiteral("title"), QString::fromUtf8(title)},
                           {QStringLiteral("topic"), QString::fromUtf8(topic)}, {QStringLiteral("field"), QString::fromUtf8(field)},
                           {QStringLiteral("unit"), QString::fromUtf8(unit)}, {QStringLiteral("low"), low}, {QStringLiteral("high"), high},
                           {QStringLiteral("color"), QString::fromUtf8(color)}, {QStringLiteral("command"), QString()},
                           {QStringLiteral("above"), qQNaN()}, {QStringLiteral("below"), qQNaN()}};
    };
    QList<QVariantMap> tiles{t("value", "Living room", "home/living/temperature", "", "°C", 10, 35, "#0284c7"),
                             t("gauge", "Bedroom humidity", "home/bedroom/climate", "humidity", "%", 0, 100, "#14b8a6"),
                             t("value", "Power use", "home/energy/power", "", "W", 0, 4000, "#f59e0b"),
                             t("gauge", "Solar", "home/solar", "watts", "W", 0, 3500, "#22c55e"),
                             t("switch", "Porch light", "home/porch/light", "", "", 0, 1, "#f59e0b"),
                             t("slider", "Kitchen dimmer", "home/kitchen/dimmer", "", "%", 0, 100, "#8b5cf6"),
                             t("value", "Freezer", "home/kitchen/freezer", "", "°C", -25, 0, "#06b6d4"),
                             t("text", "Front door", "home/front/door", "", "", 0, 1, "#64748b")};
    tiles[0][QStringLiteral("above")] = 26.0;
    tiles[4][QStringLiteral("command")] = QStringLiteral("home/porch/light/set");
    tiles[5][QStringLiteral("command")] = QStringLiteral("home/kitchen/dimmer/set");
    tiles[6][QStringLiteral("above")] = -12.0;
    return tiles;
}

static QVariantMap storable(const QVariantMap &tile)
{
    QVariantMap t = tile;
    for (const char *k : {"value", "text", "history", "alert", "updated"})
        t.remove(QLatin1String(k));
    // NaN isn't JSON: no limit is stored as null.
    for (const char *k : {"above", "below"})
        if (std::isnan(t.value(QLatin1String(k)).toDouble()) || !t.value(QLatin1String(k)).isValid())
            t[QLatin1String(k)] = QVariant();
    return t;
}

static QVariantMap readable(QVariantMap t)
{
    for (const char *k : {"above", "below"})
        if (t.value(QLatin1String(k)).isNull() || !t.value(QLatin1String(k)).isValid())
            t[QLatin1String(k)] = qQNaN();
    return t;
}

Hub::Hub(QObject *parent)
    : QObject(parent), m_mqtt(new MqttClient(this)), m_demoTimer(new QTimer(this)), m_notify(new QTimer(this))
{
    QSettings s;
    const QJsonObject saved = QJsonDocument::fromJson(s.value(kKey).toByteArray()).object();
    for (const QJsonValue &v : saved.value(QStringLiteral("tiles")).toArray())
        m_tiles << readable(v.toObject().toVariantMap());
    if (m_tiles.isEmpty() && !saved.contains(QStringLiteral("tiles")))
        m_tiles = demoTiles();
    m_broker = saved.value(QStringLiteral("broker")).toObject().toVariantMap();
    if (m_broker.isEmpty())
        m_broker = {{QStringLiteral("demo"), true}, {QStringLiteral("host"), QStringLiteral("test.mosquitto.org")}, {QStringLiteral("port"), 1883},
                    {QStringLiteral("tls"), false}, {QStringLiteral("user"), QString()}, {QStringLiteral("password"), QString()},
                    {QStringLiteral("clientId"), QStringLiteral("qt-iot-%1").arg(QRandomGenerator::global()->bounded(100000, 999999))},
                    {QStringLiteral("topics"), QStringLiteral("home/#")}, {QStringLiteral("caFile"), QString()}};

    // Changes reach the pages at most four times a second.
    m_notify->setInterval(250);
    connect(m_notify, &QTimer::timeout, this, [this] {
        if (m_tilesDirty)
            emit tilesChanged();
        if (m_topicsDirty)
            emit topicsChanged();
        m_tilesDirty = m_topicsDirty = false;
    });
    m_notify->start();
    m_demoTimer->setInterval(2000);
    connect(m_demoTimer, &QTimer::timeout, this, [this] {
        for (const auto &m : m_home.step(2))
            receive(m.topic, m.payload);
    });
    connect(m_mqtt, &MqttClient::message, this, [this](const QString &topic, const QByteArray &payload, bool) { receive(topic, payload); });
    connect(m_mqtt, &MqttClient::stateChanged, this, [this](MqttClient::State, const QString &message) {
        if (!demo()) {
            m_status = message;
            emit statusChanged();
        }
    });
    reconnect();
}

void Hub::reconnect()
{
    m_demoTimer->stop();
    m_mqtt->close();
    m_topics.clear();
    m_topicsDirty = true;
    if (demo()) {
        m_status = tr("The demo home: simulated, no broker needed.");
        for (const auto &m : m_home.retained())
            receive(m.topic, m.payload);
        m_demoTimer->start();
    } else {
        MqttClient::Settings s;
        QString host = m_broker.value(QStringLiteral("host")).toString().trimmed();
        s.tls = m_broker.value(QStringLiteral("tls")).toBool();
        if (host.startsWith(QLatin1String("mqtts://"))) {
            s.tls = true;
            host = host.mid(8);
        } else if (host.startsWith(QLatin1String("mqtt://"))) {
            host = host.mid(7);
        }
        if (host.contains(QLatin1Char(':'))) {
            s.port = quint16(host.section(QLatin1Char(':'), 1).toUInt());
            host = host.section(QLatin1Char(':'), 0, 0);
        } else {
            s.port = quint16(m_broker.value(QStringLiteral("port")).toUInt());
        }
        s.host = host;
        s.user = m_broker.value(QStringLiteral("user")).toString();
        s.password = m_broker.value(QStringLiteral("password")).toString();
        s.clientId = m_broker.value(QStringLiteral("clientId")).toString();
        s.caFile = m_broker.value(QStringLiteral("caFile")).toString();
        for (const QString &t : m_broker.value(QStringLiteral("topics")).toString().split(QRegularExpression(QStringLiteral("[,\\s]+")), Qt::SkipEmptyParts))
            s.topics << t;
        m_mqtt->open(s);
    }
    emit statusChanged();
}

void Hub::warm(int seconds)
{
    for (int t = 0; t < seconds; t += 2)
        for (const auto &m : m_home.step(2))
            if (demo())
                receive(m.topic, m.payload);
}

// --- Messages ---

double Hub::field(const QByteArray &payload, const QString &path, bool *ok)
{
    *ok = false;
    if (path.isEmpty()) {
        const QByteArray p = payload.trimmed();
        if (p.compare("ON", Qt::CaseInsensitive) == 0 || p == "true" || p.compare("open", Qt::CaseInsensitive) == 0) {
            *ok = true;
            return 1;
        }
        if (p.compare("OFF", Qt::CaseInsensitive) == 0 || p == "false" || p.compare("closed", Qt::CaseInsensitive) == 0) {
            *ok = true;
            return 0;
        }
        return p.toDouble(ok);
    }
    QJsonValue v = QJsonDocument::fromJson(payload).isArray() ? QJsonValue(QJsonDocument::fromJson(payload).array())
                                                              : QJsonValue(QJsonDocument::fromJson(payload).object());
    for (const QString &part : path.split(QLatin1Char('.'))) {
        bool isIndex = false;
        const int i = part.toInt(&isIndex);
        v = isIndex && v.isArray() ? v.toArray().at(i) : v.toObject().value(part);
    }
    if (v.isDouble()) {
        *ok = true;
        return v.toDouble();
    }
    if (v.isBool()) {
        *ok = true;
        return v.toBool() ? 1 : 0;
    }
    if (v.isString())
        return v.toString().toDouble(ok);
    return 0;
}

void Hub::receive(const QString &topic, const QByteArray &payload)
{
    Topic &t = m_topics[topic];
    t.payload = payload;
    ++t.count;
    t.at = QDateTime::currentMSecsSinceEpoch();
    m_topicsDirty = true;
    applyToTiles(topic, payload);
}

void Hub::applyToTiles(const QString &topic, const QByteArray &payload)
{
    for (int i = 0; i < m_tiles.size(); ++i) {
        QVariantMap &tile = m_tiles[i];
        if (tile.value(QStringLiteral("topic")).toString() != topic)
            continue;
        const QString path = tile.value(QStringLiteral("field")).toString();
        bool ok = false;
        const double v = field(payload, path, &ok);
        tile[QStringLiteral("text")] = path.isEmpty() ? QString::fromUtf8(payload) : (ok ? QString::number(v) : QString());
        tile[QStringLiteral("updated")] = QDateTime::currentMSecsSinceEpoch();
        m_tilesDirty = true;
        if (!ok)
            continue;
        tile[QStringLiteral("value")] = v;
        QVariantList history = tile.value(QStringLiteral("history")).toList();
        history << v;
        while (history.size() > 60)
            history.removeFirst();
        tile[QStringLiteral("history")] = history;

        // Limits: an alert starts when a reading goes past one, and ends when it comes back.
        const double above = tile.value(QStringLiteral("above")).toDouble(), below = tile.value(QStringLiteral("below")).toDouble();
        const QString title = tile.value(QStringLiteral("title")).toString(), unit = tile.value(QStringLiteral("unit")).toString();
        QString why;
        if (!std::isnan(above) && v > above)
            why = tr("%1 is %2%3, above %4%3").arg(title).arg(v).arg(unit).arg(above);
        else if (!std::isnan(below) && v < below)
            why = tr("%1 is %2%3, below %4%3").arg(title).arg(v).arg(unit).arg(below);
        const QString was = tile.value(QStringLiteral("alert")).toString();
        tile[QStringLiteral("alert")] = why;
        if (!why.isEmpty() && was.isEmpty()) {
            m_alerts.prepend(QVariantMap{{QStringLiteral("tile"), i}, {QStringLiteral("title"), title}, {QStringLiteral("message"), why},
                                         {QStringLiteral("since"), QDateTime::currentMSecsSinceEpoch()}, {QStringLiteral("active"), true}});
            emit alertsChanged();
            emit alert(title, why);
        } else if (why.isEmpty() && !was.isEmpty()) {
            for (QVariant &a : m_alerts) {
                QVariantMap m = a.toMap();
                if (m.value(QStringLiteral("tile")).toInt() == i && m.value(QStringLiteral("active")).toBool()) {
                    m[QStringLiteral("active")] = false;
                    m[QStringLiteral("ended")] = QDateTime::currentMSecsSinceEpoch();
                    a = m;
                }
            }
            emit alertsChanged();
        }
    }
}

QVariantList Hub::tiles() const
{
    QVariantList out;
    for (const QVariantMap &t : m_tiles)
        out << t;
    return out;
}

QVariantList Hub::topics() const
{
    QStringList names = m_topics.keys();
    names.sort();
    QVariantList out;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (const QString &n : names) {
        const Topic &t = m_topics.value(n);
        out << QVariantMap{{QStringLiteral("topic"), n}, {QStringLiteral("count"), t.count}, {QStringLiteral("ago"), (now - t.at) / 1000},
                           {QStringLiteral("payload"), QString::fromUtf8(t.payload)}};
    }
    return out;
}

QVariantList Hub::alerts() const { return m_alerts; }

void Hub::clearAlerts()
{
    QVariantList keep;
    for (const QVariant &a : m_alerts)
        if (a.toMap().value(QStringLiteral("active")).toBool())
            keep << a;
    m_alerts = keep;
    emit alertsChanged();
}

// --- Tiles ---

void Hub::saveTile(int index, const QVariantMap &tile)
{
    QVariantMap t = readable(tile);
    if (index >= 0 && index < m_tiles.size()) {
        const QVariantMap old = m_tiles.at(index);
        for (const char *k : {"history", "value", "text", "updated"})
            if (old.value(QStringLiteral("topic")) == t.value(QStringLiteral("topic")) && old.value(QStringLiteral("field")) == t.value(QStringLiteral("field")))
                t[QLatin1String(k)] = old.value(QLatin1String(k));
        m_tiles[index] = t;
    } else {
        m_tiles << t;
    }
    // Show what's already known for its topic.
    if (m_topics.contains(t.value(QStringLiteral("topic")).toString()))
        applyToTiles(t.value(QStringLiteral("topic")).toString(), m_topics.value(t.value(QStringLiteral("topic")).toString()).payload);
    save();
    emit tilesChanged();
}

void Hub::removeTile(int index)
{
    if (index < 0 || index >= m_tiles.size())
        return;
    m_tiles.removeAt(index);
    save();
    emit tilesChanged();
}

void Hub::moveTile(int from, int to)
{
    if (from < 0 || from >= m_tiles.size() || to < 0 || to >= m_tiles.size() || from == to)
        return;
    m_tiles.move(from, to);
    save();
    emit tilesChanged();
}

void Hub::command(int index, const QVariant &value)
{
    if (index < 0 || index >= m_tiles.size())
        return;
    const QVariantMap &t = m_tiles.at(index);
    const QString topic = t.value(QStringLiteral("command")).toString().trimmed().isEmpty() ? t.value(QStringLiteral("topic")).toString()
                                                                                         : t.value(QStringLiteral("command")).toString();
    const QString payload = t.value(QStringLiteral("kind")).toString() == u"switch" ? (value.toBool() ? QStringLiteral("ON") : QStringLiteral("OFF"))
                                                                         : QString::number(qRound(value.toDouble()));
    publish(topic, payload, false);
}

void Hub::publish(const QString &topic, const QString &payload, bool retain)
{
    if (demo()) {
        for (const auto &m : m_home.receive(topic, payload.toUtf8()))
            receive(m.topic, m.payload);
    } else {
        m_mqtt->publish(topic, payload.toUtf8(), retain);
    }
}

QVariantMap Hub::tileFor(const QString &topic) const
{
    const QByteArray payload = m_topics.value(topic).payload.trimmed();
    QString title = topic.section(QLatin1Char('/'), -1);
    if (!title.isEmpty())
        title[0] = title.at(0).toUpper();
    QVariantMap t{{QStringLiteral("kind"), QStringLiteral("text")}, {QStringLiteral("title"), title}, {QStringLiteral("topic"), topic},
                  {QStringLiteral("field"), QString()}, {QStringLiteral("unit"), QString()}, {QStringLiteral("low"), 0.0},
                  {QStringLiteral("high"), 100.0}, {QStringLiteral("color"), QStringLiteral("#0284c7")}, {QStringLiteral("command"), QString()},
                  {QStringLiteral("above"), qQNaN()}, {QStringLiteral("below"), qQNaN()}};
    bool ok = false;
    if (payload.compare("ON", Qt::CaseInsensitive) == 0 || payload.compare("OFF", Qt::CaseInsensitive) == 0) {
        t[QStringLiteral("kind")] = QStringLiteral("switch");
        t[QStringLiteral("command")] = topic + QStringLiteral("/set");
    } else if (const double v = payload.toDouble(&ok); ok) {
        t[QStringLiteral("kind")] = QStringLiteral("value");
        t[QStringLiteral("high")] = std::max(100.0, std::pow(10, std::ceil(std::log10(std::abs(v) + 1))));
    } else if (const QJsonObject o = QJsonDocument::fromJson(payload).object(); !o.isEmpty()) {
        for (auto it = o.begin(); it != o.end(); ++it)
            if (it.value().isDouble()) {
                t[QStringLiteral("kind")] = QStringLiteral("value");
                t[QStringLiteral("field")] = it.key();
                t[QStringLiteral("title")] = title + QStringLiteral(" ") + it.key();
                break;
            }
    }
    return t;
}

QString Hub::pretty(const QString &payload) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(payload.toUtf8());
    return doc.isNull() ? payload : QString::fromUtf8(doc.toJson(QJsonDocument::Indented)).trimmed();
}

void Hub::setBroker(const QVariantMap &settings)
{
    for (auto it = settings.begin(); it != settings.end(); ++it)
        m_broker[it.key()] = it.value();
    save();
    emit brokerChanged();
    reconnect();
}

// --- Saving ---

void Hub::save()
{
    QJsonArray tiles;
    for (const QVariantMap &t : m_tiles)
        tiles.append(QJsonObject::fromVariantMap(storable(t)));
    QSettings().setValue(kKey, QJsonDocument(QJsonObject{{QStringLiteral("tiles"), tiles}, {QStringLiteral("broker"), QJsonObject::fromVariantMap(m_broker)}})
                                   .toJson(QJsonDocument::Compact));
}

static QString path(const QUrl &url) { return url.isLocalFile() ? url.toLocalFile() : url.toString(); } // content: URIs on Android

QString Hub::saveDashboard(const QUrl &file) const
{
    QJsonArray tiles;
    for (const QVariantMap &t : m_tiles)
        tiles.append(QJsonObject::fromVariantMap(storable(t)));
    QVariantMap broker = m_broker;
    broker.remove(QStringLiteral("password")); // not into a file that may be shared
    QFile f(path(file));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return f.errorString();
    f.write(QJsonDocument(QJsonObject{{QStringLiteral("tiles"), tiles}, {QStringLiteral("broker"), QJsonObject::fromVariantMap(broker)}})
                .toJson(QJsonDocument::Indented));
    return {};
}

QString Hub::openDashboard(const QUrl &file)
{
    QFile f(path(file));
    if (!f.open(QIODevice::ReadOnly))
        return f.errorString();
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    if (!o.value(QStringLiteral("tiles")).isArray())
        return tr("That isn't a dashboard file.");
    m_tiles.clear();
    for (const QJsonValue &v : o.value(QStringLiteral("tiles")).toArray())
        m_tiles << readable(v.toObject().toVariantMap());
    const QVariantMap broker = o.value(QStringLiteral("broker")).toObject().toVariantMap();
    for (auto it = broker.begin(); it != broker.end(); ++it)
        m_broker[it.key()] = it.value();
    save();
    emit tilesChanged();
    emit brokerChanged();
    reconnect();
    return {};
}
