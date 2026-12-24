// The demo home: a simulated house that sends readings as a broker would, and obeys its porch
// light and dimmer, so the app can be tried without one.
#pragma once
#include <QByteArray>
#include <QList>
#include <QString>

class DemoHome
{
public:
    struct Message {
        QString topic;
        QByteArray payload;
        bool retain;
    };
    QList<Message> retained();          // everything as it is now
    QList<Message> step(double dt);     // the readings dt seconds on
    QList<Message> receive(const QString &topic, const QByteArray &payload);

private:
    double noise();
    double m_t = 0;
    quint64 m_seed = 0x2545f4914f6cdd1dULL;
    bool m_porch = true;
    double m_dimmer = 60;
    bool m_doorOpen = false;
    double m_freezer = -18;
};
