#pragma once

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

// A network manager that hangs up on a response that grows past a limit.
//
// Every place this application talks to a server reads the whole reply into
// memory - `reply->readAll()` - and Qt buffers the entire body before it
// hands over a single byte of it, so a server (or a tile host, or anything
// answering in its place) that simply keeps sending can take the application
// or the phone's free memory with it. Checking `Content-Length` is not
// enough, because a chunked response has none, so the count is taken as the
// bytes arrive and the reply is aborted the moment it is over: finished()
// then fires with an error, which every caller already handles, exactly as
// it does for a timeout.
//
// The limit is per response, and set by what the caller legitimately gets:
// a map tile is a few tens of kilobytes, a workout export a few megabytes.
class BoundedNetworkAccessManager : public QNetworkAccessManager
{
public:
    explicit BoundedNetworkAccessManager(qint64 maxResponseBytes, QObject *parent = nullptr)
        : QNetworkAccessManager(parent)
        , m_max(maxResponseBytes)
    {
    }

protected:
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &request,
                                 QIODevice *outgoingData = nullptr) override
    {
        QNetworkReply *reply = QNetworkAccessManager::createRequest(op, request, outgoingData);
        const qint64 limit = m_max;
        connect(reply, &QNetworkReply::downloadProgress, reply,
                [reply, limit](qint64 received, qint64 total) {
                    if (received > limit || total > limit)
                        reply->abort();
                });
        return reply;
    }

private:
    qint64 m_max;
};

namespace NetworkLimits {
// Generous for what each is asked to fetch, small enough to matter.
constexpr qint64 kCloudResponseBytes = 64 * 1024 * 1024;
constexpr qint64 kTileResponseBytes = 8 * 1024 * 1024;
} // namespace NetworkLimits
