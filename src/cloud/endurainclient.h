#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QNetworkRequest>
#include <QObject>
#include <QString>
#include <QUrlQuery>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

// Client for the Endurain REST API (https://github.com/endurain-project/endurain),
// written against the released 0.20.x server and checked against one.
// Carried over from harbour-endurain and trimmed to what an uploader needs:
// signing in, the session's upkeep, uploading an activity file and watching
// the import job.
//
// It signs in the way Endurain's own mobile app does, because that is the
// only way the released server lets another app read activities: API keys
// work there for uploads alone. The flow, every step with X-Client-Type:
// mobile:
//
//   1. POST /auth/login?code_challenge=S256(verifier)  (form: username, password)
//        -> { session_id }                 or { mfa_required, username }
//   2. POST /auth/mfa/verify?code_challenge=...  { username, mfa_code }   (MFA only)
//        -> { session_id }
//   3. POST /public/idp/session/{session_id}/tokens  { code_verifier }
//        -> { access_token, refresh_token, expires_in, ... }
//
// The access token lasts about 15 minutes and goes in "Authorization:
// Bearer". The refresh token lasts a week and is sent the same way to POST
// /auth/refresh, which answers with a NEW pair: the old refresh token is
// dead the moment that answer is written, so the new one must be stored
// before anything else (refreshTokenChanged).
//
// A 401 on an ordinary request is answered by one refresh and one retry. A
// refresh the server refuses (401/403) ends the session (sessionExpired); a
// refresh that fails for any other reason - no network, a 5xx - does not.
//
// Callbacks run once, on this object's thread. They are not called if the
// client is destroyed first.
class EndurainClient : public QObject
{
    Q_OBJECT
public:
    // status is the HTTP status, or 0 when the server could not be reached;
    // error is empty on success.
    using Reply = std::function<void(int status, const QJsonDocument &doc, const QString &error)>;

    enum LoginResult {
        LoginOk,          // signed in; the refresh token has been announced
        LoginMfaRequired, // call verifyMfa() with the code
        LoginRejected,    // wrong username or password, or too many attempts
        LoginFailed       // no network, a server error ...
    };
    using LoginReply = std::function<void(LoginResult result, const QString &error)>;

    explicit EndurainClient(QObject *parent = nullptr);

    void setBaseUrl(const QString &url);
    QString baseUrl() const { return m_baseUrl; }
    // Accepts "host", "host:port" or a full URL; adds https:// when there is
    // no scheme and strips a trailing slash and a pasted "/api/v1".
    static QString normalizeUrl(const QString &input);

    void setRefreshToken(const QString &token) { m_refreshToken = token; }
    QString refreshToken() const { return m_refreshToken; }
    // Seconds the server last asked us to wait (Retry-After on a 429); 0 if
    // it did not say.
    int retryAfter() const { return m_retryAfter; }
    bool hasSession() const { return !m_refreshToken.isEmpty(); }
    // Forgets both tokens locally. logoutRemote() first, to end the session
    // on the server too.
    void clearSession();

    // The three login steps above. The username is kept for the MFA step.
    void login(const QString &username, const QString &password, LoginReply cb);
    void verifyMfa(const QString &code, LoginReply cb);
    // Best effort: tells the server to end this session. Call before
    // clearSession().
    void logoutRemote();

    // GET /profile: who is signed in.
    void profile(Reply cb);
    // POST /activities/upload: one activity file as multipart "file". ext
    // is "fit", "gpx" or "tcx": Endurain picks its parser from the file
    // name's extension. The Idempotency-Key makes a retry of a request whose
    // answer was lost safe: the server answers the replay with the first
    // one's job. 202 carries the job in the body.
    // A 401 is answered by one renewal of the access token and one more try.
    void uploadBytes(const QByteArray &data, const QString &ext, const QString &idempotencyKey,
                     Reply cb, bool retried = false);
    // GET /jobs/{id}: where an upload's import is.
    void job(const QString &jobId, Reply cb);
    // Authenticated JSON calls for the pieces that have no method of their
    // own (the health records): a GET with a query, and a POST of an object.
    // Both answer a 401 with one renewal of the access token and one more try.
    void getJson(const QString &path, const QUrlQuery &query, Reply cb);
    void postJson(const QString &path, const QJsonObject &body, Reply cb, bool retried = false);
    // PATCH, which is how 0.21 changes a record that exists. `version` goes in
    // If-Match as the record's ETag; the server answers 412 when the record
    // has changed since it was listed.
    void patchJson(const QString &path, const QJsonObject &body, int version, Reply cb,
                   bool retried = false);

signals:
    // The server refused the refresh token: the session is over.
    void sessionExpired();
    // A new refresh token was issued (login, refresh); persist it at once.
    void refreshTokenChanged(const QString &token);

private:
    QNetworkRequest request(const QString &path, const QUrlQuery &query, bool authed) const;
    // One GET: waits for a usable access token first, and on a 401 refreshes
    // and tries once more.
    void get(const QString &path, const QUrlQuery &query, int timeoutMs, Reply cb, bool retried = false);
    // An unauthenticated POST with a JSON or form body (the login steps).
    void postPlain(const QString &path, const QUrlQuery &query, const QByteArray &body,
                   const QByteArray &contentType, Reply cb);
    void watch(QNetworkReply *reply, int timeoutMs, Reply cb);
    // Calls done(true) when there is a usable access token, else done(false,
    // why).
    void withAccess(std::function<void(bool ok, const QString &error)> done);
    void refreshAccess(std::function<void(bool ok, const QString &error)> done);
    bool accessUsable() const;
    void exchange(const QString &sessionId, LoginReply cb);
    void applyTokens(const QJsonObject &tokens);
    void finishLogin(int status, const QJsonDocument &doc, const QString &error, LoginReply cb);
    static QString makeVerifier();
    static QString challengeOf(const QString &verifier);

    QNetworkAccessManager *m_nam;
    QString m_baseUrl;
    QString m_accessToken;
    QDateTime m_accessExpiry;
    QString m_refreshToken;
    int m_retryAfter = 0;
    // Requests that arrived while a refresh was already in flight.
    QList<std::function<void(bool, const QString &)>> m_refreshWaiters;
    bool m_refreshing = false;

    // Between the password and the MFA code.
    QString m_pendingUser;
    QString m_mfaChallenge;
    QString m_verifier;
};
