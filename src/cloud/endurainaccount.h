#pragma once

#include "endurainclient.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

class EndurainHealthSender;
class HealthStore;
class TokenVault;
class WorkoutStore;

// The person's Endurain server account: signing in, remembering the session,
// and sending workouts to it.
//
// A second destination beside the Suunto cloud, and the first of several
// that are expected, which is why it is a class of its own and not another
// block inside AppController. What it needs from the app is two things it is
// handed: the workout store (which workouts are waiting, and the ledger of
// what has been sent) and a way to turn a stored workout into a file.
//
// **Sending is idempotent on the server's side and on ours.** Each upload
// carries an Idempotency-Key made from the workout's key, so a request whose
// answer was lost and is sent again gets the first one's job back instead of
// a second activity; and a workout is written into the ledger only when the
// server's import job says it completed.
//
// **Switching it on does not send the history.** The first time it is
// enabled for an account, every workout already on the phone is set aside
// ("held back") and only what arrives later is sent; a button releases the
// older ones on purpose. A person who turns on automatic sync does not expect
// four hundred rides to land on a server, and the server cannot be asked to
// forget them.
//
// **Health records are not held back.** They are filed by date and a second
// post for a date replaces the first, so sending them twice does no harm, and
// asking the server what it holds (EndurainHealthSender) is what decides what
// is written. The automatic path covers the last two weeks; a button sends
// everything stored.
//
// The refresh token - a week's credential that rotates on every use - lives
// in the same vault as the Suunto account's tokens. The password is used once
// and never kept.
class EndurainAccount : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString serverUrl READ serverUrl NOTIFY accountChanged)
    Q_PROPERTY(QString username READ username NOTIFY accountChanged)
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY accountChanged)
    // Two switches, one per kind of data: whether workouts, and whether
    // health records, are sent in "Sync everything" and automatically after
    // a watch sync.
    Q_PROPERTY(bool syncWorkouts READ syncWorkouts WRITE setSyncWorkouts NOTIFY accountChanged)
    Q_PROPERTY(bool syncHealth READ syncHealth WRITE setSyncHealth NOTIFY accountChanged)
    Q_PROPERTY(bool mfaRequired READ mfaRequired NOTIFY accountChanged)
    // Signing in, or asking for the code.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool uploading READ uploading NOTIFY uploadingChanged)
    // The last thing worth telling the person, errors included.
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)

public:
    // The bytes of the workout's activity file and its extension ("fit"), or
    // empty when nothing can be made of it.
    using FileProvider = std::function<QByteArray(const QString &key, QString *extension)>;

    EndurainAccount(WorkoutStore *store, HealthStore *health, TokenVault *vault,
                    const QString &settingsPath, QObject *parent = nullptr);

    void setFileProvider(FileProvider provider) { m_provider = provider; }

    QString serverUrl() const { return m_serverUrl; }
    QString username() const { return m_username; }
    bool signedIn() const { return m_signedIn; }
    bool syncWorkouts() const { return m_syncWorkouts; }
    bool syncHealth() const { return m_syncHealth; }
    bool mfaRequired() const { return m_mfaRequired; }
    bool busy() const { return m_busy; }
    // Anything going out: workouts or health records.
    bool uploading() const { return m_uploading || m_healthUploading; }
    QString message() const { return m_message; }
    void setSyncWorkouts(bool enabled);
    void setSyncHealth(bool enabled);

    // Waiting to be sent, and held back at the first switch-on.
    Q_INVOKABLE int pendingCount() const;
    Q_INVOKABLE int heldBackCount() const;

    Q_INVOKABLE void signIn(const QString &url, const QString &username, const QString &password);
    Q_INVOKABLE void submitMfa(const QString &code);
    Q_INVOKABLE void signOut();
    // Everything waiting, whether or not automatic sync is on: the person
    // asked.
    Q_INVOKABLE void uploadPending();
    // Lets the workouts held back at the first switch-on be sent too.
    Q_INVOKABLE void releaseHeldBack();

    // Sleep and steps: the last `days` days, or everything stored when 0.
    // Asked for by the person, so the switch does not matter.
    Q_INVOKABLE void uploadHealth(int days);

    // The automatic path: sends what is waiting when the account is signed
    // in and switched on. Returns whether it started anything.
    bool uploadIfEnabled();
    // The same for health records, covering the last two weeks. If a
    // workout batch is running it goes out when that one ends.
    bool uploadHealthIfEnabled();

signals:
    void accountChanged();
    void busyChanged();
    void uploadingChanged();
    void messageChanged();
    // Sent and failed counts of one batch, for the page's counters.
    void uploadFinished(int sent, int failed);

private:
    void setMessage(const QString &message);
    void setBusy(bool busy);
    void setUploading(bool uploading);
    void save() const;
    // Calls done(true) once the client holds a session: at once if it does,
    // otherwise after reading the refresh token out of the vault.
    void ensureSession(std::function<void(bool ok)> done);
    void onRefreshToken(const QString &token);
    void saveToken();
    void finishLogin(EndurainClient::LoginResult result, const QString &error,
                     const QString &url, const QString &username);

    void startHealth(int days);
    void finishHealth(int written, int failed, const QString &stopped, const QString &firstProblem);
    void sendNext(const QVector<QString> &keys, int index, int sent, int failed);
    void finishBatch(int sent, int failed, const QString &stopped);
    void pollJob(const QVector<QString> &keys, int index, int sent, int failed,
                 const QString &key, const QString &jobId, int tries);

    EndurainClient *m_client;
    EndurainHealthSender *m_health;
    WorkoutStore *m_store;
    TokenVault *m_vault;
    QString m_settingsPath;
    FileProvider m_provider;

    QString m_serverUrl;
    QString m_username;
    bool m_signedIn = false;
    bool m_syncWorkouts = false;
    bool m_syncHealth = false;
    // Whether the workouts that were on the phone have been set aside for
    // this account.
    bool m_baselined = false;
    bool m_mfaRequired = false;
    bool m_busy = false;
    bool m_uploading = false;
    bool m_healthUploading = false;
    // Health records asked for while a workout batch was running.
    bool m_healthWanted = false;
    QString m_message;
    // The server's own words for the first few refusals of a batch.
    QStringList m_batchNotes;

    // The rotating refresh token waiting for the vault: delete-then-store
    // takes two calls, and a token that arrives in between is kept here.
    QString m_tokenToSave;
    bool m_tokenDirty = false;
    bool m_tokenSaving = false;

    // Where the sign-in in progress is going, kept for the MFA step.
    QString m_pendingUrl;
    QString m_pendingUser;
};
