# Suunto Sync

A native Sailfish OS app (C++/QML, Silica) that talks to a Suunto watch
over Bluetooth LE and to the Suunto cloud over HTTPS — without the official
Android app in the loop.

## Installing

Unsigned RPMs for Sailfish OS 5.1.0.11, aarch64 and armv7hl, are attached
to every release:
**[latest release](https://github.com/jarnose/harbour-suuntosync/releases/latest)**.
Take aarch64 for any current device; armv7hl is for the older ones and is
built blind, since there is none here to test on.

**One package.** `harbour-suuntosync` is the application, and everything
below works from it alone.

Installing a local package needs **developer mode** (Settings → Developer
tools), because it goes through `devel-su`:

```
devel-su pkcon install-local -y harbour-suuntosync-1.7.1-1.aarch64.rpm
```

`pkcon` will say the package is untrusted. It is right: these are CI
builds signed by nobody, not Store packages. `-y` accepts that; leave it
off to be asked.

### Notifications need a service, and the app installs it

Forwarding the phone's own notifications to the watch needs a second
program that runs **outside** the Sailjail sandbox. That part cannot
change: seeing another application's notification means becoming a D-Bus
monitor, and the sandbox's proxy relays only the sandboxed application's
own traffic.

What changed is that it is no longer something to go and find. The
application carries that package inside itself and offers to install it:

> **Settings → Watch settings → Notifications → Install the service**

The phone's own installer asks you to confirm — the application does not
install anything itself, it writes the package out and asks the system to
open it, which is what keeps the application sandboxed. The phone has to
be allowing untrusted software for it to go through (Settings → Untrusted
software), because these builds are signed by nobody.

`suuntosync-notifyd` is still published alongside each release for anyone
who would rather install it from a terminal; it is the same package the
application carries. `docs/embedded-daemon-install.md` has the whole
mechanism, and the measurements behind it.

Two things before the app is useful:

- **Pair the watch in Settings → Bluetooth first.** The app connects to a
  watch the system has already bonded and deliberately runs no pairing
  agent of its own, so a watch that Sailfish has never paired will not
  appear.
- **A Suunto account** is needed for anything cloud-side — the workout
  list, health upload, SuuntoPlus. Reading workouts, sleep and settings
  off the watch, and writing GPS assist data to it, need no account at all.

### When a sync does not find something

The app writes what a sync did to the system journal, and on this device the
journal is volatile and keeps seconds, so it has to be **watched while the
sync runs**, not read afterwards:

```
ssh defaultuser@<phone> "journalctl _COMM=harbour-suuntos -f"
```

Start that, sync, and the lines that settle most questions are these:

| line | what it says |
|---|---|
| `logbook entries page N: … status S, after id I` | one page of the watch's workout list; 100 means more follow |
| `watch logbook: N entries: <ids>` | everything the watch listed; an id is the workout's start time as a Unix timestamp |
| `Synced X of the watch's Y workouts; Z were already here` | fetched, listed, and skipped as already stored |
| `Read from the watch: N nights, M recovery, K activity` | what the watch's health read returned; `-` is a step that never got that far |
| `sync chain: skipped … (reason)` | a step that was left out, and why |

Those two appear in the phone's own language, so on a Finnish phone they read
`Synkronoitiin …` and `Kellosta luettiin …`.

If a workout is on the watch's own screen and its start time is not among the
listed ids, the watch is not listing it. If it is listed and not stored, the
failure is on the line after it.

The `/Info` line is filtered for long unbroken runs of letters and digits,
which is where serial numbers and Bluetooth addresses live. That is a rule,
not a guarantee: read a log before posting it.

### A watch that keeps losing its pairing (Suunto 9 and other older models)

**What it looks like.** The watch is paired in the phone's Bluetooth settings
and works, and some hours later the app cannot reach it. The link comes up and
is dropped within a second, and a Bluetooth capture (`btmon`) shows
`Encryption Change … PIN or Key Missing (0x06)` followed by
`Disconnect … Authentication Failure (0x05)`. The phone still holds the pairing
key and the watch has thrown its copy away, so it no longer accepts the phone.
Pairing again works, for a while. The Suunto Race does not do this; the
Suunto 9 did, repeatedly, on the phone this was developed on.

**What seems to cause it, and how sure that is.** An Android phone gives the
watch its *identity resolving key* (IRK) while pairing. BlueZ on Sailfish does
not, because the kernel only offers an IRK when LE privacy is switched on, and
it is off. A watch that was never given one appears to keep the pairing
provisionally and drop it. The evidence is one watch (a Suunto 9, firmware
2.23.20) on two phones: paired with privacy on, the pairing survived **43
hours** of the watch being silent on a Sony Xperia XA2 (Sailfish 5.0), and
on a Jolla Phone (Sailfish 5.2) a pairing made the same way reconnected with
no new pairing after privacy had been switched off again. It is a promising
correlation, not a proof, and nothing is known about the Suunto 5 or the
9 Baro.

**Privacy is a pairing mode, not a setting to leave on.** It changes the
phone's Bluetooth address for *every* LE device. Anything paired without the
key — a heart-rate strap, the Suunto Race, an Oura ring, a bike computer —
then fails to reconnect with the very same `PIN or Key Missing`, until privacy
is switched off again. So: switch it on, pair the watch, switch it off. A Suunto
9 paired that way went on reconnecting, with no new pairing, after privacy was
off again, and the Race and the ring worked again immediately. What has **not**
been checked is whether that pairing then survives a whole night with privacy
off; if it does not, privacy has to stay on, which is a trade only worth making
if nothing else LE is paired to the phone.

**Why this is not in the app.** It edits `/etc/bluetooth/main.conf` and
restarts `bluetoothd`, which needs root, and a Store-eligible application
cannot ask for that. Two small scripts do it instead, in
[`tools/bluez-privacy/`](tools/bluez-privacy/). Whether the service package
should offer them as an opt-in helper is undecided.

**Doing it.** Developer mode and `devel-su`, as for installing. Everything
here is a change to the phone's system configuration: read the scripts first,
they are short.

1. Install the Bluetooth tools and find the adapter:

   ```
   devel-su zypper in bluez5-tools
   btmgmt info
   ```

   Note the number after `hci` (0 or 1 on the devices tried) and look at the
   `supported settings:` line. It must contain `privacy`; if it does not, this
   cannot work on that phone.

2. Copy `privacy-on.sh` and `privacy-off.sh` to the phone and turn privacy on,
   with the adapter number from step 1:

   ```
   devel-su sh privacy-on.sh 1
   ```

   It backs up `main.conf`, adds `Privacy = device` under `[General]`, writes an
   identity key, powers the adapter off and restarts `bluetoothd`. The last
   line has to say `Privacy is ON`. (The key file is there because `bluetoothd`
   wants to generate the key itself and needs the kernel's `AF_ALG` interface
   for it, which the Sailfish 5.0 and 5.2 kernels tried do not have. The
   journal then says `Failed to open crypto` and `Privacy = device` alone does
   nothing.)

3. In another terminal start a capture, then **forget the watch in the phone's
   Bluetooth settings *and* remove the phone on the watch**, and pair again:

   ```
   devel-su btmon -w /home/defaultuser/pair.btsnoop
   ```

   Stop it with Ctrl-C afterwards and check that the key was really offered:

   ```
   devel-su chown defaultuser /home/defaultuser/pair.btsnoop
   btmon -r /home/defaultuser/pair.btsnoop | grep -E "Pairing (Request|Response)|key distribution|Identity Information"
   ```

   `Initiator key distribution: EncKey IdKey Sign LinkKey` and an
   `Identity Information` line mean it was. Without privacy the list reads
   `EncKey Sign LinkKey`. **The capture contains the pairing keys in clear.**
   Read it yourself and post nothing but that `grep`'s output.

4. Switch privacy off again, unless nothing else LE is paired:

   ```
   devel-su sh privacy-off.sh 1
   ```

   It restores `main.conf` from the backup, removes the identity key and
   restarts `bluetoothd`. Leave the watch alone overnight and press its button
   in the morning: if the app connects with no pairing dialog, the pairing
   survived.

If pairing stalls at `Pairing Public Key` in the capture, the watch is not
answering the Secure Connections exchange. A forum report about a Garmin
watch got past it by forcing legacy pairing with `btmgmt --index 1 sc off`
(`sc on` restores it). That has not been tried with a Suunto, and the Suunto
9's pairing never stalled there.

**If you try it**, what is worth writing back (to an issue): the phone and
Sailfish version, the watch model and firmware, the output of `btmgmt info`
(the `current settings` and `supported settings` lines), the `grep` output from
step 3, how many hours the pairing then lasted with privacy off and on, and
whether any other Bluetooth device stopped working.

### Removing it again

**Two packages, so two removals** — even though only one was downloaded,
because installing the service really does install a second package. The
application uninstalls from its own icon in the app grid, the way any
application does. The service has no icon and never appears there, so it
goes from a terminal:

```
devel-su pkcon remove suuntosync-notifyd
```

That stops and disables the service first, so nothing is left running.

Either order works, and neither needs the other. The daemon used to
declare an RPM dependency on the application, which made removing the
application from the app grid fail with no explanation at all; it no
longer does. Left installed on its own the daemon keeps forwarding
notifications - the pairing it reads lives in the user's own data
directory - but nothing remains to configure it with.

**An uninstall does not delete your data**, and that surprises people who
expect a phone to behave the way Android does. RPM removes only the files
it installed: the binary, the icons, the service file. Everything the
application wrote while running belongs to the user, not to the package,
so the package manager has no record of it and leaves it alone - which is
why reinstalling finds every workout, the paired watch and the signed-in
account exactly as they were. It is also why an upgrade does not wipe
anything.

The other side of that is worth stating plainly: **removing the
application for privacy reasons removes no private data.** The workouts,
their GPS tracks, the sleep and recovery history, the Wi-Fi password and
the cloud session key all stay on the phone.

A deliberate clean-up, in this order:

1. In the app, **sign out** of the Suunto account (Settings → Accounts),
   and if a Wi-Fi network was saved for the watch, **"Forget the
   network"**. Both delete a secret from the Sailfish Secrets store, which
   is a separate daemon's storage that neither an uninstall nor the `rm`
   below can reach.
2. Remove the packages, as above.
3. Delete what is left:

```
rm -rf ~/.local/share/io.github.jarnose/suuntosync \
       ~/.cache/io.github.jarnose/suuntosync \
       ~/.config/io.github.jarnose/suuntosync \
       ~/.config/io.github.jarnose/suuntosync.conf
```

| what | where |
|---|---|
| workouts, routes, sample curves, sleep and recovery | `~/.local/share/io.github.jarnose/suuntosync/suuntosync.sqlite` |
| settings, which watch is paired | `~/.config/io.github.jarnose/suuntosync.conf` |
| map tiles, the daemon's log, and raw watch replies saved for diagnosis - a rendered sleep file, a workout's samples | `~/.cache/io.github.jarnose/suuntosync/` |
| cloud session key, Wi-Fi password | Sailfish Secrets, collection `SuuntoSyncSecrets` - step 1, not a file to delete |

The database is also the only copy of some workouts: the watch prunes its
own logbook, so a workout synced from it and then deleted here may exist
nowhere else. Worth copying off the phone first if that matters.

## What works

Confirmed on real hardware, not just in tests:

- **Fitness, fatigue and form.** CTL, ATL and TSB — what Suunto's app calls
  Progress — on the main page, from the cloud's own per-workout stress
  scores through the standard 42- and 7-day exponential averages. Checked
  against the official app on the same account: 15, 5 and +9 both ways, and
  again as 17, 12 and +4 a few workouts later. The second check is the
  stronger one — the figures tracked a real change rather than matching
  once, which is what says the 42- and 7-day time constants are right and
  not just the level.
  Nothing here invents a training load from duration or heart rate; a figure
  that looked like Suunto's and was not would be worse than none. Only the
  cloud scores a workout, so an upload now reads itself back - the cloud
  scores it immediately, measured - and the page says how many workouts are
  newer than the figures when something has not been scored yet. Without
  that, three workouts read off the watch left these numbers eight days
  behind in silence.

  Computing them here rather than asking for them is not a shortcut: a
  capture of the official app with every screen opened shows it fetching no
  fitness, fatigue or form figure at all. The cloud sends the home screen's
  widget *layout* and no data for it, so the numbers are the device's own
  arithmetic over the per-workout stress scores — in both apps.
- **This month at a glance.** The main page leads with how long and how
  often, the way Suunto's own app does. Deduplicated: the same outing can be
  in the database twice, once from the watch and once from the cloud, and a
  monthly total that reads double is worse than none — so starts within
  ninety seconds of each other count as one workout, and the rule has its
  own Qt-free test.
- **Personal records**, per activity, all-time and this year, from an
  endpoint the official app uses and a capture found. Every unit on that
  page is measured rather than assumed: the durations and distances by
  arithmetic that works out only one way, and the three speed records by
  joining each one to the workout it was set in and comparing against that
  workout's own distance over its time — which is how `FastestPace`
  turned out to be a speed in metres per second despite its name. The one
  type left showing a bare number is average power, because there is no
  power meter here to check it against.
- **A base map under the GPS track**, off by default, from OpenFreeMap.
  Sailfish has no QtLocation QML module, so there is no `Map` element and no
  geoservices plugin: the tiles are fetched, decoded and painted here. The
  source matters as much as the code — OpenFreeMap needs no API key, sets
  no request limit and permits commercial use, which is what lets it be the
  default in a public repository where every raster provider's key could not
  be. Its tiles are vector, so this project has a Mapbox Vector Tile decoder:
  Qt-free, 46 assertions, golden-vector tested against a real tile whose
  expected contents were read out by an independent script first. Settings
  takes any TileJSON address or `{z}/{x}/{y}` template; the attribution its
  terms require is drawn on the map. Tapping the track hands the area to Pure
  Maps, which is the one map application here with a registered URI handler -
  it takes a single coordinate, so it shows the place and not the outing. See
  `docs/base-map.md`.
- **One sync action, which depends on what is reachable.** With a watch and
  an account it reads both, in both directions — the watch's workouts and
  health data, the cloud's, and anything this phone has not sent up yet.
  With only one of the two it offers that side alone. Health data is
  included either way, which it was not when the pull-down had two entries
  that each did half the job and both reported themselves as "Syncing…".
- **A sync when the watch connects**, off by default, because a sync is
  minutes of radio time and the watch coming into range is not always a
  reason to start one. It syncs the workouts and not the health data: that
  is the longer of the two and the health page has its own action, so a
  switch that says "a sync" does not quietly mean two.
- **A cover that shows one thing, chosen.** The latest workout, lifetime
  totals, fitness/fatigue/form, last night's sleep, or nothing — because
  there is no one right answer: somebody training for a distance wants the
  totals, somebody tracking recovery wants last night, and somebody who
  only uses the app to sync wants neither. Today's steps are a separate
  switch, drawn under whichever of those is chosen, because the day's steps
  and last night's sleep are not alternatives.

  **What its one button does is a setting too**: workouts from the watch,
  health data from the watch, either of those up to the cloud, or
  everything in both directions. "Everything" is a queue — the two watch
  steps each take the Bluetooth link for themselves — and a step with
  nothing to do, or no watch, or no account, is skipped rather than
  reported.
- **Workouts from the watch over BLE.** Lists the watch's logbook, fetches
  each entry, and decodes it: route, heart rate, altitude, cadence, laps,
  per-sample charts and the watch's own summary totals. Only the entries
  that are not already stored: a workout's payload does not change once
  the watch has recorded it, and re-fetching a full logbook kept the BLE
  link busy for minutes, which is long enough for it to drop. If it does
  drop, the sync stops there and says how many it did not reach, rather
  than failing the rest of the list one by one against a dead link.

  **The logbook comes in pages of eighteen**, oldest first, and a watch
  holding more says so with a status of 100 — "call again". Until 1.6.3
  the app read one page and stopped, so a watch with more than eighteen
  workouts never delivered its newest ones, which is exactly the rides
  anyone goes looking for. Asking for the next page took a capture of the
  official app rather than a guess: four guesses at the cursor were refused
  first. It is one parameter, the last id already seen.

  **And a watch refuses after fifteen workouts in one sync** unless each
  fetch lets go of the previous one's handle, which the official app does
  and this app did not until 1.6.4. It looked like the newest workouts
  failing, in a block, on every model: a Suunto 5 stored fifteen of seventy-
  one, an Ibiza fifteen of eighteen. Confirmed on a Race by emptying twenty
  stored payloads and syncing twice: 15 of 20 before, 20 of 20 after, the
  refilled data byte-identical. Not yet seen on a Suunto 5.
- **Two watch models, a Suunto Race and a Suunto 9 Baro.** SBEM chunk ids
  are per model — a Race carries GPS in chunk 0x0c and heart rate in 0x12,
  a 9 Baro in 0x0d and 0x15 — so the field table is read off whichever
  watch is connected (`/Logbook/byId/<id>/Descriptors`) rather than
  compiled in. See `docs/sbem-chunk-map.md`.
- **Two watches at once.** Both are remembered and switched in Watch settings,
  which matters because they decode
  differently: each one's field table is kept per address, so switching back
  does not mean fetching it again. The daemon follows the switch, and
  Watch settings can forget a watch outright.
- **Accounts, and what "Sync everything" reaches.** Settings has two pages
  under it: *Accounts* and *Watch settings*. Accounts holds the Suunto sign-in
  and an Endurain server sign-in (PKCE, as Endurain's own mobile app does it,
  against the **0.21** API: the PKCE challenge is a form field of the login,
  the refresh token travels in a JSON body, tokens are collected at
  `/auth/sessions/{id}/tokens`, and a 0.20 server will not accept any of it). Each account has two switches, one for
  **workouts** and one for **health data**: with a switch on, "Sync
  everything" and the cover button send that kind of data to that account,
  and every watch sync (workouts) or health sync (health data) sends what is
  new; with it off nothing of that kind is sent there unless you send it.
  Reading from the Suunto cloud is not sending and is not affected. (The
  Suunto health switch starts out following the workouts switch, because
  health data used to follow it.) Endurain gets each watch workout as a FIT
  file, written from the stored recording (the same file the workout page's
  FIT export writes), under an idempotency key, and a workout is marked sent
  only when the server's import job says it completed. Switching workouts on
  does **not** send the history: what is on the phone at that moment is held
  back, and one button sends it deliberately. Health data goes to Endurain's
  sleep and steps records (`POST /health/sleep`, `/health/steps`), built from
  the phone's own store the way harbour-endurain builds them from the Suunto
  cloud: one record per night (stages, time in each, heart rate, SpO2, naps)
  and one per day (steps). Endurain files a record by its date, so there is
  no ledger: the server is asked what it holds, a night or day that is new is
  posted and one that differs is changed with a PATCH under its version
  (0.21 answers a second POST for a date with 409). The
  automatic path covers the last 14 days; a button sends everything stored.
  Recovery balance, stress and HRV have no place in Endurain and are not
  sent. The sign-in and the 0.21 request shapes were checked against a live
  0.21.2 server with made-up credentials; a full sign-in and a write are
  not verified from this app yet.
- **Workouts from the Suunto cloud**, with route, training metrics, sample
  data and laps — automatic and manual ones, which the cloud keeps as two
  parallel partitions of the same workout rather than one sequence, so they
  are shown grouped rather than interleaved: three auto-laps and three
  manual ones of the same 2830 m walk are not six laps. Each lap carries
  what the cloud states for it — average speed, average heart rate, ascent
  and energy — and a watch-read lap carries the two of those its samples
  can give. Which mean the cloud uses was settled by computing both ways
  over its own 2664 one-second samples: the plain one, to within 0.1 bpm.
  A cloud workout also gets the analysis the official app shows for it:
  VO2max, fitness age, EPOC, peak training effect, recovery time, and the
  heart-rate and power zones with time spent in each. The zone boundaries come
  from the server rather than being derived from a configured maximum —
  0/131/146/161/176 against a maximum of 192 is not an even division of
  anything, so computing them would have been wrong. It is a second
  endpoint, found by capture: the official app POSTs the list of extension
  types it wants to `/v1/workout/extensions/{key}`.
  Incremental: a routine sync asks only for what has reached the cloud
  since the last one, carrying the server's own cursor rather than this
  phone's clock. What the cloud's `since` compares against was measured
  rather than guessed, in two steps — a capture of the official app
  showed it is a server-side time and not the recording time, and then
  editing a three-month-old workout and syncing showed which one: the
  last-modified time. So an ordinary sync brings back edits as well as new
  workouts, and the full re-fetch in Accounts is for a local copy that is
  damaged rather than merely stale.
- **Uploading a watch-recorded workout to the cloud.** The watch's SBEM
  payload is converted to the JSON the cloud expects, zipped and posted. A
  workout recorded on the watch shows up in the official app afterwards.
  The workout list marks which watch-recorded workouts the cloud has
  taken, and which are still waiting. One the cloud has not taken can be
  deleted from the workout's own pull-down menu — behind a remorse timer,
  because the watch prunes its own logbook and the phone's copy can be the
  only one left.
- **GPS assist data to the watch**, which is what makes it find satellites
  in seconds. Watch settings has an "Update GPS data" button: it asks the watch
  which of four formats it wants, downloads that one and writes it across
  in 453-byte chunks. Confirmed on both watches: each one's ephemeris date
  moved to the current day. So the WiFi handshake the official app uses
  for a Race, and the credential it needs, are not required at all. The
  watch validates the data on its own time — seconds on a Race, minutes on
  a 9 Baro — so the date is polled rather than read once. **Needs no
  Suunto account**: the assist-data endpoints take no credential.
  Two switches next to it, "Update GPS data daily" and "Update the weather
  daily", make the first watch sync of each local day do both without being
  asked (the weather one needs a Suunto account and the watch's own WiFi). Only
  a success counts as done for the day, so a failed attempt is retried by the
  next sync; the day is remembered per watch.
- **Phone notifications on the watch.** A text message arriving on the phone
  appears on the watch, with the app closed and nothing to press — and
  disappears from the watch when it is dismissed on the phone. Missed calls,
  voicemail, email, calendar alerts and messages all have their ANCS category
  mapped and tested; a text message is the one that has been watched
  arriving, on both watch models.

  A ringing call shows **the caller's name** when the phone's address book
  has one, and its number when it does not — under a heading the watch
  writes itself, in its own language, from the ANCS category alone. That needed a privilege rather than a
  protocol: the address book is group-`privileged` and the daemon is not, so
  its binary is installed setgid `privileged` — which is what
  `harbour-amazfish` does, for the same reason. The trade is stated in
  `docs/notifications.md` rather than glossed: the daemon already reads every
  notification on the bus with its full content, so a list of names is not a
  meaningful increase in what it could learn.

  **A ringing call, too, and it needed a second source.** An incoming call
  never reaches the notification server on Sailfish — a capture of one
  shows ten seconds of ringing with no notification in it, and the first one
  arriving after the call was already missed. So the daemon also watches
  `org.nemomobile.voicecall`, which is where the ringing actually happens, and
  clears the ring when the call is answered, rejected or missed. The missed
  call then arrives as its own notification, which is the right division: the
  ring is transient and the miss is a record.

  The payload is composed, not replayed: the encoder is derived from four
  captures and from the official Android app's own code, so the category,
  the notification id and the structure's lengths are all computed — and all
  four captured requests are reproduced byte for byte in
  `tests/test_notificationcodec.cpp`.

  Observing other applications' notifications needs a D-Bus monitor
  connection, which the Sailjail proxy will not relay, so this half lives
  in **`suuntosync-notifyd`, a separate optional package** outside the
  sandbox — and the app itself stays sandboxed and Store-eligible. Only one
  process may hold a Whiteboard session at a time, so the two arbitrate with
  a file lock — a D-Bus name would have been tidier, and a sandboxed app may
  own only its own, with nothing under it. The daemon runs as a systemd user
  service that the package installs and starts.

  **A notification arrives while the app is open.** It did not use to: the
  application attached to the watch when it connected and held the session
  until it quit, so having it open — including sitting in the background,
  which on this platform is most of the time — kept the watch away from the
  daemon. The session is taken per operation now and let go as soon as the
  last holder of it goes away, which costs 537 ms for the first attach after
  launch and 91–105 ms for every one after that, measured on the device. Only
  a transfer blocks a notification now, and that wait is seconds, because
  Whiteboard is strictly one request at a time and nothing can change that.

  The app logs both when it takes the watch and how long it held it, beside
  the daemon's own log. That is not decoration: the one bug this design has
  had so far was a session held in a member variable that nothing was
  obliged to release, so opening the settings page took the watch for the
  rest of the run — and working that out took the daemon's log, the app's
  log, the lock file and the age of the app's own process, when the hold
  time alone would have said it. An operation is hundreds of milliseconds.

  **Both watch models take one.** Their requests differ by exactly five
  constants, which are per-firmware metadata rather than protocol — the same
  kind of difference as the SBEM descriptor ids — and both sets were
  captured. A watch model nobody has captured is refused rather than sent a
  guess. See `docs/notifications.md`.

- **The watch's own settings, read and written.** Settings has a switch for
  `/Settings/Ble/AncsEnabled`, which is the watch-side gate a notification
  PUT is refused by, and the daemon binary doubles as a command-line probe:

  ```
  suuntosync-notifyd --read /Settings/Ble/AncsEnabled
  suuntosync-notifyd --write-enum /Settings/Ble/AncsEnabled 1
  ```

  It exists because questions about the watch otherwise need somebody to tap
  something, and three rounds of that was two too many.

- **Sleep, recovery and daily activity.** Read from the cloud, and read
  *directly off the watch* — which matters, because a night that the watch
  has recorded but never uploaded is invisible to every other client.
  Watch-sourced entries can be pushed up to the cloud too. Daily activity
  is ten-minute buckets of steps, energy and heart rate: a day read off the
  watch summed to the same 1553 steps and 98 kcal the watch itself showed,
  and every field was cross-checked against the cloud's own entries for the
  same buckets.

  The page shows **thirty days of it**: a chart of any two of calories,
  steps, sleep duration and sleep quality — each series on its own scale,
  because none of the four share a unit — and under it one row per day
  carrying both halves, the day's steps and calories with that night's
  sleep beneath them. A day with no samples breaks the line rather than
  being drawn as a day of no steps.

- **SuuntoPlus apps, watch faces and guides** — browsed, added to the
  account's library, installed on the watch and removed again, with no
  Android app anywhere in it. The library page groups the three kinds under
  their own headings and says which ones the watch has.

  Where "the watch has it" comes from is the part that cost a long evening.
  The watch's own `/Plugin/List` resource reports less than is installed —
  fifteen names where the directory held seventeen files, the official
  app's own pushes missing from it — so the answer is read from the
  plugin *directory* instead. Each kind is named differently in there: an
  app is `<pluginId>.fea`, a watch face `<id>.wfa` and a guide `<id>.gui`,
  and all three were confirmed by deleting one and installing it again
  rather than by reading a success code.

  Guides needed a second listing: the cloud never answers a `sequence`
  from the apps-and-faces endpoint, so a guide sitting on this watch was
  invisible in the app until that was found.

  The **store** is one request. It answers fourteen categories and, in the
  same reply, the full record of 230 items — pictures and descriptions
  included — so browsing costs nothing after the first fetch and the
  per-item endpoint is not used at all. A watch face's preview is a render
  of that face *on this watch*: the image url carries the variant the watch
  reported about itself. Adding an item puts it in the library and
  installing it is a separate step, which is the division the official app
  makes too.

  One trap is worth naming because a tidy-looking fix would break it: the
  store calls a watch face a `sportsapp` and the library calls the same
  thing a `watchface`. The type is carried verbatim and never mapped. See
  `docs/suuntoplus-and-watchfaces.md`.

- **Workouts from a file, and out to one.** A FIT activity file can be
  imported as a workout of its own — route, charts, and the laps the file
  states — and uploaded to the Suunto cloud beside everything else. The
  decoder is shared with [harbour-edgesync](https://github.com/jarnose/harbour-edgesync),
  which downloads a Garmin Edge's rides over BLE and writes them out as FIT;
  a Garmin Connect or Strava export is the same format.

  The cloud accepted a ride whose `Source` is `garmin-<serial>` and gave it
  a key, which answers the one question that could not be answered without
  trying: it does not have to be a Suunto serial. An imported workout says
  what recorded it rather than borrowing the paired watch's name for a ride
  the watch never saw.

  Exporting goes the other way for all three kinds of workout: an import
  writes back the file it came from, a **watch** workout is written as FIT
  by this project's own encoder, and a cloud workout is fetched as the
  cloud's own export — through an endpoint that is not among the 266 in the
  official app and answers anyway. The SML zip can be exported too, and it
  is byte for byte what an upload would send, so a refused upload can be
  read without a capture.

  The encoder is checked three ways: a round trip through this project's
  decoder, a replay of five real files that came back identical, and — the
  one that counts, because the first two read the file back with the same
  code that wrote it — a watch workout exported here, sent to Garmin, and
  displaying correctly on connect.garmin.com.

- **The watch's own WiFi: weather and offline maps.** A Race downloads its
  forecast, its GPS predictions and its map tiles itself, over its own WiFi
  — none of it crosses the Bluetooth link. The phone's whole part is three
  settings and a nudge, and that is what this does.

  The network goes in from the settings page (the passphrase into the
  Secrets vault beside the account's own), and the watch is given two cloud
  settings: the API address, and **a credential of its own**, which `GET
  userlogin` mints against an `x-totp` header — sixteen characters, written
  as `WatchUserKey …`. The maps page then puts regions in the account's map
  library and tells the watch the library changed.

  **The weather is the watch's own errand, on the watch's own clock.** The
  router's resolver caught it asking for `weather.sports-tracker.com` at
  **04:34**, the morning after the credential was written from here, and
  its weather app showed a forecast. Nothing the phone sends triggers that
  fetch — not this app, and not the official one either: two captures, one
  with the watch's WiFi off and one with it on, show no weather pushed over
  Bluetooth at all. So the credential is the whole of the phone's part, and
  that is what this writes. `/Weather/Sync` is in there too, because the
  official app subscribes to it at the same point, but it is a
  subscription and not a command — see `docs/watch-push-resources.md`,
  which also records that the watch's own "Synk." date never moves and is
  vestigial on both sides.

  A map region added here reached the watch: the
  watch asks you to accept the download on its own screen, shows the
  progress there, and `/MapsDownload/NumberOfAreas` then counts exactly
  the regions the cloud calls `FINISHED` — two numbers that agree without
  being read from each other.

  The map list carries every region the catalogue offers, grouped as the
  cloud groups them, with a search field because that list is every country
  in the world.

  See `docs/wifi-and-offline-maps.md`, which also has the parts that are
  still unread: the watch's structure replies for the saved networks and
  the connection status.

## What doesn't, yet

- **The watch's media controls.** Both watches ask the *phone* for
  `/Media/Player/State`, `/Media/Player/Control` and `/Media/Track/Info`
  at the start of every connection. Nothing here answers them. It is the
  one direction of the protocol that has never been implemented, in either
  app.
- **The MediaTek EPO assist-data format**, which neither watch here asks
  for.
- **Saving a WiFi network into the watch's own slots.** The watch is told
  to join a network and does; storing one in `/Settings/Wifi/AccessPoints`
  is a six-field structure write, and writing structures needs the
  metadata walk this project has only read about. A network added from the
  official app, or typed on the watch, is what the maps and the weather
  use here.
- **Weather on a 9 Baro.** A Race fetches its own forecast over WiFi and
  this app can tell it to; a 9 Baro has no WiFi and no weather at all, and
  no mechanism exists to give it one over BLE.
- **Raster map tiles.** The base map draws vector tiles; an address that
  serves images is detected and says so rather than drawing a blank. It is
  the easier of the two renderers, and what it would buy is a source like
  Finland's national survey maps, which are raster and need a free key.
- **Map labels.** No place names are drawn under the track. The data is
  there — the `place` layer carries names as attributes, so no glyph
  fonts would be needed — but a name every few hundred metres may be
  clutter rather than information, and that is a judgement to make while
  looking at one.

## How it was built

Nothing here came from a published specification, because there isn't one.
The protocol was reconstructed from Bluetooth HCI snoop logs, HTTPS
captures of the official app, and decompiling `libmds.so` and the app's own
dex. `docs/` carries the results:

| document | what it covers |
|---|---|
| `logbook-data-format.md` | the BLE Whiteboard protocol, SBEM containers, the `/Data`, `/Entries` and `/Summary` transports |
| `sbem-chunk-map.md` | the watch's own descriptor table, read out of the device — and why it is per watch model |
| `workout-upload.md` | the cloud's multipart upload, and the health API |
| `watch-push-resources.md` | sleep and activity timeline files, GPS ephemeris, weather |
| `notifications.md` | the ANCS-over-Whiteboard payload, the encoder, and the daemon that feeds it |
| `suuntoplus-and-watchfaces.md` | installing apps, watch faces and guides over BLE, and the store behind them |
| `sml-schema-descriptors.md` | the field schema the watch hands out about itself |
| `activity-types.md` | both activity-id vocabularies, the watch's and the cloud's |
| `base-map.md` | why a base map needs a vector-tile decoder on Sailfish, and the one tile source that can be a default |
| `secrets-vault.md` | the session key's vault, and why a lipstick crash breaks authentication device-wide until reboot |

Three habits run through the whole thing and are worth stating, because
they caught real bugs:

**Decoders are Qt-free and tested against golden vectors.** Anything that
parses bytes lives in plain C++ with STL only, so it compiles and runs with
`g++` on a desktop. Expected values come from an independent source
wherever possible — the Suunto cloud's own figures for the same workout,
Python's `datetime` for epoch conversions, a format's published example —
rather than from this code's own output.

**Captured bytes beat inference.** Several times a plausible reading of the
protocol turned out to be wrong and only a real capture settled it: the
sleep resource path that does not exist on the wire, a parameter prefix
that looked like a length and was a type code, an upload that failed four
times for four unrelated reasons, and a daily-activity resource written off
as "a different structure" when the reply had simply been empty.

The clearest case is the most recent. A 9 Baro refused a notification with
status 400, and three plausible explanations — Do Not Disturb, the watch's
ANCS setting, and an older "legacy" notification path that genuinely exists
in the firmware library — were all eliminated by measuring rather than
reasoning. Twenty minutes of capture then showed the real answer: the layout
is identical and five constants differ. The commit messages record which
guesses were wrong, deliberately.

**What is confirmed on hardware is said so, and what is not is not.** Two
watches exist here, so "identical on both" is written down as a measurement
of those two rather than promoted to a property of the format.

## Building

Sailfish SDK, CMake. Beyond Qt5 and sailfishapp the app needs `zlib`, and
the daemon needs `dbus-1` as well — QtDBus cannot monitor another
application's traffic, so that half talks to libdbus directly.

The notification daemon is a second package out of the same tree, and its
SPEC file is in `daemon/` rather than `rpm/` because sfdk refuses to
build when it finds two of them there:

```
sfdk -c target=SailfishOS-5.1.0.11-aarch64 build
sfdk -c target=SailfishOS-5.1.0.11-aarch64 -c specfile=daemon/suuntosync-notifyd.spec build
```

`sfdk` lives in `~/SailfishOS/bin/` and is not on `PATH`, and it refuses to
build without being told the target — the first line is the application,
the second the daemon.

GitHub Actions builds unsigned RPMs of **both packages** for 5.1.0.11 on
every push, aarch64 and armv7hl, and attaches all four to a release on a
`v*` tag. The daemon needs a different SPEC file than the one `mb2` would
pick, and the build action takes no option for that — so that step drives
the same container directly and swaps the SPEC inside its own throwaway
copy, which leaves the checkout alone and keeps the daemon's SPEC out of
`rpm/` where sfdk and Qt Creator need it not to be. They are CI
builds, not Store packages: `pkcon install-local` will say the package is
untrusted, and it is right.

The daemon keeps its own log at
`~/.cache/io.github.jarnose/suuntosync/suuntosync-notifyd.log`. That is not
a preference: journald on this device runs with `Storage=volatile` and
enough log traffic that its window is seconds wide, so there is nowhere else
for a background process to leave a trail.

It records *that* a notification or call arrived and how large it was, not
its text or the caller's number; `--log-content` turns the text on for
debugging. The file is readable by its owner only. If you ran an older
version, delete the old `suuntosync-notifyd.log` and `.log.1`: they contain
the text of your messages.

Most golden-vector tests need fixtures that are **not** in this repository —
they are real captures containing GPS tracks and sleep data. See
`tests/README.md`. CI runs the seventeen suites that need none; the rest run on the
machine the captures live on. The newer ones are written to be in the first
group where they can be: the vector-tile suite builds a tile byte by byte and
inlines it as hex, so its exact checks run everywhere and only its feature
counts need the real tile.

## Licence

MIT. Vendored: [heatshrink](https://github.com/atomicobject/heatshrink)
(ISC, unmodified, in `src/ble/heatshrink/`).

Not affiliated with or endorsed by Suunto or Sports Tracker.
