#pragma once

#include "../store/workout.h"
#include "../health/healthentry.h"

#include <QVariantList>
#include <QVariantMap>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

// Thin QNetworkAccessManager client for the Suunto cloud account (Sports-
// Tracker backend). Request signing/TOTP is SuuntoAuth's job (see
// suuntoauth.h) - this class only builds/sends the actual HTTP requests and
// parses responses.
//
// Auth model here is simpler than the OAuth access/refresh pair Phase 2a's
// TokenVault/CloudAccountStore were originally scoped for: /login2 returns a
// single opaque "sessionkey" sent back as the STTAuthorization header on
// every subsequent request - no separate refresh token or documented expiry
// (confirmed by reading tajchert/suuntool's client, which never refreshes,
// only re-logs-in on a 401). AppController stores the sessionkey as
// TokenVault's "cloud_access_token" secret and leaves the unused
// "cloud_refresh_token" slot empty.
class SuuntoCloudClient : public QObject
{
    Q_OBJECT
public:
    struct Session
    {
        QString sessionKey;
        QString username;
        QString email;
        QString userKey;
        QString country;
        bool emailVerified = false;

        bool isValid() const { return !sessionKey.isEmpty(); }
    };

    using LoginCallback = std::function<void(bool ok, const Session &session,
                                               const QString &error)>;
    // What the list response's own `metadata` object carries alongside the
    // workouts. `untilMs` is the server's clock at the moment it answered -
    // the cursor to pass back as `since` next time, and the reason to use
    // it rather than the newest workout's own timestamp: a workout created
    // between the query and the reply would otherwise be skipped for ever.
    // `reportedCount` is `metadata.workoutcount`. Whether that counts every
    // match or only the ones on this page is NOT established - the captured
    // app only ever asked for one page, and got 7 of a possible 50, which
    // the two readings agree on. So it is carried for diagnostics and
    // nothing paginates off it.
    // One entry of the account's SuuntoPlus library, from
    // GET v1/suuntoplus/features/items. Sports apps and watch faces come
    // from the same endpoint and are told apart by `type`; guides are a
    // separate listing. See docs/suuntoplus-and-watchfaces.md.
    struct SuuntoPlusItem
    {
        QString id;         // the catalogue id, "zzbrnr01"
        // What the watch calls the same thing, and what the file on the
        // watch is named: "zzbrnren". /Plugin/List answers in these, so
        // this is the field that says whether an item is installed.
        QString pluginId;
        QString name;
        QString description;
        // "feature" (a sports app), "watchface", or "sequence" (a guide).
        // Guides come from their own listing and have no pluginId.
        QString type;
        QString version;
        QString iconUrl;
        bool enabled = false;
        qint64 modificationTime = 0;
    };

    // One item of the SuuntoPlus store. The store's vocabulary is not the
    // library's, and the difference is load-bearing: a watch face is a
    // `sportsapp` here, with a `zwc…` id, and comes back from the library
    // listing as a `watchface`. So `type` is carried verbatim and sent back
    // verbatim - mapping it to what the library would call the same thing
    // is how an add gets refused. Measured: the official app added the
    // watch face "Race Flow" with {"type":"sportsapp","id":"zwc05201"}.
    struct StoreItem
    {
        QString id;
        QString type;        // "sportsapp" or "guide", the store's own word
        QString title;
        QString subTitle;
        QString description;
        // A watch face's icon is a real render of the face on this watch:
        // .../watchface-widgets/<id>/preview/<variant>.png, with the variant
        // we sent in the request filling that last segment. A sports app's
        // is a square icon and a guide's a hashed one. Both hosts serve
        // these without any authentication, so an Image can load the url as
        // it stands.
        QString iconUrl;
        // The wide banner. V2 exists for the 53 watch faces and nothing
        // else, so the preferred one is picked here rather than in the page.
        QString bannerUrl;
        // The long description, newline-separated plain text - not HTML,
        // measured on both a watch face and an app. 157 of 207 sports apps
        // and 12 of 23 guides have one, so a page must read without it.
        QString richText;
        QString ownerTitle;
        QString version;
        double avgRating = 0.0;
        int reviews = 0;
        bool inLibrary = false;  // libraryStatus == "ADDED"
    };

    // One row of the store's front page: a title and the ids it holds, in
    // the store's own order. The ids are references - the records they name
    // are in StoreHome::items, which covers every category at once.
    struct StoreCategory
    {
        QString id;
        QString title;
        QStringList itemIds;
    };

    struct StoreHome
    {
        QVector<StoreCategory> categories;
        QVector<StoreItem> items;
    };

    // An answer with nothing in it but whether it worked.
    using SimpleCallback = std::function<void(bool ok, const QString &error)>;

    using StoreHomeCallback =
            std::function<void(bool ok, const StoreHome &home, const QString &error)>;

    using SuuntoPlusListCallback =
            std::function<void(bool ok, const QVector<SuuntoPlusItem> &items,
                                const QString &error)>;

    struct WorkoutPageInfo
    {
        qint64 untilMs = 0;
        int reportedCount = -1; // -1 = the server did not say
    };

    using WorkoutListCallback = std::function<void(bool ok, const QVector<Workout> &workouts,
                                                      const WorkoutPageInfo &page,
                                                      const QString &error)>;
    using WorkoutDetailCallback = std::function<void(bool ok, const QJsonObject &workout,
                                                        const QString &error)>;
    using JsonArrayCallback = std::function<void(bool ok, const QJsonArray &payload,
                                                   const QString &error)>;

    explicit SuuntoCloudClient(QObject *parent = nullptr);

    // The signed-in account's email. Currently unused for request building
    // - see authorizedRequest() for the x-totp story - but kept because the
    // two endpoints that do want it are keyed by it.
    void setAccountEmail(const QString &email) { m_accountEmail = email; }

    // GET v1/userlogin - the **watch's** own cloud credential, not the
    // phone's. Sixteen characters, which the watch sends as
    // `WatchUserKey <key>` when it fetches maps, weather and GPS
    // predictions over its own WiFi.
    //
    // It needs an `x-totp` header, and that is the interesting part: the
    // official app was measured sending x-totp on exactly 2 requests out
    // of 122, and this is one of them. The TOTP is the same per-account
    // one /login2 uses, so the account's email is the salt.
    //
    // Found in the APK (`WatchKeyRestApi.userLogin` ->
    // `UserLoginResponse(watchKey=)`), not on a wire: no capture here
    // contains it, because nothing in those sessions needed a watch key.
    // See docs/wifi-and-offline-maps.md.
    using WatchKeyCallback =
            std::function<void(bool ok, const QString &watchKey, const QString &error)>;
    void fetchWatchKey(const QString &sessionKey, WatchKeyCallback callback);

    // The request the **watch** makes for its own forecast, repeated from the
    // phone so the two answers can be compared (found in the firmware, fw
    // 2.53.42: URL builder at 0x198fec, header name `STTAuthorization`, value
    // the watch key as the phone writes it into
    // /Settings/Wifi/Cloud/STTAuthorization). The reply is handed back raw:
    // its shape is the watch's to parse, and this is a diagnostic.
    using RawGetCallback = std::function<void(bool ok, int httpStatus,
                                               const QByteArray &body, const QString &error)>;
    void fetchWatchWeather(const QString &watchKey, double latitude, double longitude,
                            RawGetCallback callback);

    // ---- offline maps ----
    //
    // The watch downloads the tiles itself over WiFi; the phone's whole
    // part is choosing regions here and then poking the watch. Paths and
    // parameter names are the official app's own, read out of its retrofit
    // annotations (tools/dex_dump.py cannot see those - the reader is in
    // the scratchpad note in docs/wifi-and-offline-maps.md):
    //
    //   GET    maps/catalogue?lat=&lon=&includeNearbyGroups=&watchCapabilities=
    //   GET    maps/library?deviceSerialNumber=&watchCapabilities=
    //   PUT    maps/library                  {regionId, watchCapabilities,
    //                                          deviceSerialNumber}
    //   DELETE maps/library/<id>?deviceSerialNumber=&watchCapabilities=
    //
    // All four answer the same `{error, metadata, payload}` envelope the
    // rest of this client already unwraps.
    //
    // A catalogue region, flattened for QML: id, name, description,
    // `storageSize` and `transferSize` in bytes (summed over the region's
    // sources), and `groupName` for the heading it came under.
    using MapRegionsCallback =
            std::function<void(bool ok, const QVariantList &regions, const QString &error)>;
    void fetchMapCatalogue(const QString &sessionKey, const QString &capabilities,
                            MapRegionsCallback callback);
    // The account's chosen regions for one watch. Each carries `status` and
    // `downloadedSize` as well, which is how far the watch has got.
    void fetchMapLibrary(const QString &sessionKey, const QString &serial,
                          const QString &capabilities, MapRegionsCallback callback);
    void addMapRegion(const QString &sessionKey, const QString &regionId,
                       const QString &serial, const QString &capabilities,
                       SimpleCallback callback);
    void removeMapRegion(const QString &sessionKey, const QString &regionId,
                          const QString &serial, const QString &capabilities,
                          SimpleCallback callback);

    // POSTs to /login2 with the signed+TOTP'd form body SuuntoAuth builds.
    // callback is invoked exactly once, on this object's thread.
    void login(const QString &email, const QString &password, LoginCallback callback);

    // GET /v1/workouts?since=<sinceMs>&limit=<limit>&offset=<offset>,
    // authenticated with sessionKey (the STTAuthorization header).
    //
    // `offset` was once hard-coded to 0 and the limit to 100, which meant
    // everything past the hundredth most recent workout never arrived - the
    // history simply stopped. It matters for more than completeness: a
    // chronic training load is an exponential average over months, and days
    // four months back still carry a few per cent of today's figure.
    //
    // The caller pages: ask for `limit`, and if `limit` came back there is
    // probably more.
    //
    // `sinceMs` is unix milliseconds, 0 for the whole history. It filters on
    // the payload's own `lastModified`, not on when the workout was
    // recorded - measured rather than assumed, by editing a workout from
    // three months earlier and syncing with a cursor standing after its
    // creation: it came back. So an incremental sync picks up edits as
    // well as new workouts.
    // The account's SuuntoPlus library for one watch. Both parameters come
    // from the watch itself and neither is optional: `capabilities` is the
    // sorted, comma-joined list from /Dev/Capabilities, and `variant` is the
    // name inside its feat_simvariant_<name> entry. The cloud answers a
    // different set for a different watch, which is the whole point of
    // sending them.
    using PluginDownloadCallback =
            std::function<void(bool ok, const QByteArray &zip, const QString &error)>;

    // One SuuntoPlus item's zip, from GET v1/suuntoplus/features/plugins/<id>.
    // Watch faces come from this same endpoint as sports apps do. The zip is
    // what goes on the watch unchanged - manifest.jsn, main.js and whatever
    // assets it carries - and the capabilities parameter is sent again here,
    // as the official app sends it.
    void downloadSuuntoPlusPlugin(const QString &sessionKey, const QString &id,
                                   const QString &capabilities,
                                   PluginDownloadCallback callback);

    void listSuuntoPlusFeatures(const QString &sessionKey, const QString &variant,
                                 const QString &capabilities,
                                 SuuntoPlusListCallback callback);

    // The account's guides (workout plans), from GET v1/suuntoplus/guides/items.
    // Deliberately no variant and no capabilities: the captured app sends
    // that URL bare, where it sends both on every features request. A guide
    // is a `sequence` and goes on the watch as <id>.gui.
    void listSuuntoPlusGuides(const QString &sessionKey, SuuntoPlusListCallback callback);

    // One guide's zip, from GET v1/suuntoplus/guides/plugins/<id>. A
    // different endpoint from downloadSuuntoPlusPlugin() but the same shape,
    // and this one does take the capabilities parameter - the listing above
    // is the odd one out, not this.
    void downloadSuuntoPlusGuide(const QString &sessionKey, const QString &id,
                                  const QString &capabilities,
                                  PluginDownloadCallback callback);

    // GET v1/store/home - the whole catalogue in one request: fourteen
    // categories and, in the same reply, the full record of every item any
    // of them names (230 of them on this account). So browsing the store
    // costs exactly one request, and the per-item endpoint
    // (store/sportsapps/<id>, which spells the parameter `watchCapabilities`
    // rather than `capabilities`) turns out to be needed for nothing at
    // all: this reply already carries `richText`, `rating`, `owner`,
    // `version` and both banner urls. It is left unimplemented.
    //
    // Both parameters are the same ones the library listing wants, and come
    // from the watch: the store answers a different catalogue for a
    // different model.
    void fetchStoreHome(const QString &sessionKey, const QString &variant,
                         const QString &capabilities, StoreHomeCallback callback);

    // PUT v1/store/library with {"type":…,"id":…,"addToWatch":true} - what
    // the official app sends, byte for byte, when a store item is added to
    // the account's library. 201 on success. `type` is the store's own word
    // for the item; see StoreItem.
    //
    // This only puts the item in the library. Getting it onto the watch is
    // ours to do over BLE afterwards, whatever `addToWatch` means to the
    // cloud - the official app sends true there and then pushes the file
    // itself, so the flag is not what installs anything.
    void addToStoreLibrary(const QString &sessionKey, const QString &type, const QString &id,
                            SimpleCallback callback);

    // DELETE v1/store/library/{sportsapps|guides}/{id}. `type` may be
    // either vocabulary's word - the store's "guide" or the library
    // listing's "sequence" - because a removal is offered from both pages.
    //
    // Confirmed working on the real account 2026-10-13, so the paragraph
    // below is now history rather than a warning.
    //
    // NOT captured: the path comes from the APK's own endpoint table
    // (SuuntoPlusStoreRestApi.removeFeatureFromLibrary /
    // removeGuideFromLibrary), where every other store call in this file was
    // read off the wire. If it is wrong the item simply stays in the
    // library, which the next listing shows.
    void removeFromStoreLibrary(const QString &sessionKey, const QString &type,
                                 const QString &id, SimpleCallback callback);

    void listWorkouts(const QString &sessionKey, qint64 sinceMs, int limit, int offset,
                       WorkoutListCallback callback);

    // GET /v1/workouts/{key} - the same fields as the list entry plus an
    // "extensions" array, which is where the cloud keeps the analysis the
    // list doesn't carry. Handed back as the raw payload object rather than
    // a struct: the extensions are typed by a discriminator, so the caller
    // decides what to make of whatever arrives.
    //
    // The official app does not use this endpoint for the extensions. It
    // POSTs the list of types it wants to /v1/workout/extensions/{key},
    // once per workout, and gets back VO2max, fitness age, EPOC, PTE, the
    // heart-rate zone boundaries and the recording watch's own serial and
    // firmware version. A capture of all of that, and of the nine workouts
    // that answer 403 to it, is written up in docs/workout-upload.md. Not
    // implemented here - it is the obvious way to give a cloud workout the
    // analysis panel a watch-fetched one already gets from /Summary.
    void fetchWorkoutDetail(const QString &sessionKey, const QString &key,
                             WorkoutDetailCallback callback);

    // POST /v1/workout/extensions/{key}, body a JSON array of the extension
    // types wanted. Not a GET, and not the same endpoint as above: this is
    // the one the official app actually uses for the analysis, and the only
    // one whose response shape has been captured. It carries VO2max, the
    // fitness age, EPOC, the peak training effect, the recovery time, the
    // heart-rate zone boundaries with time spent in each, the temperatures
    // (in kelvin) and the recording watch's serial and firmware version.
    //
    // Hands back the raw payload, same as fetchWorkoutDetail, and for the
    // same reason - and so the caller can flatten both with one function,
    // the payloads having the same {"extensions": [...]} shape.
    //
    // Some workouts answer 403 and keep answering it; see
    // docs/workout-upload.md. That is reported as an ordinary failure,
    // which for a caller enriching a page it has already drawn means
    // showing what it has.
    void fetchWorkoutExtensions(const QString &sessionKey, const QString &key,
                                 WorkoutDetailCallback callback);

    // GET /v2/personal/best/records?statsVersion=V2&tz=<IANA zone> - the
    // account's all-time bests, per activity, plus a separate set for the
    // current year. Note the v2: a v1 of this path was not observed and is
    // not assumed to exist.
    //
    // The timezone is the server's business, not decoration: a year
    // boundary decides what counts as "this year", and the official app
    // sends the phone's own zone.
    //
    // Payload is an array, handed back raw. The record *values* are not all
    // in units this project can state - the distances and the durations
    // are, the speeds and the pace are not; see docs/workout-upload.md.
    void fetchPersonalRecords(const QString &sessionKey, const QString &timezone,
                               JsonArrayCallback callback);

    // GET /v1/workouts/{key}/sml - the workout's full sample data. Despite
    // the path it is JSON rather than the binary SBEM the watch serves, and
    // it runs to several megabytes per workout, so this is only ever called
    // from an explicit user action. Handed back as the raw body: the shape
    // hasn't been captured yet, so the caller does the interpreting.
    using RawBodyCallback = std::function<void(bool ok, const QByteArray &body,
                                                 const QString &error)>;
    void fetchWorkoutSml(const QString &sessionKey, const QString &key,
                          RawBodyCallback callback);

    // GET 247.sports-tracker.com/v1/<kind>/export?since=<ms> - the watch's
    // round-the-clock data: "sleep", "sleepstages", "recovery", "activity".
    //
    // A different host and a different response convention from everything
    // above: no ASKO envelope, just NDJSON (one {"timestamp","entryData"}
    // object per line), and 204 for "nothing new" rather than an empty
    // list. Authentication is the same session key. All confirmed against a
    // real capture - see docs/workout-upload.md's health section.
    //
    // `sinceMs` is passed through to the server's own filter; 0 fetches
    // everything the account has, which for a long-standing account is
    // years of history.
    // POST /apiserver/v1/workout - uploads a watch-recorded workout.
    //
    // Multipart with exactly two parts, which is what a real capture of the
    // official app syncing from the watch contains (docs/workout-upload.md):
    // `workoutExtensions` (the JSON "[]") and `sml` (a zip of samples.json
    // and summary.json). Notably there is NO `workoutBinary` part - that is
    // what a phone-recorded workout sends instead; the two are
    // alternatives, and a watch upload carrying only SML was accepted with
    // 200. Authentication is the plain session key, no signature.
    //
    // On success the payload is the created workout, and this hands back its
    // "key" - the short identifier, not the ObjectId the payload's
    // "workoutKey" holds. Worth being exact about: an uploaded workout has
    // both, and a stored short key cannot be compared with an ObjectId seen
    // elsewhere, which is a conclusion this project got wrong once.
    using UploadCallback = std::function<void(bool ok, const QString &key,
                                                const QString &error)>;
    void uploadWorkout(const QString &sessionKey, const QByteArray &smlZip,
                        UploadCallback callback);

    using HealthCallback = std::function<void(bool ok, const QVector<HealthEntry> &entries,
                                                const QString &error)>;
    void fetchHealthEntries(const QString &sessionKey, const QString &kind, qint64 sinceMs,
                             HealthCallback callback);

    // POST 247.sports-tracker.com/v1/<kind> - pushes entries the watch gave
    // us up to the cloud, so data read over BLE ends up where the official
    // app would have put it.
    //
    // Body shape and headers copied from the capture, not chosen: a plain
    // JSON array of {"timestamp": <ISO 8601>, "entryData": {...}} with
    // content-type "application/json; charset=UTF-8" and the ordinary
    // session key. No envelope, no signature. See
    // docs/workout-upload.md's health section.
    //
    // `offsetMinutes` stamps the timestamps; the cloud's own entries carry
    // a local offset rather than UTC.
    // GPS assist data for a watch, from the same host the official app
    // uses. Unauthenticated on purpose rather than by omission: the
    // endpoints ignore the appkey the app sends, tested four ways
    // (docs/watch-push-resources.md), so nothing here needs a session or
    // an account. `formatIndex` is what the watch answered for
    // /Device/GNSS/ExtendedEphemerisData/Format.
    using RawDownloadCallback = std::function<void(bool ok, const QByteArray &data,
                                                     const QString &error)>;
    void downloadEphemeris(int formatIndex, RawDownloadCallback callback);

    // GET v1/workout/exportFit/<key> - the cloud's own FIT export of a
    // workout it holds.
    //
    // **The path comes from `tajchert/suuntool` and from nowhere else.**
    // It is not among the 266 endpoints extracted from the official
    // Android app (docs/app-api-surface.txt), so the app never calls it -
    // it is presumably what the website uses. Whether it answers at all,
    // and whether this account may use it, is what the first call will
    // say; the caller checks the bytes rather than trusting a 200.
    void downloadWorkoutFit(const QString &sessionKey, const QString &workoutKey,
                             RawDownloadCallback callback);

    void uploadHealthEntries(const QString &sessionKey, const QString &kind,
                              const QVector<HealthEntry> &entries, int offsetMinutes,
                              SimpleCallback callback);

private:
    // Every authenticated call sends the same four headers - and
    // deliberately NOT x-totp.
    //
    // This briefly did send it, on the strength of
    // Marius-Ar/suunto-api-wrapper putting it on every request. A real
    // capture of the official app (2026-09-22, see docs/workout-upload.md)
    // settled it: the app sends x-totp on 2 of 122 requests - a user
    // email-status check and a settings POST - and not on the workout
    // upload or on any read this project makes. Sending it everywhere
    // imitates a third-party client rather than the app, so it is gone.
    // SuuntoAuth::generateTotp() stays, for whichever endpoint eventually
    // needs it.
    QNetworkRequest authorizedRequest(const QString &url, const QString &sessionKey) const;

    // Shared by the features and guides listings, which answer the same
    // envelope with the same item fields from two different paths, and by
    // the two plugin-zip endpoints. `path` is everything after the base url.
    void fetchSuuntoPlusList(const QString &path, const QString &sessionKey,
                              SuuntoPlusListCallback callback);
    void fetchSuuntoPlusZip(const QString &path, const QString &sessionKey,
                             PluginDownloadCallback callback);

    QNetworkAccessManager *m_network;
    QString m_accountEmail;
};
