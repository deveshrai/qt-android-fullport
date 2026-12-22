// Money in cents (hundredths of the currency), tax and discount in basis points (1% = 100),
// time in minutes.
#pragma once
#include <QString>
#include <QStringList>

namespace Money {
const QStringList &currencies();                 // USD, EUR, GBP, INR, CAD, AUD, JPY, CHF
QString format(qint64 cents, const QString &currency);
qint64 parse(const QString &text, bool *ok = nullptr); // "95", "95.50", "1,200" → cents
QString percent(int bp);                          // 850 → "8.5"
int parsePercent(const QString &text, bool *ok = nullptr);
QString hours(int minutes);                       // 90 → "1:30"
QString hoursDecimal(int minutes);                // 90 → "1.5 h"
int parseDuration(const QString &text);           // "1:30", "1.5", "90m", "1h 30m" → 90; -1 if not
}
