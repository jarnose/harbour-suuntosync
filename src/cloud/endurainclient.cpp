#include "endurainclient.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QFile>
#include <QHttpMultiPart>
#include <QNetworkAccessManager>
#include "../network/boundednam.h"
#include <QNetworkReply>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QUuid>

namespace {
constexpr int kTimeoutMs = 20000;
// A FIT file of a long ride over a mobile connection.
constexpr int kUploadTimeoutMs = 120000;
// An access token this close to its end is replaced before the request, not
// after the 401.
constexpr int kExpirySlackSeconds = 30;

const QString kRoot = QStringLiteral("/api/v1");

// Endurain answers every error as an RFC 9457 problem document; "detail" is
// the text meant for a user ("Activity not found").
QString messageFrom(const QJsonDocument &doc)
{
    if (!doc.isObject())
        return QString();
    const QJsonObject o = doc.object();
    QString m = o.value(QStringLiteral("detail")).toString();
    if (m.isEmpty())
        m = o.value(QStringLiteral("title")).toString();
    return m;
}

QByteArray formField(const QString &key, const QString &value)
{
    // Not QUrlQuery: it leaves '+' alone, which the server reads as a space,
    // so a password containing one would be silently wrong.
    return QUrl::toPercentEncoding(key) + '=' + QUrl::toPercentEncoding(value);
}
}

EndurainClient::EndurainClient(QObject *parent)
    : QObject(parent)
    , m_nam(new BoundedNetworkAccessManager(NetworkLimits::kCloudResponseBytes, this))
{
}

QString EndurainClient::normalizeUrl(const QString &input)
{
    QString url = input.trimmed();
    if (url.isEmpty())
        return url;
    if (!url.contains(QStringLiteral("://")))
        url.prepend(QStringLiteral("https://"));
    while (url.endsWith(QLatin1Char('/')))
        url.chop(1);
    // People paste the address of the API docs or of the API root.
    if (url.endsWith(kRoot))
        url.chop(kRoot.size());
    while (url.endsWith(QLatin1Char('/')))
        url.chop(1);
    return url;
}

void EndurainClient::setBaseUrl(const QString &url)
{
    m_baseUrl = normalizeUrl(url);
}

void EndurainClient::clearSession()
{
    m_accessToken.clear();
    m_accessExpiry = QDateTime();
    m_refreshToken.clear();
    m_pendingUser.clear();
    m_mfaChallenge.clear();
    m_verifier.clear();
}

// --- PKCE ---------------------------------------------------------------------

QString EndurainClient::makeVerifier()
{
    // 48 random bytes -> 64 characters, inside the 43..128 RFC 7636 asks for.
    QByteArray raw;
    QFile random(QStringLiteral("/dev/urandom"));
    if (random.open(QIODevice::ReadOnly))
        raw = random.read(48);
    // Never reached on a Sailfish phone; a v4 UUID is random enough to fall
    // back on and is better than failing to sign in.
    while (raw.size() < 48)
        raw += QUuid::createUuid().toRfc4122();
    raw.truncate(48);
    return QString::fromLatin1(raw.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString EndurainClient::challengeOf(const QString &verifier)
{
    const QByteArray hash = QCryptographicHash::hash(verifier.toLatin1(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

// --- plumbing -----------------------------------------------------------------

QNetworkRequest EndurainClient::request(const QString &path, const QUrlQuery &query, bool authed) const
{
    QUrl url(m_baseUrl + kRoot + path);
    if (!query.isEmpty())
        url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("harbour-suuntosync"));
    // Every authenticated route answers 400 without this.
    req.setRawHeader("X-Client-Type", "mobile");
    req.setRawHeader("Accept", "application/json");
    if (authed)
        req.setRawHeader("Authorization", "Bearer " + m_accessToken.toUtf8());
    // A reverse proxy that upgrades http to https answers with a redirect.
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    return req;
}

void EndurainClient::watch(QNetworkReply *reply, int timeoutMs, Reply cb)
{
    // Qt 5.6 has no QNetworkRequest::setTransferTimeout: abort a stalled
    // request ourselves. abort() makes finished() fire with an error, and
    // the timer dies with the reply.
    QTimer *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, reply, &QNetworkReply::abort);
    timeout->start(timeoutMs);

    QPointer<EndurainClient> self(this);
    connect(reply, &QNetworkReply::finished, this, [=]() {
        reply->deleteLater();
        if (!self)
            return;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (status == 429)
            self->m_retryAfter = reply->rawHeader("Retry-After").toInt();

        if (status >= 200 && status < 300) {
            cb(status, doc, QString());
            return;
        }
        QString error = messageFrom(doc);
        if (error.isEmpty())
            error = status == 0 ? reply->errorString()
                                : tr("Server returned HTTP %1").arg(status);
        cb(status, doc, error);
    });
}

bool EndurainClient::accessUsable() const
{
    return !m_accessToken.isEmpty() && m_accessExpiry.isValid()
            && QDateTime::currentDateTimeUtc().secsTo(m_accessExpiry) > kExpirySlackSeconds;
}

void EndurainClient::withAccess(std::function<void(bool, const QString &)> done)
{
    if (accessUsable()) {
        done(true, QString());
        return;
    }
    if (m_refreshToken.isEmpty()) {
        done(false, tr("Not signed in"));
        return;
    }
    refreshAccess(done);
}

void EndurainClient::applyTokens(const QJsonObject &o)
{
    m_accessToken = o.value(QStringLiteral("access_token")).toString();
    const int expiresIn = o.value(QStringLiteral("expires_in")).toInt(900);
    m_accessExpiry = QDateTime::currentDateTimeUtc().addSecs(expiresIn);
    const QString refresh = o.value(QStringLiteral("refresh_token")).toString();
    if (!refresh.isEmpty() && refresh != m_refreshToken) {
        m_refreshToken = refresh;
        // Rotation: the old refresh token is dead already, so this one has
        // to reach the vault before anything else can go wrong.
        emit refreshTokenChanged(refresh);
    }
}

void EndurainClient::refreshAccess(std::function<void(bool, const QString &)> done)
{
    m_refreshWaiters.append(done);
    if (m_refreshing)
        return;
    m_refreshing = true;

    // The refresh token is the credential here, not the access token.
    // **Since Endurain 0.21 a mobile client sends the refresh token in the
    // JSON body (RFC 6749 section 6), never in the Authorization header.** The
    // header form is what the 0.20 server took, and the 0.21 server answers it
    // with "the session has ended" - which signed this app out on every server
    // that was upgraded.
    QNetworkRequest req = request(QStringLiteral("/auth/refresh"), QUrlQuery(), false);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QJsonObject refreshBody;
    refreshBody.insert(QStringLiteral("refresh_token"), m_refreshToken);
    QNetworkReply *reply = m_nam->post(req, QJsonDocument(refreshBody).toJson(QJsonDocument::Compact));

    QPointer<EndurainClient> self(this);
    watch(reply, kTimeoutMs, [self](int status, const QJsonDocument &doc, const QString &error) {
        if (!self)
            return;
        const bool ok = status == 200 && !doc.object().value(QStringLiteral("access_token")).toString().isEmpty();
        QString why = error;
        if (ok) {
            self->applyTokens(doc.object());
        } else if (status == 401 || status == 403) {
            // The server understood and said no: revoked, expired or reused.
            self->clearSession();
            emit self->sessionExpired();
            why = tr("The session has ended - sign in again");
        } else if (why.isEmpty()) {
            why = tr("Could not renew the session");
        }
        // Anything else (no network, a 5xx) must not throw the session away.
        self->m_refreshing = false;
        const auto waiters = self->m_refreshWaiters;
        self->m_refreshWaiters.clear();
        for (const auto &w : waiters)
            w(ok, ok ? QString() : why);
    });
}

void EndurainClient::get(const QString &path, const QUrlQuery &query, int timeoutMs, Reply cb, bool retried)
{
    if (m_baseUrl.isEmpty()) {
        cb(0, QJsonDocument(), tr("No server address set"));
        return;
    }
    QPointer<EndurainClient> self(this);
    withAccess([=](bool ok, const QString &why) {
        if (!self)
            return;
        if (!ok) {
            // 401 only when the session is really gone; a dead network is 0
            // so callers retry instead of treating the user as signed out.
            cb(self->m_refreshToken.isEmpty() ? 401 : 0, QJsonDocument(), why);
            return;
        }
        self->watch(self->m_nam->get(self->request(path, query, true)), timeoutMs,
                    [=](int status, const QJsonDocument &doc, const QString &error) {
            if (!self)
                return;
            // The access token died early (server restart, clock skew):
            // renew once and ask again.
            if (status == 401 && !retried && self->hasSession()) {
                self->m_accessToken.clear();
                self->get(path, query, timeoutMs, cb, true);
                return;
            }
            cb(status, doc, error);
        });
    });
}

void EndurainClient::postPlain(const QString &path, const QUrlQuery &query, const QByteArray &body,
                               const QByteArray &contentType, Reply cb)
{
    if (m_baseUrl.isEmpty()) {
        cb(0, QJsonDocument(), tr("No server address set"));
        return;
    }
    QNetworkRequest req = request(path, query, false);
    req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
    watch(m_nam->post(req, body), kTimeoutMs, cb);
}

// --- sign-in ------------------------------------------------------------------

void EndurainClient::login(const QString &username, const QString &password, LoginReply cb)
{
    m_pendingUser = username;
    m_mfaChallenge.clear();
    m_verifier = makeVerifier();

    // **The PKCE challenge is a form field, not a query parameter** (Endurain
    // 0.21: "body.code_challenge: Required from a mobile client"). The query
    // form is what 0.20 took, and 0.21 refuses it with 422 "The request could
    // not be validated".
    const QByteArray body = formField(QStringLiteral("grant_type"), QStringLiteral("password")) + '&'
            + formField(QStringLiteral("username"), username) + '&'
            + formField(QStringLiteral("password"), password) + '&'
            + formField(QStringLiteral("code_challenge"), challengeOf(m_verifier)) + '&'
            + formField(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));

    QPointer<EndurainClient> self(this);
    postPlain(QStringLiteral("/auth/login"), QUrlQuery(), body,
              "application/x-www-form-urlencoded",
              [self, cb](int status, const QJsonDocument &doc, const QString &error) {
        if (self)
            self->finishLogin(status, doc, error, cb);
    });
}

void EndurainClient::verifyMfa(const QString &code, LoginReply cb)
{
    if (m_mfaChallenge.isEmpty() || m_verifier.isEmpty()) {
        cb(LoginFailed, tr("The sign-in was not started"));
        return;
    }
    // The challenge the password step returned names this login; the PKCE
    // values were recorded with it and are not sent again.
    QJsonObject o;
    o.insert(QStringLiteral("mfa_challenge"), m_mfaChallenge);
    o.insert(QStringLiteral("mfa_code"), code.trimmed());

    QPointer<EndurainClient> self(this);
    postPlain(QStringLiteral("/auth/mfa/verify"), QUrlQuery(), QJsonDocument(o).toJson(QJsonDocument::Compact),
              "application/json",
              [self, cb](int status, const QJsonDocument &doc, const QString &error) {
        if (self)
            self->finishLogin(status, doc, error, cb);
    });
}

// The answer to /auth/login or /auth/mfa/verify: a session to exchange, a
// request for the MFA code, or a refusal.
void EndurainClient::finishLogin(int status, const QJsonDocument &doc, const QString &error, LoginReply cb)
{
    if (status != 200) {
        // 401 wrong password / code, 403 a locked or unapproved account,
        // 429 too many attempts, 422 a malformed request, 400 a wrong MFA code
        // on a challenge that is still live.
        const bool refused = status == 400 || status == 401 || status == 403 || status == 422
                || status == 429;
        cb(refused ? LoginRejected : LoginFailed, error);
        return;
    }
    // Every answer says what comes next (Endurain 0.21): "exchange" a session
    // for tokens, "mfa" for a second factor, "tokens" when it is done.
    const QJsonObject o = doc.object();
    const QString next = o.value(QStringLiteral("next_step")).toString();
    const QString session = o.value(QStringLiteral("session_id")).toString();
    if (next == QLatin1String("mfa")) {
        m_mfaChallenge = o.value(QStringLiteral("mfa_challenge")).toString();
        if (!m_mfaChallenge.isEmpty()) {
            cb(LoginMfaRequired, QString());
            return;
        }
    }
    if ((next == QLatin1String("exchange") || next.isEmpty()) && !session.isEmpty()) {
        exchange(session, cb);
        return;
    }
    if (next == QLatin1String("password_change")) {
        cb(LoginRejected, tr("The server wants the password changed first - do that in the browser, then sign in here"));
        return;
    }
    cb(LoginFailed, tr("The server's answer was not understood"));
}

void EndurainClient::exchange(const QString &sessionId, LoginReply cb)
{
    QJsonObject o;
    o.insert(QStringLiteral("code_verifier"), m_verifier);
    QPointer<EndurainClient> self(this);
    postPlain(QStringLiteral("/auth/sessions/%1/tokens").arg(sessionId), QUrlQuery(),
              QJsonDocument(o).toJson(QJsonDocument::Compact), "application/json",
              [self, cb](int status, const QJsonDocument &doc, const QString &error) {
        if (!self)
            return;
        const QJsonObject t = doc.object();
        if (status != 200 || t.value(QStringLiteral("access_token")).toString().isEmpty()
                || t.value(QStringLiteral("refresh_token")).toString().isEmpty()) {
            cb(LoginFailed, error.isEmpty() ? tr("The server's answer was not understood") : error);
            return;
        }
        self->m_pendingUser.clear();
        self->m_mfaChallenge.clear();
        self->m_verifier.clear();
        self->applyTokens(t);
        cb(LoginOk, QString());
    });
}

void EndurainClient::logoutRemote()
{
    if (m_baseUrl.isEmpty() || m_refreshToken.isEmpty())
        return;
    // The refresh token goes in the JSON body (RFC 7009), as for a refresh.
    QNetworkRequest req = request(QStringLiteral("/auth/logout"), QUrlQuery(), false);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QJsonObject logoutBody;
    logoutBody.insert(QStringLiteral("refresh_token"), m_refreshToken);
    QNetworkReply *reply = m_nam->post(req, QJsonDocument(logoutBody).toJson(QJsonDocument::Compact));
    // Nobody waits for the answer; the session is forgotten here either way.
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QTimer::singleShot(10000, reply, &QNetworkReply::abort);
}

// --- API ----------------------------------------------------------------------

void EndurainClient::profile(Reply cb)
{
    get(QStringLiteral("/profile"), QUrlQuery(), kTimeoutMs, cb);
}

void EndurainClient::job(const QString &jobId, Reply cb)
{
    get(QStringLiteral("/jobs/%1").arg(jobId), QUrlQuery(), kTimeoutMs, cb);
}


void EndurainClient::getJson(const QString &path, const QUrlQuery &query, Reply cb)
{
    get(path, query, kTimeoutMs, cb);
}

void EndurainClient::postJson(const QString &path, const QJsonObject &body, Reply cb, bool retried)
{
    if (m_baseUrl.isEmpty()) {
        cb(0, QJsonDocument(), tr("No server address set"));
        return;
    }
    QPointer<EndurainClient> self(this);
    withAccess([=](bool ok, const QString &why) {
        if (!self)
            return;
        if (!ok) {
            cb(self->m_refreshToken.isEmpty() ? 401 : 0, QJsonDocument(), why);
            return;
        }
        QNetworkRequest req = self->request(path, QUrlQuery(), true);
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        self->watch(self->m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact)),
                    kTimeoutMs, [=](int status, const QJsonDocument &doc, const QString &error) {
            if (!self)
                return;
            // Safe to send again: a health record is filed by its date and a
            // second post for the same date replaces the first.
            if (status == 401 && !retried && self->hasSession()) {
                self->m_accessToken.clear();
                self->postJson(path, body, cb, true);
                return;
            }
            cb(status, doc, error);
        });
    });
}

void EndurainClient::patchJson(const QString &path, const QJsonObject &body, int version,
                               Reply cb, bool retried)
{
    if (m_baseUrl.isEmpty()) {
        cb(0, QJsonDocument(), tr("No server address set"));
        return;
    }
    QPointer<EndurainClient> self(this);
    withAccess([=](bool ok, const QString &why) {
        if (!self)
            return;
        if (!ok) {
            cb(self->m_refreshToken.isEmpty() ? 401 : 0, QJsonDocument(), why);
            return;
        }
        QNetworkRequest req = self->request(path, QUrlQuery(), true);
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        // A strong ETag is the version in quotes.
        req.setRawHeader("If-Match", "\"" + QByteArray::number(version) + "\"");
        // Qt 5.6 takes the body of a custom verb as a device.
        QBuffer *data = new QBuffer(self.data());
        data->setData(QJsonDocument(body).toJson(QJsonDocument::Compact));
        data->open(QIODevice::ReadOnly);
        QNetworkReply *reply = self->m_nam->sendCustomRequest(req, "PATCH", data);
        data->setParent(reply);
        self->watch(reply, kTimeoutMs, [=](int status, const QJsonDocument &doc, const QString &error) {
            if (!self)
                return;
            // An access token that died early: renew once and ask again.
            if (status == 401 && !retried && self->hasSession()) {
                self->m_accessToken.clear();
                self->patchJson(path, body, version, cb, true);
                return;
            }
            cb(status, doc, error);
        });
    });
}

void EndurainClient::uploadBytes(const QByteArray &data, const QString &extIn,
                                 const QString &idempotencyKey, Reply cb, bool retried)
{
    if (m_baseUrl.isEmpty()) {
        cb(0, QJsonDocument(), tr("No server address set"));
        return;
    }
    QPointer<EndurainClient> self(this);
    withAccess([=](bool ok, const QString &why) {
        if (!self)
            return;
        if (!ok) {
            cb(self->m_refreshToken.isEmpty() ? 401 : 0, QJsonDocument(), why);
            return;
        }
        if (data.isEmpty()) {
            cb(-1, QJsonDocument(), tr("There is no file to send"));
            return;
        }

        QHttpMultiPart *multi = new QHttpMultiPart(QHttpMultiPart::FormDataType);
        QString ext = extIn.toLower();
        if (ext != QLatin1String("fit") && ext != QLatin1String("tcx"))
            ext = QStringLiteral("gpx");
        QHttpPart part;
        part.setHeader(QNetworkRequest::ContentTypeHeader,
                       ext == QLatin1String("fit") ? QStringLiteral("application/octet-stream")
                       : ext == QLatin1String("tcx") ? QStringLiteral("application/vnd.garmin.tcx+xml")
                                                      : QStringLiteral("application/gpx+xml"));
        part.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QStringLiteral("form-data; name=\"file\"; filename=\"activity.%1\"").arg(ext));
        part.setBody(data);
        multi->append(part);

        QNetworkRequest req = self->request(QStringLiteral("/activities/upload"), QUrlQuery(), true);
        if (!idempotencyKey.isEmpty())
            req.setRawHeader("Idempotency-Key", idempotencyKey.toUtf8());

        QNetworkReply *reply = self->m_nam->post(req, multi);
        multi->setParent(reply); // lives exactly as long as the request
        self->watch(reply, kUploadTimeoutMs,
                    [=](int status, const QJsonDocument &doc, const QString &error) {
            if (!self)
                return;
            // The access token died early (server restart, clock skew):
            // renew once and send again. Safe because of the key.
            if (status == 401 && !retried && self->hasSession()) {
                self->m_accessToken.clear();
                self->uploadBytes(data, extIn, idempotencyKey, cb, true);
                return;
            }
            cb(status, doc, error);
        });
    });
}
