#include "endurainhealth.h"

#include "endurainclient.h"
#include "iso8601.h"
#include "../health/healthstore.h"

#include <QDate>
#include <QDebug>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>
#include <QUrlQuery>

namespace {
constexpr int kGapMs = 700;      // Endurain allows 120 requests a minute
constexpr int kPageSize = 200;
constexpr int kMaxAttempts = 3;
constexpr int kMaxWaits = 15;
// Ten-minute activity entries come to about 13 000 rows in 90 days: a piece
// small enough to parse between two turns of the event loop.
constexpr qint64 kStepChunkMs = 90LL * 24 * 3600 * 1000;

bool isTransient(int status)
{
    return status == 0 || status == 408 || status == 409 || status >= 500;
}

// "2026-09-22T06:40:00" for a UTC instant seen from an offset, with no zone:
// what Endurain's naive date-time columns take.
QString naive(int64_t utcMs, int offsetMin)
{
    return QString::fromStdString(Iso8601::formatLocal(utcMs, offsetMin).substr(0, 19));
}

// The same with a "Z": 0.21 refuses an instant that carries no offset
// (the *_gmt fields), and takes the *_local ones as wall-clock readings.
QString utc(int64_t utcMs) { return naive(utcMs, 0) + QLatin1Char('Z'); }

QString stageName(int type)
{
    // The numbers are Garmin's activity levels, which 0.20 took; 0.21 takes
    // the names.
    switch (type) {
    case 0: return QStringLiteral("deep");
    case 1: return QStringLiteral("light");
    case 2: return QStringLiteral("rem");
    default: return QStringLiteral("awake");
    }
}

QString date(const std::string &d) { return QString::fromStdString(d); }

// The phone's own zone at that instant. The store keeps instants, not the
// offset the entry was stamped with, so a night is placed by where the phone
// is; across a time-zone change this is an hour or two off, which moves a
// night's date only if it ended close to midnight.
int offsetMinutesAt(qint64 ms)
{
    return QDateTime::fromMSecsSinceEpoch(ms).offsetFromUtc() / 60;
}
}

EndurainHealthSender::EndurainHealthSender(EndurainClient *client, HealthStore *store,
                                           QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_store(store)
{
}

void EndurainHealthSender::finish(const QString &stopped)
{
    m_running = false;
    m_sleepDays.clear();
    m_steps = Health::StepDays();
    m_haveSleep.clear();
    m_haveSteps.clear();
    m_jobs.clear();
    emit finished(m_done, m_failed, stopped, m_firstProblem);
}

void EndurainHealthSender::start(int days)
{
    if (m_running)
        return;
    m_running = true;
    m_days = days;
    m_sleepDays.clear();
    m_steps = Health::StepDays();
    m_haveSleep.clear();
    m_haveSteps.clear();
    m_jobs.clear();
    m_done = m_failed = m_waits = 0;
    m_firstProblem.clear();
    m_firstDate = days > 0
            ? QDate::currentDate().addDays(-(days - 1)).toString(Qt::ISODate) : QString();
    readSleep();
}

// --- reading the phone's store ------------------------------------------------

void EndurainHealthSender::readSleep()
{
    // A night that ends on the first day started the evening before, so the
    // window opens a day earlier than the first date.
    const qint64 since = m_days == 0 ? 0
            : QDateTime(QDate::currentDate().addDays(-m_days), QTime(0, 0)).toMSecsSinceEpoch();

    std::vector<Health::SleepEntry> sleep;
    std::vector<Health::StageEntry> stages;
    for (const HealthEntry &e : m_store->loadSince(QStringLiteral("sleep"), since, nullptr)) {
        const QJsonObject d = QJsonDocument::fromJson(e.data).object();
        Health::SleepEntry s;
        s.startMs = e.timestamp;
        s.offsetMin = offsetMinutesAt(e.timestamp);
        s.duration = d.value(QStringLiteral("duration")).toDouble();
        s.deep = d.value(QStringLiteral("deepSleepDuration")).toDouble();
        s.light = d.value(QStringLiteral("lightSleepDuration")).toDouble();
        s.rem = d.value(QStringLiteral("remSleepDuration")).toDouble();
        s.hrAvgHz = d.value(QStringLiteral("hrAvg")).toDouble(-1);
        s.hrMinHz = d.value(QStringLiteral("hrMin")).toDouble(-1);
        s.maxSpo2 = d.value(QStringLiteral("maxSpo2")).toDouble(-1);
        s.isNap = d.value(QStringLiteral("isNap")).toBool();
        sleep.push_back(s);
    }
    for (const HealthEntry &e : m_store->loadSince(QStringLiteral("sleepstages"), since, nullptr)) {
        const QJsonObject d = QJsonDocument::fromJson(e.data).object();
        Health::StageEntry s;
        s.startMs = e.timestamp;
        s.stage = d.value(QStringLiteral("stage")).toString().toStdString();
        s.duration = d.value(QStringLiteral("duration")).toDouble();
        stages.push_back(s);
    }
    m_sleepDays = Health::buildSleepDays(sleep, stages);
    if (!m_firstDate.isEmpty()) {
        const std::string first = m_firstDate.toStdString();
        std::vector<Health::SleepDay> kept;
        for (const Health::SleepDay &d : m_sleepDays) {
            if (d.date >= first)
                kept.push_back(d);
        }
        m_sleepDays.swap(kept);
    }

    qint64 from = 0;
    if (m_days > 0) {
        from = QDateTime(QDate::currentDate().addDays(-(m_days - 1)), QTime(0, 0))
                       .toMSecsSinceEpoch();
    } else {
        from = m_store->oldestTimestamp(QStringLiteral("activity"));
    }
    const qint64 end = QDateTime::currentMSecsSinceEpoch() + 24LL * 3600 * 1000;
    if (from <= 0 && m_days == 0) {
        // No activity stored at all.
        m_steps = Health::StepDays();
        listEndurain(QStringLiteral("/health/sleep"), 1, 0);
        return;
    }
    readStepsFrom(from, end);
}

void EndurainHealthSender::readStepsFrom(qint64 fromMs, qint64 endMs)
{
    const qint64 to = qMin(fromMs + kStepChunkMs, endMs);
    for (const HealthEntry &e : m_store->loadBetween(QStringLiteral("activity"), fromMs, to, nullptr)) {
        const QJsonObject d = QJsonDocument::fromJson(e.data).object();
        const double steps = d.value(QStringLiteral("stepCount")).toDouble();
        if (steps <= 0)
            continue;
        const std::string day = QDateTime::fromMSecsSinceEpoch(e.timestamp)
                                        .date().toString(Qt::ISODate).toStdString();
        m_steps.add(day, steps);
    }
    if (to >= endMs) {
        listEndurain(QStringLiteral("/health/sleep"), 1, 0);
        return;
    }
    QTimer::singleShot(0, this, [this, to, endMs]() { readStepsFrom(to, endMs); });
}

// --- reading Endurain --------------------------------------------------------

void EndurainHealthSender::listEndurain(const QString &path, int page, int step)
{
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("page_number"), QString::number(page));
    q.addQueryItem(QStringLiteral("num_records"), QString::number(kPageSize));
    m_client->getJson(path, q, [this, path, page, step](int status, const QJsonDocument &doc,
                                                         const QString &error) {
        if (status == 429) {
            wait429([this, path, page, step]() { listEndurain(path, page, step); });
            return;
        }
        if (status == 401) {
            finish(tr("the session has ended - sign in again"));
            return;
        }
        if (status < 200 || status >= 300) {
            finish(tr("could not read Endurain's health records: %1").arg(error));
            return;
        }
        // A page is {items, total, page, num_records, next} on 0.21; 0.20
        // called the list "records". Each record carries its id and version,
        // which is what a change to it needs.
        const QJsonArray records = doc.object().value(QStringLiteral("items")).toArray();
        for (const QJsonValue &v : records) {
            const QJsonObject r = v.toObject();
            const QString d = r.value(QStringLiteral("date")).toString().left(10);
            Have h;
            h.id = r.value(QStringLiteral("id")).toString();
            h.version = r.value(QStringLiteral("version")).toInt(1);
            if (step == 0) {
                h.value = r.value(QStringLiteral("total_sleep_seconds")).toInt(-1);
                m_haveSleep[d] = h;
            } else {
                h.value = r.value(QStringLiteral("steps")).toInt(-1);
                m_haveSteps[d] = h;
            }
        }
        if (records.size() >= kPageSize) {
            listEndurain(path, page + 1, step);
            return;
        }
        if (step == 0)
            listEndurain(QStringLiteral("/health/steps"), 1, 1);
        else
            buildJobs();
    });
}

QJsonObject EndurainHealthSender::sleepBody(const Health::SleepDay &d)
{
    QJsonObject o;
    o.insert(QStringLiteral("date"), date(d.date));
    o.insert(QStringLiteral("sleep_start_time_gmt"), utc(d.startMs));
    o.insert(QStringLiteral("sleep_end_time_gmt"), utc(d.endMs));
    o.insert(QStringLiteral("sleep_start_time_local"), naive(d.startMs, d.offsetMin));
    o.insert(QStringLiteral("sleep_end_time_local"), naive(d.endMs, d.offsetMin));
    o.insert(QStringLiteral("total_sleep_seconds"), d.totalSeconds);
    o.insert(QStringLiteral("deep_sleep_seconds"), d.deepSeconds);
    o.insert(QStringLiteral("light_sleep_seconds"), d.lightSeconds);
    o.insert(QStringLiteral("rem_sleep_seconds"), d.remSeconds);
    o.insert(QStringLiteral("awake_sleep_seconds"), d.awakeSeconds);
    if (d.napSeconds > 0)
        o.insert(QStringLiteral("nap_time_seconds"), d.napSeconds);
    if (d.avgHr > 0)
        o.insert(QStringLiteral("avg_heart_rate"), d.avgHr);
    if (d.minHr > 0)
        o.insert(QStringLiteral("min_heart_rate"), d.minHr);
    if (d.restingHr > 0)
        o.insert(QStringLiteral("resting_heart_rate"), d.restingHr);
    if (d.highestSpo2 > 0)
        o.insert(QStringLiteral("highest_spo2_percent"), d.highestSpo2);
    o.insert(QStringLiteral("awake_count"), d.awakeCount);
    if (!d.stages.empty()) {
        QJsonArray stages;
        for (const Health::StageOut &s : d.stages) {
            QJsonObject so;
            so.insert(QStringLiteral("stage_type"), stageName(s.type));
            so.insert(QStringLiteral("start_time_gmt"), utc(s.startMs));
            so.insert(QStringLiteral("end_time_gmt"), utc(s.endMs));
            so.insert(QStringLiteral("duration_seconds"), s.seconds);
            stages.append(so);
        }
        o.insert(QStringLiteral("sleep_stages"), stages);
    }
    return o;
}

void EndurainHealthSender::buildJobs()
{
    m_jobs.clear();
    const int stepDays = int(m_steps.days().size());
    for (const Health::SleepDay &d : m_sleepDays) {
        const QString key = date(d.date);
        auto have = m_haveSleep.find(key);
        if (have != m_haveSleep.end() && qAbs(have->second.value - d.totalSeconds) <= 1)
            continue;
        Job j;
        j.path = QStringLiteral("/health/sleep");
        j.date = key;
        j.body = sleepBody(d);
        if (have != m_haveSleep.end()) {
            j.id = have->second.id;
            j.version = have->second.version;
        }
        m_jobs.append(j);
    }
    for (const auto &kv : m_steps.days()) {
        const QString key = date(kv.first);
        auto have = m_haveSteps.find(key);
        if (have != m_haveSteps.end() && have->second.value == int(kv.second))
            continue;
        Job j;
        j.path = QStringLiteral("/health/steps");
        j.date = key;
        QJsonObject b;
        b.insert(QStringLiteral("date"), key);
        b.insert(QStringLiteral("steps"), int(kv.second));
        j.body = b;
        if (have != m_haveSteps.end()) {
            j.id = have->second.id;
            j.version = have->second.version;
        }
        m_jobs.append(j);
    }
    qWarning().noquote() << QStringLiteral("endurain health: phone has %1 nights and %2 step days "
                                           "(%3), Endurain has %4 and %5, %6 to write")
                                    .arg(m_sleepDays.size()).arg(stepDays)
                                    .arg(m_days > 0 ? tr("last %1 days").arg(m_days) : tr("all"))
                                    .arg(m_haveSleep.size()).arg(m_haveSteps.size())
                                    .arg(m_jobs.size());
    next();
}

// --- writing Endurain --------------------------------------------------------

void EndurainHealthSender::next()
{
    if (m_jobs.isEmpty()) {
        finish(QString());
        return;
    }
    send(0);
}

void EndurainHealthSender::wait429(std::function<void()> resume)
{
    if (++m_waits > kMaxWaits) {
        finish(tr("Endurain keeps asking for a pause"));
        return;
    }
    const int seconds = qMax(m_client->retryAfter(), 30) + 3;
    QTimer::singleShot(seconds * 1000, this, [resume]() { resume(); });
}

void EndurainHealthSender::send(int attempt)
{
    const Job j = m_jobs.first();
    const auto done = [this, attempt, j](int status, const QJsonDocument &, const QString &error) {
        if (status == 429) {
            wait429([this, attempt]() { send(attempt); });
            return;
        }
        if (status == 401) {
            finish(tr("the session has ended - sign in again"));
            return;
        }
        if (isTransient(status)) {
            if (attempt + 1 >= kMaxAttempts) {
                finish(tr("Endurain is not answering (%1)").arg(error));
                return;
            }
            QTimer::singleShot(3000 * (attempt + 1), this, [this, attempt]() { send(attempt + 1); });
            return;
        }
        m_waits = 0;
        if (status >= 200 && status < 300) {
            ++m_done;
        } else {
            ++m_failed;
            qWarning().noquote() << QStringLiteral("endurain health: %1 %2 refused (%3): %4")
                                            .arg(j.path, j.date).arg(status).arg(error);
            if (m_firstProblem.isEmpty())
                m_firstProblem = QStringLiteral("%1: %2").arg(j.date, error);
        }
        m_jobs.removeFirst();
        QTimer::singleShot(kGapMs, this, [this]() { next(); });
    };
    if (j.id.isEmpty())
        m_client->postJson(j.path, j.body, done);
    else
        m_client->patchJson(j.path + QLatin1Char('/') + j.id, j.body, j.version, done);
}
