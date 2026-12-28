#include "endurainaccount.h"

#include "endurainhealth.h"
#include "../health/healthstore.h"
#include "../secrets/tokenvault.h"
#include "../store/workoutstore.h"

#include <QDateTime>
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>
#include <QSettings>
#include <QTimer>

namespace {

const QString kTokenSecret = QStringLiteral("endurain-refresh-token");

// A job is polled every two seconds for a minute. An import of one workout
// takes a moment; one that is still going after that is left for the next
// attempt, whose idempotency key brings back the same job.
constexpr int kPollIntervalMs = 2000;
constexpr int kPollTries = 30;

bool isTransient(int status)
{
    return status == 0 || status == 408 || status == 429 || status >= 500;
}

QString idOf(const QJsonValue &value)
{
    // The released server writes ids as integers in some places and strings
    // in others.
    if (value.isString())
        return value.toString();
    if (value.isDouble())
        return QString::number(static_cast<qint64>(value.toDouble()));
    return QString();
}

} // namespace

// What the automatic path covers: the nights and days that can still change
// or have only just arrived.
constexpr int kAutoHealthDays = 14;

EndurainAccount::EndurainAccount(WorkoutStore *store, HealthStore *health, TokenVault *vault,
                                 const QString &settingsPath, QObject *parent)
    : QObject(parent)
    , m_client(new EndurainClient(this))
    , m_health(new EndurainHealthSender(m_client, health, this))
    , m_store(store)
    , m_vault(vault)
    , m_settingsPath(settingsPath)
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    m_serverUrl = settings.value(QStringLiteral("endurain/url")).toString();
    m_username = settings.value(QStringLiteral("endurain/username")).toString();
    // A note rather than a read of the vault: whether there is a session is
    // what the page needs to decide what to show, and a read would wake the
    // Secrets daemon on every launch. The session itself is read when it is
    // first needed (ensureSession()).
    m_signedIn = settings.value(QStringLiteral("endurain/signedIn"), false).toBool()
            && !m_serverUrl.isEmpty();
    // "sync" is the workouts' switch under the name it was first stored by.
    m_syncWorkouts = m_signedIn && settings.value(QStringLiteral("endurain/sync"), false).toBool();
    m_syncHealth = m_signedIn
            && settings.value(QStringLiteral("endurain/syncHealth"), false).toBool();
    m_baselined = settings.value(QStringLiteral("endurain/baselined"), false).toBool();
    if (!m_serverUrl.isEmpty())
        m_client->setBaseUrl(m_serverUrl);

    connect(m_health, &EndurainHealthSender::finished, this, &EndurainAccount::finishHealth);
    connect(m_client, &EndurainClient::refreshTokenChanged, this, &EndurainAccount::onRefreshToken);
    connect(m_client, &EndurainClient::sessionExpired, this, [this]() {
        // The server said no to the refresh token: revoked, expired or
        // reused. Nothing more can be sent until the person signs in again.
        m_signedIn = false;
        m_vault->deleteSecret(kTokenSecret, [](bool, const QString &) {});
        save();
        setMessage(tr("The Endurain session has ended - sign in again."));
        emit accountChanged();
    });
}

void EndurainAccount::save() const
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    settings.setValue(QStringLiteral("endurain/url"), m_serverUrl);
    settings.setValue(QStringLiteral("endurain/username"), m_username);
    settings.setValue(QStringLiteral("endurain/signedIn"), m_signedIn);
    settings.setValue(QStringLiteral("endurain/sync"), m_syncWorkouts);
    settings.setValue(QStringLiteral("endurain/syncHealth"), m_syncHealth);
    settings.setValue(QStringLiteral("endurain/baselined"), m_baselined);
}

void EndurainAccount::setMessage(const QString &message)
{
    // The page shows this; the journal gets it too, because a sync that ran
    // from the cover leaves nobody looking at the page.
    qWarning().noquote() << QStringLiteral("endurain: %1").arg(message);
    m_message = message;
    emit messageChanged();
}

void EndurainAccount::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void EndurainAccount::setUploading(bool uploading)
{
    if (uploading == m_uploading)
        return;
    m_uploading = uploading;
    emit uploadingChanged();
}

int EndurainAccount::pendingCount() const
{
    return m_signedIn ? m_store->keysPendingEndurain().size() : 0;
}

int EndurainAccount::heldBackCount() const
{
    return m_signedIn ? m_store->endurainBaselineCount() : 0;
}

void EndurainAccount::setSyncHealth(bool enabled)
{
    if (enabled == m_syncHealth)
        return;
    if (enabled && !m_signedIn) {
        setMessage(tr("Sign in to Endurain first."));
        emit accountChanged();
        return;
    }
    m_syncHealth = enabled;
    save();
    emit accountChanged();
}

void EndurainAccount::setSyncWorkouts(bool enabled)
{
    if (enabled == m_syncWorkouts)
        return;
    if (enabled && !m_signedIn) {
        setMessage(tr("Sign in to Endurain first."));
        // The switch showed itself on; tell it it is not.
        emit accountChanged();
        return;
    }
    m_syncWorkouts = enabled;
    if (enabled && !m_baselined) {
        // The first time: what is on the phone now stays there.
        const int held = m_store->baselineEndurain(QDateTime::currentMSecsSinceEpoch());
        m_baselined = true;
        if (held > 0) {
            setMessage(tr("%1 workouts already on the phone are not sent automatically. "
                          "You can send them below.").arg(held));
        }
    }
    save();
    emit accountChanged();
}

// --- sign-in --------------------------------------------------------------------

void EndurainAccount::signIn(const QString &url, const QString &username, const QString &password)
{
    if (m_busy)
        return;
    const QString base = EndurainClient::normalizeUrl(url);
    const QString user = username.trimmed();
    if (base.isEmpty() || user.isEmpty() || password.isEmpty()) {
        setMessage(tr("Enter the server address, the user name and the password."));
        return;
    }
    m_client->clearSession();
    m_client->setBaseUrl(base);
    m_mfaRequired = false;
    m_pendingUrl = base;
    m_pendingUser = user;
    setBusy(true);
    setMessage(tr("Signing in…"));
    emit accountChanged();
    m_client->login(user, password, [this, base, user](EndurainClient::LoginResult result,
                                                         const QString &error) {
        finishLogin(result, error, base, user);
    });
}

void EndurainAccount::submitMfa(const QString &code)
{
    if (m_busy || !m_mfaRequired)
        return;
    setBusy(true);
    const QString base = m_pendingUrl;
    const QString user = m_pendingUser;
    m_client->verifyMfa(code, [this, base, user](EndurainClient::LoginResult result,
                                                  const QString &error) {
        finishLogin(result, error, base, user);
    });
}

void EndurainAccount::finishLogin(EndurainClient::LoginResult result, const QString &error,
                                  const QString &url, const QString &username)
{
    setBusy(false);
    switch (result) {
    case EndurainClient::LoginMfaRequired:
        m_mfaRequired = true;
        setMessage(tr("Enter the code from your authenticator app."));
        emit accountChanged();
        return;
    case EndurainClient::LoginRejected:
        setMessage(tr("The server did not accept the sign-in: %1").arg(error));
        emit accountChanged();
        return;
    case EndurainClient::LoginFailed:
        setMessage(tr("Could not sign in: %1").arg(error));
        emit accountChanged();
        return;
    case EndurainClient::LoginOk:
        break;
    }

    // What was sent belongs to the account it was sent to. A different
    // server or user starts from nothing; the same one signing in again keeps
    // its ledger, so nothing is sent twice.
    if (url != m_serverUrl || username != m_username) {
        m_store->clearEndurain();
        m_baselined = false;
        m_syncWorkouts = false;
        m_syncHealth = false;
    }
    m_serverUrl = url;
    m_username = username;
    m_signedIn = true;
    m_mfaRequired = false;
    save();
    setMessage(tr("Signed in to %1 as %2.").arg(url, username));
    emit accountChanged();
}

void EndurainAccount::signOut()
{
    m_client->logoutRemote();
    m_client->clearSession();
    m_vault->deleteSecret(kTokenSecret, [](bool, const QString &) {});
    m_store->clearEndurain();
    m_signedIn = false;
    m_syncWorkouts = false;
    m_syncHealth = false;
    m_baselined = false;
    m_mfaRequired = false;
    save();
    setMessage(tr("Signed out of Endurain."));
    emit accountChanged();
}

// --- the session ----------------------------------------------------------------

void EndurainAccount::onRefreshToken(const QString &token)
{
    m_tokenToSave = token;
    m_tokenDirty = true;
    saveToken();
}

void EndurainAccount::saveToken()
{
    if (m_tokenSaving || !m_tokenDirty)
        return;
    m_tokenSaving = true;
    m_tokenDirty = false;
    const QByteArray token = m_tokenToSave.toUtf8();
    // Delete, then store: the Secrets daemon does not overwrite a secret that
    // exists, it fails the store with a UNIQUE constraint. This token changes
    // on every renewal, so it is the case that matters.
    m_vault->deleteSecret(kTokenSecret, [this, token](bool, const QString &) {
        m_vault->storeSecret(kTokenSecret, token, [this](bool ok, const QString &error) {
            m_tokenSaving = false;
            if (!ok)
                setMessage(tr("Could not store the Endurain session: %1").arg(error));
            // A newer token arrived while this one was being written.
            saveToken();
        });
    });
}

void EndurainAccount::ensureSession(std::function<void(bool ok)> done)
{
    if (m_client->hasSession()) {
        done(true);
        return;
    }
    if (!m_signedIn) {
        done(false);
        return;
    }
    m_client->setBaseUrl(m_serverUrl);
    m_vault->loadSecret(kTokenSecret, [this, done](bool ok, const QByteArray &data,
                                                     const QString &error) {
        if (!ok || data.isEmpty()) {
            setMessage(tr("Could not read the stored Endurain session: %1")
                               .arg(ok ? tr("it is empty") : error));
            done(false);
            return;
        }
        m_client->setRefreshToken(QString::fromUtf8(data));
        done(true);
    });
}

// --- sending --------------------------------------------------------------------

bool EndurainAccount::uploadIfEnabled()
{
    if (!m_signedIn || !m_syncWorkouts || m_uploading)
        return false;
    if (m_store->keysPendingEndurain().isEmpty())
        return false;
    uploadPending();
    return m_uploading;
}

void EndurainAccount::releaseHeldBack()
{
    const int n = m_store->releaseEndurainBaseline();
    setMessage(tr("Sending %1 older workouts.").arg(n));
    uploadPending();
}

void EndurainAccount::uploadPending()
{
    if (m_uploading)
        return;
    if (!m_signedIn) {
        setMessage(tr("Sign in to Endurain first."));
        return;
    }
    const QVector<QString> keys = m_store->keysPendingEndurain();
    if (keys.isEmpty()) {
        setMessage(tr("Nothing to send - every workout is already on the server."));
        return;
    }
    m_batchNotes.clear();
    setUploading(true);
    ensureSession([this, keys](bool ok) {
        if (!ok) {
            finishBatch(0, 0, tr("there is no session - sign in again"));
            return;
        }
        sendNext(keys, 0, 0, 0);
    });
}

void EndurainAccount::sendNext(const QVector<QString> &keys, int index, int sent, int failed)
{
    QByteArray data;
    QString ext;
    // A workout that cannot be made into a file is not a failure to retry:
    // it would fail the same way next time, and it would sit in the count for
    // ever. It is set aside as unusable and counted once.
    while (index < keys.size()) {
        ext.clear();
        data = m_provider ? m_provider(keys.at(index), &ext) : QByteArray();
        if (!data.isEmpty())
            break;
        m_store->markEndurain(keys.at(index), QStringLiteral("unusable"), QString(),
                              QDateTime::currentMSecsSinceEpoch(), nullptr);
        ++failed;
        ++index;
    }
    if (index >= keys.size()) {
        finishBatch(sent, failed, QString());
        return;
    }

    const QString key = keys.at(index);
    m_client->uploadBytes(data, ext.isEmpty() ? QStringLiteral("fit") : ext,
                          QStringLiteral("suuntosync-") + key,
                          [this, keys, index, sent, failed, key](int status,
                                                                 const QJsonDocument &doc,
                                                                 const QString &error) {
        if (status >= 200 && status < 300) {
            const QString job = idOf(doc.object().value(QStringLiteral("id")));
            if (job.isEmpty()) {
                finishBatch(sent, failed, tr("the server's answer named no import job"));
                return;
            }
            pollJob(keys, index, sent, failed, key, job, 0);
            return;
        }
        if (status == 401) {
            finishBatch(sent, failed, tr("the session has ended - sign in again"));
            return;
        }
        if (isTransient(status)) {
            finishBatch(sent, failed, error);
            return;
        }
        // The server read it and refused: this file will be refused again.
        m_store->markEndurain(key, QStringLiteral("rejected"), QString(),
                              QDateTime::currentMSecsSinceEpoch(), nullptr);
        if (m_batchNotes.size() < 3)
            m_batchNotes << error;
        sendNext(keys, index + 1, sent, failed + 1);
    });
}

void EndurainAccount::pollJob(const QVector<QString> &keys, int index, int sent, int failed,
                              const QString &key, const QString &jobId, int tries)
{
    m_client->job(jobId, [this, keys, index, sent, failed, key, jobId, tries](
                                 int status, const QJsonDocument &doc, const QString &error) {
        if (status < 200 || status >= 300) {
            // 404: the server forgot the job. Either way this one is left
            // unmarked, so the next batch sends it again under the same key
            // and the server says what became of it.
            finishBatch(sent, failed,
                        status == 404 ? tr("the server lost track of an import") : error);
            return;
        }
        const QJsonObject o = doc.object();
        const QString state = o.value(QStringLiteral("status")).toString();
        // "completed" on the 0.20.x servers, "succeeded" on 0.21 and later.
        if (state == QLatin1String("completed") || state == QLatin1String("succeeded")) {
            const QJsonArray ids = o.value(QStringLiteral("activity_ids")).toArray();
            m_store->markEndurain(key, QStringLiteral("sent"),
                                  ids.isEmpty() ? QString() : idOf(ids.first()),
                                  QDateTime::currentMSecsSinceEpoch(), nullptr);
            sendNext(keys, index + 1, sent + 1, failed);
            return;
        }
        if (state == QLatin1String("failed")) {
            // 0.21 names the reason in "error_code"; 0.20 had "error".
            QString why = o.value(QStringLiteral("error_code")).toString();
            if (why.isEmpty())
                why = o.value(QStringLiteral("error")).toString();
            if (why.isEmpty())
                why = o.value(QStringLiteral("detail")).toString();
            if (why.isEmpty())
                why = tr("the import failed");
            m_store->markEndurain(key, QStringLiteral("rejected"), QString(),
                                  QDateTime::currentMSecsSinceEpoch(), nullptr);
            if (m_batchNotes.size() < 3)
                m_batchNotes << why;
            sendNext(keys, index + 1, sent, failed + 1);
            return;
        }
        if (tries + 1 >= kPollTries) {
            finishBatch(sent, failed, tr("an import is still running on the server"));
            return;
        }
        QTimer::singleShot(kPollIntervalMs, this, [this, keys, index, sent, failed, key, jobId,
                                                    tries]() {
            pollJob(keys, index, sent, failed, key, jobId, tries + 1);
        });
    });
}

void EndurainAccount::finishBatch(int sent, int failed, const QString &stopped)
{
    setUploading(false);
    QString text;
    if (!stopped.isEmpty()) {
        text = tr("Sent %1 workouts to Endurain, then stopped: %2").arg(sent).arg(stopped);
    } else if (failed > 0) {
        text = tr("Sent %1 workouts to Endurain. %2 could not be sent.").arg(sent).arg(failed);
    } else {
        text = tr("Sent %1 workouts to Endurain.").arg(sent);
    }
    if (!m_batchNotes.isEmpty())
        text += QLatin1Char(' ') + m_batchNotes.join(QStringLiteral("; "));
    setMessage(text);
    emit uploadFinished(sent, failed);
    emit accountChanged();
    // Health records that were asked for while this batch ran.
    if (m_healthWanted) {
        m_healthWanted = false;
        startHealth(kAutoHealthDays);
    }
}

// --- health records -------------------------------------------------------------

bool EndurainAccount::uploadHealthIfEnabled()
{
    if (!m_signedIn || !m_syncHealth)
        return false;
    // Something is going out already - a workout batch, or an earlier health
    // run that may have read the store before this sync filled it. Once more
    // when it ends.
    if (uploading()) {
        m_healthWanted = true;
        return false;
    }
    startHealth(kAutoHealthDays);
    return m_healthUploading;
}

void EndurainAccount::uploadHealth(int days)
{
    if (!m_signedIn) {
        setMessage(tr("Sign in to Endurain first."));
        return;
    }
    if (uploading())
        return;
    startHealth(days);
}

void EndurainAccount::startHealth(int days)
{
    if (m_healthUploading || m_uploading)
        return;
    m_healthUploading = true;
    emit uploadingChanged();
    ensureSession([this, days](bool ok) {
        if (!ok) {
            finishHealth(0, 0, tr("there is no session - sign in again"), QString());
            return;
        }
        m_health->start(days);
    });
}

void EndurainAccount::finishHealth(int written, int failed, const QString &stopped,
                                   const QString &firstProblem)
{
    m_healthUploading = false;
    QString text;
    if (!stopped.isEmpty()) {
        text = tr("Wrote %1 health records to Endurain, then stopped: %2").arg(written).arg(stopped);
    } else if (failed > 0) {
        text = tr("Wrote %1 health records to Endurain. %2 could not be written: %3")
                       .arg(written).arg(failed).arg(firstProblem);
    } else if (written == 0) {
        text = tr("Endurain already has the health records.");
    } else {
        text = tr("Wrote %1 health records to Endurain.").arg(written);
    }
    setMessage(text);
    emit uploadingChanged();
    emit accountChanged();
    if (m_healthWanted) {
        m_healthWanted = false;
        // Not after a stop: it would meet the same trouble again at once.
        if (stopped.isEmpty())
            startHealth(kAutoHealthDays);
    }
}
