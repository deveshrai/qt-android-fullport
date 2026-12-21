// Amounts as people read and type them.
#pragma once

#include <QString>

namespace Money {

QString symbol(const QString &code);
// 123456 cents → "$1,234.56"; negative amounts get a leading "-".
QString format(qint64 cents, const QString &code = QStringLiteral("USD"));
// With a sign either way: "+$5,200.00", "-$6.50".
QString signedFormat(qint64 cents, const QString &code = QStringLiteral("USD"));
// Whole units for chart labels: "$3,020", "$12k".
QString shortFormat(qint64 cents, const QString &code = QStringLiteral("USD"));
// What someone typed ("12.5", "1,200", "$8.99") as positive cents; -1 if it isn't an amount.
qint64 parse(const QString &text);

} // namespace Money
