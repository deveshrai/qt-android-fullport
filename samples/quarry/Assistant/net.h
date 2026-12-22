// Blocking HTTP for the worker thread: a request that waits for its answer (with an
// event loop of its own), optionally handing over each line as it arrives, for streamed
// answers, and giving up when `stop` is set.
#pragma once

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

#include <atomic>
#include <functional>

namespace Net {

using Headers = QList<QPair<QByteArray, QByteArray>>;

struct Result
{
    int status = 0;          // HTTP status; 0 when there was no answer
    QByteArray body;         // what was read (lines handed to onLine aren't kept)
    Headers headers;
    QString error;           // why there's no answer; empty when there is one
    bool ok() const { return error.isEmpty() && status > 0 && status < 400; }
    // The server's own reason for refusing ("model not found"), else its status.
    QString reason() const;
};

Result request(const QByteArray &verb, const QUrl &url, const QByteArray &body = {}, const Headers &headers = {},
               int timeoutMs = 60000, const std::atomic<bool> *stop = nullptr,
               const std::function<void(const QByteArray &line)> &onLine = {}, qint64 limit = 32 << 20);

// What every request says it is: the app, never the person.
inline const QByteArray userAgent = "Assistant (Qt sample)";

} // namespace Net
