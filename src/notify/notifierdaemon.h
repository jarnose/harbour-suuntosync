#pragma once

#include "callmonitor.h"
#include "contactlookup.h"
#include "notificationmonitor.h"
#include "notificationrouter.h"
#include "watchlink.h"
#include "../ble/bluezadapter.h"
#include "../ble/linkhealth.h"
#include "../ble/mdswhiteboardclient.h"
#include "../ble/pairedwatch.h"
#include "../ble/pairedwatchstore.h"

#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

class QTimer;

// The notification daemon: watch the session bus, send what arrives to the
// watch.
//
// A separate package from the application on purpose. Observing other
// applications' notifications needs a D-Bus monitor connection, which the
// Sailjail proxy will not relay - so the daemon lives outside the sandbox
// and the application stays inside it, and stays Store-eligible.
//
// It reads the application's own database to learn which watch to talk to
// rather than having configuration of its own: same user, same file, one
// source of truth, and nothing to keep in step when the user switches
// watches in the app.
//
// It holds the watch only while it has something to send, and lets go
// immediately afterwards - see watchlink.h for why that asymmetry is the
// arbitration, and what it costs.
class NotifierDaemon : public QObject
{
    Q_OBJECT
public:
    // `dryRun` sends nothing and logs what it would have sent, which is how
    // the monitoring half gets tested with no watch in the room.
    NotifierDaemon(const QString &databasePath, bool dryRun, QObject *parent = nullptr);

    // `withMonitor` false builds the watch half only, for the one-shot
    // probes below: there is no point watching the bus for a single read.
    bool start(QString *error, bool withMonitor = true);

    // Reads a watch resource, or writes a one-byte enum to it, once, and
    // then emits finished(). Uses the same queue as a notification, so it
    // gets the lock, the connect, the attach and the timeouts for free.
    //
    // This exists because every question about the watch's own settings
    // otherwise needs somebody to tap something in the application. The
    // 9 Baro refusing notifications with 400 was three round trips of
    // "what does the switch say" before this was worth building.
    void requestRead(const QString &path);
    void requestWriteEnum(const QString &path, quint8 value, quint16 type = 3);

signals:
    void finished(bool ok);

private slots:
    void onPosted(const PhoneNotification &notification);
    void onClosed(quint32 id);
    void onIncomingCall(const QString &callPath, const QString &lineId);
    void onCallEnded(const QString &callPath);
    void onDeviceUpdated(const BluezAdapter::Device &device);
    void onConnectFinished(const QString &objectPath, bool ok, const QString &error,
                            const QString &errorName);
    // BlueZ's own word on the watch's link, as it changes. See
    // subscribeWatchLink() for why this exists.
    void onWatchPropertiesChanged(const QString &interface, const QVariantMap &changed,
                                   const QStringList &invalidated);
    void pump();

private:
    // One thing to do to the watch. Removals ride the same queue as sends
    // so that a notification dismissed on the phone a second after it
    // arrived cannot overtake its own arrival.
    struct Pending
    {
        enum Kind { Add, Remove, Read, WriteEnum };
        Kind kind = Add;
        Ancs::Notification add;
        quint32 removeId = 0;
        QString path;
        quint8 value = 0;
        quint16 type = 3;
        // How many times this has been handed to the watch and timed out.
        // A failed send used to be dropped outright, which meant one
        // timeout lost a notification - or, worse, lost a *removal*, so a
        // ringing call stayed on the watch until it was dismissed by hand.
        // See kMaxAttempts.
        int attempts = 0;
        // When it was queued. A notification nobody could deliver because
        // the watch was out of range is noise by the time it comes back,
        // and without a deadline it would keep the retry timer - and a
        // connect attempt every five seconds - going for as long as the
        // daemon lives.
        qint64 queuedAtMs = 0;
    };

    // Offers a failed piece of work to the watch again, up to kMaxAttempts
    // and within the queue's own age bound. `what` names it for the log.
    //
    // Declared after Pending on purpose: an elaborated `const struct
    // Pending &` in a parameter list would declare a *different* Pending at
    // namespace scope rather than referring to this one, and the definition
    // would then match nothing.
    // True when the work went back on the queue, false when it has been
    // offered enough times. The caller lets the watch go on a true: a
    // retry that keeps the session holds it for the whole storm.
    bool requeue(const Pending &pending, const QString &what);

    void reloadWatch();

    // Asks BlueZ, rather than trusting what it last said. BluezAdapter does
    // not subscribe to a device's PropertiesChanged - it learns state from
    // refresh() and InterfacesAdded only - so a disconnect is invisible to
    // it. The application gets away with that because a person drives it; a
    // daemon that believed a four-hour-old "connected" claimed the watch
    // lock and sat in an attach that could never finish.
    bool watchIsConnected();

    // **A night in this daemon's log used to be blank.** It learned the link's
    // state only by asking, and it only asked when a notification needed
    // delivering - so a link that went down at three in the morning and came
    // back at seven left no trace at all, and a report of "the connection
    // drops overnight" could not be checked against anything the phone had
    // recorded. 744 failed connects in one evening were in the log and not one
    // disconnect in five days, over 321 sessions that each ended in one.
    //
    // Idempotent: called wherever the watch may have changed.
    void subscribeWatchLink();
    // One line of what BlueZ says about the watch right now: Connected,
    // ServicesResolved, Paired, Bonded, Trusted, Blocked, address type.
    QString linkSnapshot();
    QString m_linkSubscribedPath;
    QTimer *m_heartbeat;
    // An experiment, see kKeepAliveMs: keeps an already-open link from going
    // quiet by reading something trivial from the watch now and then.
    QTimer *m_keepAlive;
    void keepAliveTick();
    // Connect attempts in a row that BlueZ refused, for the log's sake.
    int m_connectFailures = 0;
    LinkHealth m_linkHealth;
    QElapsedTimer m_linkClock;
    // Gives up the Whiteboard session and the lock, and deliberately leaves
    // the Bluetooth connection up: BlueZ refcounts it, the application can
    // open its own, and keeping it means the next notification pays for a
    // handshake rather than for a whole reconnect.
    void letGo();

    PairedWatchStore m_store;
    bool m_dryRun;

    BluezAdapter *m_adapter;
    MdsWhiteboardClient *m_client;
    NotificationMonitor *m_monitor;
    CallMonitor *m_calls;
    ContactLookup *m_contacts;
    QTimer *m_retry;
    // An attach that never completes used to hold the lock for ever:
    // MdsWhiteboardClient waits for ServicesResolved with no deadline of its
    // own, and the handshake timeout only fires once the handshake has been
    // sent.
    QTimer *m_attachTimeout;
    // Clears a ring the end of whose call was never seen. One call in
    // several has been observed to produce no end signal that this daemon
    // noticed - not reproduced under a bus capture, cause unknown - and the
    // visible result was an incoming call sitting on the watch until it was
    // dismissed by hand. This is the net under that, and it is deliberately
    // a net rather than a fix: it does not care why the signal went missing.
    QTimer *m_ringTimeout;
    WatchLink m_link;

    PairedWatch m_watch;
    bool m_connected = false;
    bool m_busy = false;
    // attachToDevice() takes seconds - GATT resolution, StartNotify, the
    // session handshake - and BlueZ reports device properties repeatedly
    // while it happens. Without this, every property change started the
    // attach over, each one detaching the last one's half-finished state,
    // and the log filled with ready/gone pairs and handshake timeouts from
    // attempts nobody was waiting for any more.
    bool m_attaching = false;
    // The daemon has to open the Bluetooth connection itself. Waiting for
    // one, the way the first version did, means it only ever works just
    // after the application has been using the watch - which is exactly
    // when it is least needed. The watch drops the link within seconds of
    // the last client letting go.
    bool m_connecting = false;
    // One-shot mode: quit after the queue drains rather than waiting for
    // the next notification.
    bool m_oneShot = false;

    // Bounded: long enough that a burst does not evict itself, short enough
    // that a watch coming back into range does not replay a whole morning.
    QList<Pending> m_queue;

    // Phone notification id -> the id we sent it to the watch as, so a
    // close on the phone can take the right one off the watch.
    QHash<quint32, quint32> m_sent;
    // The watch-side id of each ringing call, by its D-Bus object path, so
    // the ring can be taken off again. Separate from m_sent because a call
    // has no notification-server id to key on - it never went through the
    // notification server at all.
    QHash<QString, quint32> m_ringing;

    // The last notification's package, title and message, and when it was
    // seen. Sailfish's mail server posts the same notification twice - ids
    // 531 and 532, same sender, same subject, within the same second - and
    // because the watch id is derived from the phone's id, the two are
    // different notifications as far as the watch is concerned. A person
    // would see one message arrive and two appear on their wrist.
    QString m_lastContent;
    qint64 m_lastContentAtMs = 0;
};
