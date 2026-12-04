#pragma once

#include "../health/healthmath.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>
#include <map>
#include <vector>

class EndurainClient;
class HealthStore;

// Copies the nights and the daily step counts this phone holds into
// Endurain's health records: one record per night (the stages, the time in
// each, heart rate, SpO2) and one per day (steps). Recovery balance, stress
// and heart-rate variability have no place in Endurain and are left out.
//
// The same idea as harbour-endurain's import from the Suunto cloud, with the
// phone's own store as the source instead of the cloud: the store keeps
// both the watch's rows and the cloud's in the cloud's shape, which is what
// Health::buildSleepDays reads.
//
//   idle -> reading the store -> reading Endurain -> writing -> finished
//
// **There is no ledger.** Endurain files a record by its date and a second
// post for the same date replaces it, so the question "has this been sent"
// is answered by asking the server: a night or a day whose total already
// matches is skipped, anything else is (re)written. That is also what keeps
// today's step count right as it grows through the day. The price is that a
// record the server holds for a date is replaced when the phone's differs;
// the person has been told so on the switch.
//
// A caller asks for the last `days` days, which is what the automatic path
// does, or for everything stored (days == 0), which is a button.
class EndurainHealthSender : public QObject
{
    Q_OBJECT
public:
    EndurainHealthSender(EndurainClient *client, HealthStore *store, QObject *parent = nullptr);

    bool running() const { return m_running; }

    // Reads the store, compares with Endurain and writes what differs.
    // Ignored while a run is going.
    void start(int days);

signals:
    // `stopped` is empty when the run reached its end, else why it did not.
    void finished(int written, int failed, const QString &stopped, const QString &firstProblem);

private:
    struct Job
    {
        QString path;  // "/health/sleep" or "/health/steps"
        QString date;
        QJsonObject body;
    };

    void finish(const QString &stopped);
    void readSleep();
    void readStepsFrom(qint64 fromMs, qint64 endMs);
    void listEndurain(const QString &path, int page, int step);
    void buildJobs();
    void next();
    void send(int attempt);
    void wait429(std::function<void()> resume);
    static QJsonObject sleepBody(const Health::SleepDay &d);

    EndurainClient *m_client;
    HealthStore *m_store;

    bool m_running = false;
    int m_days = 0;
    QString m_firstDate; // "" = no lower bound

    std::vector<Health::SleepDay> m_sleepDays;
    Health::StepDays m_steps;
    // What Endurain has: date -> total sleep seconds, date -> steps.
    std::map<QString, int> m_haveSleep;
    std::map<QString, int> m_haveSteps;

    QVector<Job> m_jobs;
    int m_done = 0, m_failed = 0, m_waits = 0;
    QString m_firstProblem;
};
