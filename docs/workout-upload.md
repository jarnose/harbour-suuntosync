# Uploading a workout to the Suunto cloud

How the official Android app (`com.stt.android.suunto` 6.7.12) pushes a
workout it just pulled off the watch back up to the cloud. Recovered from the
APK on 2026-09-22; every claim below is read out of the app's own bytecode,
and the "Still open" section at the end says plainly what is *not* known.

This matters because the app's private API is the one this project already
authenticates against (`api.sports-tracker.com/apiserver/v1/`,
`STTAuthorization` session key - see `src/cloud/suuntocloudclient.cpp`). The
upload therefore needs no new auth work: it is the same session key on the
same host.

## Getting past R8

The APK's Retrofit annotations are obfuscated - the string `retrofit2/http`
does not appear in any of the ten dex files, so neither the HTTP verbs nor
the paths can be read directly, and androguard exposes annotation *types*
but not their values.

The way through: Retrofit's own `RequestFactory.Builder.parseMethodAnnotation`
does an `instanceof` against each annotation class and passes the verb along
as a string literal. That method survives obfuscation as
`Lm51/w$a;->e(Ljava/lang/annotation/Annotation;)V`, and reading its bytecode
gives the mapping directly:

| obfuscated class | annotation |
|---|---|
| `Lr51/b;` | `@DELETE` |
| `Lr51/f;` | `@GET` |
| `Lr51/g;` | `@HEAD` |
| `Lr51/n;` | `@PATCH` |
| `Lr51/o;` | `@POST` |
| `Lr51/p;` | `@PUT` |
| `Lr51/m;` | `@OPTIONS` |

The `instanceof` order matches Retrofit's source exactly (DELETE, GET, HEAD,
PATCH, POST, PUT, OPTIONS), which is the cross-check that this is that
method rather than a coincidence. Parameter annotations were read the same
way: `s` = `@Path`, `t` = `@Query`, `i` = `@Header`, `a` = `@Body`,
`q` = `@Part`, `l` = `@Multipart`.

The tooling is in this session's scratchpad (`dexannots.py` reads the dex
annotation tables androguard skips; `dexclass.py` dumps one interface in
full). Both are throwaway analysis scripts, deliberately not part of the
app build.

## The request

`com.stt.android.remote.workout.WorkoutRestApi`:

```
@Multipart
@POST("workout")
saveWorkout(@Part MultipartBody.Part, @Part MultipartBody.Part, @Part MultipartBody.Part)
```

So: `POST /apiserver/v1/workout`, `multipart/form-data`, exactly three parts.
The response is the ordinary ASKO envelope this project already unwraps
(`AskoResponse.e()` is called on the result).

`WorkoutRemoteApi.n()` (unobfuscated name `saveWorkout`, confirmed by the
`WorkoutRemoteApi$saveWorkout$1` continuation class) builds the parts from a
`RemoteUnsyncedWorkout(workoutFile: File, remoteWorkoutExtensions: List, smlZipFile: File)`:

| part name | filename | source | content type |
|---|---|---|---|
| `workoutBinary` | `binary` | `workoutFile` | `application/octet-stream` |
| `workoutExtensions` | `extension` | Moshi `toJson` of the extensions list | `application/json;charset=` |
| `sml` | `sml.zip` | `smlZipFile` | `application/zip` |

Content types come from `com.stt.android.remote.MediaTypes` (`a()` json,
`b()` octet-stream, `c()` zip).

The caller is
`com.stt.android.data.workout.sync.SyncNewWorkout.g(WorkoutHeader, List)`,
which gets `workoutFile` from
`com.stt.android.data.workout.binary.BinaryFileRepository.c(WorkoutHeader)`
and logs `"Syncing a new workout. Has SML: <x>, extensions: <n>"` - the
phrasing of that log line is the reason to think the SML part is optional
while the binary part is not.

## What this means for this project

The third part is SML, which is what the watch already hands us - so a
watch-to-cloud path does **not** need a FIT encoder, and does not need the
official partner API at `cloudapi.suunto.com` (OAuth2 +
`Ocp-Apim-Subscription-Key`, a registered `client_id`/`client_secret`, and a
FIT file - see `jmallach/suunto-garmin-sync`, whose own docstring marks
several of its paths as unconfirmed). Everything here rides on the session
key this app already has.

## `workoutBinary`: Sports Tracker's legacy container

Traced on the same day. The write path is
`FsBinaryFileRepository.n(Workout)` -> `.m()` ->
`WorkoutBinaryController.e()` -> `.d()`, and `.d()` writes three sections
back to back into one `DataOutputStream` - so the whole file is Java's
`DataOutput` encoding: big-endian, and `writeUTF` is modified UTF-8 with a
two-byte length prefix.

```
workoutBinary := HeaderSerializer.c(out, LegacyHeader, appVersion)
                 ServiceHeaderSerializer.b(out, LegacyServiceHeader)
                 LegacyWorkoutSerializer.c(out, LegacyWorkout)
```

The read side (`WorkoutBinaryController.b()`) consumes the same three in the
same order, and the original method name survives as a Kotlin null-check
message: `readLegacyWorkoutBinary`.

**`LegacyWorkoutSerializer.c` is simple** - eight blocks, three of which are
hardcoded zeroes:

| # | content |
|---|---|
| 1 | `writeInt(n)` + n x `EventSerializer.b` |
| 2 | `writeInt(n)` + n x `LocationEventSerializer.c` (delta-coded: each call gets the previous event) |
| 3 | `writeInt(0)` - constant |
| 4 | `writeInt(0)` - constant |
| 5 | `writeInt(n)` + n x `HeartrateEventSerializer.b` |
| 6 | `writeInt(n)` + n x `LocationEventSerializer.e` |
| 7 | `writeInt(n)` + n x `MediaEventSerializer.b` |
| 8 | `writeInt(0)` - constant |

With every list empty that section is 32 zero bytes. The reader's count
validation (`b()`) accepts 0 and rejects negatives or anything above
2,000,000, so an empty section is legal by its own rules.

That matters because of how a **manually added** workout is stored:
`FsBinaryFileRepository$create$2` builds its `WorkoutData` from
`emptyList()` throughout and logs "Unable to store binary file for manually
added workout %d" on failure. So the app itself writes binaries with no
track, no heart rate and no events - which is the shape a watch-synced
upload could plausibly use, letting the SML part carry the actual data.
**Plausibly** - this has not been tested against the server.

**`HeaderSerializer.c` is the bulk of the work**: roughly forty scalar
fields (`writeInt`/`writeShort`/`writeByte`/`writeDouble`/`writeUTF`, with
the name truncated to 256 chars and two other strings to 32), then two
`WorkoutGeoPoint`s via `CoordinatesSerializer.e`, five `Statistics` blocks
via `StatisticsSerializer.b`, and a `LegacyHeartRateData` via
`HeartRateDataSerializer.b`. Every one of those is readable the same way;
none of it has been transcribed field by field yet.

## What a third reverse-engineering adds: `x-totp`

`Marius-Ar/suunto-api-wrapper` (TypeScript, no license file) targets this
same private API. It does **not** implement the workout upload - it covers
reads plus the social and SuuntoPlus surfaces - but two things in it are
worth having:

- Its TOTP key material (`PART1`, and the XOR key
  `Bh8nsTyCeC0Ql2drMen78awk84AE3ZxW`) matches `suuntoauth.cpp`'s constants
  byte for byte. Those were ported from `tajchert/suuntool`'s Go, so this is
  an independent third party arriving at the same bytes - a real
  cross-check on the one piece of this project's auth that came from someone
  else's work.
- Its `AuthSession` sends **`x-totp`** on *every* request, not just at
  login. The APK corroborates that the header exists: `WorkoutRestApi`
  declares it as an explicit `@Header("x-totp")` on
  `fetchCompetitionWorkoutResult`.

Reads demonstrably work without it (everything this project does today), so
it is not a fix for anything broken. It is groundwork: if the upload turns
out to require it, the alternative is debugging a 401 with no idea which of
several unknowns caused it. `SuuntoCloudClient::authorizedRequest()` now
sends it whenever the account email is known.

Also noted for later, not acted on: that wrapper fetches a workout via
`GET /apiserver/v2/workouts/{username}/{workoutKey}/combined` with
`extensions` and `additionalData` query parameters, which would collapse
this project's separate detail and extensions calls into one.

## Confirmed by a real capture (2026-09-22)

Captured off a rooted LineageOS 21 device running the same APK version
(6.7.12), mitmproxy's CA bind-mounted over the Conscrypt APEX store. Two
workouts created **on the phone** - one added by hand, one recorded with the
app's own tracker - both accepted with 200.

What the real requests settle:

- **There are only two parts, not three.** Neither upload carried an `sml`
  part at all, and both succeeded. So the minimum accepted body is
  `workoutBinary` + `workoutExtensions`, and `[]` is a valid extensions
  value (the tracked workout sent one `WeatherExtension`). This confirms
  the reading of the `"Has SML:"` log line: SML is optional, and a
  phone-recorded workout has none to send. A watch-synced upload should
  add it as the third part; that case is still uncaptured.
- **The headers are exactly the four this project already sends**:
  `sttauthorization`, `user-agent`, `accept-language`, plus the multipart
  `content-type`. No signature, no timestamp, no salt - the session key
  alone authenticates a write.
- **No `x-totp`.** See below.
- **`workoutBinary` is small**: 672 bytes for the manual workout, 880 for
  the tracked one. Both are checked in as
  `tests/fixtures/workout_binary_manual.bin` and
  `..._tracked.bin` - the golden vectors this format was missing.

A first pass over the manual one against `HeaderSerializer.c`'s field order
lands its three strings exactly where the bytecode says they should be:
offset 28 `"testi"` (the description typed in), 49 `"jarnoselnp"`
(username), 61 `"9/22/26 9:28 PM"` (workout name). The order read out of the
bytecode is therefore right; the remaining scalar fields just need
transcribing, now against bytes that can prove it.

### The x-totp correction

This project briefly sent `x-totp` on every authenticated request, on the
strength of `Marius-Ar/suunto-api-wrapper` doing so. The capture measured
it: the real app sends it on **2 of 122** requests - a user email-status
check and a settings POST - and not on the workout upload nor on any read
this project makes. That change has been reverted;
`SuuntoAuth::generateTotp()` stays for whichever endpoint eventually wants
it. A third-party client's habit is not the app's behaviour, and only the
capture could tell them apart.

## The watch-synced capture (2026-09-22, second run)

Paired the watch to the same device and synced. This is the case the first
capture couldn't reach, and it overturns the conclusion drawn from it.

**A watch-synced upload has no `workoutBinary` at all.** Both requests
carried exactly two parts:

| part | content |
|---|---|
| `workoutExtensions` | `[]` |
| `sml` | a zip, 2.3-2.5 kB |

Both returned 200. So neither `workoutBinary` nor `sml` is mandatory -
they are alternatives. A phone-recorded workout sends the binary; a
watch-recorded one sends SML. **This project therefore never needs to
produce Sports Tracker's legacy binary format at all**, and the
`HeaderSerializer` transcription described above is not on the critical
path. The fixtures and the analysis stay because they document the format,
not because we need to write it.

### What is in `sml.zip`

Two JSON files - not the binary SBEM the watch serves:

```
samples.json    {"Samples": [ ... per-sample entries ... ]}
summary.json    {"Samples": [ ... Windows ..., Header ]}
```

A samples entry:

```json
{"Attributes": {"suunto/sml": {"Sample": {"HR": 1.35}}},
 "Source": "suunto-2352D0001234",
 "TimeISO8601": "2026-09-22T15:20:28.430+03:00"}
```

`Source` is `"suunto-"` plus the watch serial. Events appear the same way
(`Sample.Events[].Lap.Type`, `.Activity.ActivityType`). `summary.json`
carries `Windows` entries plus a `Header` whose field names match the ones
`Summary::decode()` already reads off the watch (`ActivityType`,
`Altitude.Max/Min`, `Ascent`, `DateTime`, `Device.Info`, ...).

The field names and units are the watch's own: `HR: 1.35` is hertz, the
same canonical unit `sbemdescriptors.cpp` uses. That also closes the
hertz-vs-bpm question left open in `appcontroller.cpp`'s cloud series
parser - the cloud stores hertz because the watch uploads hertz.

**So the upload path is a format conversion this project is already most of
the way through**: `Sml::decode()` yields (descriptor, value, timestamp)
triples and `Summary::decode()` yields the header fields; both need
emitting as these two JSON documents, zipped, and posted. No new protocol
work, no FIT encoder, no legacy binary.

Fixtures: `tests/fixtures/cloud_sml_samples.json`, `cloud_sml_summary.json`.

## Health data: `247.sports-tracker.com`

The same sync also pushed the watch's round-the-clock data to a second
host, over `AskoTimelineRestApi`:

```
POST v1/sleep         @Body List    GET v1/sleep/export?since=<ms>
POST v1/sleepstages   @Body List    GET v1/sleepstages/export?since=<ms>
POST v1/recovery      @Body List    GET v1/recovery/export?since=<ms>
POST v1/activity      @Body List    GET v1/activity/export?since=<ms>
```

Authentication is the same `sttauthorization` session key, `content-type:
application/json; charset=UTF-8`, nothing else. Reads stream back NDJSON
(one JSON object per line, no ASKO envelope); writes take a plain JSON
array. Every entry has the same two-key shape:

```json
{"timestamp": "2026-09-21T22:54:00.000+03:00", "entryData": { ... }}
```

Per endpoint, from the real capture (fixtures in `tests/fixtures/cloud_247_*.json`):

- **sleep** - one entry per night: `deepSleepDuration`, `lightSleepDuration`,
  `remSleepDuration`, `duration`, `hrAvg`, `hrMin` (hertz), `quality`,
  `sleepId` (a unix timestamp in seconds, same convention as a logbook id),
  `maxSpo2`, `altitude`, `avgHrv`, `avgHrvSampleCount`, `isNap`,
  `sleepOnsetLatencyDuration`, `wakeAfterSleepOnsetDuration`,
  `wakeBeforeOffBedDuration`.
- **sleepstages** - 21 entries for one night: `stage` (`LIGHT`, `AWAKE`,
  `DEEP`, and presumably `REM`) and `duration` seconds.
- **recovery** - 61 entries at 30-minute spacing: `balance`, `stressState`.
- **activity** - 182 entries at 10-minute spacing: `hr` (hertz),
  `stepCount`, `energyConsumption`.

Jarno's immediate question - why last night's sleep never reached the
cloud - is answered by the capture itself: the `POST /v1/sleep` in it
carried a `2026-09-21T22:54` entry. The data was sitting on the watch
waiting for a sync that hadn't happened, not missing. Getting it out over
BLE is a separate matter: the resources exist (`/Sleep/<x>/Entries` and
`/Activity/<x>/Entries` were both in the very first string dump) but
neither has been fetched or decoded by this project.

## First real upload attempt: two bugs (2026-09-23)

The server answered `500` with
`{"error":{"code":"523","description":"Workout could not be saved"}}`. That
the multipart parsed and the session key was accepted at all is useful - it
narrowed the problem to the content. Pulling the stored zip off the phone
(`~/.local/share/io.github.jarnose/suuntosync/suuntosync.sqlite`, table
`workout_sml`) showed both causes immediately, neither of them a guess:

1. **The JSON was invalid.** Every double came out as `"HR":1,35`.
   `snprintf`'s `%g` honours the C library's current locale, and the phone
   runs a Finnish one. The tests here never saw it because they run under a
   C locale - a class of bug that no golden vector catches, because the
   vector and the test agree with each other. Fixed by normalising the
   separator after formatting (not by touching the process locale, which
   would be a thread-unsafe side effect in a Qt app), and
   `tests/test_smljson.cpp` now runs the whole document build under `fi_FI`
   and asserts no digit-comma-digit sequence survives.

2. **`summary.json` was missing entirely** - the zip held only
   samples.json. A `/Summary` payload has no clock chunk, so every entry in
   it had `timeMs == 0` and the writer skipped them all. The captured
   upload stamps summary.json's entries at the *end* of the workout, so
   `buildDocument` gained a `fallbackTimeMs` and the caller passes the
   workout's stop time.

Worth recording: the earlier "known difference" about nil readings being
omitted rather than written as `null` was **not** the cause, and remains
untested either way.

### Third attempt: `local64` fields are ISO strings

With summary.json finally in the payload, the server's answer changed from
a flat 523 to a specific one:

```
422 {"error":{"code":"322","description":
     "Header DateTime is not a valid ISO datetime: 1790186340390"}}
```

Which is exactly right: `Header.DateTime` is `<FRM>local64`, this writer
was emitting it as the raw millisecond number, and the captured upload has
`"DateTime": "2026-09-22T15:20:28.420+03:00"`.

The rule is by format, not by field name - four descriptors are `local64`:

| id | field |
|---|---|
| 60 | `Sample.UTC` |
| 74 | `Sample.GpsRef.utc` |
| 136 | `Header.DateTime` |
| 211 | `Header.Settings.SgeeEpoTimestamp` |

(32 and 33 are also local64 but are envelope fields, already filtered out.)

All four are now written as ISO strings with the document's offset, the
same way the entry's own `TimeISO8601` is. Worth noting how much better a
422 is than a 500 here: the server validates field by field and names the
field and the value, so each round trip now costs one bug rather than a
guess.

### ✅ Working, 2026-09-23

Fourth attempt returned 200, and the workout shows up in the official
Android app. The full chain - BLE fetch, Heatshrink, SBEM decode, JSON
build, zip, multipart POST - works from Sailfish with no Android app
involved.

Four bugs stood between the first attempt and this one, and it's worth
recording that **none of them was the one I predicted**. I flagged the
omitted nil readings as "the first thing to look at"; the upload succeeds
without them, so that difference is now confirmed harmless. What actually
broke it:

1. A locale-dependent decimal separator (`1,35`) - invisible to every test
   here, because the tests and the fixtures shared the same C locale.
2. `summary.json` missing entirely, because a /Summary payload has no clock
   chunk and every entry got skipped.
3. Full float precision where the schema's `precision=` says to round.
4. `local64` timestamps written as numbers instead of ISO strings.

Three of the four were things the captured upload already showed plainly;
I had the evidence and read past it. The fourth (locale) no capture could
have revealed. The lesson that generalises: a golden vector proves the
*structure* of what you build, and proves nothing about the environment
you build it in.

### Health upload works (2026-09-23)

`POST 247.sports-tracker.com/v1/<kind>` accepted a watch-decoded sleep
entry. One bug on the way, and the server named it exactly: *"'quality'
with value 2.55 is outside of range 0.0...1.0"*. 2.55 is 255/100, and 0xFF
is the sentinel for a byte field the watch didn't measure - three of
twelve captured nights carry it. Those keys are now omitted rather than
sent.

A note on bookkeeping, because the first successful run reported only one
entry and that looked wrong. It wasn't: a cloud sync had already brought
those nights down, so they were demonstrably in the cloud and needed no
upload. Only the newest night - on the watch but never synced by the
official app - was actually pending. That is the case this whole path
exists for.

The conflict rule is now directional, which the first version got only
half right:

- from the **cloud**: clear the pending flag, even if a watch sync set it.
  The row is up there.
- from the **watch**: update the payload, leave the flag alone. A row the
  cloud already gave us stays not-pending; a genuinely new one keeps the
  `pending = 1` it was inserted with.

## Laps, from the cloud's own sample data (2026-10-05)

`GET /v1/workouts/{key}/sml` carries the laps, and not where the curves
are. The response is

```
{ "Data":    { "Samples": [ ... 12974 per-sample points ... ] },
  "Summary": { "Samples": [ ... 10 ... ] } }
```

and the laps are in **Summary**. Each summary sample has
`Attributes["suunto/sml"]`, and the interesting ones hold a `Windows` array
whose entries carry a `Type`:

| `Type` | what it is |
|---|---|
| `Autolap` | an automatic lap |
| `Lap` | one the wearer pressed for |
| `Activity` | the whole activity |
| `Move` | the whole recording |

Captured from a walk on 2026-10-02 with both kinds on it - three of each:

```
Autolap  1076.0 s  1000 m      Lap  1446.5 s  1349 m
Autolap   996.3 s  1000 m      Lap   365.8 s   270 m
Autolap   590.7 s   830 m      Lap   850.8 s  1211 m
```

**The two kinds are parallel partitions of the same workout, not a
sequence.** Each set sums to the whole on its own - 2830 m and 2663 s both
ways, matching `Move` exactly. So they are numbered within their own kind;
interleaving them would double every distance.

`Distance` and `Duration` are each window's own rather than cumulative,
which is the opposite of how the watch's own lap markers work - those are
absolute and the decoder differences them. `TimeISO8601` on the sample is
where the window ended.

A window also carries the lap's `Altitude`, `Cadence`, `HR`, `Power`,
`Speed`, `Temperature` and `VerticalSpeed` as `{Avg, Max, Min}`, plus
`Ascent`, `Descent`, `Energy` and a long row of dive and running-dynamics
fields that are null on a walk. None of that is read yet; the four fields
the lap list shows are.

One unit worth noting because it confirms an older question: `HR` here is
**hertz** - `Avg: 1.29` for a walk, which is 77 bpm - and `Energy` is joules,
333688 for the first lap, the same unit the watch uses.

The names map onto the vocabulary the BLE decoder already uses for the
watch's own markers: `Autolap` is a distance lap and `Lap` is a manual one.
Both sources therefore produce the same words in the lap list.

## The workout list is paginated, and was not being paged (2026-10-05)

`GET /v1/workouts?since=0&limit=100&offset=0` - with the offset hard-coded.
So the hundred most recent workouts arrived and nothing older ever did. The
database here had 104 cloud workouts only because several syncs over weeks
each brought the latest hundred and the older ones stayed.

It matters for more than tidiness. A chronic training load is an
exponential average with a 42-day time constant, so days four months back
still carry about six per cent of today's figure - and six per cent of a
CTL of 15 is most of the 1.2 that this app's figure was short of the
Android app's.

Paged now: ask for 100, store the page, and ask again at the next offset
while a full page keeps coming back, to a ceiling of ten thousand so a
server that always answers with a full page cannot loop for ever. Pages
already stored stay stored if a later one fails.

**What paging actually brought.** 104 cloud workouts became **1162**, with
history back to 2010-09-20 - and the six-month hole in early 2026 that
looked like a training break was simply the hundred-row cut. Recomputed over
the whole history: CTL 14.58, ATL 4.68, TSB +9.47, against the Android
app's 15, 5 and 9.

**Confirmed on the phone**: with the paged sync actually finished, the app
shows 15, 5 and +9 - the same three figures the official app shows, from
Suunto's own per-workout stress scores through the standard 42- and 7-day
averages. Nothing is being approximated.

**Checked a second time, 2026-10-05**, after the incremental sync below and
a few more workouts: the official app showed 17, 12 and +4, and so did this
one. That is the more informative of the two checks. A single agreement can
come from a level that happens to coincide; agreement after ATL has more
than doubled and TSB has swung from +9 to +4 says the decay constants
themselves are right.

Worth knowing about the first such sync: it fetches twelve pages and more
than a thousand workouts. Every later sync used to re-fetch the lot,
because `since` was hard-coded to 0 - what it meant had not been
established, and guessing it would quietly drop edited workouts. A capture
settled it; see the next section.

**A wrong explanation, recorded because it was stated confidently.** The
first account of that 1.2 was that the database's newest workout was three
days old and the Android app was counting newer ones. Jarno pointed out
what that overlooks: CTL *decays* without training, which this
implementation already does - 14.8 on the day of the last workout, 13.8
three days later. If there was nothing newer to count then both figures are
today's and the gap is real. The missing history is the better candidate,
and unlike the first one it is measurable.

## What `since` means, and where Progress comes from (2026-10-05)

A second capture, the same bind-mounted-CA recipe as before, with the
official app's own cold start and then every screen scrolled through:
238 flows, 91 of them to `api.sports-tracker.com`.

### `since` is the cloud's clock, not the workout's

```
GET /v1/workouts?since=1791180021266&limit=50&offset=0
  -> metadata: { "workoutcount": "7", "until": "1791205512579" }
```

`since` = 5.10 09:00:21. The seven workouts that came back **started**
between 25.9 and 5.10 - so it is not filtering on `startTime`. All seven
were `created` 5.10 15:48, which is when they reached the cloud. So `since`
is a server-side ingest time, and a workout recorded a fortnight ago but
uploaded this afternoon still arrives.

**Which field: `lastModified`. Measured, 2026-10-06.** The payload carries
both `created` (second granularity - it is the ObjectId's own timestamp)
and `lastModified` (milliseconds). The capture could not separate them,
because every workout in it was newer than the cursor by both. So the
experiment was run instead: a workout recorded on 30 September, already in
the phone's database as 1321 s, was edited in the official app to 1322 s,
with the phone's cursor standing at 6 October 08:54 - months after that
workout was created. An ordinary incremental sync brought it back, and the
local copy now reads 1322.

That is the answer worth having, because it is the good one: **an
incremental sync picks up edits**, not only new workouts. Nothing has to
change, and the full re-fetch is for a local copy that is damaged rather
than merely behind.

The cursor the app carries forward is `metadata.until`, which is the
server's own clock at the moment it answered - 16:05:12.579, against a
request sent at 16:05:12.535. Not the newest workout's timestamp: a workout
created between the query and the reply would fall in the gap between the
two and never be asked for again. Both numbers arrive as JSON **strings**,
not numbers.

`metadata.workoutcount` was 7, for 7 returned out of a possible 50 - which
is exactly as consistent with "all matches" as with "this page", and the
app only ever asked for one page. So this client carries it for diagnostics
and pages off a full page coming back, as before.

**Confirmed on the phone, 2026-10-05.** The first sync after the change
still fetched twelve pages, because the stored cursor starts at zero; the
next one finished almost immediately, which is the cursor surviving a write
and a read and the server agreeing that nothing is newer. Progress stayed
at the official app's own 17 / 12 / +4 across both, so the shorter request
is not a shorter answer.

**Implemented**: `CloudAccount.workoutCursor` (unix ms, its own column,
*not* `lastSync` - that one is this phone's clock and the comparison happens
on the server's), stored only when a sync finishes, and only ever moved
forward. The first page's `until` is the one stored, not the last page's,
for the same gap reason. Settings has "Fetch all workouts again" for when
the local copy is suspect rather than merely stale.

### There is no Progress endpoint

This is the question the capture was taken to answer, and the answer is a
negative worth having. With the home screen's eleven widgets rendered and
every page scrolled, the official app fetched:

- `workouts?since=…` (7 workouts),
- `247.sports-tracker.com/v1/{activity,recovery,sleep,sleepstages}/export`,
- `GET /apiserver/v2/personal/best/records?statsVersion=V2&tz=Europe/Helsinki`,
- and configuration: `/v1/user/settings`, `/v1/user/appconfig`.

Nothing that returns a fitness, fatigue or form figure. `/v1/user/appconfig`
confirms what the widgets even are - the server sends the home screen's
layout, `FitnessProgressTrend` and `TrainingTrend` among them - but sends no
data for them. **So CTL, ATL, TSB and the "Kunto pysyy samana" verdict are
computed on the device, from the per-workout stress scores in the local
database.** Which is what this app does, and why the three figures matched
exactly rather than approximately.

The relevant settings the app computes against, for the record:
`hr_max: 192`, `hr_rest: 45`, `hr_threshold_2: null`,
`preferredTssCalculationMethods: null`, `intensityZones.heartRateZoneType:
"max"`, and goals (`weeklyTrainingDuration: 10800`, `dailySteps: 8000`).

### `tssList`: two scores per workout, and the list field is one of them

```json
"tss":     {"calculationMethod":"PACE","trainingStressScore":10.29,
            "intensityFactor":0.194,"averageGradeAdjustedPace":1.87},
"tssList": [ {...PACE, 10.29...}, {"calculationMethod":"MET",
             "trainingStressScore":31.12} ]
```

The two methods disagree by a factor of three, so which one the load is
built from is not a detail. `tss` is the PACE one here, and `tss` is what
this app reads - confirmed correct by the match against the official app's
own 15 / 5 / +9 rather than by reasoning about it.

### Another new endpoint: `GET /v2/personal/best/records`

```
GET /apiserver/v2/personal/best/records?statsVersion=V2&tz=Europe%2FHelsinki
```

Note the **v2** - a v1 of this path was not observed and is not assumed to
exist. The timezone is not decoration: a year boundary decides what counts
as "this year", and the app sends the phone's own IANA zone, slash
percent-encoded.

The payload is an array, one entry per activity:

```json
{ "activityId": 1,
  "types": ["LongestDistance","FastestPace","KM5","KM10",
            "HalfMarathon","FullMarathon"],
  "records":  { "KM5": {"type":"KM5","value":1552.9,
                        "workoutKey":"5b34fef3b99d960f7b252e21",
                        "date":1445090887000}, ... },
  "thisYear": { ... same shape, this year's bests ... } }
```

`types` is the only ordering information in the response, and it matters:
`records` is a JSON object, and reading its keys back alphabetically puts
the marathon before the 5 km.

**Units: partly established, and deliberately not guessed for the rest.**

- **Durations** - `LongestDuration`, `KM5`, `KM10`, `KM20`, `KM40`,
  `KM180`, `HalfMarathon`, `FullMarathon` - are **seconds**. This is
  arithmetic rather than assumption: 5 km in 1552.9 s is 5:11/km and
  10 km in 3728.5 s is 6:13/km, a correctly-ordered pair that no other
  unit produces.
- **`LongestDistance`** is **metres** (10130.0 for a run), matching the
  workout list's own `totalDistance`.
- **`MaxAscent`** is metres by the same reading.
- **`FastestPace`, `MaxSpeed` and `MaxAvgSpeed` are all metres per
  second** - measured 2026-10-06, and `FastestPace` is a *speed* despite
  its name. Each record also carries the `date` of the workout it was set
  in, and that date joins straight onto a local workout's `start_time`, so
  no identifier was needed: seven records were compared against their own
  workout's distance over its time, and all seven matched to three decimal
  places.

  ```
  FastestPace act1 this year   2.64        d/t = 2.643 m/s
  FastestPace act1 all time    3.22        d/t = 3.218 m/s
  MaxAvgSpeed act2 this year   6.44        d/t = 6.440 m/s
  MaxAvgSpeed act2 all time    7.42        d/t = 7.416 m/s
  MaxSpeed    act2 this year  65.04847     max_speed 65.04848
  MaxSpeed    act2 all time  100.0         max_speed 100.0
  MaxSpeed    act10 all time   8.38        max_speed 8.38
  ```

  This also settles the contradiction that made the question look hard:
  3.22 all-time against 2.64 this year is correctly ordered once bigger
  means faster. The three `MaxSpeed` values are the workout list's own
  `maxSpeed` field exactly, which this client already treats as m/s.

  So `FastestPace` is shown as minutes per kilometre and the other two as
  km/h - both exact conversions of the same measured figure, read the way
  the activity usually is.

  **The absurd ones are bad data, not a bad unit.** 100.0 m/s is 360 km/h
  and 65.05 m/s is 234 km/h; both are single-sample GPS glitches that the
  cloud has faithfully recorded as records, and the official app shows the
  same. Nothing here clamps them: a record the cloud holds is what this
  page is for.

- **`MaxAvgPower` is still shown bare.** There is no power meter on this
  account, so every value of it is null and there was nothing to check
  against. Watts is the obvious guess, which is why it is not made.

### A new endpoint: `POST /v1/workout/extensions/<workoutKey>`

Not a GET. The body is a JSON array of the extension types wanted:

```json
["SummaryExtension","FitnessExtension","SkiExtension","IntensityExtension",
 "DiveHeaderExtension","SwimmingHeaderExtension","WeatherExtension",
 "WeatherStreamExtension","JumpRopeExtension"]
```

The app fires one per workout on the list - 50 of them at startup. What
comes back is everything the list response does not carry:

- **FitnessExtension**: `maxHeartRate`, `vo2Max`, `estimatedVo2Max`,
  `fitnessAge`.
- **IntensityExtension**: `zones.heartRate.zone1..5` as
  `{totalTime, lowerLimit}`, so the zone boundaries come from the server
  rather than being derived from `hr_max`.
- **SummaryExtension**: `pte`, `peakEpoc`, `recoveryTime`, `ascentTime`,
  `descentTime`, min/avg/max temperature **in kelvin** (299.7, 300.6,
  303.3), `heartRateRecovery`, and `gear` - manufacturer, `displayName`,
  `serialNumber`, `softwareVersion`, `hardwareVersion`. Also `apps`: the
  SuuntoPlus app outputs, with localised names ("Rasva", "Hiilihydraatit").

`{"extensions": []}` for a workout that has none - an empty list is a 200,
so an absent extension document is not what the 403s below are.

**Wired up, 2026-10-05.** `loadCloudDetails()` now chains this after the
detail GET and merges both into the same flattened field map, so there is
one write and one signal. Either half may fail without losing the other;
the extensions half failing is logged rather than shown, because the page
is already drawn and this is an enrichment.

The nine type names are sent verbatim and in the captured order. A subset
would very likely work - the server is being told what to include, not
matched against a signature - but there is no measurement saying so, and
sending what was observed costs nothing.

VO2max (`estimatedVo2Max`, the decimal one; `vo2Max` is the same figure
rounded, kept as a fallback), the fitness age and the five heart-rate zones
are new on the workout page. The zone *boundaries* matter more than they
look: they come from the server rather than being derived from the
configured maximum, and 0/131/146/161/176 against an `hr_max` of 192 is not
an even division of anything. They are also **per workout**, not per
account - another on the same phone reads 0/126/135/144/152 - so there was
never a single set to cache and reuse. EPOC, PTE and the recovery time were already
arriving from the detail GET, so those rows are unchanged.

**Confirmed on hardware, 2026-10-05**: a cloud workout shows VO2max, the
fitness age and the five zones with time in each.

One thing the flattening still drops: `gear`, whose fields are strings, and
`flattenJson()` only keeps numbers and booleans. The recording watch's
serial and firmware version are therefore captured and documented but not
displayed.

### Nine workouts answer 403: deleted test uploads (answered)

Of 50 unique workout keys, 41 answered 200 and **nine answered
`403 Forbidden`**, retried and refused again. Their ObjectId timestamps -
the server's own creation time, in the key's first four bytes - cluster in
evening pairs: 22.9 21:29-21:39, 23.9 21:10 and 21:35, 25.9 21:17. Those
are the evenings this project's upload path was being tested, and the
200-answering keys are bulk bursts from the official app instead.

**Confirmed 2026-10-06**: they are workouts this app uploaded during that
testing, which Jarno then deleted from the account. The official Android app
kept local stubs of them, still asks for their extensions on every start,
and gets 403 - not 404 - for a workout that is gone.

So the 403s say nothing about whether this app's uploads are well formed,
which is what the question was really about. They are the official app
asking after the dead.

**Two attempts to settle this, both recorded because both were wrong about
something.**

The first version of this section said no upload here ever kept the key the
server returned. It does - `WorkoutStore::markSmlUploaded()` writes
`workout_sml.uploaded_key`. So the second version said the question was one
query away. It is not, and the query is what showed why.

The phone's database has exactly **one** upload on record, and the key it
kept is `6vuh9b4s5jlblmhi` - sixteen characters, not a twenty-four-digit
ObjectId. Which brings out something this project had backwards:

### `key` and `workoutKey` are two different identifiers, and not the way round it looks

```json
"key":        "29sc0l5ro6vvnfpo",
"workoutKey": "6ac39c973e7e17771cad991b"
```

`key` is the short one. `workoutKey` is the ObjectId - whose first four
bytes are a unix timestamp, which is where the creation times used above
come from. An earlier pass through this capture printed `workoutKey` under
the label "key" and reasoned from that; the mix-up is recorded rather than
quietly fixed because the two look nothing alike and the error was in the
labelling, not the data.

This client stores `key`, the short one, and the upload returns one of
those too. So `uploaded_key` could not be compared with the nine ObjectIds
at all. `Workout::workoutKey` was added for exactly this, and with it
filled in the nine were still absent from all 1171 workouts - which looked
like the hypothesis collapsing, and was in fact only the consequence of
their having been deleted. Three steps to an answer, two of them wrong
about why: the first about what was stored, the second about what absence
from the list meant.

**Measured while looking**: `POST /v1/workout/extensions/<key>` accepts the
**short** key, not only the ObjectId the official app sends. Nine of the
thirteen detail rows on the phone carry a `FitnessExtension` and an
`IntensityExtension` fetched that way. Worth having written down, because
the capture alone would suggest the ObjectId is required.

## Still open

1. **The rest of a lap window.** Nine `{Avg, Max, Min}` groups and a dozen
   scalars per lap, of which four fields are read. Nothing needs them yet.
2. **`workoutBinary`'s exact field order** - `HeaderSerializer.c`,
   `ServiceHeaderSerializer.b` and the four sub-serializers. Readable, not
   read. **Not needed**: a watch-recorded upload sends SML instead, and
   that path works. This stays documented in case a phone-recorded workout
   ever matters.
3. **Whether omitting nil readings matters.** The upload succeeds without
   them, so the difference is confirmed harmless - but it has never been
   tested the other way.
4. **`Header.TraingingLoadPeak`** is in the descriptor table but has never
   been observed non-zero on this watch.
5. **`MaxAvgPower`'s unit** - and this one will stay open. It needs a
   workout recorded with a power meter, and there is no power meter here to
   record one with. Watts is the obvious guess; the records page prints the
   figure bare rather than making it, and that is the end state rather than
   a placeholder.
6. **`FitnessExtension` does not always carry VO2max and the fitness age** -
   and this one is answered rather than open. The captured workout has
   `vo2Max`, `estimatedVo2Max` and `fitnessAge`; nine real ones on the phone
   carry only `maxHeartRate`. Jarno's explanation, which the data cannot
   give: those nine came into the Suunto cloud from a *Garmin* account
   through SyncMyTracks, so Suunto never computed its own fitness analysis
   for them. Nothing was measured on a Suunto watch, so there is nothing to
   report.

   Worth knowing because it changes what an absent row means. It is not a
   gap in this client, nor a field the cloud sometimes omits: it is a
   workout Suunto's own analysis never ran on. The "Recorded with" line
   added at the same time is the visible counterpart - a workout whose gear
   is not one of the two watches here is one that came in from somewhere
   else.

## Setting up HTTPS interception again (2026-09-25)

Written down because it was not, last time, and that cost an evening: the
2026-09-22 capture recorded two values only as `https://api.sports-
tracker.com/apiserver...` and `WatchUserKey A2d6...`, and by the time the
full values were wanted the capture was gone and the CA mount had died
with a reboot.

The device is a rooted LineageOS 21 (Android 14) phone with Magisk. The
system CA store lives in the Conscrypt APEX, which is mounted read-only
and, worse, is mounted per-namespace - so it is not enough to change it
once, it has to be changed inside every namespace whose processes should
see it.

```sh
# 1. The CA, named by its subject hash. openssl -subject_hash_old, not
#    -subject_hash: Android wants the old algorithm.
openssl x509 -inform PEM -subject_hash_old -in ~/.mitmproxy/mitmproxy-ca-cert.cer -noout
cp ~/.mitmproxy/mitmproxy-ca-cert.cer <hash>.0
adb push <hash>.0 /data/local/tmp/

# 2. Stage a full copy of the store plus the new certificate. The SELinux
#    label matters as much as the mode; without it apps get an empty store.
adb shell su -c '
  rm -rf /data/local/tmp/cacerts && mkdir -p /data/local/tmp/cacerts
  cp /apex/com.android.conscrypt/cacerts/* /data/local/tmp/cacerts/
  cp /data/local/tmp/<hash>.0 /data/local/tmp/cacerts/
  chown root:root /data/local/tmp/cacerts/*
  chmod 644 /data/local/tmp/cacerts/*
  chcon u:object_r:system_file:s0 /data/local/tmp/cacerts/*'

# 3. Bind it in, in init's namespace and in every zygote - apps fork from
#    zygote, so that is the one that decides what new processes see.
adb shell su -c '
  for p in 1 $(pgrep -f zygote); do
    nsenter --mount=/proc/$p/ns/mnt -- mount --bind /data/local/tmp/cacerts /apex/com.android.conscrypt/cacerts
  done'

# 4. Proxy over USB rather than the network: no IP to get wrong, and it
#    stops working the moment the cable is out, which is a feature.
mitmdump --listen-port 8080 -w capture.flows &
adb reverse tcp:8080 tcp:8080
adb shell su -c 'settings put global http_proxy 127.0.0.1:8080'

# 5. Apps already running kept the old namespace. Restart the one you want.
adb shell su -c 'am force-stop com.stt.android.suunto'
```

**Check it with an app, not with `curl`.** `curl` on the device carries its
own CA bundle and fails with `ssl_verify_result=20` no matter how correct
the system store is; that failure means nothing. What means something is a
real app getting a 200 through the proxy - `api.sports-tracker.com`
answering 200 is the proof that the Suunto app is interceptable and does
not pin.

**Undo**, in the order that leaves the phone working:

```sh
adb shell su -c 'settings put global http_proxy :0'
adb reverse --remove tcp:8080
```

Everything else is a tmpfs bind mount and disappears on reboot. Leaving the
proxy set while the cable is out, or across a reboot, breaks networking for
every app on the phone until somebody notices - so unset it before walking
away, even if the capture is not finished.

## The 523 that was a unit, not a shape (2026-10-12)

The first watch-recorded workout with a real `/Data` payload that this app
tried to upload - a bike ride, 57 kB compressed where every earlier one held
under 300 bytes - was refused with `523 Workout could not be saved`. It took
six attempts to find, and five of them were structural fixes that were each
correct and none of which was the cause. Worth recording in that order,
because the order is the lesson.

**The cause: latitude and longitude were in degrees, and the cloud's format
is radians.**

```
official  Latitude 1.0863220158439137   Longitude 0.4489132274415984
ours      Latitude 62.2416667           Longitude 25.7208333
```

`Sample.Latitude` is `<FRM>int32 <MOD>PI*x/(10^7*180)`, so the schema's own
unit is radians, and `src/ble/sbemtable.cpp` has deviated from it since it
was written, with a comment saying why: degrees are what the map and the
rest of the app work in. That is right for the app and wrong at the
serialisation boundary, where the field's range is ±π/2 and 61.48 is not a
latitude. The table now reports a factor back to the schema's unit - read
off the `<MOD>` for a watch's own table, named explicitly for the two fields
in the compiled-in one, which carries the deviation but not the fact of it.

### What broke the deadlock

Two things, neither of them a fix.

**An indoor workout.** Jarno recorded a few minutes of pilates while
cooking and it uploaded without complaint. That one observation ruled out
every "the document is incomplete" theory at once - the indoor document is
missing the same 85 null fields - and pointed at what an outdoor ride has
and an indoor session does not. It also saved a large table-driven rewrite
that was about to be started on the strength of exactly that theory.

**Comparing values instead of structure.** Everything up to that point had
compared path sets, entry counts and JSON types. The position was wrong by a
constant factor the whole time and no structural comparison can see that.

### The five fixes that were right but not it

1. `'+'` is not a dot. Reading it as an ordinary character produced keys
   like `"Windows+Window"`.
2. `'+'` marks an array, and an element-marker segment belongs to its
   parent: `Windows.Window.ActivityId` is `Windows[].ActivityId`.
3. Enums are written as names, which is also how the watch states its own
   serial number, model and firmware - `enum:0=2352D0001234`. The upload
   had carried `"SerialNumber": 0`.
4. The altitude calibration event is dropped, as the official app drops it.
5. Array-ness comes from the schema, not from which readings arrived: `'+'`
   sits on one member of a group and that member can be nil.

All five stand on their own merits, and 3 and 5 recovered data that was
being lost. But the upload could not have worked with any of them alone.

### Method notes worth keeping

- **A capture of the official app uploading the same workout is worth more
  than any amount of reasoning**, and a rejected request is as good as an
  accepted one for this purpose: the 403'd `POST /v1/workout` in the
  2026-10-12 capture carried a complete body.
- **Rebuild the document locally from the stored bytes.** `workout_sml`
  keeps them, `SmlJson` is Qt-free, and a 60-line driver turns one into the
  other in a second. Every finding here was verified that way before
  anything was built.
- **Watch for a duplicate confounder.** Once the official app had uploaded
  the ride, our attempts could not be distinguished from a re-upload, and
  the test was meaningless until it was deleted from the cloud.
- One of my own probes misled me: Python's `dict.get()` returns `None` for
  an absent key, which `json.dumps` prints as `null`, and I reported a bare
  null field that was simply missing.

### Still different, and tolerated

`Sample.UTC` and `Settings.SgeeEpoTimestamp` go out as the same instant with
the local offset where the official app writes `+00:00`. local64 carries its
own offset and `Sbem::decodeLocal64` folds it away, so writing it back
exactly needs that offset kept. The upload is accepted as it is. The fields
the official writes as null and this omits are likewise accepted.

## Cloud laps are two partitions, not one (2026-10-13)

`/v1/workouts/{key}/sml`'s `Summary.Samples[].Attributes["suunto/sml"].
Windows[]` carries the laps, and `Type` separates them: `Autolap`, `Lap`,
and `Activity`/`Move` for the whole workout, which the summary fields
already have.

The thing worth knowing is that **the auto-laps and the manual laps are each
a complete partition of the same workout**, and the file interleaves them by
time. Measured on a 2830 m walk recorded 2026-10-02: three auto-laps of
1000, 1000 and 830 m summing to 2830 m and 2663.0 s, and three manual laps
of 1349, 270 and 1211 m summing to the same 2830 m and 2663.1 s - against a
`Header.Duration` of 2663.035 s. Each sample's `TimeISO8601` is the lap's
*end*: 07:07:11.370 plus the first auto-lap's 1076 s lands on 07:25:07,
which is exactly that sample's timestamp.

So emitting them in file order gives a lap table with two rows numbered 1,
two numbered 2, and twice the real distance down the column.
`buildCloudLapsJson()` groups them - every auto-lap, then every manual one -
so each run of rows is one whole partition and the existing type column says
which.

Units inside a `Window`: `HR` and `Cadence` are **hertz**, `Speed` metres
per second, `Energy` **joules**, `Temperature` **kelvin**, `Distance` metres
and `Duration` seconds. The same conventions as the rest of the cloud's SML.

Each of those fields except `Distance`, `Duration`, `Ascent` and `Energy`
is a **one-element array of `{Avg, Max, Min}`**, and a reading the workout
does not have is `null` inside it rather than the field being absent. Both
read as 0, which is what the rest of the detail page already treats as "not
recorded".

A lap row now shows average speed, average heart rate, ascent and energy
from this, converted to the page's own units - km/h, bpm, metres, kcal.
Checked against the same walk: the first auto-lap's `Speed.Avg` 0.929 m/s
is 3.3 km/h, its `HR.Avg` 1.29 Hz is 77 bpm, and the three auto-laps'
333688 + 281771.7 + 230274 J come to 202 kcal, which is what the whole
workout reports. `Cadence` is deliberately left out: nothing else on that
page shows a cadence, so there is no unit convention here to be consistent
with, and 0.79 Hz is 47 of something per minute whose name depends on the
sport.

A watch-read workout's laps get two of those four, derived. The watch sends
no per-lap figures at all - those laps are the stretches between *marker*
events, which carry a time and a type and nothing else - but the samples
are there:

- **Average speed** is the lap's distance over its duration, and that is
  not an approximation of the cloud's number but the same definition: for
  the lap of 1000 m in 1076 s, distance over duration is 0.929 m/s and the
  cloud's `Speed.Avg` is 0.929.
- **Average heart rate** is the plain mean of the samples inside the lap.
  Which mean the cloud uses was the open question, and the cloud's own
  response answered it: computed both ways over its 2664 one-second HR
  samples, the sample mean and the time-weighted mean agreed with its own
  `HR.Avg` to within 0.1 bpm on all six laps. At one sample a second there
  is nothing to choose between them, so the simpler one is right.

The other two stay out. **Energy** is in no sample, and apportioning the
workout's total by time would be inventing a figure. **Ascent** could come
off the altitude series, but this project's 2 m hysteresis already lands
about 10% from the watch's own whole-workout figure, and inside a lap of a
few hundred metres that error is proportionally worse.

Both unit conversions go through `toDisplayUnits()` rather than being
multiplied at the call site: hertz to bpm and joules to kcal live in that
one function, and a second copy of those factors is a second place to get
them wrong.

## Importing a FIT file (2026-10-15)

A workout can also come from a file. `harbour-edgesync` - the same
workspace, the same author - downloads a Garmin Edge's rides over BLE and
writes them out as the original FIT, and a Garmin Connect or Strava export
is the same format.

The decoder is **copied** from that app (`src/fit/`, plus its CRC-16), not
reimplemented: FIT is FIT, and nothing in it is Edge-specific. Both copies
now exist, which is a cost worth naming - a fix in one belongs in the
other, and the header comments say so.

What the import does with a file:

| from the file | into |
|---|---|
| `session` summary | the workout row, key `fit_<start time in seconds>` |
| `record` messages | the route, and the charts |
| `lap` messages | the laps, typed `FIT` |

Three decisions in it are worth stating:

- **The sport is mapped by name, not by number.** FIT's sport enum and
  Suunto's SML ActivityType are different id spaces - cycling is 2 in one
  and 4 in the other - so the join goes through `Fit::sportKey()`'s stable
  name ("cycling", "trail_running") and `docs/activity-types.md`. The id
  stored is the watch's, so the list reads it from the same table a watch
  workout does.

  **The first version of that table was written from memory and was wrong**
  in a way nothing noticed until a real ride came through: six ids were for
  the wrong sport (indoor cycling pointed at Nordic skiing) and six of
  `sportKey()`'s own names were missing, so a ride the Edge reported as
  sport 2 / sub-sport 28 - `e_biking` - filed itself as *Unspecified
  sport*, and uploaded that way. The table is now in `src/fit/suuntosport.*`
  with one entry for every string that function can return, and
  `tests/test_fitsml.cpp` walks all twenty of them. The lesson is the dull
  one: a mapping between two vocabularies has two ends, and reading one of
  them off the screen is not the same as reading both out of the source.
- **The duration is the timer, not the elapsed time.** A FIT file carries
  both, and the figure shown everywhere else here is the moving one - a
  watch workout's `Duration - PauseDuration`. One of the fixtures makes the
  difference plain: 4736 s elapsed against 2300 s of timer.
- **The key is the start time**, so importing the same file twice
  overwrites rather than duplicates, and a cloud copy of the same outing
  stays its own row the way a watch-read one does. A file with no start
  time is refused rather than keyed by the clock at import.

The units the charts want are the watch's, not the file's: heart rate and
cadence go in as hertz and temperature as kelvin, because
`seriesJsonFromSamples()` applies `toDisplayUnits()` on the way out.

Reading the file needs the `Documents` Sailjail permission, verified on the
device to exist and to whitelist `${HOME}/Documents`.

### Uploading an imported workout

The file itself is kept in the same column a watch workout's `/Data`
payload lives in, and that is what puts an import in the upload queue:
`keysPendingUpload()` asks for rows that have `data` and no cloud key, so
an import appears in "send N workouts to the cloud" beside the others with
nothing else to wire. `buildUploadZip()` tells the two apart by the key's
prefix, which the import wrote itself.

The two documents are the same shape either way; only what they are built
from differs. `SmlJson::buildFitSamples()` and `buildFitSummary()` live in
the same module as the watch-side builder on purpose - `formatNumber()` is
locale-proof and was got right once, and a second number formatter is a
second chance to send a decimal comma, which this project has already done.

Checked against the real cloud document for the same kind of workout:

| field | in | the real document, same place |
|---|---|---|
| `Latitude` | radians | 1.0863220 for a spot this prints as 1.0863224 |
| `HR` | hertz | 1.35 for 81 bpm |
| `Cadence` | hertz | |
| `Temperature` | kelvin | |
| `Energy` | joules | 132 kcal goes out as 552288 |
| `Distance`, `Altitude` | metres | |
| `Speed` | m/s | |

Two decisions in the summary:

- **`Duration` is the whole span and `PauseDuration` sits beside it**, the
  way the watch states them - the cloud subtracts one from the other to get
  the moving time, so sending the timer as `Duration` would hide the pauses
  rather than report them. The workout row shown in this app keeps the
  moving figure, which is what it shows everywhere else.
- **`Device` says what the file says.** A watch upload puts the watch's own
  name and serial there; borrowing those for a ride the watch never
  recorded would file it as the watch's. An Edge ride goes up as
  `garmin-<serial>`, named "Edge Explore 2".

The Header is deliberately a dozen fields where a watch's own carries
sixty. A minimal document is known to be accepted - an indoor workout with
almost nothing in it uploaded cleanly while a richer one was being refused
for an unrelated reason - and inventing figures the file does not state
would be worse than letting the cloud compute them from the samples.

`tests/test_fitsml.cpp` builds the activity in code rather than decoding a
file, because the decoder is tested in the app it came from and what is new
here is the units. It runs in CI.

### Exporting

The workout page writes a workout out to `~/Documents/SuuntoSync`, beside
what harbour-edgesync writes but under its own name, so it stays clear
which app produced which file.

What can be exported depends on what this app actually holds, and the menu
asks before offering it:

| | FIT | SML zip |
|---|---|---|
| imported | the original file, unchanged | built |
| from the watch | - | built |
| from the cloud | - | - |

A watch workout cannot be written as FIT because that needs a FIT
*encoder*, and this project has only a decoder.

A **cloud** workout is now offered, through
`GET v1/workout/exportFit/<key>`. That path comes from `tajchert/suuntool`
and from nowhere else: it is **not** among the 266 endpoints extracted from
the official Android app, so the app never calls it and it is presumably
what the website uses. The attempt is offered anyway because its failure is
readable - and the answer is checked twice before it is called a success,
once for the `.FIT` signature at offset 8 and once by decoding it into an
activity with our own decoder. A 200 carrying an error page would otherwise
land on disk as a .fit nobody can open.

The SML export is deliberately `buildUploadZip()`'s own output rather than
a second code path: what lands on disk is byte for byte what an upload
would send, which is most of what makes it worth having - a refused upload
can be inspected without a capture.

## Writing FIT (2026-10-15)

`src/fit/fitencoder.*` writes an activity file. Where each fact came from
matters more than usual, because every one of them is a number that makes
the file open nowhere if it is wrong:

- **The container** - the 14-byte header, the definition and data record
  headers, the base-type bytes, the invalid values - is what
  `fitdecoder.cpp` already reads, so it is taken from code proven against
  real Garmin and Suunto files rather than from a specification nobody here
  has.
- **The field numbers for `record`, `lap` and `session`** likewise come
  from the decoder's own read functions. `session` numbers ascent and
  descent 22 and 23 where `lap` numbers them 21 and 22 - the format's own
  asymmetry, and the kind of thing that would have been copied wrong.
- **`file_id` and `activity`**, which the decoder never reads, were read
  out of `muktihari/fit`'s generated profile: in
  `profile/mesgdef/file_id_gen.go` the fields are indexed by their own
  numbers (`vals[0]` type, `vals[1]` manufacturer, `vals[3]`
  serial_number, `vals[4]` time_created), and `activity_gen.go` the same
  way (`vals[253]` timestamp, `vals[0]` total_timer_time, `vals[1]`
  num_sessions, `vals[2]` type). Read as source, not as a summary of it.

Every message of a kind shares one definition record and a missing reading
is written as the base type's **invalid** value rather than omitted, which
is how a fixed layout says "not recorded". The decoder already treats those
as absent, so a gap survives a round trip as a gap.

### The CRC, and a correction

`muktihari/fit` resets its running checksum after a 14-byte header and sums
the data alone; this project's decoder runs it over the header and the data
together. Reading that, it looked as though the decoder had been wrong all
along and nobody had noticed, since `crcOk` is computed and never read.

**Measured on five real files, both rules give the same number.** Appending
a block's own CRC leaves the running value at zero, which is exactly where
the data section would otherwise start. The decoder is right, the reference
is right, and the "bug" was mine for a minute.

### Tested by round trip

`tests/test_fitencoder.cpp` encodes an activity and reads it back with this
project's own decoder, comparing every field: the units, the gaps, the
sport, the CRC. The decoder is the proven half, so what it reads back is
what other tools read.

Run separately against the five real FIT files here - decode, re-encode,
decode again - every sample, every lap and every summary field came back
identical, with valid CRCs. The sizes differ either way (one fixed
definition per message type is sometimes smaller than the original's
several, sometimes larger) while the content does not.

### A watch workout as FIT

`src/fit/watchactivity.*` turns a stored `/Data` payload into the shape the
encoder writes, so "Export the FIT file" now works for a watch workout too.
The samples come from the payload; the summary comes from the stored row,
because a watch workout's ascent, descent and energy are the watch's own
arithmetic out of `/Summary` rather than something worth deriving twice.
The laps are the stored ones - the stretches between the watch's markers -
with their start times as a running sum, since the stored form carries a
duration and not a clock.

**One record per chunk, and deliberately not one per second.** Merging by
timestamp is tempting: it would give the shape a FIT file usually has and a
quarter the records. Measured on the two real payloads here, it would also
lose readings - 827 and 219 cases where one second holds the same field
twice *with different values*, because the watch samples some fields faster
than it stamps them. So the chunks stay separate, each carrying its own
timestamp, which a FIT reader is content with.

### Confirmed by a reader that is not ours (2026-10-15)

A watch workout exported as FIT was imported into harbour-edgesync, sent to
Garmin from there, and **displays correctly on connect.garmin.com**.

That is the test the two local ones could not be: both the unit round trip
and the five-file replay read the file back with *this project's own
decoder*, so a field understood consistently wrongly at both ends would
have passed them. Garmin's own reader has now accepted it.

The file itself, read back off the phone: 7728 records, one lap, 4991 m,
heart rate 99/147, 29 m of ascent, 217 kcal, manufacturer 23, sport
cycling. Worth noting beside its imported twin of the same ride, six
seconds apart in start time: the watch recorded it as *Cycling* and the
Edge as *E-biking*, because the watch does not know about the motor. Both
files state what their recorder knew.

## Strava (2026-10-16), removed again (2026-10-19)

**It is gone from the app.** Strava's upload API needs a paid subscription
to be usable with a client of one's own, and the workouts already arrive in
Strava anyway — through the Suunto cloud's own connection to it, which this
app feeds. A second route to the same place, behind a paywall, is not worth
the settings page.

The rest of this section is kept as it was written, because the endpoints
and the decisions are the expensive part and the code is the cheap part: if
there is ever a reason to bring it back, this is what it took. The commit
that removed it is the one to revert.

### What it was

A second destination for the same bytes. Strava's upload endpoint takes a
FIT file directly, which is the whole reason this arrives now and not
earlier: before the encoder (`src/fit/fitencoder.*`) there was nothing to
send for a watch workout.

Endpoint shapes were read out of
[`stravalib`](https://github.com/stravalib/stravalib)'s own source
(`protocol.py`, `client.py`) and
[`strava-cli`](https://github.com/bwilczynski/strava-cli), not from
documentation about them:

| step | request |
|---|---|
| authorise | `GET https://www.strava.com/oauth/authorize?client_id=…&redirect_uri=http://localhost&response_type=code&approval_prompt=auto&scope=activity:write,activity:read` |
| exchange | `POST https://www.strava.com/oauth/token`, `grant_type=authorization_code` |
| refresh | the same url, `grant_type=refresh_token` |
| upload | `POST /api/v3/uploads`, multipart: `file`, `data_type=fit`, `external_id` |
| poll | `GET /api/v3/uploads/<id>` until `activity_id` is set |

Decisions worth not relitigating:

- **The credentials are the user's own.** Strava issues them per
  developer, and a client secret in a public repository is not a secret.
  `strava-cli` reads the same two values from the environment for the same
  reason. So the client id is an ordinary setting and the secret goes into
  the Secrets vault; the settings page points at
  `strava.com/settings/api`.
- **`http://localhost` as the redirect, with the code copied by hand.**
  Strava accepts localhost for any application, and this app cannot
  receive the redirect: a listening socket inside Sailjail is not a thing
  that works. The browser lands on a page that does not load and its
  address bar carries `code=…`. Clumsy, and it needs no server.
- **The refresh token rotates on every use**, so the reply's token
  replaces the stored one before anything else happens with it. The
  secret is stored first and the refresh token second: a stored refresh
  token with no secret beside it cannot be used for anything.
- **Nothing in `StravaClient` is logged.** This project logs liberally,
  and stravalib carries a comment about exactly this hazard - its issue
  #740 was an application writing the token endpoint's parameters to a
  log.
- **Whether the vault holds credentials is a note in the settings**, not a
  read of the vault at launch: the question is only asked to decide which
  button to show, and answering it would wake the Secrets daemon on every
  start. A note that turns out to be wrong surfaces as a readable error on
  the first upload, which is the moment it matters.
- **No `name` is sent.** Strava names an activity from its sport and the
  time of day, which reads better than anything this app knows to call it.
  The `external_id` is this app's own workout key, so a second attempt
  comes back as Strava's own "duplicate of activity &lt;id&gt;" rather than
  as a silent second copy - and that answer is recorded as success, with
  the activity id when the reply carries one.
- **The automatic upload covers what a sync brought in**, not everything
  that could be sent. Switching the setting on should not push a year of
  history to someone's account. The Suunto half of it is the existing
  action unchanged, which uploads every watch workout the cloud has not
  taken.
- **One Strava upload at a time**, because the token refresh and the poll
  both belong to the one in flight; the rest wait in a queue that the
  finish of each one drains.

Untested until a real account says otherwise: everything above. The code
builds and the shapes match two independent clients, but no request has
been sent yet.

## An upload reads itself back (2026-10-23)

Only the cloud scores a workout, so sending one and not reading it back
leaves the fitness figures behind by exactly the workouts that were sent -
the state that read 14/4/+9 here against the official app's 17/19/0 four
days ago.

Both upload paths now run a cloud sync when they finish: the single-workout
action and the batch, the batch once at the end and only if something
succeeded. The duplicate row that creates is hidden by the list's own
filter, which has the exact cloud key the upload just recorded.

**The cloud computes the training stress score immediately** - measured: a
workout sent from the watch moved CTL, ATL and TSB as soon as the read
came back. So there is no retry here and no guessed delay. Should an
upload ever come back unscored, the cursor is the cloud's own
`lastModified`, so the workout arrives again on an ordinary sync once the
score exists, and until then the main page says how many workouts are
newer than the figures.

## One row per outing, whatever recorded it (2026-10-25)

The list collapses copies of the same outing, and the first version of
that rule was written for the case it was reported for: a watch workout
uploaded from here comes back from the next cloud sync as a second row, so
a cloud row was hidden when a local one sat beside it. One-directional, on
purpose - the eleven hundred cloud-only rows in this account are nobody's
duplicate.

It showed a ride twice anyway. `ble_1792068690` and `fit_1792068684`, six
seconds apart, 4991 m and 5149 m: the same ride synced from the watch
**and** imported from a FIT file. Both are local, so neither hid the
other, and the rule had no opinion about them.

Measured in the real database rather than reasoned about: 1207 rows, and
exactly one such pair. The cloud copy of that ride was being hidden
correctly the whole time, which is why this looked like the old bug coming
back when it was a different one.

So the question is not direction but **source**: each gets a rank, and a
row is hidden when the same outing is present under a higher-ranked one.

| source | rank | why |
|---|---|---|
| `ble` | 3 | the watch's own copy; route, curves and laps are stored under its key |
| `fit` | 2 | came from the device that recorded it |
| `cloud` | 1 | the round trip |

**Equal ranks never collapse**, and that is the part to keep. Nine pairs
of cloud rows in 2018-2019 share a start time, one of each pair carrying
zero distance - real duplicates in the account, from long before any of
this. Two cloud entries are two entries, and it is not for this app to
decide that one of them is not real.

Re-run against the same 1207 rows: 19 hidden where 18 were before, all
fourteen watch rows kept, and the only groups still showing more than one
row are cloud-and-cloud.
