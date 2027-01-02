#pragma once

#include "activitydecoder.h"
#include "logentriesdecoder.h"
#include "mdswirecodec.h"
#include "notificationcodec.h"

#include <QObject>
#include <QQueue>
#include <QString>
#include <QTimer>
#include <functional>
#include <memory>
#include <vector>

// Speaks the Movesense/Suunto Whiteboard protocol (see mdswirecodec.h for
// the wire format) over a BlueZ-connected device's GATT objects, using
// org.bluez.GattCharacteristic1's WriteValue/StartNotify - not Qt Bluetooth
// (unavailable on this SDK target, see BluezAdapter's header comment).
//
// BlueZ only creates GattService1/GattCharacteristic1 D-Bus objects once the
// device's Device1.ServicesResolved property becomes true, which can lag a
// moment behind Connect() finishing - attachToDevice() accounts for that by
// checking immediately and also listening for the property to flip.
//
// Requests are strictly serialized (one in flight at a time, FIFO queue) -
// confirmed necessary, not just cautious, by an independent reverse-
// engineering of this exact protocol (wylandplex/zappctl, docs/PROTOCOL.md,
// which also independently confirmed this project's GATT UUIDs and SLIP/CRC
// framing byte-for-byte): "Ack model: strictly 1:1 - send one frame, wait
// for exactly one notify, send the next."
class MdsWhiteboardClient : public QObject
{
    Q_OBJECT
public:
    using ResponseCallback = std::function<void(bool ok, const Mds::Frame &frame,
                                                  const QString &error)>;
    using DataCallback = std::function<void(bool ok, const std::vector<uint8_t> &data,
                                              const QString &error)>;
    using EntriesCallback = std::function<void(bool ok,
                                                 const std::vector<LogEntries::Entry> &entries,
                                                 const QString &error)>;

    explicit MdsWhiteboardClient(QObject *parent = nullptr);

    // Starts watching the given (already BlueZ Connect()ed) device for its
    // Whiteboard GATT service/characteristics to become available, and
    // subscribes to the notify characteristic once found. readyChanged()
    // fires once get() can actually be used.
    void attachToDevice(const QString &deviceObjectPath);
    void detach();

    // Throws away what was measured about the *connection* rather than the
    // session - today that is the MTU. Call it when the watch disconnects:
    // BlueZ renegotiates the MTU per connection, and keeping a larger one
    // than the new link allows means oversized writes that fail silently,
    // because the characteristic is write-without-response.
    void forgetConnection();

    // Gated on the session handshake completing (see
    // Mds::literalSessionHandshakeRequest()'s doc comment), not just on the
    // GATT characteristics being found - a first attempt at this without
    // the handshake sent every GET request correctly (confirmed via a real
    // HCI capture) and never got a single response back.
    bool isReady() const
    {
        return !m_writeCharPath.isEmpty() && !m_notifyCharPath.isEmpty() && m_handshakeAcked;
    }

    // Issues a Whiteboard GET request (e.g. path = "/Logbook/Entries") and
    // calls callback exactly once, either with the matching response Frame
    // (ok=true) or after a timeout with ok=false. Safe to call while another
    // get() is still outstanding - queued and sent strictly one at a time
    // (see the class comment on why).
    void get(const QString &path, ResponseCallback callback);

    // Experimental - see Mds::encodeStreamStartTrigger()'s doc comment for
    // exactly what's confirmed vs. not about this sequence, and
    // docs/logbook-data-format.md for the pipeline the result feeds into
    // (Logbook::decode(), src/ble/logbookdecoder.h). Fetches a paginated/
    // streamed resource such as "/Logbook/byId/<id>/Data": issues the
    // ordinary GET, and if the ack looks right, sends the TYPE=0x10 trigger
    // built from it, then collects the flood of TYPE=0x01/reqId=0
    // notifications that should follow - stripping each one's 28-byte MDS
    // header (see docs/logbook-data-format.md's Stage 1) and concatenating
    // the rest - until kBulkStreamSilenceMs passes with nothing new. Calls
    // callback exactly once with the assembled (still Heatshrink-
    // compressed) bytes, or ok=false if the GET/trigger step itself failed
    // or nothing at all was collected. Like get(), queued behind anything
    // else already in flight.
    void fetchLogbookData(const QString &path, DataCallback callback);

    // Experimental - see Mds::encodeEntriesFetchTrigger()'s doc comment for
    // exactly what's confirmed vs. not. Fetches a structured (non-bulk)
    // resource such as "/Logbook/Entries" by issuing the ordinary GET, then
    // - unlike fetchLogbookData()'s TYPE=0x10 stream trigger - a single
    // TYPE=0x0D handle-fetch request built from the ack, decoded via
    // LogEntries::decode() (src/ble/logentriesdecoder.h). This is the
    // shortcut that replaced the earlier (confirmed-not-working on real
    // hardware, see docs/logbook-data-format.md) attempt to reuse
    // fetchLogbookData()'s own stream-trigger mechanism for /Entries.
    void fetchLogEntries(const QString &path, EntriesCallback callback);

private:
    // One page of /Logbook/Entries, and the next, until the watch stops
    // saying "call again". See the definition for the frame the official
    // app sends and what it took to find it.
    // After a /Data or /Summary GET has been acked: let go of the handle the
    // previous one took, if there was one, then carry on. A failed release
    // never fails the fetch it precedes - it is housekeeping, and the thing
    // it protects against is a limit, not a requirement.
    void releaseHeldLogbookHandle(const std::vector<uint8_t> &newAck,
                                   std::function<void()> next);

    void fetchEntriesPage(const std::vector<uint8_t> &ackBody, uint32_t startAfterId,
                           std::vector<LogEntries::Entry> collected, int pages,
                           EntriesCallback callback);

public:

    // The same two-step exchange fetchLogEntries() uses - GET, then a
    // TYPE=0x0D handle fetch built from the ack - but handing back the raw
    // response body instead of running it through LogEntries::decode().
    //
    // For probing resources whose structure isn't known yet:
    // /Sleep/<serial>/Entries and /Activity/<serial>/Entries are real
    // resources (they're in the APK's string table, see
    // docs/watch-push-resources.md) but nothing here knows what they reply
    // with. Decoding them as logbook entries would either fail or, worse,
    // succeed with nonsense.
    void fetchStructuredRaw(const QString &path, DataCallback callback);

    // Reads one of the watch's rendered timeline files - how sleep and
    // daily activity actually come off the device (docs/watch-push-
    // resources.md). Three steps, all confirmed against the 2026-09-23
    // capture:
    //
    //   1. GET `resourcePath` (e.g. "/Daily/Sleep/Timeline/Data")
    //   2. a parameterised handle fetch carrying `newerThanMs` and
    //      `filename` - this is what makes the watch render the file
    //   3. GET /Dev/FileSystem/Stream, then paged reads of `filename` at
    //      increasing offsets until the watch stops saying "continue"
    //
    // The payload is an SBEM container, but version 0102 rather than the
    // 0103 a workout carries - close, and deliberately not assumed
    // identical.
    //
    // The rendered file is deleted afterwards, as the official app does.
    // That cleanup is best effort: the data is already in hand by then, so
    // a failed delete does not fail the fetch.
    void fetchTimelineFile(const QString &resourcePath, const QString &filename,
                            qint64 newerThanMs, DataCallback callback);

    // GET `path`, then the 0x10 stream-start trigger, and hand back what
    // the watch answers. This is the shape the official app's weather sync
    // has: `GET /Weather/Sync`, a stream start, and a short reply with no
    // payload in it - because the forecast does not come over BLE at all.
    // The watch fetches it over WiFi with the credentials written to
    // /Settings/Wifi/Cloud/*, and its own event log says so
    // ("Weather sync ok d:1500 f:0", "synced city:Tampere"). See
    // docs/watch-push-resources.md.
    void triggerStreamSync(const QString &path, DataCallback callback);

    // The watch renders a named file and we read it back - the same shape
    // fetchTimelineFile() has, with one parameter instead of two.
    //
    // Measured for `/Analytics/Data` with `"sysevt.sbm"`, which is the
    // watch's own event log (the thing that says "Weather sync ok d:1500
    // f:0" and "synced city:Tampere"): GET the resource, hand it the
    // filename, read that file off /Dev/FileSystem/Stream, delete it. The
    // file is the watch's copy of its log, made for this read, so
    // deleting it is the cleanup the official app does too.
    void fetchRenderedFile(const QString &resourcePath, const QString &filename,
                            DataCallback callback);

    // Reads a file that already exists on the watch, by name: the second
    // half of fetchTimelineFile() without the render step and without the
    // delete. For a file that is the watch's own and not one it made for
    // us - `b:/zapp/index.db`, the plugin registry - so deleting it
    // afterwards would be vandalism rather than cleanup.
    void readWatchFile(const QString &filename, DataCallback callback);

    // Writes a string to a watch resource: GET the path for a handle, then
    // PUT through it. This is how the official app configures the watch -
    // see docs/watch-push-resources.md.
    //
    // Deliberately narrow. A write to the wrong resource on someone's
    // watch is not something to offer a generic API for, so callers name
    // the path explicitly and there is no "write anything anywhere" entry
    // point.
    using SimpleCallback = std::function<void(bool ok, const QString &error)>;

    // For the two calls that hand something to the watch and can usefully be
    // retried. `answered` is false only when the watch said nothing at all -
    // a timeout, or a link that went away. A refusal is an answer: retrying
    // it changes nothing, and when it comes back instantly it spins. That is
    // not hypothetical - a removal answered "no notification with that id"
    // was retried nine times in under a second before this distinction
    // existed.
    using DeliveryCallback =
            std::function<void(bool ok, bool answered, const QString &error)>;
    // `verb` and `session` are the registration's own - see
    // Mds::encodeRegisterRequest(). Everything but the watch's filesystem
    // resources registers as a read; /Dev/FileSystem/* wants the write verb,
    // measured across all nine registrations in the captured install.
    void putString(const QString &path, const QString &value, SimpleCallback callback,
                    uint8_t verb = Mds::kVerbRead, uint8_t session = 0x00);

    // A PUT with no value - used for the "do this now" resources, and for
    // deleting a rendered file once its name has been written.
    void putEmpty(const QString &path, SimpleCallback callback);

    // ---- WiFi ----
    //
    // The watch brings up its own WiFi and downloads its own maps and GPS
    // ephemeris over it; the phone's whole part is a handful of settings
    // and a nudge. See docs/wifi-and-offline-maps.md for where these paths
    // and their payloads come from (the official app's own code) and for
    // what is still unmeasured, which is most of it: nothing below has
    // been on a wire yet.

    // GET /Device/Connectivity/Wifi/Connect with the SSID and the
    // passphrase as two string parameters - `{Ssid, Key}` as the official
    // app spells them. The reply is a result structure whose layout is not
    // decoded here; the body is handed back so the caller can report it,
    // which is how the layout gets learned.
    void connectWifi(const QString &ssid, const QString &key, DataCallback callback);

    // PUT a one-byte 1 or 0. The resource depends on the firmware: the
    // official app writes /Settings/Wifi/Enabled above 2.40.38 and
    // /Settings/Connectivity/Current/Wifi/Enabled at or below it, so the
    // caller names the path.
    //
    // The type code is this project's `kParamSmallEnum`, which is what
    // every measured /Settings/... toggle uses. The official app writes a
    // Boolean, and whether the watch spells that the same way as an enum
    // is the first thing a real attempt will say.
    void setWifiEnabled(const QString &path, bool enabled, SimpleCallback callback);

    // Writes a one-byte enum to a watch resource - which is what every
    // /Settings/... toggle looks like on the wire. Confirmed against the
    // official app writing /Settings/Unit/WeekType; see
    // Mds::kParamSmallEnum.
    // `type` is the wire type code, 3 for an enum; /Settings/Ble/AncsEnabled
    // reads back as type 1 and refused a type-3 write with 400.
    void putSmallEnum(const QString &path, quint8 value, SimpleCallback callback,
                      quint16 type = Mds::kParamSmallEnum);

    // Sets the watch's clock and time zone (/Settings/General/TimeZoneInfo,
    // see Mds::WatchClock). Reads the watch's own value first and writes
    // nothing unless it parses exactly as the layout in mdswirecodec.h says,
    // writes, and reads the value back. The report says how far off the
    // watch was and whether the read-back agrees; `ok` is false when
    // nothing was written or the watch refused.
    //
    // `wanted.utcTime` is ignored: the time written is the phone's at the
    // moment the PUT is built, because a connect, a session and two reads
    // come before it and a time taken earlier would put the watch that many
    // seconds behind - and, compared with itself afterwards, report that the
    // watch agrees. The before and after figures are likewise against the
    // phone's clock at the moment each reply arrives.
    //
    // The layout comes from a report on a Suunto 9 Baro and has not been
    // checked on a watch here; the read-first guard is what stands between
    // an unlike watch and a write.
    using ClockCallback = std::function<void(bool ok, const QString &report)>;
    void setClock(const Mds::WatchClock &wanted, ClockCallback callback);

    // Marks one workout in the watch's logbook as synced, the way the
    // official app does after it has taken a workout: GET
    // /Logbook/byId/<id>/Flags for a handle, then PUT the value 3 through
    // it. The watch's own list of unsynchronised logs
    // (/Logbook/UnsynchronisedLogs) is what the official app uses to decide
    // what is new, so a workout this app has taken but never marked is sent
    // to the Suunto cloud a second time by the official app.
    //
    // The callback's `gone` is true when the **watch answered** and refused
    // - the workout is no longer in its logbook, say - as opposed to the
    // link failing. Only the second is worth trying again.
    using MarkSyncedCallback = std::function<void(bool ok, bool gone, const QString &error)>;
    void markLogbookSynced(const QString &logbookId, MarkSyncedCallback callback);

    // Writes a GPS ephemeris blob to the watch, which is how a watch with
    // no WiFi of its own gets assisted GPS (docs/watch-push-resources.md).
    // Five steps, all confirmed against a real Suunto 9 Baro upload:
    //
    //   1. GET /Device/GNSS/ExtendedEphemerisData/Upload/0 for a handle
    //   2. a PUT with no parameters - the "begin"
    //   3. one PUT per chunk, each carrying its own length and the running
    //      total (Mds::encodeEphemerisChunk)
    //   4. GET /Device/GNSS/ExtendedEphemerisData/Load for a handle
    //   5. a PUT with no parameters - the commit, answered with 202
    //
    // `progress` is called with (bytes sent, total) after each chunk, since
    // 60 kB at 453 bytes a time over BLE is not instant.
    using ProgressCallback = std::function<void(int sent, int total)>;
    void putEphemeris(const std::vector<uint8_t> &blob, ProgressCallback progress,
                       SimpleCallback callback);

    // Pushes a phone notification to the watch, and takes one back off.
    //
    //   GET  /Device/Connectivity/Ble/Ancs/Notification/Add    for a handle
    //   PUT  through it, carrying the notification id and the structure
    //
    // and .../Notification/Del the same way, with only the id - Del, not
    // Remove, which is the sort of thing only a capture tells you. The
    // watch answers a PUT with status 200; deleting an id it has never
    // seen answers 403, which
    // is reported rather than swallowed because it is the difference
    // between "gone" and "never arrived".
    //
    // The notification must already fit - Ancs::truncateToFit() - or the
    // encoder throws and this reports it. See src/ble/notificationcodec.h
    // and docs/notifications.md.
    void sendNotification(const Ancs::Notification &notification,
                           DeliveryCallback callback);
    void removeNotification(quint32 notificationId, DeliveryCallback callback);

    // Removes a file the watch rendered for us. fetchTimelineFile() calls
    // this itself once the data is read.
    void deleteWatchFile(const QString &filename, SimpleCallback callback);

    // The recovery series from /Activity/Moments/Sync/Data. Unlike sleep
    // this needs no rendered file - the reply carries the records directly,
    // in the same paged framing /Summary uses.
    //
    // `newerThanSeconds` is unix SECONDS: the captured request passes them
    // that way, where the sleep fetch passes milliseconds. Same parameter
    // type code, different unit, which is exactly the kind of thing worth
    // not guessing.
    void fetchRecoveryMoments(qint64 newerThanSeconds, DataCallback callback);

    // One GET plus one parameterised handle fetch carrying a single
    // integer cursor, handing back the reply body **with its paged header
    // still on the front**. Everything else here strips that header; this
    // one keeps it because a probe needs to read the status code in it,
    // which is how the watch says whether more fragments follow.
    //
    // `typeCode` is Mds::kParamInt32 or kParamInt64, and the unit of
    // `value` is the resource's business, not this function's: sleep
    // counts milliseconds, recovery counts seconds, and neither announces
    // which. Callers say what they mean.
    void fetchWithCursor(const QString &path, uint16_t typeCode, qint64 value,
                          DataCallback callback);

    // Reads a resource's value: the ordinary GET, then a handle fetch
    // carrying no parameters at all. That is how the official app reads a
    // scalar - the captured read of /Device/GNSS/ExtendedEphemerisData/
    // Format is exactly the ack's six bytes with a zero count appended.
    //
    // Not the same as fetchStructuredRaw(), which forces the handle's
    // first byte to 0xF0 because /Logbook/Entries needed that. Resources
    // whose handle starts 0xF1 or 0x01 - and several do - need the ack's
    // own bytes left alone.
    void readValue(const QString &path, DataCallback callback);

    // The daily-activity series from /Activity/TrendData - ten-minute
    // buckets of steps, energy and heart rate (docs/watch-push-
    // resources.md). Records come straight back in the reply, like
    // recovery and unlike sleep.
    //
    // Fragmented, and not in the way everything else here is: the watch
    // sends about ten records at a time and says **202** to mean "ask
    // again", where /Summary and the rest use 100. It is also not a byte
    // offset that advances - the next request carries a new timestamp
    // cursor, taken from the last record received - so this cannot go
    // through readPages() and has its own loop.
    //
    // `newerThanMs` is unix milliseconds. It is NOT a strict lower bound -
    // the one observed reply started fifty-four minutes before the cursor
    // it was given (docs/watch-push-resources.md) - so the caller may get
    // back buckets it already has. Harmless: health_entries upserts on
    // (kind, timestamp). What stops the loop is a cursor that stopped
    // advancing, not the watch promising anything about the window.
    using ActivityCallback = std::function<void(bool ok,
                                                 const std::vector<ActivityTrend::Sample> &samples,
                                                 const QString &error)>;
    void fetchActivityTrend(qint64 newerThanMs, ActivityCallback callback);

    // Fetches a paged resource such as "/Logbook/byId/<id>/Summary": the
    // ordinary GET, then repeated Mds::encodePagedReadRequest() reads at
    // increasing byte offsets until a page comes back marked "last" (see
    // that function's doc comment for the paging protocol). Calls back once
    // with the pages' payloads concatenated - an SBEM0103 container, ready
    // for Summary::decode(). Unlike fetchLogbookData() there is no bulk
    // stream and no Heatshrink layer involved.
    void fetchSummary(const QString &path, DataCallback callback);

signals:
    void readyChanged(bool ready);
    void errorOccurred(const QString &message);

private slots:
    void onDevicePropertiesChanged(const QString &interface, const QVariantMap &changed,
                                    const QStringList &invalidated);
    void onNotifyPropertiesChanged(const QString &interface, const QVariantMap &changed,
                                    const QStringList &invalidated);

private:
    void tryDiscoverGattObjects();
    // Asks BlueZ what this link's ATT MTU actually is, by acquiring the
    // write channel for as long as it takes to read the number out of the
    // reply and letting the descriptor close again.
    void learnWriteChunkSize();
    void subscribeToNotify();
    void sendHandshake();
    // Writes a fully-framed message (as produced by Mds::encodeGetRequest()
    // or Mds::literalSessionHandshakeRequest()) to the write characteristic
    // in kWriteChunkSize-byte pieces. Returns false (with *error set) if any
    // chunk's D-Bus WriteValue call itself fails - a value making it onto
    // the air at all is not verified either way, "Write without Response"
    // has no ATT-level acknowledgement to check.
    bool writeChunked(const std::vector<uint8_t> &framed, QString *error);
    // Common to get()/fetchLogbookData()'s first two steps: queues a
    // request whose framed bytes are built lazily (once a requestId has
    // been assigned) rather than always via Mds::encodeGetRequest() - get()
    // is a thin wrapper around this.
    using FrameBuilder = std::function<std::vector<uint8_t>(uint16_t requestId)>;
    void getRaw(FrameBuilder builder, ResponseCallback callback);
    // Sends the next queued request if none is currently in flight. No-op
    // if the queue is empty or a request is already outstanding.
    void dispatchNext();
    // Resolves the in-flight request (if its requestId still matches - a
    // request already resolved before its timeout fires is a safe no-op)
    // and advances to the next queued one.
    void resolveInFlight(uint16_t requestId, bool ok, const Mds::Frame &frame,
                          const QString &error);
    // Strips a single TYPE=0x01/reqId=0 bulk chunk's 28-byte MDS header
    // (see docs/logbook-data-format.md's Stage 1 - MDS_HEADER_SIZE=28 from
    // the wire packet's start, i.e. this frame's *body* here since the
    // outer SYNC/TYPE/LEN/REQID envelope is already stripped by Mds::Frame,
    // so body offset 22) and appends the chunk_size-byte payload (LE u16 at
    // body offset 14) to m_bulkBuffer. Ignores a frame too short to contain
    // a full header, or whose claimed chunk_size doesn't fit.
    void appendBulkChunk(const std::vector<uint8_t> &body);
    // (Re)arms m_bulkSilenceTimer; when it fires with no further bulk chunk
    // having reset it, the fetch is considered complete.
    void armBulkSilenceTimer();
    // Sends the TYPE=0x11 stop for the stream just collected, then
    // finishes the fetch with the given result regardless of whether the
    // watch acked the stop - the collected data is what the caller asked
    // for, and a failed stop shouldn't throw it away. Sending this at all
    // is what makes a *second* fetch on the same connection possible; see
    // Mds::encodeStreamStopTrigger()'s doc comment.
    void endBulkStream(bool ok, const QString &error);
    void finishBulkFetch(bool ok, const QString &error);
    // One step of fetchSummary()'s page loop: reads at the given offset,
    // appends the payload to collected, and either recurses for the next
    // page or hands the whole thing to callback.
    // Shared by /Summary's paged reads and the timeline-file reads: the
    // reply framing is identical (19-byte header, 100 = continue,
    // 200 = last), only the request differs, so the encoder is a parameter.
    using PageRequestEncoder = std::function<std::vector<uint8_t>(uint16_t, uint32_t)>;
    // One step of fetchActivityTrend()'s fragment loop.
    void fetchActivityFragment(qint64 cursorMs, std::vector<ActivityTrend::Sample> collected,
                                int fragments, ActivityCallback callback);
    // One step of putEphemeris()'s chunk loop, and its commit.
    // The blob travels as a shared_ptr through the chunk loop: it is 60 kB
    // and there are 136 hops, and capturing it by value in each step's
    // lambda would copy it every time.
    void sendEphemerisChunk(const std::vector<uint8_t> &ackBody,
                             const std::shared_ptr<const std::vector<uint8_t>> &blob,
                             size_t offset, ProgressCallback progress,
                             SimpleCallback callback);
    void commitEphemeris(SimpleCallback callback);
    // Walks streamSetupWalk()'s frames one at a time, then calls `then`.
    void runStreamSetup(const std::vector<std::vector<uint8_t>> &bodies, size_t index,
                         const std::function<void(bool ok, const QString &error)> &then);
    void sendPluginChunk(const std::vector<uint8_t> &ackBody,
                          const std::shared_ptr<const std::vector<uint8_t>> &blob,
                          size_t offset, ProgressCallback progress, SimpleCallback callback);
    // How a paged read's cursor advances between pages. /Summary and the
    // timeline files count bytes; /Dev/Capabilities counts *items*, ten to a
    // page, and says how many it returned in its header. Advancing one the
    // other way re-reads the first page for ever.
    enum class PageAdvance { Bytes, Items };

    // The tail of fetchRenderedFile() and of fetchTimelineFile(): open
    // the filesystem stream, page the named file off it, delete it.
    void readRenderedFile(const std::string &name, DataCallback callback);
    void readPages(PageRequestEncoder encoder, uint32_t offset,
                    std::vector<uint8_t> collected, DataCallback callback,
                    PageAdvance advance = PageAdvance::Bytes);

    void readNextPage(const std::vector<uint8_t> &ackBody, uint32_t offset,
                       std::vector<uint8_t> collected, DataCallback callback);

public:
    // The watch's capability list, as Capabilities::parse() wants it: the
    // concatenated payload of /Dev/Capabilities' pages. Nothing in the
    // SuuntoPlus store can be listed or installed without it - see
    // docs/suuntoplus-and-watchfaces.md.
    void fetchCapabilities(DataCallback callback);

    // The plugins installed on the watch, from /Plugin/List - one handle
    // fetch, no paging, answered in a single frame. Hands back the paged
    // reply's payload for Capabilities::tokens().
    void fetchPluginList(DataCallback callback);

    // Takes a plugin out of the watch's own registry: /Plugin/Uninstall,
    // with the plugin id as a string parameter (`MdsUninstallPluginRequest(id=)`
    // in the official app, whose resource table is where this path comes
    // from). Deleting the file does **not** do this - three deleted .dev
    // builds left three nameless rows in the watch's own SuuntoPlus menu,
    // which is what `index.db` disagreeing with the filesystem looks like
    // from the watch's side.
    void uninstallPlugin(const QString &id, SimpleCallback callback);

    // Lists a directory on the watch. Hands back the whole reply body: the
    // JSON sits somewhere inside it, and finding it by its braces is what
    // zappctl does too rather than trusting an offset.
    //
    // This exists because /Plugin/List turned out to be the wrong question.
    // The official app pushed /zapp/zzaeroen.zip and that name never
    // appeared there either, so the plugin list does not enumerate
    // everything on the watch, and an install cannot be judged by it. The
    // filesystem can.
    void listDirectory(const QString &path, DataCallback callback);

    // Deletes one file on the watch. `path` is the full path, as the
    // filesystem's other resources take it - /Dev/FileSystem/Stream's
    // filename parameter and DirectoryList's both do. The captured delete
    // passes a bare "sysevt.sbm", but whatever directory that is relative
    // to is not known, and a full path is the unambiguous form.
    //
    // This is the only call in this client that removes something from the
    // watch.
    void deleteFile(const QString &path, SimpleCallback callback);

    // Writes a SuuntoPlus zip to the watch and installs it. `fileName` is
    // what the file is called under the zapp directory: a watch face takes
    // its catalogue id and a sports app its pluginId, both with ".zip" -
    // see docs/suuntoplus-and-watchfaces.md.
    //
    // The sequence is the captured one with the introspection walks left
    // out. SyncFix and zappctl both replay 139 frames before the write and
    // six before the commit; this registers the paths itself and uses the
    // handles it is given, which is what those walks resolve. Leaving them
    // out is the experiment - a wrong guess here times out, which is this
    // protocol's usual failure, rather than writing anything wrong.
    //
    // The data frames are encodeEphemerisChunk()'s: the zapp stream and the
    // GPS ephemeris upload use the same frame, which is why this needed no
    // new encoder and starts from something already proven on hardware.
    using LocationCallback =
            std::function<void(bool ok, const QString &location, const QString &error)>;

    // Where the watch wants plugins written, from /Plugin/InstallAid - it
    // answers with the directory itself, "b:/zapp" on the Race.
    //
    // Asking removes a trap rather than just a constant. The drive prefix is
    // per generation (NG1 takes /zapp, NG3 takes b:/zapp) and zappctl
    // records that the wrong one writes where the watch does not look while
    // the install still answers 200. The watch knows; nothing else has to.
    void fetchInstallLocation(LocationCallback callback);

    void installPlugin(const QString &fileName, const QByteArray &zip,
                        ProgressCallback progress, SimpleCallback callback);

private:

    QString m_deviceObjectPath;
    QString m_servicePath;
    QString m_writeCharPath;
    QString m_notifyCharPath;
    // Whether this session's PropertiesChanged hook for the notify
    // characteristic is in place. QDBusConnection::connect() does not
    // deduplicate, so subscribing twice delivers every notification twice,
    // and the decoder cannot survive that - see subscribeToNotify().
    bool m_notifySubscribed = false;
    // How many bytes one WriteValue may carry, learned from the link rather
    // than assumed - see learnWriteChunkSize(). 20 until a session says
    // otherwise, which is the BLE-mandated minimum and always safe.
    int m_writeChunkSize = 20;

    Mds::Decoder m_decoder;
    uint16_t m_nextRequestId = 1;
    bool m_handshakeAcked = false;
    // Bumped on every attach and detach. The handshake's own timeout is a
    // one-shot timer, and detaching before it fires used to make it report
    // a failure for a session that had succeeded and simply been handed
    // back - which read like an error in the log and was not one. The timer
    // captures the generation it belongs to and does nothing if it has
    // moved on.
    // Writes one removal using the registration already in m_removalAck.
    // `mayRetry` allows exactly one fallback: drop the cached registration,
    // register the path again and try once more. Only the cached path sets
    // it, since a registration made a moment ago cannot be stale and
    // registering a second time is the thing the watch refuses.
    void putRemoval(quint32 notificationId, bool mayRetry, DeliveryCallback callback);

    quint32 m_sessionGeneration = 0;

    // The ack body from a successful GET of the notification-removal path,
    // kept for the life of one Whiteboard session.
    //
    // It is kept because the watch will not hand it out twice. A capture of
    // the official Android app shows it registering
    // /Device/Connectivity/Ble/Ancs/Notification/Del nine times in a row:
    // the watch answers the first with 200 and **ignores the other eight**,
    // while answering the PUTs that follow them normally - so it is not
    // wedged, it is refusing to register a path it has already registered.
    // Re-running the GET on every removal therefore timed out on every
    // removal but the first, which is why a ring could sit on the watch
    // until it was dismissed by hand. See docs/notifications.md.
    //
    // Cleared by detach(), because the handle inside it is session-scoped,
    // and cleared on a failed PUT so the next attempt registers afresh - the
    // exact lifetime the watch gives a registration is not established, and
    // a cached handle with that fallback holds under any of the candidates.
    std::vector<uint8_t> m_removalAck;

    // The ack of the most recent /Logbook/byId/<id>/Data or /Summary GET,
    // whose handle the next one has to let go of - see
    // releaseHeldLogbookHandle(). Session-scoped like m_removalAck: a
    // handle means nothing to the next connection.
    std::vector<uint8_t> m_heldLogbookAck;

    struct QueuedRequest
    {
        FrameBuilder builder;
        ResponseCallback callback;
    };
    QQueue<QueuedRequest> m_queue;
    uint16_t m_inFlightRequestId = 0; // 0 = none (real request IDs start at 1)
    ResponseCallback m_inFlightCallback;

    // Bulk-transfer collection state (fetchLogbookData()) - only one such
    // fetch can be active at a time, same "strictly serialized" reasoning
    // as the request queue above; a second call while one is active fails
    // immediately rather than queueing, since interleaving two bulk streams
    // isn't something this project has ever observed and guessing at how
    // it would behave isn't worth the risk.
    bool m_bulkFetchActive = false;
    std::vector<uint8_t> m_bulkBuffer;
    DataCallback m_bulkCallback;
    // Only for the timeout's own message - see the constructor. A report
    // that names the resource, the trigger's status and the chunk count is
    // worth a dozen rounds of asking.
    QString m_bulkPath;
    int m_bulkChunkCount = 0;
    quint16 m_bulkTriggerStatus = 0;
    QTimer m_bulkSilenceTimer;
    // The GET ack the stream was started from, kept so the matching stop
    // can be built from it. Cleared once the stop has been sent, so a late
    // chunk re-arming the silence timer can't send a second one.
    std::vector<uint8_t> m_bulkAckBody;
};
