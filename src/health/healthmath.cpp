#include "healthmath.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Health {

bool parseOffsetMinutes(const std::string &iso, int *minutes)
{
    if (iso.empty())
        return false;
    if (iso.back() == 'Z') {
        *minutes = 0;
        return true;
    }
    // The zone is the last "+HH:MM" / "-HH:MM" / "+HHMM", after the time.
    const size_t t = iso.find('T');
    if (t == std::string::npos)
        return false;
    const size_t sign = iso.find_last_of("+-");
    if (sign == std::string::npos || sign < t)
        return false;
    int hh = 0, mm = 0;
    const std::string z = iso.substr(sign + 1);
    if (std::sscanf(z.c_str(), "%2d:%2d", &hh, &mm) != 2 && std::sscanf(z.c_str(), "%2d%2d", &hh, &mm) != 2)
        return false;
    const int total = hh * 60 + mm;
    *minutes = iso[sign] == '-' ? -total : total;
    return true;
}

// Days since 1970-01-01 -> civil date (Howard Hinnant's algorithm).
static void civilFromDays(int64_t z, int *y, unsigned *m, unsigned *d)
{
    z += 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = unsigned(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t yy = int64_t(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp < 10 ? mp + 3 : mp - 9;
    *y = int(yy + (*m <= 2));
}

std::string localDate(int64_t utcMs, int offsetMin)
{
    const int64_t local = utcMs + int64_t(offsetMin) * 60000;
    // Floor division, so an instant before 1970 still lands on its own day.
    int64_t days = local / 86400000;
    if (local % 86400000 < 0)
        --days;
    int y;
    unsigned m, d;
    civilFromDays(days, &y, &m, &d);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02u", y, m, d);
    return buf;
}

int bpmFromHz(double hz)
{
    if (hz <= 0)
        return -1;
    const int bpm = int(std::lround(hz * 60.0));
    return bpm >= 20 && bpm <= 220 ? bpm : -1;
}

namespace {
int stageType(const std::string &s)
{
    if (s == "DEEP") return 0;
    if (s == "LIGHT") return 1;
    if (s == "REM") return 2;
    if (s == "AWAKE") return 3;
    return -1;
}
int secs(double v) { return v > 0 ? int(std::lround(v)) : 0; }
}

std::vector<SleepDay> buildSleepDays(const std::vector<SleepEntry> &sleep, std::vector<StageEntry> stages)
{
    std::sort(stages.begin(), stages.end(),
              [](const StageEntry &a, const StageEntry &b) { return a.startMs < b.startMs; });

    std::map<std::string, SleepDay> byDate;
    std::map<std::string, int> napByDate;
    for (const SleepEntry &e : sleep) {
        if (e.duration <= 0)
            continue;
        if (e.isNap) {
            napByDate[localDate(e.startMs, e.offsetMin)] += secs(e.duration);
            continue;
        }
        SleepDay d;
        d.startMs = e.startMs;
        d.endMs = e.startMs + int64_t(std::llround(e.duration * 1000.0));
        d.offsetMin = e.offsetMin;
        d.date = localDate(d.endMs, e.offsetMin);
        d.deepSeconds = secs(e.deep);
        d.lightSeconds = secs(e.light);
        d.remSeconds = secs(e.rem);
        d.totalSeconds = d.deepSeconds + d.lightSeconds + d.remSeconds;
        d.awakeSeconds = std::max(0, secs(e.duration) - d.totalSeconds);
        d.avgHr = bpmFromHz(e.hrAvgHz);
        d.minHr = bpmFromHz(e.hrMinHz);
        d.restingHr = d.minHr;
        if (e.maxSpo2 > 0) {
            const int pct = int(std::lround(e.maxSpo2 * 100.0));
            if (pct >= 70 && pct <= 100)
                d.highestSpo2 = pct;
        }
        // The longer of two sleeps ending on the same date is the night.
        auto it = byDate.find(d.date);
        if (it == byDate.end() || it->second.totalSeconds < d.totalSeconds)
            byDate[d.date] = d;
    }

    std::vector<SleepDay> out;
    for (auto &kv : byDate) {
        SleepDay &d = kv.second;
        auto nap = napByDate.find(d.date);
        d.napSeconds = nap == napByDate.end() ? 0 : nap->second;
        for (const StageEntry &s : stages) {
            if (s.startMs < d.startMs)
                continue;
            if (s.startMs >= d.endMs)
                break;
            const int type = stageType(s.stage);
            if (type < 0 || s.duration <= 0)
                continue;
            StageOut o;
            o.type = type;
            o.startMs = s.startMs;
            o.seconds = secs(s.duration);
            o.endMs = s.startMs + int64_t(o.seconds) * 1000;
            if (type == 3)
                ++d.awakeCount;
            d.stages.push_back(o);
        }
        out.push_back(d);
    }
    std::sort(out.begin(), out.end(), [](const SleepDay &a, const SleepDay &b) { return a.date < b.date; });
    return out;
}

void StepDays::add(const std::string &iso, double steps)
{
    if (iso.size() < 10 || iso[4] != '-' || iso[7] != '-' || steps <= 0)
        return;
    m_days[iso.substr(0, 10)] += long(std::lround(steps));
}

} // namespace Health
