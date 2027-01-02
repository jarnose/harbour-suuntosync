# Notifications to the watch: what two shipping apps settle

Phase 0c has been the open question since the plan was written: *can a
sandboxed `harbour-` app observe other apps' notifications at all?*

**It can't.** Two real, shipping Sailfish companion apps both hit this and
both ended up in the same place, and one of them documents having confirmed
it on-device. No experiment of our own is needed to answer the question -
only to confirm the workaround behaves the same on Jarno's device.

Sources, read rather than copied (Amazfish is GPL-3.0; this project is not,
so its code stays read-only reference the same way libdivecomputer did):

- `piggz/harbour-amazfish` - Amazfit/Xiaomi wearables, 133 stars, actively
  maintained.
- `sznowicki-sailfish/vapaamin` (codefloe.com) - Garmin watches. Already
  cited in this project's plan for its BLE chunking strategy.

## The finding

Both apps carry this in their `.desktop` file:

```ini
[X-Sailjail]
Sandboxing=Disabled
```

Vapaamin's file explains why, and says it was verified on hardware:

> Omitting this section entirely ... turns out NOT to mean "unconfined" on
> this SFOS version - apps with no `[X-Sailjail]` group still get launched
> inside a Firejail sandbox with a filtering D-Bus proxy (confirmed
> on-device: `DBUS_SESSION_BUS_ADDRESS` pointed at
> `/run/firejail/mnt/dbus/user` even with no section present at all), which
> can only relay messages to/from the app's own connection - never the
> eavesdrop/BecomeMonitor traffic NotificationMonitor needs to see *other*
> apps' notifications, and, separately, never our own daemon's custom D-Bus
> service name either.

So there are two separate walls, not one:

1. The D-Bus proxy relays only the app's own traffic, so monitoring other
   apps is out.
2. A custom service name (e.g. `org.sailfishos.vapaamin.NotificationMonitor`)
   isn't in any `Permissions=` category either, so even a daemon/UI split
   can't hand the data across while sandboxed.

## The mechanism, if we go ahead

Both apps monitor the session bus the same way - vapaamin's
`NotificationMonitor.cpp` is effectively a rewrite of `libwatchfish`'s, with
the same rules:

1. Try `org.freedesktop.DBus.Monitoring.BecomeMonitor` (dbus 1.10+).
2. On failure, fall back to legacy `eavesdrop='true'` match rules.
3. Watch for `org.freedesktop.Notifications.Notify` **method calls** (not
   signals - the notification is intercepted in flight to the daemon),
   their `method_return`s (to learn the assigned id), and
   `NotificationClosed` signals.
4. Read Sailfish's own `x-nemo-preview-summary`, `x-nemo-preview-body` and
   `x-nemo-owner` hints, which is where the useful text actually lives.

Both split into a daemon plus a UI app, with the daemon doing the
monitoring. Both ship an identical privileges file:

```
/usr/bin/<daemon>,cehlmnpu
```

Vapaamin's daemon re-exposes what it sees as plain Qt signals on its own
D-Bus service, which the UI attaches to with `QDBusConnection::connect()`.
One trap it records, worth copying rather than rediscovering: the
`Q_CLASSINFO("D-Bus Interface", ...)` on that class is **required**, not
cosmetic - without it Qt builds an outgoing signal with an invalid
interface name and `dbus_message_new_signal()` aborts the process. They hit
it in practice: the daemon ran fine, became a monitor, then SIGABRT'd on
the first real notification.

## The decision this forces

`Sandboxing=Disabled` means **the app cannot go in the Jolla Store**.
Amazfish and vapaamin both ship through SailfishOS:Chum / OpenRepos
instead.

That is a product decision, not a technical one, and it is Jarno's to make.
Two things worth weighing:

- Everything this project does *today* - cloud sync, BLE logbook, health,
  upload - works fine sandboxed. Only notifications force this.
- The plan's Phase 9 already lists "Chum/OpenRepos packaging metadata", so
  Store distribution may never have been the goal.

A middle route exists and is worth considering: keep `harbour-suuntosync`
sandboxed and Store-eligible, and ship notifications as a **separate,
optional daemon package** that the user installs from Chum only if they
want that feature. That is more packaging work, and the two reference apps
did not do it - but neither of them had a working Store-eligible app to
protect when they made the call.

## What the watch actually wants (2026-09-26, from libmds.so)

The sandboxing question was settled long ago; what a notification *is* on
the wire never was. `libmds.so` has a whole class for it,
`OBI2::ANCSNotification`, and its method names give the shape:

```
put  del  doOp  getConnectionType  parseSerial
wbNotif  legacyNotif
truncateContentIfNeeded  truncateUtf8String
```

**Two branches again**, chosen by `getConnectionType` - the same split the
GPS ephemeris turned out to have, and presumably the same two generations.

- **`wbNotif`** builds `/net/<serial>/…` and performs `add` or `delete`,
  matching the resources `/Device/Connectivity/Ble/Ancs/Notification/Add`
  and `/Del`. ANCS is Apple's Notification Center Service; Suunto's
  version rides over Whiteboard rather than over the standard GATT
  service, but the vocabulary is borrowed.
- **`legacyNotif`** builds an SML tree under the prefix
  `sml.UserNotification.` and hands it to `convertNotificationToSml`,
  which fails with "Failed to generate a string from the notification
  tree". So for the older generation a notification is an SML structure,
  not an ANCS-style record.

Field names visible in the string table: `notificationId`,
`notificationType`, `categoryId`, `requestData`, `Subheader`, `Body`,
`Timestamp`. Not a complete list and not typed - the useful ones are
obvious but their order and encoding are not.

And `truncateContentIfNeeded` with `truncateUtf8String` beside it says
there is a length limit, enforced on a UTF-8 boundary rather than a byte
one. Whatever it is, it is worth respecting rather than discovering.

**What is still missing** is the same thing that was missing for
`/Logbook/Entries` before it was cracked: the structure of the request. It
is not in the watch's SBEM descriptor tables - those describe workout
data, and neither watch's table mentions notifications at all.

Two ways to get it, in increasing order of cost:

1. **Ask the watch.** `AppController::probePath()` on
   `/Device/Connectivity/Ble/Ancs/Notification/Add` says immediately
   whether a given watch has that resource.
2. **Capture one.** An Android sync with a real notification arriving,
   the same btsnoop route everything else here came from.

### What the probe answered

Both watches have it, and both refuse to be read without arguments:

```
9 Baro  f0 12 03 01 80 00  90 01  00 00
Race    f0 12 04 01 80 00  90 01  00 00
```

`0x0190` is **400**. The GET resolved a handle - that is why the resource
counts as present - and the zero-parameter fetch was rejected, which is
what a resource that exists to be written to should do.

So **one code path covers both watches**, and the generation split that
`wbNotif`/`legacyNotif` implies is not a split between these two.
`getConnectionType` is more likely choosing by transport than by model;
whatever `legacyNotif` is for, it is not the 9 Baro.

That leaves only the field list, and 400 does not name it. The schema walk
the official app runs before its PUTs would - but that walk is
`protocol_v9`'s structure traversal, which took a Ghidra pass to
understand and has been shortcut past everywhere else in this project
precisely because the watch does not require it. Implementing it to read a
schema, when a capture shows the finished bytes directly, is the more
expensive of the two routes.

**So: capture one.** The rig is already there - btsnoop runs permanently
on the S7, the Race is paired to it, and no mitmproxy is needed because
none of this touches HTTPS. Turn notifications on in the official app,
make the phone produce one, and the bytes are in the log.

## The daemon, if it happens: who owns the link

The constraint that shapes everything: **Whiteboard is strictly one
request, one response, with matched request ids.** Two processes writing
to the same watch corrupt each other. So exactly one of them may hold a
Whiteboard session at a time - and note that this is about the session,
not the Bluetooth connection. BlueZ refcounts the connection; handing over
means `MdsWhiteboardClient::detach()` and `attachToDevice()`, which exist.

Two shapes were considered.

**The daemon owns the link whenever it is running**, and the app talks to
the watch through it. This is what Amazfish and Vapaamin do. It means the
app needs a second, complete implementation of every watch operation as a
D-Bus client, *and* keeps the direct one for when no daemon is installed -
because a Store-eligible app that stops working without a Chum package is
not what was wanted. More code, two paths to keep in step, and the daemon
becomes a dependency of the thing it was supposed to stay out of.

**The app wins ties; the daemon holds the link the rest of the time.**
The app is unchanged except for claiming the link when it needs one and
releasing it after. The daemon holds it otherwise and sends notifications.
A D-Bus name with `AllowReplacement` and `ReplaceExisting` is the whole
mechanism: the app takes the name, the daemon gets `NameLost` and
detaches; the app finishes, the daemon gets the name back and reattaches.

The second is recommended. Its cost is real and worth stating: **a
notification arriving while a sync is running is delayed** until the sync
finishes, or dropped if the daemon does not queue. A sync is minutes. The
consolation is that the app holding the link means somebody is looking at
the phone.

Nothing here is worth building before the payload is known, because a
daemon that can arbitrate perfectly and send nothing is not a daemon.


## The captured notification (2026-09-26)

One calendar alert from the S7 to a Race - the watch showed "Testi" and
"8:49 PM" beneath it. The whole thing is a single `0x0e` PUT of 153 bytes,
preceded by the schema walk the official app always does, and that walk
names every field:

```
/Device/Connectivity/Ble/Ancs/Notification/Add
  notificationId
  requestData : AncsRequestData
      modifyExisting  categoryId  categoryCount  eventFlags  date
      appId  title  subtitle  message
      positiveLabel : LabelData { label, supportsReply }
      negativeLabel : LabelData { label, supportsReply }

AncsCategory:  IncomingCall MissedCall Voicemail Social Schedule Email
               News HealthAndFitness BusinessAndFinance Location Entertainment
```

Those are ANCS's own category names, so the vocabulary is Apple's even
though the transport is not.

### What the bytes say so far

The PUT body is `[handle 6][count=2][type 0x0007][notificationId][type][structure]`,
and the structure is a fixed part followed by a string pool starting at
byte 86.

**Strings are referenced by 32-bit offsets relative to byte 18**, which is
where the structure's own body begins. Every string in the capture checks
out:

| at | value | string |
|---|---|---|
| 30 | 68 | `org.lineageos.etar` — `appId` |
| 38 | 87 | `Testi` — `title` |
| 54 | 93 | `8:49 PM` — `subtitle` |
| 122 | 120 | `Dismiss` — `positiveLabel.label` |
| 130 | 128 | `Snooze` — `negativeLabel.label` |

And **byte 22 is a unix timestamp in seconds**: 1790444940 is 20:49 local
on the day of the capture, which is the time the watch displayed. That is
`date`, confirmed against a clock rather than assumed.

`tests/fixtures/notification_add_body.bin` holds the 153 bytes.

### What is not pinned down

Which of the remaining uint32s are `modifyExisting`, `categoryId`,
`categoryCount`, `eventFlags` and the two `supportsReply` flags, and
whether `message` was empty or is one of the strings already assigned.
Several of them read 0 or 1 in this capture, which is exactly the
situation where guessing looks easy and is not.

The cheap way through is differential rather than analytical: **capture two
or three more notifications that differ in one thing each** - a longer
title, a different app, an email rather than a calendar alert, one with no
action buttons. Bytes that move identify themselves. The rig needs nothing
new; btsnoop is always running and no HTTPS is involved.


## Three notifications, differentially (2026-09-26)

Two more, from a test app rather than the calendar:

| | app | title | subtitle | buttons | bytes |
|---|---|---|---|---|---|
| A | `org.lineageos.etar` | Testi | 8:49 PM | Dismiss, Snooze | 153 |
| B | `com.mand.notitest` | Testi ilmoitus | Alarivin teksti | Dismiss | 154 |
| C | `com.mand.notitest` | 69-character title | 54-character message | Dismiss | 246 |

**Nothing is truncated on the wire.** C's full 69- and 54-character
strings crossed intact, so `truncateContentIfNeeded` did not fire at these
lengths and what the watch showed cut short was its own screen. Where the
limit actually is remains unknown, and is now known not to be near here.

### The fixed part, field by field

Offsets are into the PUT body; string references are 32-bit and relative
to byte 18.

| at | A | B | C | reading |
|---|---|---|---|---|
| 18 | 0x02010000 | 0x02010000 | 0x02010**1** | low byte varies - the only thing that changed is that C followed B from the same app, so `modifyExisting` fits |
| 22 | 1790444940 | 1790445756 | 1790445859 | **`date`**, unix seconds, matched against the clock |
| 26 | 0x21018001 | same | same | constant across all three |
| 30 | 68 | 68 | 68 | **`appId`** offset |
| 38 | 87 | 86 | 86 | **`title`** offset |
| 54 | 93 | 101 | 156 | **`subtitle`** offset |
| 78 | **2** | **1** | **1** | **number of labels** - A had two buttons, B and C one |
| 82 | 104 | 120 | 212 | offset to the label array |
| 34, 46, 50, 62, 74 | 1, 1, 1, 42, 1 | same | same | unidentified and constant |
| 42, 58, 66, 70 | 0 | same | same | unidentified and zero |

### LabelData, and a trap in it

Each entry is **eight bytes: a 32-bit label offset, one byte
`supportsReply`, and three bytes of padding** - and the padding is
uninitialised. A carries `4b 01 00` there and B carries `73 73 00`, which
is `ss` left over from a previous `Dismiss`. C happened to get zeros.

Reading those three bytes as anything would be reading somebody else's
stale buffer. They are skipped on the way in and should be written as zero
on the way out.

### What is left

`categoryId` is among the constants, and it did not move between a
calendar alert and a test app - so both were filed the same way, and
separating it needs a notification whose category genuinely differs: an
SMS, or an incoming call. `message` was empty in all three, so whichever
offset holds it has never been exercised.

One more capture would settle both: **a notification with all three of
title, subtitle and message, and one from a different category.** After
that the encoder can be written against three golden vectors instead of
guessed at.

## The encoder can be written now, without decoding the rest

The constant block - offsets 26, 34, 42, 46, 50, 58, 62, 66, 70 and 74 -
is **byte-identical across all three captures**, which between them differ
in app, title, subtitle, button count and total length (153 against 246
bytes). Nothing about the content moves them.

That is evidence rather than hope, and it has a practical consequence:
those bytes can be replayed verbatim. An encoder that writes the constant
block as captured and fills in only the parts that were observed to
vary - `date`, the three string offsets, the label count, the offset to
the label array, and the string pool itself - should produce a
notification the watch accepts, without anyone knowing which of those
constants is `categoryId`.

So the daemon is not blocked on finishing the decode. What it gives up is
category: every notification would arrive filed the way a calendar alert
and a test app were both filed, because that is the value being replayed.
Sorting mail from messages can come later, and needs exactly one capture
whose category genuinely differs.

The risk worth naming: if one of those constants were secretly a length
or a count, replaying it would break as soon as our strings differed from
the captured ones. B and C differ by 92 bytes of string and the constants
did not move, so that is ruled out for everything except a field that
happens to be constant for both a calendar and a test app.


## The fixed part, from the app's own code (2026-09-30)

The differential capture above left two things open - which constant is
`categoryId`, and whether `message` had ever been exercised. Both are now
answered, and not by another capture: by decompiling the class that builds
the request. That is cheaper than a capture and, unlike a capture, it says
what the values *mean* rather than only what they were on one evening.

`com.suunto.connectivity.notifications.MdsNotification$Companion.create()`
builds a `MdsNotificationRequestData` - a Moshi data class, so its JSON
keys are in the dex verbatim - out of an `AncsMessage`:

```
MdsNotificationRequestData(
    modifyExisting,   // false from create(), true from createUpdate()
    categoryId,       // AncsPackages.getCategory(...)
    eventFlags,       // the literal constant 2
    date,             // AncsMessage.timestamp / 1000
    title, message,   // resolveTitleAndMessage()
    categoryCount,    // the literal constant 1
    appId,            // the posting package name
    labels)           // null when the list is empty
```

There is **no `subtitle` key at all**, in the data class or in its
generated adapter's `options`. The app never sends one.

### Byte 18 is four fields, not one

The walk's field order is `modifyExisting categoryId categoryCount
eventFlags`, and those four are **one byte each**, at 18, 19, 20 and 21:

| byte | field | A | B | C | why that value |
|---|---|---|---|---|---|
| 18 | `modifyExisting` | 0 | 0 | **1** | C followed B from the same app, so it was an update |
| 19 | `categoryId` | 0 | 0 | 0 | see below - 0 is `Other`, and correct for all three |
| 20 | `categoryCount` | 1 | 1 | 1 | a literal `1` in `AncsMessage.create()` |
| 21 | `eventFlags` | 2 | 2 | 2 | a literal `2` in `MdsNotification.create()` |

Four values, four independent reasons, all from the decompiled code rather
than from the bytes - and they happen to be exactly the bytes
`00 00 01 02`, which the differential table had recorded as one uint32
`0x02010000` with only its low byte understood.

`eventFlags = 2` is ANCS's `EventFlagImportant`. The app sets it on every
notification and never anything else.

### `categoryId` is the ANCS category, and how it is chosen

`AncsPackages.getCategory(id, packageName, category)`, in order:

1. `packageName` in `{com.google.android.dialer, com.sonymobile.android.dialer,
   com.android.phone}`: `category == "call"` → 1; no category and
   `id != 1` → 1; anything else → 2.
2. First matching package set wins:
   `com.android.providers.downloads`, `com.sec.android.providers.downloads`,
   `com.android.vending`, `com.android.systemui`,
   `com.sonyericsson.updatecenter`, `com.wssyncmldm`,
   `com.samsung.android.themestore`, `android` → **-1**;
   `com.android.dialer`, `com.android.incallui`, `com.asus.asusincallui`,
   `com.samsung.android.incallui`, `com.samsung.android.dialer` → **1**;
   `com.android.server.telecom` → **2**;
   `com.sonyericsson.conversations`, `com.android.mms`, `com.htc.sense.mms`,
   `com.pantech.app.mms`, `com.asus.message`, `com.android.contacts`,
   `com.samsung.android.messaging`, `com.google.android.talk`,
   `com.google.android.gm`, `ch.protonmail.android`,
   `com.suunto.suuntoandroidtest` → **6**.
3. Otherwise `Notification.category`: `email` → 6, `event` → 5,
   `location_sharing` → 10, `msg` → 6, `reminder` → 5, `social` → 4,
   `workout` → 8.
4. Otherwise **0**.

Those numbers are the standard ANCS `CategoryID`s, and they line up with
the enum the schema walk printed, in its order: 1 IncomingCall,
2 MissedCall, 3 Voicemail, 4 Social, 5 Schedule, 6 Email,
7 News, 8 HealthAndFitness, 9 BusinessAndFinance, 10 Location,
11 Entertainment, with 0 as `Other`. Two independent sources agreeing on
eleven numbers is not a coincidence, so the vocabulary is settled.

Note what the table means for SMS: a text message is filed as **Email**,
because `com.samsung.android.messaging` and friends map to 6, the same
value `category == "msg"` maps to. The watch has no separate message
category and the app does not invent one.

And note why all three captures read 0: `org.lineageos.etar` and
`com.mand.notitest` are in none of those package sets, and neither set a
`Notification.category` the table knows. Zero was the right answer, so the
capture was never going to separate `categoryId` from the other constants
by itself.

**A falsifiable prediction**, which is the point of writing this down:
post a notification from the same test app with
`setCategory(Notification.CATEGORY_MESSAGE)` and byte 19 must read 6.
Nothing else in the body should move.

### Offset 54 is `message`, not `subtitle`

Since the app sends no subtitle, the string at 54 - `8:49 PM` in A,
`Alarivin teksti` in B - is `message`. Both were the notification's body
text, which is what `resolveTitleAndMessage` returns as the second
element. So `message` was exercised in all three captures after all, and
the earlier "`message` was empty in all three" is withdrawn.

`subtitle` is then one of the remaining constants, pointing at an empty
string. Byte 19 is a zero byte, and a string offset of 1 relative to byte
18 lands on it; offset 46 reads exactly 1 in all three captures, which
fits, but a pointer into the middle of the header is odd enough that it is
recorded as a fit rather than a finding.

### How the app picks title and message

`resolveTitleAndMessage(Notification, categoryId)` reads
`EXTRA_TITLE`, then `EXTRA_TEXT`, then `EXTRA_SUB_TEXT`, treating an empty
string as absent throughout, and falls back to `tickerText` and then
`extras["android.infoText"]`. If nothing yields a title it logs the
available extras and drops the notification.

It also carries two special cases - `categoryId == 1` clears both strings
and replaces an empty message with a single space, `categoryId == 2` turns
an absent title into the literal `Unknown` - which appear to be
unreachable, because every package that can produce those two ids is on the
suppressed list below and never reaches this function. Recorded because
they are in the binary, not because they were observed.

### What arrives with its text stripped

`shouldIgnoreNotification` does not discard anything. `create()` still
builds a message and still sends it; it just sets title and message to
empty strings, so the watch gets the category and the count and no text.
That is the mechanism behind an incoming call: the watch renders its own
call screen from `categoryId = 1` rather than from anything we wrote.

Stripped:

- any package in `CALL_PACKAGES`, which is the union of the three call sets
  above - so **every dialer, in-call UI and telecom notification**
- any package with `clock` in its name after the first dot
- `com.miui.screenshot`, `com.miui.securitycenter`,
  `com.mi.globalminusscreen`, `com.miui.cleaner`, `com.miui.gallery`
- `Notification.visibility == VISIBILITY_SECRET`
- `Notification.category` in `{alarm, err, navigation, progress, promo,
  recommendation, status, service, stopwatch, sys, transport}`
- channel id `channel_id_alarm`
- `StatusBarNotification.getTag() == "MissedCallNotifier"`
- `FLAG_LOCAL_ONLY`, `FLAG_ONGOING_EVENT` or `FLAG_GROUP_SUMMARY` set -
  `com.tencent.mm` is exempt from the first two, by name, lowercased

### What this leaves

The encoder can now write `categoryId` as a real value rather than
replaying a zero, which was the one thing the previous section said it
would have to give up. What is still unidentified is which constants are
`subtitle` and the two `LabelData` structs' fixed parts - and neither
blocks anything, because both were constant across captures that differed
by 92 bytes of string.

No further capture is needed to build this. One would still be worth
running as a check rather than as discovery: a notification with
`CATEGORY_MESSAGE`, to confirm byte 19 reads 6.

### Exercising a category without a SIM

The S7 has no SIM, so neither a text message nor a call can arrive on it.
Neither is needed. `getCategory` reads a package name and a string field;
nothing in it touches the radio.

- **`categoryId = 6`**, which is what a text message produces: post a
  notification with `setCategory(Notification.CATEGORY_MESSAGE)` or
  `CATEGORY_EMAIL` from any package. A mail app on an IMAP account does it
  by itself, and so does any XMPP or Matrix client - none of which want a
  phone number.
- **`categoryId = 1` and `2`**, incoming and missed call: these come only
  from the package name, so the notification has to be posted *by* a
  dialer. A SIP client that registers with Telecom (Linphone with its
  system-integration option on) makes `com.android.incallui` post the
  ringing notification on a VoIP call, with no SIM involved. Both arrive
  with their text stripped, per the section above, so the only thing to
  check is byte 19.
- **`categoryId = 5, 4, 8, 10`**: `event`/`reminder`, `social`, `workout`,
  `location_sharing` respectively, all reachable from `setCategory` alone.

`cmd notification post` over adb needs no SIM and no app, and its
`-S bigtext` style will exercise a long `message`, but it posts as
`com.android.shell` and sets no category, so it can only ever produce 0.
The test app that produced captures B and C is the cheaper place to add one
`setCategory` call.


## The encoder (2026-09-30)

`src/ble/notificationcodec.h`/`.cpp`, Qt-free, and
`tests/test_notificationcodec.cpp` rebuilds all three captured requests
**byte for byte** - not "the constants replayed", the whole body computed
from an app id, a title, a message, a date and a list of buttons.

Three things had to be understood first that the differential pass had not
reached:

**Byte 15 is a length.** It reads 136, 137 and 229 in the three captures,
which is each body's total minus 17, every time. So the structure is
length-prefixed and the prefix has to be computed; replaying it would have
worked only for a notification the same size as the captured one. Five
more structure-carrying writes elsewhere in the same log follow the same
rule, so it is not a coincidence of these three.

It is **one byte**, which caps the whole request at 272 bytes - and C, at
246, was already close. `truncateToFit()` shortens the message and then
the title on UTF-8 boundaries; `encodeAdd()` refuses rather than letting
the length wrap.

**The parameter's type code is not a constant.** It reads `0x1209` here,
and its high byte is the ack body's second byte in all six structure
writes in the capture - `0xa4` with an `0xa4` handle, `0x31` with `0x31`,
and so on. A 9 Baro hands out its own handles, so this is computed from
the ack rather than compiled in. The low byte, `0x09`, identifies
`AncsRequestData` within that family and is still only known from a Race.

**`notificationId` is derivable.** `AncsMessage.createId()` is
`abs(((sourceId * 31 + categoryId) * 31 + appId.hashCode()))` clamped at
zero, and it reproduces both captured ids exactly - Etar's notification 1
and the test app's notification 0. That matters because a removal, and an
update, address a notification by this number.

The string pool's own rules fell out of the three captures agreeing: it
starts at a fixed offset 68 from the structure body, holds appId, title
and message in that order, then pads to a four-byte boundary for the label
array, whose entries are an offset, a `supportsReply` byte and three bytes
of padding the watch never initialises.

### Not yet confirmed

**Superseded - see "It works" and the daemon sections below.** Kept as
written because it records what was and was not known at the time.

Nothing here has been sent to a watch. Three captured requests reproduced
byte for byte is a strong check on the layout and no check at all on
whether the watch accepts one we composed. The 9 Baro is a second
question again: its handle differs, and the structure's low type byte
might.

### What the watch answers

A PUT to `/Notification/Add` comes back as a `0x07` with status **200**,
and so does a delete that found something. Deleting an id the watch does
not have answers **403** - measured, in a capture where the app removed a
notification twice.

The delete resource is `/Device/Connectivity/Ble/Ancs/Notification/Del` -
`Del`, not `Remove`. The name appears only on the wire; the app builds the
path at runtime, so nothing in the dex spells it out.

That 403 is worth keeping rather than flattening into "failed": it is the
difference between a notification the user dismissed on the watch and one
that never arrived.

### The probe

`AppController::testNotification()`, on the pairing page, with fields for
a title, a message and a category. It writes to the watch's notification
queue, so unlike `probePath()` it is not read-only and is a button rather
than anything automatic. "Take it back" removes the same id.

The category picker is there because the category is the one field whose
effect cannot be seen from this side at all - only the watch's own screen
shows whether 6 is filed differently from 0.

### It works (2026-10-02)

A notification composed by this app, from the encoder above, **arrives on a
Suunto Race and renders properly** - title and message both. Status 200,
first try, no capture replayed.

So the layout derived from three captures is right, and the parts that were
computed rather than copied - the length byte, the parameter's type code,
the string pool's offsets, the notification id - are all right too. That
was the open question the previous section ended on.

Still untested: the 9 Baro, and whether a non-zero `categoryId` changes
anything the watch shows.


## The daemon, built (2026-10-02)

The decision was made: **a separate package, and the application stays
Store-eligible.** `suuntosync-notifyd`, built from the same tree with

```
sfdk -c specfile=daemon/suuntosync-notifyd.spec build
```

which sets `-DBUILD_APP=OFF -DBUILD_DAEMON=ON`. Its SPEC file lives in
`daemon/` rather than `rpm/` for a dull but load-bearing reason: sfdk
refuses to build when it finds two SPEC files in `rpm/`, and Qt Creator
passes it no `specfile` option, so a second one there breaks the ordinary
application build outright. It installs as a systemd *user* service,
`Requires: harbour-suuntosync` because the app owns the pairing and the
database it reads.

### Two premises, measured on the phone first

Neither of these was assumed, because the whole package split rests on them.

**An unsandboxed process does see other applications' notifications.** A
`dbus-monitor` run over SSH caught a `Notify` call made from a separate
connection in full - app name, summary, body, every hint - and then the
reply carrying the id the server assigned. The bus is D-Bus 1.16.2, so
`BecomeMonitor` is available and succeeded. This is the premise, and it is
why the daemon is a separate package: inside Sailjail the filtering D-Bus
proxy relays only the sandboxed application's own traffic.

**`defaultuser` can drive BlueZ.** It is in the `bluetooth` group, and
enumerating `org.bluez`'s object tree from a plain SSH shell returns the
adapter, both bonded watches, and their services and characteristics.

### What could not be done with a D-Bus name, and what replaced it

The plan above was one well-known name with `AllowReplacement` and
`ReplaceExisting`: the app takes it, the daemon yields. **That does not
work**, and the reason is on the device rather than in the design.
Sailjail's `Base.permission` grants a sandboxed application

```
dbus-user.own       org.sailfishos.coveraction.*
```

and nothing else *from a permission file*. **Correction, 2026-10-02:** the
running application's firejail command line also carries

```
--dbus-user.own=io.github.jarnose.suuntosync
```

which sailjail derives from `OrganizationName` and `ApplicationName`. So a
sandboxed app does get exactly one name of its own - that one, with no
sub-names under it, so `io.github.jarnose.suuntosync.WatchLink` is still
out. Arbitration on the bare name would in fact have worked, with the
daemon watching `NameOwnerChanged`. The flock stays because it is in and
proven, and because it covers "the app is mid-send" as well as "the app is
running"; but the claim that a sandboxed app cannot own a name was too
strong and is withdrawn.

Anything beyond that one name would need a permission file installed into
`/etc/sailjail/permissions` - which is exactly what Whisperfish ships
(`dbus-user.own be.rubdos.harbour-whisperfish.*`), and which is not a thing
a package aimed at the Store should be doing.

So the arbitration is an **advisory file lock** - `flock` on
`watch-link.lock` beside the database, in the directory both processes
already agree on. No permission is involved, and the kernel releases it when
the holder dies, which a D-Bus name does not improve on.

The two sides are deliberately asymmetric:

- The **application** takes the lock when it attaches to the watch, waiting
  up to five seconds in quarter-second steps for it, and holds it until it
  detaches. It wins ties by only being willing to wait that long; after that
  it attaches anyway, because a stuck daemon should not make the watch
  unusable from the app.
- The **daemon** attaches only while it holds the lock, sends what is
  queued, and lets go immediately. So "the app is open" means notifications
  wait, and nothing else does.

**Corrected 2026-10-02.** The application used to attach *regardless*, at
once, on the reasoning that it is the side with a person waiting on it. That
reasoning is wrong in its consequence: barging in puts two writers on one
Whiteboard session, the framing corrupts, and the symptom is the watch never
acknowledging the session handshake - a true error message about a
self-inflicted problem, and one that reads exactly like a broken watch. It
was reported that way. Waiting costs nothing, because a second or two is all
the daemon ever holds the lock for.

It also explains why the notification switch had nothing to show: reading
the watch's setting needs a working session, the session never came up, and
the switch had no way to say so.

The cost, stated plainly: each notification the daemon sends pays for an
attach - StartNotify plus the session handshake, a second or two. On a wrist
that is invisible. The alternative was holding the session permanently and
having to hand it back, which is the part that needed the name.

### What it does with a notification

`src/notify/notificationrouter.*` is Qt-free and tested
(`tests/test_notificationrouter.cpp`, 32 assertions, in CI). Sailfish's
real category strings - read off
`/usr/share/lipstick/notificationcategories` on the device, not taken from
the freedesktop specification - map to ANCS categories by longest prefix:

| Sailfish | ANCS |
|---|---|
| `x-nemo.call.missed*` | 2 MissedCall |
| `x-nemo.messaging.voicemail*` | 3 Voicemail |
| `x-nemo.messaging.*` (sms, mms, im, group) | 6 Email |
| `x-nemo.calendar*` | 5 Schedule |
| `x-nemo.social*` | 4 Social |
| `im.received` | 6 Email |
| `harbour-whisperfish-call` | 1 IncomingCall |
| `harbour-whisperfish-message` | 6 Email |
| anything else | 0 Other |

A text message is **Email**, because that is what the official Android app
does and the watch has no message category. And an incoming call is not
normally a notification on Sailfish at all - voicecall-ui shows its own
screen - so category 1 arrives only from a VoIP app that posts one. That is
also the only way to exercise it on a phone with no SIM, which answers the
question from a week ago about simulating a call.

Dropped before the watch: our own notifications, anything with no title,
and `x-nemo.battery`, `x-nemo.system-update`, `x-nemo.messaging.error`,
`x-nemo.messaging.authorizationrequest`, `x-jolla.lipstick.*`,
`x-jolla.cellular.error`.

`x-nemo-owner` is preferred over `app_name` as the `appId` the watch shows,
and the two preview hints over the plain summary and body, because that is
where the text a person actually reads tends to be.

### Testing it

`suuntosync-notifyd --dry-run` monitors and logs and never touches a watch,
which separates the two halves. The real run wants the app closed, since the
app holds the lock while it is attached.

**The monitoring half is confirmed on the phone (2026-10-02.)** Five
notifications posted from a separate connection, five correct decisions:

```
notification 500 category=x-nemo.messaging.sms      -> ancs 6: Matti Meikalainen / Moi, nahdaanko illalla?
notification 501 category=x-nemo.call.missed        -> ancs 2: Vastaamaton puhelu / Matti Meikalainen
ignoring x-nemo.battery from lipstick: category stays on the phone
notification 503 category=x-nemo.calendar.reminder  -> ancs 5: Testi / 20:49
ignoring x-nemo.messaging.im from someapp: no title
```

`BecomeMonitor` worked from the binary, not only from a shell, and the
preview hints came through as the title and body.

### The bug that found itself immediately

The first run monitored nothing and said

```
QSocketNotifier: Invalid socket 6 and type 'Read', disabling...
```

The filter was returning `DBUS_HANDLER_RESULT_NOT_YET_HANDLED`, with a
comment explaining that a monitor must not claim messages addressed to
somebody else. That reasoning is exactly backwards. `NOT_YET_HANDLED` lets
libdbus fall through to its own default, and its default for a method call
nobody handled is to **send back
`org.freedesktop.DBus.Error.UnknownMethod`** - it does not check who the
message was addressed to. A monitor that sends anything is disconnected by
the bus, so the first notification closed the socket under us, every time.

`DBUS_HANDLER_RESULT_HANDLED`, unconditionally, is correct: on a monitor
connection nothing else is going to act on these messages, and the only
alternative is libdbus answering on our behalf. libwatchfish returns
`HANDLED` from its filter too, which was the confirmation after the fact.

One practical note for testing: Sailfish's Qt sends `qInfo`/`qDebug` to the
journal, so a manual run needs `QT_LOGGING_TO_CONSOLE=1` or the log looks
empty.

### The sending half works too (same day)

End to end, with the application closed and nothing touched by hand:

```
15:17:58 watching the session bus via BecomeMonitor
15:17:58 paired watch: "Suunto Race 2352D0001234" "AA:BB:CC:11:22:33"
15:17:58 watch connected
15:18:46 notification 513 from jolla-messages category=x-nemo.messaging.sms -> ancs 6: Maija Meikalainen / Moi, nahdaanko illalla?
15:18:47 whiteboard session ready
15:18:48 the watch took notification 2073402632
15:18:48 whiteboard session gone
15:19:08 whiteboard session ready
15:19:08 took notification 2073402632 off the watch
15:19:08 whiteboard session gone
```

The watch showed it. The last three lines were not planned for this test and
are the better result: when the phone's own notification expired, lipstick
sent `NotificationClosed`, and the daemon took the notification back off the
watch - so the removal path is confirmed as well.

Two bits of the design hold up in the numbers. Attaching costs about a
second (46.7 -> 47.3 to ready, 48.1 for the send), and re-attaching after
having let go costs about a tenth of that, because the Bluetooth connection
is deliberately left up. Letting go after each burst is what makes the
file-lock arbitration cheap.

### Three more bugs that only running could find

**The daemon never connected to the watch.** It waited for BlueZ to report
a connection and only ever acted on one, which meant it worked exactly once
- in the first test, where the application had just been using the watch so
the link was still up. A watch drops the link within seconds of the last
client letting go, so by the time a notification arrives there is normally
nothing to attach to. It opens the connection itself now.

**`connectFinished` arrives before the `Connected` property.** Pumping the
queue on the strength of the property alone spun: every pump saw "not
connected" and started another connect. The log filled with 15,273 lines of
`connecting to "Suunto Race"`, dozens per millisecond. Taking
`connectFinished(ok)` as connected - which is what the application has
always done - is the fix.

**A stale handshake timeout reported failure for a session that had
succeeded.** The handshake's 10-second timer captured only `this`, and
`detach()` resets the acked flag, so a session handed back cleanly produced
`Watch didn't acknowledge the session handshake` ten seconds later. The
timer now carries the session generation it belongs to and says nothing if
that has moved on. This one was in `MdsWhiteboardClient`, so the
application had it too.

### Email, and what naming the package was for

Two genuine notifications arrived during a test - GitHub emails - and they
carry **no `category` hint at all**, so they landed as Other. The log was
changed to name the sending package for exactly that reason, and a
deliberate test message answered it:

```
notification 531 from messageserver5 category=(none) -> ancs 0: Matti Meikalainen / testiviestin otsikko
notification 532 from messageserver5 category=(none) -> ancs 0: Matti Meikalainen / testiviestin otsikko
```

`messageserver5` is Sailfish's own mail server, and it sets no category at
all. So `categoryFor()` has a second table, consulted only when the category
says nothing: one entry, `messageserver5` -> Email, because one is what has
been measured. It grows that way or not at all. A category still wins when
an app sets one, because an app that sets one means it.

**And it posts twice.** Ids 531 and 532, same sender, same subject, within
the same second - and because the watch id is derived from the phone's id,
those are two different notifications as far as the watch is concerned. One
message arriving, two appearing on a wrist. The daemon now drops a
notification whose package, title and message match the last one within
three seconds: long enough to catch a double post, short enough that two
genuinely identical messages a few seconds apart both get through.

Confirmed on the phone, with the same text the mail server sent:

```
21:01:39 notification 533 from messageserver5 category=(none) -> ancs 6: Matti Meikalainen / testiviestin otsikko
21:01:39 ignoring notification 534: the same one again
21:01:41 ignoring notification 535: the same one again
```

### 403 confirmed live, by accident

Two daemons ran at once for a few minutes - one started by hand while a test
instance was already up - and the log is worth keeping:

```
waiting for the watch: the other process is using the watch
...
removal failed: "The watch has no notification with that id"
```

The first line is the file lock doing exactly its job: the second instance
queued and waited rather than writing into the first one's session. The
second is the first time the **403** path has been seen on hardware, which
confirms the status code taken from the capture - both instances see the same
bus, so both tried the removal, and the one that had never sent anything got
told so by the watch.

A single instance is what the systemd unit gives, so this is not a case to
design for; it is a free measurement.

### The systemd unit, confirmed without being able to read the log

`pkcon install-local` of the RPM enables and starts the service from its
`%post`, and it comes up `enabled` and `active`. Proving it *works* needed a
detour, because the journal is not readable: `defaultuser` is not in
`systemd-journal`, so the service's own output is root-only
(`devel-su journalctl _COMM=suuntosync-noti`).

The flock turned out to be the evidence. With the service as the only daemon
running, a notification posted on the phone produced this in `/proc/locks`:

```
t+0s  FLOCK ADVISORY WRITE 36929 fe:02:6686107 0 EOF
t+1s  FLOCK ADVISORY WRITE 36929 fe:02:6686107 0 EOF
```

pid 36929 being `/usr/bin/suuntosync-notifyd`, the service. It took the lock
for about two seconds and let go - attach, send, release - which is the whole
cycle, observed from outside the process.

Two notes for whoever runs this next:

- **`systemctl-user` is root-only**; from a normal shell it is
  `systemctl --user`. The `%post` scriptlet uses the former because it runs
  as root during installation.
- **`Restart=on-failure` does not restart after a `kill`.** systemd excludes
  SIGTERM, SIGINT, SIGHUP and SIGPIPE from "failure", so killing the daemon
  by hand leaves it stopped until it is started again - and a crash still
  restarts it. That is the behaviour worth having, and it is easy to mistake
  for the unit being broken.

### An accident worth keeping

Two instances ran at once for a while, the service and a hand-started one.
They both sent, and the watch did not end up with two notifications -
because `notificationId` is derived from the phone's id, the category and
the package, so both instances computed the same number and the second send
was a re-add of the same notification. Predictable in hindsight, and not
something that was designed.

### Four hours later, two bugs the clock found

The service was still up after four hours, same pid, no restarts, and it
reacted to a notification immediately - so the monitor connection survives.
What it then did was wrong in two ways, and both needed the watch to have
gone away, which is the state no earlier test had been in.

**It believed a four-hour-old "connected".** `BluezAdapter` does not
subscribe to a device's `PropertiesChanged` - it learns state from
`refresh()` and `InterfacesAdded` only - so a disconnect is invisible to it.
The application gets away with that because a person drives it and the
pairing page refreshes; a daemon does not. Believing it, the daemon claimed
the watch lock and sat in an attach that could never finish, **holding the
lock indefinitely** - the one thing the lock exists to avoid doing to the
application. It asks BlueZ for the property now, every time it matters.

**An attach had no deadline.** `MdsWhiteboardClient` waits for
`ServicesResolved` with no timeout of its own, and its handshake timeout
only starts once the handshake has been sent - so an attach that never got
that far hung for ever. The daemon gives it twenty seconds and lets go.

And one thing that was missing rather than wrong: a queued notification had
no expiry, so a watch out of range meant a connect attempt every five
seconds for as long as the daemon lived. Two minutes is the limit now, and
the queue emptying is what stops the retries.

With all three, a notification arriving while the watch is away reads like
this:

```
19:42:14 notification 528 from jolla-messages category=x-nemo.messaging.sms -> ancs 6: Kello poissa / ...
19:42:14 connecting to "Suunto Race 2352D0001234"
19:44:24 could not connect to the watch: Did not receive a reply ...
19:44:30 giving up on a notification the watch never took
```

One connect attempt, no lock held at any point in those two minutes, and the
queue empty afterwards. BlueZ's `Connect()` took 130 seconds to fail, which
is worth knowing and is not something to fix here.

### The journal is not where to look

`Storage=volatile` and `SplitMode=none` on this device, and the phone
produces enough log noise that the window is **seconds** wide: "Logs begin
at 19:38:02" with the clock at 19:38:11. Adding `defaultuser` to
`systemd-journal` (`gpasswd -a`, since there is no `usermod` here) makes the
journal readable, and there is nothing in it to read. `/proc/locks` turned
out to be the more useful instrument.

So the daemon keeps its own log:
`~/.cache/io.github.jarnose/suuntosync/suuntosync-notifyd.log`, appended to,
rotated once at 256 kB, and still written to stderr as well so running it by
hand is unchanged. `--log <file>` moves it and `--no-log` turns it off.

**The log says that a notification happened, not what it said.** It used to
carry every sender, subject, body, caller name and number in full, which is a
searchable record of a person's private messages kept on the phone for a
debugging convenience - and the docs in this repository were written from such
a log, which is how a contact's name and a private message ended up in a
public history that had to be rewritten. Title and text now appear as their
length (`<12 chars>`), a caller's number as a digit count. `--log-content`
puts the text back, for watching what the router does with one particular
message, and the daemon warns at start-up when it is on. The file is created
owner-only (`0600`), as is its rotated `.1`. A log written by an older
version still holds the text: delete `suuntosync-notifyd.log` and `.log.1`
once after updating.

### A packaging bug worth the two minutes it cost

`%post` ran `systemctl-user enable --now`, and `--now` does nothing to a
service that is already running - so installing an upgrade left the old
binary running and the new one unused on disk, with `ActiveEnterTimestamp`
from before the install as the only clue. It is `enable` followed by
`restart` now: restart starts a stopped service and replaces a running one,
which is what an install and an upgrade both want.

Worth knowing for testing by hand:
`systemctl --user restart suuntosync-notifyd.service` needs no root.

### The 9 Baro refuses it: status 400 (2026-10-02)

Everything up to the watch worked. The application held the lock while it
was open, the daemon queued and waited, the lock freed when the app closed,
the daemon connected, the session opened - and the watch answered the PUT
with **400**:

```
21:07:17 notification 536 ... -> ancs 6: Baro-testi / Nakyyko tama kellossa
21:07:17 waiting for the watch: the other process is using the watch
   (x4, five seconds apart, while the application held the lock)
21:08:07 whiteboard session ready
21:08:07 sending failed: "The watch refused the notification (status 400)"
```

400 means the frame was understood - the CRC passed and the handle resolved
- and the body was not. Two things can account for that, and only one of
them is expensive:

1. **Notifications may simply not be enabled on this watch.** The Race has
   been used with the official app and had them turned on at some point;
   the 9 Baro may never have. The resource exists either way, which is why
   the handle resolved. `/Settings/Ble/AncsEnabled` is readable with the
   application's probe.

   **This was it** - see below.
2. **The structure's type byte or its form byte may differ.** `0x09` and
   `0x6a` are known from a Race and nothing else. The type's *high* byte is
   computed from the ack, so it is not a suspect. If this is the cause the
   answer is not guessable: it needs a capture of the official Android app
   sending a notification to a 9 Baro - the same rig that produced the
   Race's bytes.

   **This is where it stands** - see below.

Worth stating because it is the opposite of a disappointment: the
arbitration, the connect-on-demand, the queue and the lock all behaved
exactly as designed against a watch that then said no.

### `/Settings/Ble/AncsEnabled` is the answer, and it was in the captures

Jarno checked the 9 Baro's own menu and notifications were on there, which
ruled out the obvious reading of hypothesis 1 and not the hypothesis. The
answer had been sitting in two week-old captures: the official app reads
`/Settings/Ble/AncsEnabled` on every connection, and both replies are
there.

```
9 Baro   f0 3b 05 01 80 00  c8 00  01 00 00     value 0
Race     f0 3b 05 01 80 00  c8 00  01 00 01     value 1
```

Same handle, same 200, and the value - a 16-bit little-endian integer at
the end - differs. **ANCS is off on the Baro and on on the Race**, at the
protocol level, whatever the watch's own menu says about notifications.
That is a 400 on a notification PUT, exactly.

The probe could never have found this, and the earlier conclusion that
"one code path covers both watches" was drawn from the resource *existing*
on both. It does. Its value is what matters, and only reading it says so.

### Writing it

The official app's own write of a `/Settings/...` enum is in the same
capture - `/Settings/Unit/WeekType`:

```
f0 39 02 01 80 00  01  03 00  00
[ack handle    ]  [1] [type ] [value]
```

One parameter, type **0x0003**, one byte of value. So
`Mds::kParamSmallEnum` and `MdsWhiteboardClient::putSmallEnum()`, and a
switch in Settings that reads the watch's value and writes it. The switch is
hidden until the watch has answered, because a switch showing a guess is
worse than no switch - and it is labelled as the watch's own setting,
because that is what it is.

What is assumed rather than captured: that `AncsEnabled` takes the same
type as `WeekType`. The read reply's shape agrees, and the cost of being
wrong is a 400 and a switch that snaps back.

### Not the setting, and not Do Not Disturb either

Two things were eliminated by trying them.

The watch had **Do Not Disturb** on. Turning it off changed nothing: still
400.

And `/Settings/Ble/AncsEnabled` **reads 1 on the Baro now**, measured
directly rather than from a week-old capture:

```
/Settings/Ble/AncsEnabled = 11 bytes: f0 3b 05 01 80 00 c8 00 01 00 01
```

So the setting difference was real when the captures were taken and is not
the current cause. Enabled, not disturbed, and still refusing.

### Which leaves the structure, and there is a precedent for that

`libmds.so` has `SDS::WB::ConnectionType` with a `LEGACY` member, and every
`legacy/` source path in it belongs to `legacy/Communist/...` - the
Ambit-era NSP protocol. **A 9 Baro is not a legacy device**: it speaks the
same Whiteboard this project has used to decode its workouts, its ephemeris
and its daily activity. So `legacyNotif` is not what it wants, and the
resource path is not the difference.

That leaves what is inside the structure, and the precedent is strong
rather than speculative: **the Baro's SBEM descriptor ids were completely
different from the Race's**, which is why the field table is read off
whichever watch is connected instead of compiled in. The notification
structure's type id (`0x1209`) and its form byte (`0x6a`) come from the
same kind of per-firmware metadata.

Two ways to get them, and the first has worked four times already:

1. **Capture one.** The official Android app sending a notification to the
   9 Baro, on the rig that produced the Race's three captures. Known cost,
   ground truth, and it would also validate the second route.
2. **Ask the watch.** Implement `protocol_v9`'s structure traversal - the
   schema walk the official app runs before its PUTs and that this project
   has shortcut past everywhere.

The first one took twenty minutes, so the second is still unbuilt.

## The 9 Baro's own bytes (2026-10-05)

The S7 on a USB cable, the 9 Baro paired to it, HCI snoop already running,
one `cmd notification post` over adb, and the log grew by 14 kB. The PUT is
170 bytes on ATT handle `0x000e`.

**The layout is identical.** The length rule, the structure tag, the four
one-byte fields, the string-offset base, the pool order, the four-byte
alignment before the label array, the label entries - all of it. Exactly
five values differ:

| | Race | 9 Baro |
|---|---|---|
| structure type | `0x1209` | `0x1207` |
| form byte | `0x6a` | `0x00` |
| prologue | `01 1f 01 21` | `01 00 00 00` |
| word at rel 28 | 1 | 0 |
| word at rel 44 | 42 | 0 |

Which is the same kind of difference the SBEM descriptor ids turned out to
be: per-firmware metadata, not protocol. Three of the four constants that
were never understood are simply **zero** on the Baro, which says what they
probably are - optional metadata an older firmware does not fill in. Both
watches' values for rel 28 and rel 44 point at a NUL byte inside the header,
so both spellings mean "an empty string".

So `Ancs::Profile` is five fields, there are two of them, and
`profileForAck()` picks one by the third byte of the handle the watch gave
for `/Notification/Add` - `0x04` on a Race, `0x03` on a 9 Baro. **A watch
that is neither gets no profile and `encodeAdd()` refuses**, because sending
a Race's profile to a 9 Baro is precisely what produced the 400 this all
started with, and "nobody has captured this watch" is more useful than
repeating that.

`tests/test_notificationcodec.cpp` now reproduces all four captured
requests byte for byte - three from a Race and this one - and checks that
the same notification through the other watch's profile comes out
different, so the profile cannot quietly stop being applied.

Noted and not relied upon: `2 * ack[2] + 1` gives both type bytes. Two
points fit any line, and the arithmetic does not hold for the other
structure-carrying resources in the capture.

### And it takes one (2026-10-05, twenty minutes later)

Paired back to the Sailfish phone, switched to in the application, and the
daemon composed one from the Baro's profile:

```
11:27:02 paired watch: "Suunto 9 182610001234" "AA:BB:CC:44:55:66"
11:27:02 watch connected
11:27:08 notification 45 from jolla-messages category=x-nemo.messaging.sms -> ancs 6: Baro profiililla / Hyvaksyyko se nyt
11:27:08 whiteboard session ready
11:27:08 the watch took notification 2073852380
11:27:08 whiteboard session gone
```

And it was on the watch's screen, which is the half of that the log cannot
report.

**Both watches, then.** Which closes the notification path: the monitor, the
routing, the encoder, the arbitration, the connect-on-demand, the queue, the
removal, and two watch models whose requests differ by five constants.

One practical note from the switch. A Suunto watch bonds to one phone at a
time, so pairing the Baro to the Android phone for the capture removed its
BlueZ object from the Sailfish phone entirely - the application fell back to
the Race, and the daemon followed the database. Nothing was broken; it is
just a thing to know before wondering why a watch that is "right here" is
not there.

### A stale watch, found the same minute

The daemon read the active watch from the database **only at startup**, so
switching watches in the application left it addressing the old one. It
re-reads whenever it has something to deliver now - one indexed SELECT on a
local file - and when the address has changed it puts down the session, the
lock and its belief that anything is connected.

This was visible the moment the 9 Baro was connected: the log still said
`paired watch: "Suunto Race ..."` while the database already said
`Suunto 9 ...`, and only a restart moved it.



## An incoming call is not a notification (2026-10-06)

Jarno noticed that the watch said nothing while the phone rang, and then
announced the call once it had been missed. The reason turned out to be
exactly that: **a ringing call never reaches the notification server**, so a
daemon watching notifications cannot see one.

A session-bus capture of one real incoming call, rejected without answering,
settles it. Times are seconds from the same clock:

```
147.833  /calls/a4f3...  VoiceCall.statusChanged   int32 5   "incoming"
147.833  /calls/active   VoiceCall.statusChanged   int32 5   "incoming"
147.834  /              VoiceCallManager.voiceCallsChanged
147.976  /              VoiceCallManager.playRingtone  jolla-ringtone.ogg
157.690  /calls/a4f3...  VoiceCall.statusChanged   int32 7   "disconnected"
157.697  /calls/a4f3...  VoiceCall.statusChanged   int32 0   "null"
157.712  /org/freedesktop/Notifications  Notify          <- the missed call
```

Ten seconds of ringing with no `Notify` in it, and the first one arrives after
the call is over. Corroborated from the other side: the device's
`/usr/share/lipstick/notificationcategories` has `x-nemo.call.missed.conf` and
`harbour-whisperfish-call.conf` and **no** `x-nemo.call.incoming` of any kind.
So there was never a category for `categoryFor()` to map; the router's own
comment had said as much in words since the table was written.

### What the signal gives, and three details that matter

`org.nemomobile.voicecall.VoiceCall.statusChanged(int32, string)`.

- **The text, not the number.** The capture shows `5 "incoming"`,
  `7 "disconnected"` and `0 "null"` - three values of an enum whose definition
  this project has never seen. The string is self-describing and the number is
  not, so `CallMonitor` matches on the string.
- **Every signal arrives twice**, once on the call's own object and once on
  the fixed `/calls/active` alias. Acting on both would ring the watch twice
  and then try to clear one notification twice, so the alias is ignored.
- **The caller's number is a second round trip**, `Properties.Get` for
  `lineId` on the call's object. The property name came from the symbols in
  the device's own `libvoicecall.so.1.0.0` - `lineId`, `isIncoming`,
  `isForwarded`, `statusText` - rather than from guessing at the interface.
  The read is asynchronous: a daemon that blocks on D-Bus while the phone
  rings is a daemon that has stopped answering its own bus. A call can end
  while that read is in flight, which is a second or two for a rejected call,
  and announcing it then would leave a ring on the watch that nothing would
  clear - so an abandoned lookup is dropped rather than delivered late.

### What the watch now sees

ANCS category **1, IncomingCall** - the one value the mapping table could
never produce - with the caller's number as the title and "Incoming call" as
the message, removed again the moment the status stops being `incoming`.
Answered, rejected and missed all mean the same thing to the ring: stop.

A missed call still arrives afterwards as a real notification, category 2.
That division is right rather than redundant: the ring is transient and the
miss is a record.

Deliberately **no Dismiss label** on a ringing call, unlike every other
notification this sends. Dismissing a ring on the watch would mean rejecting
the call on the phone, and whether the watch reports a button press back has
never been established. A button that looks like it rejects a call and does
nothing is worse than no button.

### The watch refused it, and the reason was a missing label (2026-10-06)

The first version of the incoming-call notification carried no label, on the
reasoning that a Dismiss button on a ringing call would imply rejecting the
call and nobody has established whether the watch reports a press back.

The watch refused it. Three `Add` attempts timed out, and the log shows why
that is not a link problem:

```
15:09:04  incoming call on /calls/febda... from +358401234567
15:09:04  incoming call -> ancs 1: +358401234567 / Incoming call
15:09:04  whiteboard session ready
15:09:12  call ... is now null (0) - clearing the watch
15:09:15  sending failed: the watch did not answer the notification
...
15:10:03  whiteboard session ready
15:10:03  removal failed: the watch has no notification with that id   <- answered
15:10:04  the watch took notification 1577272528                       <- accepted
```

Within one session the watch **answered a removal and accepted an ordinary
notification**, and refused this one three times. The difference is the
payload, and the structural difference is the label array: with no labels its
offset points at the end of the pool - past the structure itself - with a
count of zero. The watch drops that in silence, which is how it drops every
malformed frame in this project's history.

So an incoming call carries one Dismiss label like everything else. The
original reasoning was also inconsistent: the uncertainty about whether a
press is reported back applies to every notification this sends, and all of
them carry the label.

Worth keeping from the same log: when the watch is already connected the
Whiteboard session opens inside the same second the call arrives, so the
ring is not going to be late for want of a link.

### With the label, it works - and the label is harmless (2026-10-06)

```
15:13:22  incoming call on /calls/5c00... from +358401234567
15:13:22  incoming call -> ancs 1: +358401234567 / Incoming call
15:13:22  whiteboard session ready
15:13:23  the watch took notification 1446502879
```

One second from the call arriving to the watch accepting it, with the watch
already connected. The Race alerts while the phone is ringing.

**The Dismiss button dismisses the notification, not the call.** Confirmed by
pressing it. That settles a question this document had twice called
unestablished - and it was the whole basis for leaving the label off in the
first place, so that reasoning was wrong twice over: once because the watch
refuses a label-less structure, and once because the button does not do the
thing it was feared to do.

### The ring not being cleared: recorded, then not reproduced

The run above has no `clearing the watch` line. The call did end - the missed
call notification arrived twenty seconds later - so
`VoiceCall.statusChanged` should have left `incoming` and
`CallMonitor::onStatusChanged` should have logged and emitted `callEnded`.

It did fire on the two earlier attempts, before the label fix, on both a
`null (0)` and a `disconnected (7)`:

```
15:09:12  call /calls/febda... is now null (0) - clearing the watch
15:10:03  call /calls/5afc... is now disconnected (7) - clearing the watch
```

and nothing in that path changed between those builds. So the cause is not
yet known, and the two candidates are worth writing down before they are
forgotten: either the end signal did not arrive at the daemon that time, or
`m_ringing` did not hold the path it arrived for. A full-bus capture across
one whole call - ring to hangup - would separate them, since it shows whether
the signal was on the bus at all.

**It did not reproduce (2026-10-09).** A full-bus capture across one whole
call, ring to hangup, with the daemon log beside it:

```
bus   22:17:29.166  /calls/455471...  statusChanged  5  "incoming"
log   22:17:29       incoming call on /calls/455471... from +358...
log   22:17:30       the watch took notification 447718153
bus   22:17:39.288  /calls/455471...  statusChanged  0  "null"
bus   22:17:39.288  /calls/active     statusChanged  0  "null"
log   22:17:39       call /calls/455471... is now null (0) - clearing the watch
log   22:17:39       took notification 447718153 off the watch
log   22:17:39       the watch took notification 1577365745   <- the missed call
```

The whole sequence, both sides, working. So the earlier miss is unexplained
rather than fixed, and this section stays as the record of it: one run out of
three had no clearing line, with the same binary and the same code path. If
it happens again the capture above is the shape to take.

One difference worth noting from the same capture: this time the `incoming`
signal arrived **once**, on the call's own path, where the first capture had
it on the `/calls/active` alias too. The end arrived on both. So the
duplication is not consistent, and ignoring the alias is right either way.

## The caller's name, and where two shipping apps keep the answer (2026-10-09)

A ringing call showed its number. Getting the name turned out to need no new
protocol work at all - it needed reading how `harbour-amazfish` and
`vapaamin` do it, which Jarno suggested.

**Vapaamin does not do incoming calls**, at all: `voicecall`, `ringing` and
`QContact` have no matches anywhere in its tree. A clean negative, worth
recording so nobody looks twice.

**Amazfish does, through `piggz/libwatchfish`**, and the mechanism is in two
unrelated places.

### The code half: QtContacts, and one flag that matters

```cpp
QMap<QString, QString> parameters;
parameters.insert("mergePresenceChanges", "false");
contacts = new QContactManager("", parameters, this);

numberFilter.setDetailType(QContactDetail::TypePhoneNumber,
                            QContactPhoneNumber::FieldNumber);
numberFilter.setMatchFlags(QContactFilter::MatchPhoneNumber);
...
person = found[0].detail(QContactDetail::TypeDisplayLabel).value(0).toString();
```

`MatchPhoneNumber` is the valuable part: the backend compares numbers the way
an address book does, so a call from `+358401234567` finds a contact saved as
`040 123 4567`. Normalising by hand would have been a second and worse
implementation of that, and it would have been wrong for some format nobody
here ever tested.

Note the empty manager name - the *default* store, with no `nonprivileged`
parameter. So it really does open the privileged address book.

### The other half is in the RPM spec

```
%attr(2755,root,privileged) %{_bindir}/%{name}d
```

**Setgid `privileged`.** That is the whole answer to a question this project
had been circling: `~/.local/share/system/privileged/Contacts` is
`drwxrwx--- privileged privileged` and `defaultuser` is in neither, so the
daemon could not read it - and Sailjail's `privileged-data Contacts` grant is
a sandbox mechanism, useless to a daemon that deliberately is not sandboxed.
A setgid binary needs neither.

Amazfish also ships `/usr/bin/harbour-amazfishd,cehlmnpu` in mapplauncherd's
`privileges.d` - the same line this document already recorded from both apps
for notification monitoring. Not copied here: that is for invoker-launched
processes and this daemon is a systemd user service, so there is nothing it
would do.

### What was taken, and what it costs

Setgid privileged, copied, plus `Qt5Contacts`. The cost stated plainly: that
binary can now read **every** privileged store, not only contacts. It is
narrower than putting the user in the group - one binary rather than every
process the user runs - but it is a real privilege.

It was taken on this reasoning: the daemon already observes every
notification on the session bus with its full content, every message and
every mail. Read access to a list of names is not a meaningful increase in
what it could learn, and pretending otherwise would be theatre.

The alternative that needs no privilege at all, measured and then not built:
a missed-call notification carries the name as its title **and** the number
in its hints, QDataStream-encoded - `x-commhistoryd-data` and the "call back"
remote action both decode to `+358…` as a 4-byte type, an isNull byte, a
4-byte length and UTF-16BE text. A daemon could learn number-to-name pairs
from those and from message notifications, with no permission whatsoever.
Rejected because it only ever knows people who have texted or left a missed
call: somebody whose calls you always answer would stay a number for ever.

### What the watch shows

Who above what. A known contact's name as the title with the number under it
- which earns its line, since it says whether this is the mobile or the
landline - and the number alone as the title when the address book has
nothing, with "Incoming call" underneath.

### What the Race actually renders for category 1 (2026-10-09)

```
Saapuva Puhelu
Matti Meikalainen
```

Neither line is a string this sends. **"Saapuva Puhelu" is the watch's own
heading for ANCS category 1**, in the watch's own language - the category
number is enough for it to say what kind of notification this is, and it
says so in Finnish without being told. Underneath it puts the
notification's *title*, which is where the name goes.

Two consequences, one of them mildly embarrassing:

- The `message` field - the number, when a contact was found - does not
  appear on that screen. Whether it is on a detail view behind it has not
  been checked. So the number is at best secondary, and the title is the
  only field that reliably reaches the eye.
- The English `"Incoming call"` this puts in the message when neither a name
  nor a number is known is therefore probably never seen - and if it ever is,
  it would be an English line in a Finnish interface. Left alone rather than
  emptied: the watch has just finished teaching this project what it does to
  a structure it dislikes, and an empty string in a field every capture
  filled is not a change worth making to fix something invisible.

The useful shape falls out of it either way. With a contact the watch reads
"Saapuva Puhelu / Matti Meikalainen"; without one, "Saapuva Puhelu /
+358401234567". Who, under what, in the watch's own words.

### A failed send was dropped, which is why a ring could stay on the watch (2026-10-09)

Jarno rejected a call from the phone and the notification stayed on the
watch until he dismissed it there. The log says where it went:

```
22:36:38  the watch took notification 355120360          <- the ring, accepted
22:36:47  call ... is now null (0) - clearing the watch   <- detection, correct
22:36:48  whiteboard session ready
22:36:58  removal failed: Del ... timed out
22:37:08  sending failed: Add ... timed out               <- the missed call, too
22:37:08  whiteboard session gone
```

The call half did everything right. The **Whiteboard link went quiet**, and
both the removal and the missed-call notification behind it timed out at ten
seconds each.

And then they were gone, because `pump()` takes a piece of work off the
queue with `takeFirst()` and **nothing puts it back on failure**. One quiet
moment therefore lost a notification outright - and lost more than that for
a removal, since a ring nobody takes off the watch stays there to be
dismissed by hand. The queue's two-minute expiry was bounding the wait for a
*connection*, not retrying a failed request; there was no retry at all.

Fixed by re-queueing at the head - order is load-bearing, since a removal
that overtook its own arrival would take nothing off and then leave the
notification up for ever - with a four-attempt cap and the existing age
bound left as the real limit. `queuedAtMs` is deliberately not refreshed,
so retrying cannot keep something alive past the two minutes it is worth
showing for.

**What this does not explain.** Why the link goes quiet. Of three real calls
the removal succeeded once and timed out twice, same binary, watch connected
and a session reported ready in each case - and in the successful run the
removal landed in the same second the session opened, nine seconds after the
ring went up. So it is not the alert blocking the bus and not the
re-attachment: it looks like ordinary BLE flakiness, which the retry now
absorbs rather than diagnoses. If four attempts still lose it, that is the
thread to pull.

### The Race answers nothing while it is showing a call alert (2026-10-11)

The retry from the previous section works - the log shows attempts 2, 3 and
4 - and it was not enough:

```
13:53:43  the watch took notification 100217617     <- the ring, one second
13:53:47  call ... is now null (0) - clearing the watch
13:53:57  removal failed: Del ... timed out    -> retrying, attempt 2
13:54:07  removal failed: Del ... timed out    -> retrying, attempt 3
13:54:17  removal failed: Del ... timed out    -> retrying, attempt 4
```

Four timeouts in a row, forty seconds, with the watch connected and a
session reported ready each time. That is not a link going quiet at random,
which is what the previous section guessed.

**The better reading: while the Race displays an incoming-call alert it
answers no Whiteboard request at all.** Two things support it. The missed-call
notification queued *behind* a removal timed out with it on an earlier call
(2026-10-06 22:37:08), so it is not the `Del` resource specifically. And the
one removal that ever succeeded landed nine seconds after the ring went up,
in the same second its session opened - consistent with the alert having
already gone by then, and with nothing else.

So the retry has to outlast the *alert*, not the link, and forty seconds was
simply too short a guess. `kMaxAttempts` is now sixteen - deliberately more
than the two-minute age bound can ever reach at a ten-second timeout, so the
age bound is the real limit and the count only exists to stop a request that
fails *instantly* from spinning.

What that buys: a ring clears itself once the watch starts answering again,
within the two minutes the notification is worth showing for. What it does
not buy: anything at all if the alert outlasts those two minutes. Then the
ring stays until it is dismissed on the watch, which is where this started.

**Not yet established**: whether the watch resumes answering the moment the
alert is dismissed, or whether something else has to happen first. The
experiment is one call left to ring, hung up from the phone, then dismissed
on the watch inside the two-minute window - if the pending removal then
succeeds, the mechanism is confirmed and the fix is complete. If it does
not, the alert is not the whole story.

### Confirmed: the retry clears the ring (2026-10-11)

```
19:47:19  removal failed: Del ... timed out
19:47:29  retrying removal of 841340026, attempt 2
19:47:33  took notification 841340026 off the watch
19:47:33  the watch took notification 1577415717     <- the missed call, behind it
```

First attempt timed out, second succeeded four seconds in, and the
missed-call notification queued behind it went through in the same second.
That is the whole fix working: without the retry both would have been
dropped and the ring would have stayed on the watch.

It also puts a number on the window. Earlier the same day four attempts
across forty seconds all failed; here two across fourteen seconds were
enough. So how long the watch stays unresponsive varies, which is exactly
why the bound is two minutes of wall clock rather than a count of tries.

**Still a hypothesis**: *why* it stops answering. The alert being the cause
fits every observation so far, but confirming it needs one more call where
the alert is dismissed on the watch at a known moment and the log is read
against it. What is settled is the behaviour that matters - a ring now
clears itself.

### One call in several loses its end, and a net under it (2026-10-11)

A later call that evening left the ring on the watch again, and this time
for a different reason than the removal timing out:

```
19:49:39  the watch took notification 808467117
19:49:42  notification 265 from commhistoryd ... 3 vastaamatonta puhelua
```

**No `clearing the watch` line at all.** The call plainly ended - the missed
call arrived three seconds later - but `CallMonitor` never saw it, so no
removal was ever queued. Retrying cannot help something nobody asked for.

The obvious suspect was the `/calls/active` alias, which the monitor ignored
outright: if some ends arrive only there, they were being thrown away. A bus
capture of the very next call says otherwise:

```
538.468  /calls/f49f2313...  statusChanged  5  "incoming"
541.721  /calls/active       statusChanged  0  "null"
541.721  /calls/f49f2313...  statusChanged  0  "null"
```

Both paths, 0.1 ms apart, and the daemon logged `clearing the watch` for it.
So the alias was not the cause in any call that has been captured, and the
19:49 miss has not been reproduced. Cause unknown.

Two changes rather than one guess.

The alias is now accepted **for an end** - not because it has ever been the
only carrier, but because throwing one away would have exactly the observed
consequence, and it costs nothing to accept. A *ring* is still taken from
the concrete path only, so the watch cannot be rung twice.

And the real guard, which does not care why a signal went missing: a ring
whose call has shown no end for **ninety seconds is taken off anyway**. In
normal operation it never fires, since an end arrives within a second of the
call finishing. If a call is genuinely still talking at ninety seconds then
removing the *incoming-call* alert is right rather than wrong - the watch
should have stopped showing one the moment it was answered.

Said plainly: the cause is still unexplained, and this is a net rather than
a fix. What it guarantees is that a ring cannot outlive the call by more than
a minute and a half.

## What the official Android app actually does with a call (2026-10-11)

Jarno's observation first, because it reframes everything below: **the
notifications stay on the watch with the official Suunto app too.** So the
symptom this project had been chasing is not its own bug.

A full HCI capture settled the rest. Taken on an unrooted Galaxy S24 - the
snoop log is a developer-options toggle (`settings put global
bluetooth_hci_log 1`, then restart Bluetooth), and `adb bugreport` carries
the file out without root, at `FS/data/log/bt/btsnoop_hci.log`. Only the ATT
handles 0x0012 and 0x0015 appear, so every frame below is the Race.

### The incoming-call notification, as the official app sends it

```
--> GET  /Device/Connectivity/Ble/Ancs/Notification/Add   reqid 0x0730
<-- ack 200
--> PUT  reqid 0x0731, 124 bytes
<-- put-resp 200
```

Parsed with this project's own field order:

```
id 0x5c9ebe72   type 0x1209   len 107   tag 0x14   form 0x00
modifyExisting 0   categoryId 1   categoryCount 1   eventFlags 0x02
appId   "com.android.phone"
title   "Matti Meikalainen"
message " "            <- a single space
labels  none
```

Then the missed call, three seconds later: `categoryId 2`,
**`modifyExisting 1`**, the same appId and title, message again a space, and
one label - `"Hylkää"`. Sent **three times**, identically, each answered 200.

### Two things this project had written down wrong

**The `form` byte is not per watch model.** `notificationcodec.cpp` carries
it as a per-device constant - 0x6a for a Race, 0x00 for a 9 Baro - derived
from captures where that is what each watch's own app traffic used. Here the
official app sends **0x00 to the Race**, on the Race's own ATT handle, and
the watch answers 200. Both values are accepted by the same watch, so
whatever the byte selects, it is not the device. This project's own 0x6a
works and is left alone; the claim about what it *means* is what was wrong.

**A label-less notification is accepted.** An earlier section here concluded
that the watch refuses a structure whose label array is empty, on the
strength of three timeouts followed by a success once a label was added. The
official app's incoming call has **no label at all** and is answered 200. So
that conclusion is unsupported: the timeouts were the non-response pattern
below, and the label was a coincidence. The label stays - it is harmless and
the Dismiss button turned out to be useful - but it was not the fix.

### Why a removal times out, which is the useful part

```
--> GET /...Notification/Del   reqid 0x0732   <-- ack 200
--> GET /...Notification/Del   reqid 0x0733   (no answer)
--> GET /...Notification/Del   reqid 0x0734   (no answer)
    ... six more, none answered ...
--> PUT reqid 0x073b           <-- put-resp 200
--> PUT reqid 0x073c           <-- put-resp 200
```

Nine registrations of the same path; **the first is answered and the other
eight are ignored** - and the PUTs immediately after are answered normally,
so the watch is not wedged. It is refusing to register `/Del` again while it
already has.

And the official app does not care: it fires nine, takes one answer, and
never writes a removal payload at all. **It never completes a removal.**
Which is exactly why its notifications stay on the watch, and why this
project's do.

`MdsWhiteboardClient::removeNotification()` re-ran `GET /Del` on every single
call, so every retry was another registration of a path the watch had
already registered. That is the shape of the bug.

**Fixed** by registering once and keeping the ack body for the life of the
Whiteboard session, which is what the protocol's handle model is for. The
cache is cleared by `detach()`, since the handle inside it is session-scoped,
and cleared again on a failed removal - and that one failure is allowed
exactly one fallback: register the path afresh and try once more. Only the
cached path gets that fallback, because a registration made a moment ago
cannot be stale, and registering a second time is precisely the thing the
watch refuses. So a watch that is simply silent still costs one timeout per
removal rather than two.

**Not established**: the exact rule. "Answered once per session" fits this
capture but not this project's own logs, where a retry ten seconds later
sometimes succeeds. Some expiry is involved. A cached handle with a
re-register fallback would work under any of the candidate rules, which is
the argument for doing it that way.

### The alert hypothesis, now with evidence - and a retry bug of my own (2026-10-11)

With the cached registration in place, a real call gave the clearest run yet:

```
attempt 1..7   GET /Del ... timed out        (ten seconds apart)
attempt 7      "The watch has no notification with that id"
attempt 8..16  the same, instantly
               giving up on removal of 2013412544 after 16 attempts
```

Seven silences, and then the watch **answers** - with "no notification with
that id". So:

- The silence is not the link and not the registration. The watch simply
  does not answer while it is showing the call alert, which is what the
  previous sections suspected and this run shows directly: silence, then a
  real reply the moment it stops.
- And by the time it answers, **the notification is already gone**. The
  alert ending and the notification ending are the same event. So a removal
  that is possible is a removal that is no longer needed - which is exactly
  why the official app does not bother completing one.

That reframes what the retry is for. It is not useless: one earlier run had
a removal succeed on attempt 2, so the window does sometimes open while the
notification is still there. But it cannot be relied on, and it was never
the thing keeping a ring on the watch.

**The bug in that log is mine.** Attempts 8 to 16 retried a *definitive*
answer, nine times in under a second, until the attempt cap stopped it.
`requeue()` retried on any failure, and "no notification with that id" is
not a failure to retry - it is the watch saying the job is done.

Fixed by splitting the two: `sendNotification` and `removeNotification` now
report `answered` alongside `ok`, false only when the watch said nothing at
all. A refusal is an answer, and the daemon re-queues on silence only. The
attempt cap stays, now as a guard rather than the thing doing the work.

### Where this ends up (2026-10-11, confirmed)

```
20:33:06  attempt 2   timed out
20:33:16  attempt 3   timed out
20:33:29  attempt 4   timed out
20:33:53  attempt 5   timed out
20:33:53  "The watch has no notification with that id"   <- stops here
20:33:54  the watch took notification 1577420522         <- the missed call
```

Four silences, one answer, done. No spin, no attempt cap reached, and the
missed-call notification queued behind the removal delivered a second later.

And the user-visible behaviour, which is the thing that started all of this:
**the alert stays on the watch's screen for a while after the call is
rejected, but the vibration stops - and it does exactly the same with the
official Android app.** So the lingering alert is the watch's own, not
something either client controls.

That is the end of this thread, and it is worth being plain about what each
piece actually bought:

- Watching `VoiceCall.statusChanged` is what makes a ringing call reach the
  watch at all. That is the feature.
- The contact lookup puts a name on it.
- Retrying on silence, and *only* on silence, is what stops a transient quiet
  moment from losing a notification - which was a real bug affecting every
  notification, not just calls.
- Registering `/Del` once per session is correct and cheap, and was derived
  from the official app's own traffic.
- The ninety-second net bounds a ring whose end was never seen.

None of it makes the alert go away sooner, because nothing can: the watch
decides that, and it decides the same for Suunto's own app.

## An unsolicited reqId-0 frame crashed the phone's UI (2026-10-11)

Launching the application restarted the whole Sailfish UI. The journal's own
window on this device is under a minute, so it was captured by following the
journal into a file across the crash, and the first line of the cascade is
the answer:

```
invoker[31817]: terminate called after throwing an instance of 'std::bad_function_call'
booster-generic[3542]: Boosted process (pid=27817) exit(134)
...
systemd[3520]: lipstick.service: Main process exited, code=killed, status=11/SEGV
```

The application aborts first (134 is SIGABRT); the compositor's SEGV and the
"did the Wayland compositor die?" chorus from every other process are the
consequence. On this hardware an aborting GL client takes lipstick with it.

`gdb --batch -ex "catch throw" -ex run -ex bt` on the device - it is
installed, and catching the throw stops before the abort, so this diagnosis
cost no further UI restarts - gave the site exactly:

```
#1  std::__throw_bad_function_call()
#2  MdsWhiteboardClient::resolveInFlight(...)
#3  MdsWhiteboardClient::onNotifyPropertiesChanged(...)
```

### The hole, which a comment in the code had described as impossible

Incoming frames were matched to a pending request with

```cpp
if (frame.requestId != m_inFlightRequestId)
    continue;
```

and the comment beside it said reqId 0 could not collide, "since get() starts
its own counter at 1". That is true of every request this client makes, and
it misses the other side: **an idle client's `m_inFlightRequestId` is itself
0.** So any unsolicited reqId-0 frame passed the test, reached
`resolveInFlight()` with no callback set, and threw.

And the watch sends plenty of reqId-0 traffic. The handshake reply is one,
bulk-transfer chunks are more, and the watch asks its own questions at the
start of every connection - the `/Media/Player/State` family this project has
always known about and never answered. Worse, the two branches that handle
reqId 0 were *conditional*: a second handshake reply (`!m_handshakeAcked`
already false) or a bulk chunk with no fetch active fell straight through to
the bottom.

Why it surfaced now rather than months ago: the daemon connects, hands over
and disconnects far more than anything did before, so the application far
more often has the watch talking to it while nothing is pending.

### Fixed

- Nothing in flight resolves nothing: both the frame loop and
  `resolveInFlight()` now require `m_inFlightRequestId != 0`.
- The two reqId-0 branches `continue` unconditionally, so a repeat handshake
  or a stray chunk can never fall through.
- Every member callback is checked before it is called -
  `resolveInFlight()`, `detach()`'s in-flight and queue drain, and
  `finishBulkFetch()`. An empty one is a bug, but returning quietly is
  survivable and aborting is not.

This was in the client from the day it was written, and it is in the half the
application shares - so it could have taken the UI down at any time the watch
said something unprompted.

## Two processes, one characteristic, every notification twice (2026-10-12)

Reading sleep off the watch, and listing its logbook entries, both failed
with `paged read at offset 0 ... timed out`. Both had worked before.

An HCI capture from the phone (`btmon -w`, decoded with `tshark`) cleared the
watch completely. The paged read went out at t=5.716 and the reply came back
at t=5.923 — 0.2 seconds — as a complete, CRC-valid 470-byte `TYPE=0x05`
frame in ten notifications inside 20 ms, carrying the continue status and an
`SBEM0102` payload. The application then sat silent for exactly the
ten-second request timeout and deleted the file it had asked the watch to
render. So the bytes were on the air and we made nothing of them.

One `qDebug()` per decoded frame said why: every frame was logged twice.
Every notification was being delivered to the application twice.

### The mechanism

**BlueZ emits `PropertiesChanged` once per notifying client**, and
`MdsWhiteboardClient::detach()` only disconnected our own signal hook. It
never called `StopNotify`, so BlueZ went on counting that D-Bus connection
among the characteristic's notifying clients for the rest of the process's
life. The daemon attaches, does its work and lets go — `letGo()` drops the
flock and detaches, with a comment saying the application should be able to
pick the watch up without waiting for us — but until now it had no way to
make that fully true. One daemon that had attached once, plus the
application, meant two clients and two emissions.

Why it hid for so long: a reply that fits in **one** notification survives
being doubled. The duplicate arrives after the real one has already resolved
the request, so `m_inFlightRequestId` has moved on and the request-id guard
drops it. Every short GET therefore kept working, which is almost everything
the daemon does. A reply spanning **several** notifications does not survive
it: the decoder sees chunk1 chunk1 chunk2 chunk2, and no frame ever satisfies
its length-and-CRC check, so the request times out with the watch having
answered perfectly.

The fix is `StopNotify` in `detach()`, ignoring its errors — "no notify
session" is the state being asked for, and that is also what a failure means.

### What this cost, and what shortened it

Two wrong turns first, both plausible and both measured away: a guard on the
subscription (`m_notifySubscribed`) and an idempotent `attachToDevice()`.
Neither was the cause. They were worth keeping on their own merits, and the
logging they came with is what settled it — the log showed **one** attach,
**one** subscribe and still doubled frames, which ruled out any duplication
of our own and pointed outside the process.

Three hypotheses died to measurement before that: the reqId-0 crash fix in
`75f7abc` (the paged reply is `TYPE=0x05` with a matching id, so its
unconditional `continue` branches cannot swallow it), the daemon competing
for requests (the `flock` handover works; the daemon logs that it is waiting),
and a shared timeout timer (`dispatchNext()` captures the request id).

The decisive move was stopping the daemon and retrying: the sync went through
immediately, which turned "something duplicates notifications" into "a second
subscriber duplicates notifications" in one step.

### A correction worth recording

Earlier analysis in this project explained `btmon` showing every event on
both `hci0` and `hci1` as a monitor artefact, mirroring across two HCI
indices. That was wrong. This phone really has two adapters —
`/sys/class/bluetooth` lists `hci0`, `hci1` and the connection `hci1:512` —
and the watch is on `hci1`
(`/org/bluez/hci1/dev_AA_BB_CC_11_22_33/service0010/char0014`). It is not
what caused this bug, and deduplicating a capture by `hci_mon.adapter_id` is
still the right thing to do, but the reason is that the same traffic is
genuinely visible on two adapters, not that the monitor invents a copy.

### One `qDebug()` stays

One line per non-bulk frame, with its type, request id, body size and the
current in-flight id. It is what made this visible, and nothing else in this
class was observable from outside: a capture proves what the watch sent, not
what we did with it. Bulk chunks are excluded — they are the one
high-volume case and are counted elsewhere.

## A removal gets two attempts, not sixteen (2026-10-16)

Measured twice, in this project's own daemon log:

- A removal timed out ten times in a row, and the eleventh attempt was
  answered **"The watch has no notification with that id"**. The watch had
  carried the removal out before the first timeout and simply never said
  so.
- Both storms ended with the watch refusing even the session handshake
  (`TYPE=0x13` unacknowledged), after which nothing reached it until the
  link recovered. The retries were doing damage, not catching up.

The second one is why this matters beyond tidiness: hammering the removal
path wedges the Whiteboard channel for *everything*, including the sends
that do matter.

So `kMaxRemovalAttempts` is 2 where `kMaxAttempts` stays 16, because
silence means different things for the two. A notification nobody saw is a
notification lost, and worth asking about again. A removal nobody confirmed
has most likely already happened, and its worst case is a stale alert the
wearer dismisses on the watch - which the log now says, rather than leaving
a bare "giving up".

Related, same day: the daemon lets go of the watch between attempts instead
of pumping straight back into it. It used to hold the session for the whole
storm - eighty seconds once - which is exactly the time the application
spends waiting for its turn.

## The ring is no longer taken off the watch (2026-10-16)

Every bad episode of 2026-10-16 began the same way, seven times out of
seven: a call ended, the daemon sent `Del` for the ring, the request timed
out, and within a minute the watch stopped acknowledging the session
handshake. The last of them left the **watch frozen** - black screen, no
button response.

**How the watch came back**, since this is a state this software can put it
in and the recovery is not obvious: on the charger, with the upper and
lower buttons held down together for a moment. Measured on a Race, not
taken from a manual.

The counts say it was not the rate of attaching, which was the first
suspicion: 15 October had 42 sessions, one removal failure and no wedges;
16 October had 34 sessions, 28 removal failures and 7 wedges. Capping the
retries at two helped the symptom and not the cause - the final cluster
wedged the watch after exactly two attempts.

**And the removal was unnecessary.** The watch clears a call alert by
itself after a moment, which Jarno confirmed by watching the official
Android app do the same thing: the alert lingers briefly after the call is
hung up and then goes. So this was asking the watch to do something it had
already undertaken to do, down a path that has never been reliable - see
`MdsWhiteboardClient`'s own comment about having to re-register it.

So `onCallEnded()` no longer queues a removal. The missed call still arrives
as its own notification, which is the record of it; what is gone is the
attempt to clear the transient ring.

`Del` is still used where the phone dismisses an ordinary notification
(`onClosed()`), which is a real synchronisation and is not implicated: no
wedge today followed one. If it turns out to misbehave the same way, the
same reasoning applies and the same question arises - whether the official
app sends `Del` at all, which a capture would answer.

## The ring is sent as category 0, because category 1 freezes the watch (2026-10-16)

The watch froze on an incoming call three times, the third one hard enough
to need the charger. What the ANCS frame for a call actually is, measured
by building both and diffing them:

```
captured calendar notification:  88146a0000 010200…   (138 bytes)
our incoming call:               88146a0001 010200…   (138 bytes)
                                           ^^
                                  byte 4 = categoryId, 0x00 against 0x01
```

**One byte.** Everything else is identical to a frame this watch has
accepted hundreds of times.

And the thing that makes that byte the suspect rather than a coincidence:
**no capture contains an incoming call.** All three notification captures
taken off the official Android app - `btsnoop_notification_2026-09-26`,
`btsnoop_notifications_2026-09-26`, `btsnoop_9baro_notification_2026-10-05`
- carry nothing but ordinary application notifications (a calendar event,
a shell notification, a test app), every one of them category 0. So there
is no evidence the official app ever sends category 1, and the firmware's
handling of a category its own app may never use is the obvious place for a
crash to live.

So both ways of reaching category 1 are closed: `incomingCall()` builds
with `CategoryOther`, and the mapping table's `harbour-whisperfish-call`
entry with it. The cost is that the watch writes its own heading from the
category, so the alert no longer announces itself as a call - the caller's
name is the title and the number the line under it, which is what it
carried anyway.

**Confirmed the same evening.** With the ring going out as category 0 the
watch took it and **did not crash** - the first clean confirmation of the
day. The alert now reads: message icon, the caller's name, the number.
Before it was the call icon, the words "saapuva puhelu" written by the
watch itself, and the name. So the diagnosis holds in both directions: one
byte, category 1, is the difference between a notification and a frozen
watch, and the heading and icon are what the category buys.

**What would reopen it:** a capture of the official app sending an incoming
call. If it sends category 1 and the watch takes it, something else in our
frame is wrong and this workaround is hiding it. If it does not send
category 1 at all, this is the right behaviour and not a workaround.

### The application froze too, and that one is ours alone

Sending to a watch that had stopped answering froze the whole UI. Every
blocking BlueZ call in the attach-and-write path runs on the UI thread -
`GetManagedObjects`, `StartNotify`, `StopNotify`, `AcquireWrite`, and one
`WriteValue` per 124-byte chunk - and D-Bus's default timeout is 25 seconds
*per call*. A hundred-kilobyte write is some eight hundred chunks, so the
worst case was most of an hour of frozen application.

They all carry `Bluez::kCallTimeoutMs` now. A healthy call answers in
milliseconds; the chunk loop gives up on the first failure, so a dead watch
costs one timeout rather than eight hundred. Making them asynchronous is
the real answer and a much larger change; this bounds the damage.

### "Write acquired", and the end of the MTU probe (2026-10-16)

Every write started coming back **"Write acquired"**: BlueZ had marked the
characteristic's write channel acquired and refused `WriteValue` for the
rest of the connection. Disconnecting and reconnecting the watch clears it;
nothing else does.

We did that to ourselves. `learnWriteChunkSize()` called `AcquireWrite` to
learn the real ATT MTU - 127, so 124-byte writes instead of the 20-byte
floor, which is the difference between seconds and minutes on a
hundred-kilobyte plugin. The comment there said the descriptor it hands
back closes as soon as the reply goes out of scope, "so asking costs
nothing", and `mdswirecodec.h` has carried "can AcquireWrite wedge BlueZ"
as an open question since the day it was written.

It can. A call that fails or times out is the likely mechanism: BlueZ
processes the acquisition and writes the descriptor into a reply nobody
reads, so nothing closes it. The watch froze several times today, which is
exactly the condition that produces a failed call.

So the probe is gone and the floor is the value again. It costs speed on a
large write and nothing on the rest, because ordinary use is reads and
small writes. Bringing it back needs either a way to release the channel -
BlueZ offers none on `GattCharacteristic1`, the fd closing is the release -
or a way to read the MTU that acquires nothing, which this BlueZ does not
have.

## The official app's own incoming call, captured on the S7 (2026-10-16)

Taken on the rooted S7 with the SIM moved over, the watch paired to the
official app, HCI snoop on from before the first connection: a full sync
and then one incoming call. Saved as
`btsnoop_s7_call_20261016.log` and `btsnoop_s7_sync_weather_20261016.log`
in the private fixtures.

**The official app sends category 1 and this watch takes it.** The alert
vibrated, showed "saapuva puhelu" with the number, stayed on screen after
the call was hung up and then became "Vastaamaton puhelu" by itself. So
category 1 is not what crashes the watch, and the earlier claim here that
no capture contained a call was wrong - one did, on an S24, and its
findings were already in this file.

What it actually sends, aligned against this project's own field order
(the frame's leading id and type belong to the request envelope, not to the
structure):

| | official | ours |
|---|---|---|
| len | 0x64 | 0x65 |
| tag, form | 0x14, 0x6a | 0x14, 0x6a |
| modify, category, count, flags | 0, **1**, 1, 2 | 0, 1, 1, 2 |
| date | present | present |
| prologue (bytes 11-14) | `01 3b 01 00` | `01 1f 01 21` |
| word at 28 | `39 00 00 04` | `00 00 00 01` |
| bytes 43-71 | 28 bytes of data | zeroes |
| appId | `com.android.phone` | ours |
| title | the number | the caller, or the number |
| message | a single space | the number, or "Incoming call" |
| labels | none | one |

So `form` **is** 0x6a here, which is what we send - the S24 capture's 0x00
was a different phone and the note in this file about that byte stands as
"not per device", now with a second value from the same model.

The three real differences are the prologue, the word at 28, and a block of
28 bytes we fill with zeroes. Their meaning is **not** established: the
block is not aligned floats and not text, and `notificationcodec.h` has
always described these as "optional metadata the older firmware does not
populate" - values taken from captures older than this firmware.

**The next experiment, and it is one experiment:** send category 1 with the
official frame's prologue, word and block replayed verbatim. If the watch
takes it, the crash was our constants and not the category, and the ring
can have its icon and heading back. If it freezes, the constants are not
it either and the category-0 workaround is the right place to stay. The
cost of being wrong is a watch that needs the charger and both buttons.

### The experiment: category 1 with the official app's own constants

Set up by building our frame for the same call the capture holds and
diffing it against the wire. With `raceCallProfile()` and no label, the two
are **102 bytes each and byte-identical up to +43** - every field the watch
can plausibly read now matches:

| | before | now |
|---|---|---|
| prologue | `01 1f 01 21` | `01 3b 01 00` |
| word at +24 | `00 00 00 00` | `00 39 00 00` |
| word at +28 | `01 00 00 00` | `04 00 00 00` |
| labels | one | none |
| length | 0x65 | 0x64, as the official frame |

The last one needed a change of its own: the pool was padded to a
four-byte boundary for the label array even when there was no label, which
made the structure one byte longer than the official app's for the same
strings. The padding is now only emitted when there is an array to align.

From +44 onward the two still differ, and deliberately: that region is
uninitialised memory in the official app's frame - its own label count
reads as 1.1 billion - so the watch does not read it for this form, and
imitating someone else's stale stack would be imitating noise.

**The watch took it.** Sent from the pairing page's notification test with
the category set to Incoming call: phone icon, "Saapuva puhelu", the name,
and the watch carried on working. Then with a real call, end to end - the
alert arrived, and it **disappeared by itself** when the call ended, which
is also the confirmation that dropping the ring's removal was right: the
watch clears a call alert without being asked, exactly as the official app
leaves it to.

So the answer, after a day of wrong ones: **the crash was our constants,
not the category.** Category 1 selects a firmware path that reads the
prologue and the words at +24 and +28; ours came from captures older than
this firmware, and that path read them. Every other category tolerates the
old values, which is why nothing else ever crashed.

### What the missed call says about those words

The same capture's missed call, measured the same way:

| | prologue | +24 | +28 | labels |
|---|---|---|---|---|
| ordinary notification (ours) | `01 1f 01 21` | 0 | 1 | one |
| official missed call, category 2 | `01 1f 01 22` | 0 | 1 | one |
| official incoming call, category 1 | `01 3b 01 00` | `00 39 00 00` | 4 | none |

So the prologue is **not** a per-device constant, which is what this file
used to assume: it varies by what the notification is. The official missed
call differs from our ordinary notification in the prologue's last byte
alone - 0x22 against 0x21 - and our category-2 notifications have been
arriving all day without trouble, so that byte is not load-bearing the way
the category-1 words are.

Nothing is changed for category 2 on the strength of one byte and no
symptom. It is written down because the next person to wonder what those
words are should start here.
