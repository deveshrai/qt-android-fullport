// Everything QML needs: the tiles with their latest values and history, every topic seen
// (the Explorer), alerts, and the connection (the demo home or a broker). Saved with
// QSettings; a dashboard can also be saved to a file and opened.
#pragma once
#include "demohome.h"
#include "mqttclient.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QTimer;

class Hub : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList tiles READ tiles NOTIFY tilesChanged)
    Q_PROPERTY(QVariantList topics READ topics NOTIFY topicsChanged)
    Q_PROPERTY(QVariantList alerts READ alerts NOTIFY alertsChanged)
    Q_PROPERTY(QVariantMap broker READ broker NOTIFY brokerChanged)
    Q_PROPERTY(bool demo READ demo NOTIFY brokerChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool online READ online NOTIFY statusChanged)
public:
    explicit Hub(QObject *parent = nullptr);

    // A tile: {kind (value, gauge, switch, slider, text), title, topic, command, field, unit,
    // low, high, color, above, below (NaN: none)} plus, read-only: value, text, history,
    // alert ("" or why), updated (ms).
    QVariantList tiles() const;
    QVariantList topics() const;   // [{topic, count, ago (s), payload}], by topic
    QVariantList alerts() const;   // [{tile, title, message, since, active}] newest first
    QVariantMap broker() const { return m_broker; }
    bool demo() const { return m_broker.value(QStringLiteral("demo")).toBool(); }
    QString status() const { return m_status; }
    bool online() const { return demo() || m_mqtt->state() == MqttClient::Connected; }

    Q_INVOKABLE void saveTile(int index, const QVariantMap &tile); // index -1 adds
    Q_INVOKABLE void removeTile(int index);
    Q_INVOKABLE void moveTile(int from, int to);
    Q_INVOKABLE void command(int index, const QVariant &value);    // a switch or slider
    Q_INVOKABLE void publish(const QString &topic, const QString &payload, bool retain);
    Q_INVOKABLE QVariantMap tileFor(const QString &topic) const;   // a guess at the right tile
    Q_INVOKABLE QString pretty(const QString &payload) const;      // JSON indented, else as is
    Q_INVOKABLE void setBroker(const QVariantMap &settings);       // reconnects
    Q_INVOKABLE void clearAlerts();
    Q_INVOKABLE QString saveDashboard(const QUrl &file) const;     // "" or what went wrong
    Q_INVOKABLE QString openDashboard(const QUrl &file);
    void warm(int seconds);                                        // run the demo ahead

    static double field(const QByteArray &payload, const QString &path, bool *ok); // "temperature", "sensor.temp", "values.0"

signals:
    void tilesChanged();
    void topicsChanged();
    void alertsChanged();
    void brokerChanged();
    void statusChanged();
    void alert(const QString &title, const QString &message);

private:
    struct Topic {
        QByteArray payload;
        int count = 0;
        qint64 at = 0;
    };
    void receive(const QString &topic, const QByteArray &payload);
    void applyToTiles(const QString &topic, const QByteArray &payload);
    void reconnect();
    void save();
    QList<QVariantMap> m_tiles;
    QHash<QString, Topic> m_topics;
    QVariantList m_alerts;
    QVariantMap m_broker;
    QString m_status;
    MqttClient *m_mqtt;
    DemoHome m_home;
    QTimer *m_demoTimer, *m_notify;
    bool m_tilesDirty = false, m_topicsDirty = false;
};
