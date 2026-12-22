// Stock data from free services that need no API key, as plain maps (so Qt Widgets and QML
// read them the same way):
//
//   Quote and daily (or weekly) prices   Yahoo Finance chart API
//   Sector and industry                  Yahoo Finance search
//   The company's SEC id (CIK)           SEC EDGAR's search index
//   Address, incorporation, filings      SEC EDGAR submissions
//
// load() answers with loaded() or failed(); a slow answer never replaces a newer one.
// quote() answers with quoted(), for watchlists.
#pragma once
#include <QJsonObject>
#include <QObject>
#include <QVariantMap>

#include <functional>

class QNetworkAccessManager;

class StockData : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit StockData(QObject *parent = nullptr);

    // "1 month", "3 months", "6 months", "1 year", "5 years" (weekly)
    Q_INVOKABLE static QStringList ranges();
    Q_INVOKABLE static QString normalize(const QString &ticker); // "" when it can't be one
    Q_INVOKABLE void load(const QString &ticker, int range);
    Q_INVOKABLE void quote(const QString &ticker);
    bool busy() const { return m_pending > 0; }

    // Parsing, separate from fetching.
    static QVariantMap parseChart(const QJsonObject &chart, QString *error);
    static QVariantMap parseSubmissions(const QJsonObject &v);
    static QString parseSecSearch(const QJsonObject &v, const QString &ticker);

signals:
    // {quote: {symbol, name, currency, exchange, price, previousClose, change, changePercent,
    //          dayLow, dayHigh, yearLow, yearHigh, volume},
    //  bars: [{time (ms), open, high, low, close, volume}] oldest first,
    //  company: {sector, industry, cik, secName, sic, address, incorporated, fiscalYearEnd,
    //            website, reportForm, reportDate, reportUrl},
    //  links: {yahoo, sec, report, website} ("" when there's nowhere to go)}
    void loaded(const QVariantMap &data);
    void failed(const QString &ticker, const QString &message);
    void quoted(const QString &ticker, const QVariantMap &quote);
    void busyChanged();

private:
    void get(const QString &url, const QString &ticker, std::function<void(const QJsonObject &, const QString &)> done);
    QNetworkAccessManager *m_net;
    int m_generation = 0;
    int m_pending = 0;
};
