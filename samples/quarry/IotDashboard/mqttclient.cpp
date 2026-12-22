#include "mqttclient.h"

#include <QFile>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QTimer>

MqttClient::MqttClient(QObject *parent)
    : QObject(parent), m_socket(new QSslSocket(this)), m_ping(new QTimer(this)), m_retry(new QTimer(this))
{
    m_ping->setInterval(25000);
    m_retry->setSingleShot(true);
    connect(m_ping, &QTimer::timeout, this, [this] { send(0xC0, {}); }); // PINGREQ
    connect(m_retry, &QTimer::timeout, this, &MqttClient::connectNow);
    connect(m_socket, &QSslSocket::connected, this, [this] { if (!m_settings.tls) onConnected(); });
    connect(m_socket, &QSslSocket::encrypted, this, &MqttClient::onConnected);
    connect(m_socket, &QSslSocket::readyRead, this, &MqttClient::onReadyRead);
    connect(m_socket, &QSslSocket::disconnected, this, [this] { onDropped(tr("The broker closed the connection.")); });
    connect(m_socket, &QSslSocket::errorOccurred, this, [this](QAbstractSocket::SocketError e) {
        switch (e) {
        case QAbstractSocket::HostNotFoundError: onDropped(tr("There's no broker called %1.").arg(m_settings.host)); break;
        case QAbstractSocket::ConnectionRefusedError: onDropped(tr("%1 refused the connection on port %2.").arg(m_settings.host).arg(m_settings.port)); break;
        case QAbstractSocket::SocketTimeoutError: onDropped(tr("%1 didn't answer.").arg(m_settings.host)); break;
        case QAbstractSocket::RemoteHostClosedError: break; // disconnected() says it
        default: onDropped(m_socket->errorString());
        }
    });
    connect(m_socket, &QSslSocket::sslErrors, this, [this](const QList<QSslError> &errors) {
        if (!errors.isEmpty())
            onDropped(tr("The broker's certificate isn't trusted: %1").arg(errors.first().errorString()));
    });
}

void MqttClient::open(const Settings &settings)
{
    close();
    m_settings = settings;
    m_wanted = true;
    m_retryDelay = 1000;
    connectNow();
}

void MqttClient::close()
{
    m_wanted = false;
    m_retry->stop();
    m_ping->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        if (m_state == Connected)
            send(0xE0, {}); // DISCONNECT
        m_socket->blockSignals(true);
        m_socket->abort();
        m_socket->blockSignals(false);
    }
    setState(Disconnected, tr("Not connected."));
}

void MqttClient::connectNow()
{
    m_buffer.clear();
    setState(Connecting, tr("Connecting to %1:%2…").arg(m_settings.host).arg(m_settings.port));
    if (m_settings.tls) {
        QSslConfiguration config = QSslConfiguration::defaultConfiguration();
        if (!m_settings.caFile.isEmpty()) {
            QFile ca(m_settings.caFile);
            if (ca.open(QIODevice::ReadOnly))
                config.setCaCertificates(QSslCertificate::fromData(ca.readAll()) + config.caCertificates());
        }
        m_socket->setSslConfiguration(config);
        m_socket->connectToHostEncrypted(m_settings.host, m_settings.port);
    } else {
        m_socket->connectToHost(m_settings.host, m_settings.port);
    }
}

QByteArray MqttClient::string(const QString &s)
{
    const QByteArray utf8 = s.toUtf8();
    QByteArray out;
    out.append(char(utf8.size() >> 8)).append(char(utf8.size() & 0xff)).append(utf8);
    return out;
}

void MqttClient::send(quint8 header, const QByteArray &body)
{
    QByteArray packet(1, char(header));
    int length = int(body.size());
    do { // the remaining length, 7 bits a byte
        quint8 byte = length % 128;
        length /= 128;
        if (length > 0)
            byte |= 0x80;
        packet.append(char(byte));
    } while (length > 0);
    packet.append(body);
    m_socket->write(packet);
}

void MqttClient::onConnected()
{
    // CONNECT: protocol "MQTT" level 4, clean session, keep alive 30 s.
    quint8 flags = 0x02;
    QByteArray payload = string(m_settings.clientId);
    if (!m_settings.user.isEmpty()) {
        flags |= 0x80;
        payload += string(m_settings.user);
        if (!m_settings.password.isEmpty()) {
            flags |= 0x40;
            payload += string(m_settings.password);
        }
    }
    QByteArray body = string(QStringLiteral("MQTT"));
    body.append(char(4)).append(char(flags)).append(char(0)).append(char(30));
    send(0x10, body + payload);
}

void MqttClient::onReadyRead()
{
    m_buffer += m_socket->readAll();
    for (;;) {
        if (m_buffer.size() < 2)
            return;
        int length = 0, multiplier = 1, i = 1;
        quint8 byte;
        do {
            if (i >= m_buffer.size())
                return;
            byte = quint8(m_buffer.at(i++));
            length += (byte & 0x7f) * multiplier;
            multiplier *= 128;
        } while (byte & 0x80);
        if (m_buffer.size() < i + length)
            return;
        const quint8 header = quint8(m_buffer.at(0));
        const QByteArray body = m_buffer.mid(i, length);
        m_buffer.remove(0, i + length);
        handle(header >> 4, header & 0x0f, body);
    }
}

void MqttClient::handle(quint8 type, quint8 flags, const QByteArray &body)
{
    switch (type) {
    case 2: { // CONNACK
        const int code = body.size() >= 2 ? quint8(body.at(1)) : 255;
        if (code != 0) {
            static const char *why[] = {"", "The broker doesn't speak MQTT 3.1.1.", "The broker refused the client id.",
                                        "The broker isn't available.", "The broker refused the user name or password.",
                                        "The broker says this client isn't allowed."};
            onDropped(code <= 5 ? tr(why[code]) : tr("The broker refused the connection (%1).").arg(code));
            return;
        }
        m_retryDelay = 1000;
        m_ping->start();
        // SUBSCRIBE to every topic filter at QoS 0.
        if (!m_settings.topics.isEmpty()) {
            QByteArray sub;
            sub.append(char(m_packetId >> 8)).append(char(m_packetId & 0xff));
            ++m_packetId;
            for (const QString &t : m_settings.topics)
                sub += string(t) + QByteArray(1, 0);
            send(0x82, sub);
        }
        setState(Connected, tr("Connected to %1.").arg(m_settings.host));
        break;
    }
    case 3: { // PUBLISH
        if (body.size() < 2)
            return;
        const int topicLength = (quint8(body.at(0)) << 8) | quint8(body.at(1));
        const QString topic = QString::fromUtf8(body.mid(2, topicLength));
        int at = 2 + topicLength;
        const int qos = (flags >> 1) & 3;
        if (qos > 0) {
            const QByteArray id = body.mid(at, 2);
            at += 2;
            if (qos == 1)
                send(0x40, id); // PUBACK
        }
        emit message(topic, body.mid(at), flags & 1);
        break;
    }
    default: // SUBACK, PINGRESP, PUBACK: nothing to do
        break;
    }
}

void MqttClient::publish(const QString &topic, const QByteArray &payload, bool retain)
{
    if (m_state == Connected)
        send(0x30 | (retain ? 1 : 0), string(topic) + payload);
}

void MqttClient::onDropped(const QString &why)
{
    m_ping->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->blockSignals(true);
        m_socket->abort();
        m_socket->blockSignals(false);
    }
    if (!m_wanted)
        return;
    // Try again, waiting longer each time (up to a minute).
    setState(Connecting, tr("%1 Trying again in %2 s.").arg(why).arg(m_retryDelay / 1000));
    m_retry->start(m_retryDelay);
    m_retryDelay = std::min(m_retryDelay * 2, 60000);
}

void MqttClient::setState(State s, const QString &message)
{
    m_state = s;
    emit stateChanged(s, message);
}
