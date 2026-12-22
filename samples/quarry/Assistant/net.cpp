#include "net.h"

#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

#include <memory>

namespace Net {

QString Result::reason() const
{
    if (!error.isEmpty())
        return error;
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    QString why = o.value(QLatin1String("error")).toObject().value(QLatin1String("message")).toString();
    if (why.isEmpty())
        why = o.value(QLatin1String("error")).toString();
    if (why.isEmpty())
        why = QString::fromUtf8(body).trimmed().left(300);
    return why.isEmpty() ? QStringLiteral("it refused (HTTP %1)").arg(status) : why;
}

Result request(const QByteArray &verb, const QUrl &url, const QByteArray &body, const Headers &headers, int timeoutMs,
               const std::atomic<bool> *stop, const std::function<void(const QByteArray &)> &onLine, qint64 limit)
{
    // One manager per thread, made on first use (it belongs to the thread that made it).
    thread_local std::unique_ptr<QNetworkAccessManager> nam;
    if (!nam)
        nam = std::make_unique<QNetworkAccessManager>();
    Result r;
    if (!url.isValid() || (url.scheme() != QLatin1String("http") && url.scheme() != QLatin1String("https"))) {
        r.error = QStringLiteral("%1 isn't an http(s) address").arg(url.toString());
        return r;
    }
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, userAgent);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    for (const auto &[k, v] : headers)
        req.setRawHeader(k, v);
    QNetworkReply *reply = nam->sendCustomRequest(req, verb, body);
    QEventLoop loop;
    QByteArray pending;
    bool tooBig = false;
    auto drain = [&](bool all) {
        QByteArray chunk = reply->readAll();
        if (!onLine) {
            r.body += chunk;
            if (r.body.size() > limit) {
                tooBig = true;
                reply->abort();
            }
            return;
        }
        pending += chunk;
        qsizetype nl;
        while ((nl = pending.indexOf('\n')) >= 0) {
            QByteArray line = pending.left(nl);
            pending.remove(0, nl + 1);
            if (line.endsWith('\r')) line.chop(1);
            // A refusal's body isn't a stream: keep it to report.
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status >= 400) r.body += line + '\n';
            else onLine(line);
        }
        if (all && !pending.isEmpty()) {
            onLine(pending);
            pending.clear();
        }
    };
    QObject::connect(reply, &QNetworkReply::readyRead, &loop, [&] { drain(false); });
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer timeout;
    timeout.setSingleShot(true);
    bool timedOut = false;
    QObject::connect(&timeout, &QTimer::timeout, &loop, [&] { timedOut = true; reply->abort(); });
    timeout.start(timeoutMs);
    QTimer poll;
    bool stopped = false;
    if (stop) {
        QObject::connect(&poll, &QTimer::timeout, &loop, [&] {
            if (*stop) { stopped = true; reply->abort(); }
        });
        poll.start(100);
    }
    if (!reply->isFinished())
        loop.exec();
    if (!stopped && !timedOut && !tooBig)
        drain(true);
    r.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    for (const auto &h : reply->rawHeaderPairs())
        r.headers.append(h);
    if (timedOut) r.error = QStringLiteral("no answer in %1 s").arg(timeoutMs / 1000);
    else if (tooBig) r.error = QStringLiteral("the answer is too big");
    else if (stopped) r.error = QStringLiteral("stopped");
    else if (reply->error() != QNetworkReply::NoError && r.status == 0) r.error = reply->errorString();
    delete reply; // finished: safe now, and this thread may not run an event loop again
    return r;
}

} // namespace Net
