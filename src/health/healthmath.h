#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Turns the Suunto cloud's round-the-clock entries (the 247 API) into what
// Endurain's health records hold: one record per night, one per day. Qt-free,
// so a plain g++ test can check it (tests/test_healthmath.cpp).
//
// The facts it rests on, all from real captures (harbour-suuntosync,
// docs/workout-upload.md):
//   - a sleep entry's timestamp is the start of the night, in local time with
//     its offset ("2026-09-21T22:54:00.000+03:00"); `duration` is the whole
//     time in bed, `deep`+`light`+`rem` the time asleep, the rest awake;
//   - heart rates are in hertz (0.8333 is 50 bpm), SpO2 a fraction (0.99);
//   - sleep stages are separate entries (UTC start, a stage name, seconds);
//   - activity entries come every ten minutes with a step count.
namespace Health {

struct SleepEntry
{
    int64_t startMs = 0;      // UTC
    int offsetMin = 0;        // the local offset the entry carried
    double duration = 0;      // s, time in bed
    double deep = 0, light = 0, rem = 0; // s
    double hrAvgHz = -1, hrMinHz = -1;   // hertz, -1 = absent
    double maxSpo2 = -1;      // fraction, -1 = absent
    bool isNap = false;
};

struct StageEntry
{
    int64_t startMs = 0; // UTC
    std::string stage;   // "DEEP", "LIGHT", "REM", "AWAKE"
    double duration = 0; // s
};

struct StageOut
{
    int type = 0; // Endurain: 0 deep, 1 light, 2 rem, 3 awake
    int64_t startMs = 0, endMs = 0;
    int seconds = 0;
};

struct SleepDay
{
    std::string date; // the local calendar date the night ended on
    int64_t startMs = 0, endMs = 0; // UTC
    int offsetMin = 0;
    int totalSeconds = 0; // asleep: deep + light + rem
    int deepSeconds = 0, lightSeconds = 0, remSeconds = 0, awakeSeconds = 0;
    int napSeconds = 0;   // naps that started on that date
    int avgHr = -1, minHr = -1;   // bpm, -1 = absent or implausible
    int restingHr = -1;           // the night's lowest, the usual definition
    int highestSpo2 = -1;         // percent
    int awakeCount = 0;
    std::vector<StageOut> stages;
};

// "2026-09-21T22:54:00.000+03:00" -> 180. False if there is no offset
// ("Z" is 0).
bool parseOffsetMinutes(const std::string &iso, int *minutes);

// The calendar date ("2026-09-22") of a UTC instant in a zone `offsetMin`
// from UTC.
std::string localDate(int64_t utcMs, int offsetMin);

// Beats per minute from hertz, or -1 if it is not a plausible heart rate
// (Endurain accepts 20..220).
int bpmFromHz(double hz);

// One SleepDay per night, oldest first. Naps (isNap) are added to the
// nap time of the day they started on and never make a day of their own.
// Two long sleeps ending on one date keep the longer. Stages are the entries
// that start inside the night.
std::vector<SleepDay> buildSleepDays(const std::vector<SleepEntry> &sleep,
                                     std::vector<StageEntry> stages);

// Steps per local calendar date, summed over the ten-minute entries.
class StepDays
{
public:
    // `iso` is the entry's own timestamp, whose first ten characters are the
    // local date. Entries with no readable date are ignored.
    void add(const std::string &iso, double steps);
    const std::map<std::string, long> &days() const { return m_days; }

private:
    std::map<std::string, long> m_days;
};

} // namespace Health
