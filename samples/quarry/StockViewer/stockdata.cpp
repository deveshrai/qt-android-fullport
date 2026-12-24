#include "stockdata.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QUrl>

#include <cmath>
#include <memory>

StockData::StockData(QObject *parent)
    : QObject(parent), m_net(new QNetworkAccessManager(this))
{
    m_net->setTransferTimeout(20000);
}

QStringList StockData::ranges()
{
    return {tr("1 month"), tr("3 months"), tr("6 months"), tr("1 year"), tr("5 years")};
}

QString StockData::normalize(const QString &ticker)
{
    const QString t = ticker.trimmed().toUpper();
    static const QRegularExpression ok(QStringLiteral("^[A-Z0-9.\\-^=]{1,12}$"));
    return ok.match(t).hasMatch() ? t : QString();
}

void StockData::get(const QString &url, const QString &ticker, std::function<void(const QJsonObject &, const QString &)> done)
{
    QNetworkRequest request{QUrl(url)};
    // SEC asks automated clients to say what they are.
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Qt-stock-sample/1.0"));
    QNetworkReply *reply = m_net->get(request);
    ++m_pending;
    emit busyChanged();
    connect(reply, &QNetworkReply::finished, this, [this, reply, ticker, done, url] {
        reply->deleteLater();
        --m_pending;
        emit busyChanged();
        const QString host = QUrl(url).host();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray body = reply->readAll();
        if (status == 404 && body.isEmpty())
            return done({}, tr("No data for %1.").arg(ticker));
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(body, &err);
        if (reply->error() != QNetworkReply::NoError && !doc.isObject())
            return done({}, tr("Couldn't reach %1: %2").arg(host, reply->errorString()));
        if (!doc.isObject())
            return done({}, tr("%1 sent something unexpected.").arg(host));
        done(doc.object(), QString());
    });
}

void StockData::load(const QString &tickerText, int range)
{
    const QString ticker = normalize(tickerText);
    if (ticker.isEmpty()) {
        emit failed(tickerText, tr("“%1” isn't a ticker.").arg(tickerText.trimmed()));
        return;
    }
    static const char *yahooRange[] = {"1mo", "3mo", "6mo", "1y", "5y"};
    range = std::clamp(range, 0, 4);
    const int generation = ++m_generation;
    // The chart is required; sector/industry and the SEC details are best effort, so a fund
    // or a foreign listing still shows its prices. Everything is gathered, then sent once.
    auto result = std::make_shared<QVariantMap>();
    auto company = std::make_shared<QVariantMap>();
    auto waiting = std::make_shared<int>(3);
    auto finish = [this, generation, result, company, waiting, ticker] {
        if (--*waiting > 0 || generation != m_generation)
            return;
        if (result->isEmpty())
            return;
        (*result)[QStringLiteral("company")] = *company;
        const QVariantMap q = result->value(QStringLiteral("quote")).toMap();
        const QString cik = company->value(QStringLiteral("cik")).toString();
        const QString site = company->value(QStringLiteral("website")).toString();
        (*result)[QStringLiteral("links")] = QVariantMap{
            {QStringLiteral("yahoo"), QStringLiteral("https://finance.yahoo.com/quote/") + q.value(QStringLiteral("symbol")).toString()},
            {QStringLiteral("sec"), cik.isEmpty() ? QString() : QStringLiteral("https://www.sec.gov/cgi-bin/browse-edgar?action=getcompany&CIK=%1&owner=include&count=40").arg(cik)},
            {QStringLiteral("report"), company->value(QStringLiteral("reportUrl")).toString()},
            {QStringLiteral("website"), site.isEmpty() ? QString() : site.startsWith(QLatin1String("http")) ? site : QStringLiteral("https://") + site}};
        emit loaded(*result);
    };

    get(QStringLiteral("https://query1.finance.yahoo.com/v8/finance/chart/%1?range=%2&interval=%3")
            .arg(QString::fromLatin1(QUrl::toPercentEncoding(ticker)), QLatin1String(yahooRange[range]), range == 4 ? QStringLiteral("1wk") : QStringLiteral("1d")),
        ticker, [this, generation, result, finish, ticker](const QJsonObject &v, const QString &error) {
            QString problem = error;
            if (problem.isEmpty())
                *result = parseChart(v, &problem);
            if (!problem.isEmpty() && generation == m_generation) {
                result->clear();
                emit failed(ticker, problem);
            }
            finish();
        });
    get(QStringLiteral("https://query1.finance.yahoo.com/v1/finance/search?q=%1&quotesCount=5&newsCount=0").arg(QString::fromLatin1(QUrl::toPercentEncoding(ticker))),
        ticker, [company, finish, ticker](const QJsonObject &v, const QString &) {
            for (const QJsonValue &q : v.value(QStringLiteral("quotes")).toArray()) {
                if (q[QStringLiteral("symbol")].toString() == ticker) {
                    // Some of Yahoo's answers lack the display names.
                    (*company)[QStringLiteral("sector")] = q[QStringLiteral("sectorDisp")].toString(q[QStringLiteral("sector")].toString());
                    (*company)[QStringLiteral("industry")] = q[QStringLiteral("industryDisp")].toString(q[QStringLiteral("industry")].toString());
                }
            }
            finish();
        });
    get(QStringLiteral("https://efts.sec.gov/LATEST/search-index?keysTyped=%1").arg(QString::fromLatin1(QUrl::toPercentEncoding(ticker))), ticker,
        [this, company, finish, ticker](const QJsonObject &v, const QString &) {
            const QString cik = parseSecSearch(v, ticker);
            if (cik.isEmpty())
                return finish();
            get(QStringLiteral("https://data.sec.gov/submissions/CIK%1.json").arg(cik), ticker,
                [company, finish](const QJsonObject &sub, const QString &error) {
                    if (error.isEmpty()) {
                        const QVariantMap c = parseSubmissions(sub);
                        for (auto it = c.begin(); it != c.end(); ++it)
                            (*company)[it.key()] = it.value();
                    }
                    finish();
                });
        });
}

void StockData::quote(const QString &tickerText)
{
    const QString ticker = normalize(tickerText);
    get(QStringLiteral("https://query1.finance.yahoo.com/v8/finance/chart/%1?range=5d&interval=1d").arg(QString::fromLatin1(QUrl::toPercentEncoding(ticker))),
        ticker, [this, ticker](const QJsonObject &v, const QString &error) {
            QString problem = error;
            const QVariantMap data = problem.isEmpty() ? parseChart(v, &problem) : QVariantMap();
            if (problem.isEmpty())
                emit quoted(ticker, data.value(QStringLiteral("quote")).toMap());
        });
}

QVariantMap StockData::parseChart(const QJsonObject &v, QString *error)
{
    const QJsonObject chart = v.value(QStringLiteral("chart")).toObject();
    const QString desc = chart.value(QStringLiteral("error")).toObject().value(QStringLiteral("description")).toString();
    if (!desc.isEmpty()) {
        *error = desc;
        return {};
    }
    const QJsonObject r = chart.value(QStringLiteral("result")).toArray().at(0).toObject();
    if (r.isEmpty()) {
        *error = tr("No such ticker.");
        return {};
    }
    const QJsonObject m = r.value(QStringLiteral("meta")).toObject();
    auto f = [&m](const char *k) { return m.value(QLatin1String(k)).toDouble(); };
    QVariantMap quote{
        {QStringLiteral("symbol"), m.value(QStringLiteral("symbol")).toString()},
        {QStringLiteral("name"), m.value(QStringLiteral("longName")).toString(m.value(QStringLiteral("shortName")).toString())},
        {QStringLiteral("currency"), m.value(QStringLiteral("currency")).toString()},
        {QStringLiteral("exchange"), m.value(QStringLiteral("fullExchangeName")).toString()},
        {QStringLiteral("price"), f("regularMarketPrice")},
        {QStringLiteral("dayLow"), f("regularMarketDayLow")},
        {QStringLiteral("dayHigh"), f("regularMarketDayHigh")},
        {QStringLiteral("yearLow"), f("fiftyTwoWeekLow")},
        {QStringLiteral("yearHigh"), f("fiftyTwoWeekHigh")},
        {QStringLiteral("volume"), f("regularMarketVolume")},
    };
    double previous = m.contains(QStringLiteral("previousClose")) ? f("previousClose") : f("chartPreviousClose");

    // Days without a close (a holiday mid-range, a day that hasn't closed) are skipped.
    const QJsonArray times = r.value(QStringLiteral("timestamp")).toArray();
    const QJsonObject q = r.value(QStringLiteral("indicators")).toObject().value(QStringLiteral("quote")).toArray().at(0).toObject();
    auto col = [&q](const char *k, int i) { return q.value(QLatin1String(k)).toArray().at(i); };
    QVariantList bars;
    for (int i = 0; i < times.size(); ++i) {
        if (!col("close", i).isDouble())
            continue;
        bars << QVariantMap{{QStringLiteral("time"), qint64(times.at(i).toDouble()) * 1000},
                            {QStringLiteral("close"), col("close", i).toDouble()},
                            {QStringLiteral("open"), col("open", i).toDouble(qQNaN())},
                            {QStringLiteral("high"), col("high", i).toDouble(qQNaN())},
                            {QStringLiteral("low"), col("low", i).toDouble(qQNaN())},
                            {QStringLiteral("volume"), col("volume", i).toDouble()}};
    }
    // Over a range longer than a day, the meta's previous close is the one before the range;
    // the day's change is against the bar before the last.
    // When the latest price is newer than the last bar (the chart lags a day or two), the
    // last bar is the previous close.
    const qint64 marketTime = qint64(f("regularMarketTime")) * 1000;
    const qint64 lastBar = bars.isEmpty() ? 0 : bars.last().toMap().value(QStringLiteral("time")).toLongLong();
    const bool lagging = !bars.isEmpty() && marketTime && QDateTime::fromMSecsSinceEpoch(marketTime).date() > QDateTime::fromMSecsSinceEpoch(lastBar).date();
    if (lagging)
        previous = bars.last().toMap().value(QStringLiteral("close")).toDouble();
    else if (bars.size() >= 2)
        previous = bars.at(bars.size() - 2).toMap().value(QStringLiteral("close")).toDouble();
    const double price = quote.value(QStringLiteral("price")).toDouble();
    quote[QStringLiteral("previousClose")] = previous;
    quote[QStringLiteral("change")] = price - previous;
    quote[QStringLiteral("changePercent")] = previous ? (price - previous) / previous * 100 : 0.0;
    quote[QStringLiteral("open")] = bars.isEmpty() || lagging ? qQNaN() : bars.last().toMap().value(QStringLiteral("open")).toDouble();
    return {{QStringLiteral("quote"), quote}, {QStringLiteral("bars"), bars}};
}

QString StockData::parseSecSearch(const QJsonObject &v, const QString &ticker)
{
    for (const QJsonValue &h : v.value(QStringLiteral("hits")).toObject().value(QStringLiteral("hits")).toArray()) {
        const QStringList tickers = h[QStringLiteral("_source")][QStringLiteral("tickers")].toString().split(QLatin1Char(','));
        const QString id = h[QStringLiteral("_id")].toString();
        static const QRegularExpression digits(QStringLiteral("^\\d+$"));
        for (const QString &t : tickers)
            if (t.trimmed().compare(ticker, Qt::CaseInsensitive) == 0 && digits.match(id).hasMatch())
                return id.rightJustified(10, QLatin1Char('0'));
    }
    return {};
}

// SEC writes addresses in capitals: ONE APPLE PARK WAY → One Apple Park Way (state codes stay).
static QString titlecase(const QString &text)
{
    QStringList words = text.split(QLatin1Char(' '));
    for (QString &w : words) {
        if (w.size() <= 2 || w.contains(QRegularExpression(QStringLiteral("\\d"))))
            continue;
        w = w.left(1).toUpper() + w.mid(1).toLower();
    }
    return words.join(QLatin1Char(' '));
}

QVariantMap StockData::parseSubmissions(const QJsonObject &v)
{
    auto s = [&v](const char *k) { return v.value(QLatin1String(k)).toString().trimmed(); };
    const QString cik = s("cik").rightJustified(10, QLatin1Char('0'));
    const QJsonObject a = v.value(QStringLiteral("addresses")).toObject().value(QStringLiteral("business")).toObject();
    auto part = [&a](const char *k) { return a.value(QLatin1String(k)).toString().trimmed(); };
    QStringList cityLine;
    for (const char *k : {"city", "stateOrCountry", "zipCode"})
        if (!part(k).isEmpty())
            cityLine << part(k);
    QStringList address;
    for (const QString &p : {part("street1"), part("street2"), cityLine.join(QLatin1Char(' '))})
        if (!p.isEmpty())
            address << p;

    QVariantMap c{{QStringLiteral("cik"), cik},
                  {QStringLiteral("secName"), s("name")},
                  {QStringLiteral("sic"), s("sicDescription")},
                  {QStringLiteral("address"), titlecase(address.join(QStringLiteral(", ")))},
                  {QStringLiteral("incorporated"), s("stateOfIncorporation")},
                  {QStringLiteral("fiscalYearEnd"), s("fiscalYearEnd")},
                  {QStringLiteral("website"), s("website")}};
    // Filings are newest first: the latest annual report.
    const QJsonObject recent = v.value(QStringLiteral("filings")).toObject().value(QStringLiteral("recent")).toObject();
    const QJsonArray forms = recent.value(QStringLiteral("form")).toArray();
    for (int i = 0; i < forms.size(); ++i) {
        const QString form = forms.at(i).toString();
        if (form != u"10-K" && form != u"20-F")
            continue;
        const QString accession = recent.value(QStringLiteral("accessionNumber")).toArray().at(i).toString().remove(QLatin1Char('-'));
        const QString doc = recent.value(QStringLiteral("primaryDocument")).toArray().at(i).toString();
        QString plainCik = cik;
        while (plainCik.startsWith(QLatin1Char('0')))
            plainCik.remove(0, 1);
        c[QStringLiteral("reportForm")] = form;
        c[QStringLiteral("reportDate")] = recent.value(QStringLiteral("filingDate")).toArray().at(i).toString();
        c[QStringLiteral("reportUrl")] = QStringLiteral("https://www.sec.gov/Archives/edgar/data/%1/%2/%3").arg(plainCik, accession, doc);
        break;
    }
    return c;
}
