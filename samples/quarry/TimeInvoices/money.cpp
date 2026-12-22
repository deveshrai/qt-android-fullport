#include "money.h"

#include <QLocale>
#include <QRegularExpression>

#include <cmath>

namespace Money {

const QStringList &currencies()
{
    static const QStringList list{QStringLiteral("USD"), QStringLiteral("EUR"), QStringLiteral("GBP"),
                                  QStringLiteral("INR"), QStringLiteral("CAD"), QStringLiteral("AUD"),
                                  QStringLiteral("JPY"), QStringLiteral("CHF")};
    return list;
}

static QString symbol(const QString &c)
{
    if (c == u"USD") return QStringLiteral("$");
    if (c == u"EUR") return QStringLiteral("€");
    if (c == u"GBP") return QStringLiteral("£");
    if (c == u"INR") return QStringLiteral("₹");
    if (c == u"CAD") return QStringLiteral("CA$");
    if (c == u"AUD") return QStringLiteral("A$");
    if (c == u"JPY") return QStringLiteral("¥");
    return c + QLatin1Char(' ');
}

QString format(qint64 cents, const QString &currency)
{
    const QLocale en(QLocale::English);
    const bool whole = currency == u"JPY";
    const QString number = whole ? en.toString(qint64(std::llround(double(std::llabs(cents)) / 100.0)))
                                 : en.toString(double(std::llabs(cents)) / 100.0, 'f', 2);
    return (cents < 0 ? QStringLiteral("−") : QString()) + symbol(currency) + number;
}

qint64 parse(const QString &text, bool *ok)
{
    QString t = text.trimmed();
    t.remove(QLatin1Char(',')).remove(QRegularExpression(QStringLiteral("[^0-9.\\-]")));
    bool good = false;
    const double v = t.toDouble(&good);
    if (ok)
        *ok = good;
    return good ? std::llround(v * 100.0) : 0;
}

QString percent(int bp)
{
    return bp % 100 == 0 ? QString::number(bp / 100) : QString::number(bp / 100.0, 'g', 6);
}

int parsePercent(const QString &text, bool *ok)
{
    QString t = text.trimmed();
    t.remove(QLatin1Char('%'));
    bool good = false;
    const double v = t.isEmpty() ? 0 : t.toDouble(&good);
    if (t.isEmpty())
        good = true;
    if (ok)
        *ok = good && v >= 0 && v <= 100;
    return int(std::lround(v * 100));
}

QString hours(int minutes)
{
    return QStringLiteral("%1:%2").arg(minutes / 60).arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

QString hoursDecimal(int minutes)
{
    return QLocale(QLocale::English).toString(minutes / 60.0, 'f', minutes % 60 ? 1 : 0) + QStringLiteral(" h");
}

int parseDuration(const QString &text)
{
    const QString t = text.trimmed().toLower();
    QRegularExpressionMatch m;
    if ((m = QRegularExpression(QStringLiteral("^(\\d+):(\\d{1,2})$")).match(t)).hasMatch())
        return m.captured(1).toInt() * 60 + m.captured(2).toInt();
    if ((m = QRegularExpression(QStringLiteral("^(\\d+(?:\\.\\d+)?)\\s*h?$")).match(t)).hasMatch())
        return int(std::lround(m.captured(1).toDouble() * 60));
    if ((m = QRegularExpression(QStringLiteral("^(\\d+)\\s*m(?:in)?$")).match(t)).hasMatch())
        return m.captured(1).toInt();
    if ((m = QRegularExpression(QStringLiteral("^(\\d+)\\s*h\\s*(\\d+)\\s*m(?:in)?$")).match(t)).hasMatch())
        return m.captured(1).toInt() * 60 + m.captured(2).toInt();
    return -1;
}

} // namespace Money
