// A small MQTT 3.1.1 client on Qt Network: connect (plain or TLS, user name and password),
// subscribe at QoS 0, publish (retained or not), keep alive, and come back by itself after a
// dropped link, waiting longer between tries. Enough for a dashboard; no QoS 2, no will.
#pragma once
#include <QObject>
#include <QStringList>

class QSslSocket;
class QTimer;

class MqttClient : public QObject
{
    Q_OBJECT
public:
    struct Settings {
        QString host;
        quint16 port = 1883;
        bool tls = false;
        QString user, password, clientId, caFile;
        QStringList topics;
    };
    enum State { Disconnected, Connecting, Connected };

    explicit MqttClient(QObject *parent = nullptr);
    void open(const Settings &settings);
    void close();
    void publish(const QString &topic, const QByteArray &payload, bool retain = false);
    State state() const { return m_state; }

signals:
    void stateChanged(MqttClient::State state, const QString &message);
    void message(const QString &topic, const QByteArray &payload, bool retain);

private:
    void connectNow();
    void onConnected();
    void onReadyRead();
    void onDropped(const QString &why);
    void handle(quint8 type, quint8 flags, const QByteArray &body);
    void send(quint8 header, const QByteArray &body);
    void setState(State s, const QString &message);
    static QByteArray string(const QString &s);

    Settings m_settings;
    QSslSocket *m_socket;
    QTimer *m_ping, *m_retry;
    QByteArray m_buffer;
    State m_state = Disconnected;
    quint16 m_packetId = 1;
    int m_retryDelay = 1000;
    bool m_wanted = false;
};
