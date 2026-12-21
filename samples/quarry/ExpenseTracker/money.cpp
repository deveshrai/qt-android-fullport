#include "money.h"

#include <QRegularExpression>

namespace Money {

QString symbol(const QString &code)
{
    if (code == QLatin1String("USD"))
        return QStringLiteral("$");
    if (code == QLatin1String("EUR"))
        return QStringLiteral("€");
    if (code == QLatin1String("GBP"))
        return QStringLiteral("£");
    return code + QLatin1Char(' ');
}

static QString digits(qint64 cents)
{
    const quint64 c = quint64(cents < 0 ? -cents : cents);
    const QString whole = QString::number(c / 100);
    QString grouped;
    for (int i = 0; i < whole.size(); ++i) {
        if (i > 0 && (whole.size() - i) % 3 == 0)
            grouped += QLatin1Char(',');
        grouped += whole.at(i);
    }
    return grouped + QLatin1Char('.') + QStringLiteral("%1").arg(c % 100, 2, 10, QLatin1Char('0'));
}

QString format(qint64 cents, const QString &code)
{
    return (cents < 0 ? QStringLiteral("-") : QString()) + symbol(code) + digits(cents);
}

QString signedFormat(qint64 cents, const QString &code)
{
    return cents > 0 ? QLatin1Char('+') + format(cents, code) : format(cents, code);
}

QString shortFormat(qint64 cents, const QString &code)
{
    const qint64 units = (cents < 0 ? -cents : cents) / 100;
    const QString sign = cents < 0 ? QStringLiteral("-") : QString();
    if (units >= 10000)
        return sign + symbol(code) + QString::number((units + 500) / 1000) + QLatin1Char('k');
    QString d = digits(units * 100);
    d.chop(3); // ".00"
    return sign + symbol(code) + d;
}

qint64 parse(const QString &text)
{
    QString t = text.trimmed();
    t.remove(QRegularExpression(QStringLiteral("[^0-9.]")));
    if (t.isEmpty() || t.count(QLatin1Char('.')) > 1)
        return -1;
    const int dot = t.indexOf(QLatin1Char('.'));
    QString whole = dot < 0 ? t : t.left(dot);
    QString frac = dot < 0 ? QString() : t.mid(dot + 1);
    if (frac.size() > 2)
        return -1;
    while (frac.size() < 2)
        frac += QLatin1Char('0');
    if (whole.isEmpty())
        whole = QStringLiteral("0");
    bool ok1 = false, ok2 = false;
    const qint64 w = whole.toLongLong(&ok1);
    const qint64 f = frac.toLongLong(&ok2);
    return ok1 && ok2 ? w * 100 + f : -1;
}

} // namespace Money
