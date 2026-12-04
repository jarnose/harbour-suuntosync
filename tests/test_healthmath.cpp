// Qt-free tests for src/health/healthmath: the Suunto 247 entries as Endurain's
// sleep and step days. The numbers are from a real capture (a night starting
// 2026-09-21T22:54+03:00: deep 5610 s, light 15630 s, rem 6690 s, duration
// 27960 s, hr 0.8333 / 0.7667 Hz).

#include "../src/health/healthmath.h"
#include "../src/cloud/iso8601.h"
#include "check.h"

#include <string>

using namespace Health;

namespace {

SleepEntry night(const char *iso, double duration, double deep, double light, double rem, bool nap = false)
{
    SleepEntry e;
    int64_t ms = 0;
    Iso8601::parseToUnixMs(iso, &ms);
    parseOffsetMinutes(iso, &e.offsetMin);
    e.startMs = ms;
    e.duration = duration;
    e.deep = deep;
    e.light = light;
    e.rem = rem;
    e.hrAvgHz = 0.8333333;
    e.hrMinHz = 0.76666665;
    e.maxSpo2 = 0.99;
    e.isNap = nap;
    return e;
}

StageEntry stage(const char *iso, const char *name, double seconds)
{
    StageEntry s;
    Iso8601::parseToUnixMs(iso, &s.startMs);
    s.stage = name;
    s.duration = seconds;
    return s;
}

void testDates()
{
    int off = 99;
    CHECK(parseOffsetMinutes("2026-09-21T22:54:00.000+03:00", &off));
    CHECK_EQ(off, 180);
    CHECK(parseOffsetMinutes("2026-01-05T08:00:00.000-05:30", &off));
    CHECK_EQ(off, -330);
    CHECK(parseOffsetMinutes("2026-09-21T19:54:00.000Z", &off));
    CHECK_EQ(off, 0);
    CHECK(parseOffsetMinutes("2026-09-21T19:54:00+0200", &off));
    CHECK_EQ(off, 120);
    CHECK(!parseOffsetMinutes("2026-09-21", &off));
    CHECK(!parseOffsetMinutes("", &off));

    int64_t ms = 0;
    Iso8601::parseToUnixMs("2026-09-21T22:54:00.000+03:00", &ms);
    CHECK_EQ(localDate(ms, 180), std::string("2026-09-21"));
    CHECK_EQ(localDate(ms, 0), std::string("2026-09-21")); // 19:54 UTC
    CHECK_EQ(localDate(ms, 360), std::string("2026-09-22")); // 01:54 next day
    CHECK_EQ(localDate(0, 0), std::string("1970-01-01"));
    CHECK_EQ(localDate(-1, 0), std::string("1969-12-31"));
    CHECK_EQ(localDate(951782400000LL, 0), std::string("2000-02-29")); // a leap day
}

void testHeartRate()
{
    CHECK_EQ(bpmFromHz(0.8333333), 50);
    CHECK_EQ(bpmFromHz(0.76666665), 46);
    CHECK_EQ(bpmFromHz(0), -1);
    CHECK_EQ(bpmFromHz(-1), -1);
    CHECK_EQ(bpmFromHz(0.1), -1);  // 6 bpm: not a heart
    CHECK_EQ(bpmFromHz(9.0), -1);  // 540 bpm
}

void testNight()
{
    std::vector<SleepEntry> sleep = { night("2026-09-21T22:54:00.000+03:00", 27960, 5610, 15630, 6690) };
    std::vector<StageEntry> stages = {
        stage("2026-09-21T19:54:00.000+00:00", "LIGHT", 1200),
        stage("2026-09-21T20:14:00.000+00:00", "AWAKE", 30),
        stage("2026-09-21T20:14:30.000+00:00", "DEEP", 1200),
        stage("2026-09-21T18:00:00.000+00:00", "LIGHT", 600), // the evening before: not this night
        stage("2026-09-22T09:00:00.000+00:00", "REM", 600),   // after waking
        stage("2026-09-21T21:00:00.000+00:00", "NONSENSE", 60),
    };
    const std::vector<SleepDay> days = buildSleepDays(sleep, stages);
    CHECK_EQ(days.size(), size_t(1));
    const SleepDay &d = days[0];
    // The night ended 22:54 + 7 h 46 m = 06:40 on the 22nd.
    CHECK_EQ(d.date, std::string("2026-09-22"));
    CHECK_EQ(d.totalSeconds, 27930);
    CHECK_EQ(d.deepSeconds, 5610);
    CHECK_EQ(d.lightSeconds, 15630);
    CHECK_EQ(d.remSeconds, 6690);
    CHECK_EQ(d.awakeSeconds, 30);
    CHECK_EQ(d.avgHr, 50);
    CHECK_EQ(d.minHr, 46);
    CHECK_EQ(d.restingHr, 46);
    CHECK_EQ(d.highestSpo2, 99);
    CHECK_EQ(d.endMs - d.startMs, int64_t(27960000));
    CHECK_EQ(d.stages.size(), size_t(3));
    CHECK_EQ(d.stages[0].type, 1);
    CHECK_EQ(d.stages[1].type, 3);
    CHECK_EQ(d.stages[2].type, 0);
    CHECK_EQ(d.awakeCount, 1);
    CHECK_EQ(d.stages[0].endMs - d.stages[0].startMs, int64_t(1200000));
}

void testNapsAndDuplicates()
{
    std::vector<SleepEntry> sleep = {
        night("2026-09-21T22:54:00.000+03:00", 27960, 5610, 15630, 6690),
        night("2026-09-22T14:00:00.000+03:00", 1800, 0, 1800, 0, true), // a nap on the 22nd
        night("2026-09-23T23:00:00.000+03:00", 3600, 600, 2400, 600),    // a short sleep ending the 24th
        night("2026-09-24T01:00:00.000+03:00", 25200, 5000, 15000, 5000), // the longer one, also ending the 24th
    };
    const std::vector<SleepDay> days = buildSleepDays(sleep, {});
    CHECK_EQ(days.size(), size_t(2));
    CHECK_EQ(days[0].date, std::string("2026-09-22"));
    CHECK_EQ(days[0].napSeconds, 1800); // the nap started on the 22nd
    CHECK_EQ(days[1].date, std::string("2026-09-24"));
    CHECK_EQ(days[1].totalSeconds, 25000);
}

void testImplausible()
{
    SleepEntry e = night("2026-09-21T22:54:00.000+03:00", 28000, 5000, 15000, 6000);
    e.hrAvgHz = 9.0;
    e.hrMinHz = -1;
    e.maxSpo2 = 0.4;
    const std::vector<SleepDay> d = buildSleepDays({ e }, {});
    CHECK_EQ(d.size(), size_t(1));
    CHECK_EQ(d[0].avgHr, -1);
    CHECK_EQ(d[0].minHr, -1);
    CHECK_EQ(d[0].restingHr, -1);
    CHECK_EQ(d[0].highestSpo2, -1);
    // No duration, no night.
    SleepEntry none = night("2026-09-21T22:54:00.000+03:00", 0, 0, 0, 0);
    CHECK(buildSleepDays({ none }, {}).empty());
}

void testSteps()
{
    StepDays s;
    s.add("2026-09-22T21:30:00.000+03:00", 120);
    s.add("2026-09-22T21:20:00.000+03:00", 80.4);
    s.add("2026-09-23T00:10:00.000+03:00", 30);
    s.add("2026-09-22T21:10:00.000+03:00", 0);  // nothing
    s.add("garbage", 5);
    CHECK_EQ(s.days().size(), size_t(2));
    CHECK_EQ(s.days().at("2026-09-22"), 200L);
    CHECK_EQ(s.days().at("2026-09-23"), 30L);
}

} // namespace

int main()
{
    testDates();
    testHeartRate();
    testNight();
    testNapsAndDuplicates();
    testImplausible();
    testSteps();
    std::printf("%d passed, %d failed\n", Check::passes(), Check::failures());
    return Check::failures() ? 1 : 0;
}
