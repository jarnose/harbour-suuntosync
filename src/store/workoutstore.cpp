#include "workoutstore.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QFileInfo>
#include <QDir>

WorkoutStore::WorkoutStore(const QString &dbPath)
    : m_dbPath(dbPath)
    , m_connectionName(QStringLiteral("suuntosync_workouts"))
{
}

bool WorkoutStore::open(QString *error)
{
    QDir().mkpath(QFileInfo(m_dbPath).absolutePath());

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_dbPath);
    if (!db.open()) {
        if (error)
            *error = db.lastError().text();
        return false;
    }

    QSqlQuery q(db);
    const bool ok = q.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS workouts ("
            "  key TEXT PRIMARY KEY,"
            "  source TEXT NOT NULL,"
            "  activity_id INTEGER NOT NULL,"
            "  start_time INTEGER NOT NULL,"
            "  stop_time INTEGER NOT NULL,"
            "  total_time REAL NOT NULL,"
            "  total_distance REAL NOT NULL,"
            "  total_ascent REAL NOT NULL,"
            "  total_descent REAL NOT NULL,"
            "  max_speed REAL NOT NULL DEFAULT 0,"
            "  energy_consumption REAL NOT NULL DEFAULT 0,"
            "  step_count INTEGER NOT NULL DEFAULT 0,"
            "  avg_heart_rate REAL NOT NULL DEFAULT 0,"
            "  max_heart_rate REAL NOT NULL DEFAULT 0,"
            "  epoc REAL NOT NULL DEFAULT 0,"
            "  peak_training_effect REAL NOT NULL DEFAULT 0,"
            "  recovery_time REAL NOT NULL DEFAULT 0,"
            "  max_vo2 REAL NOT NULL DEFAULT 0,"
            "  training_load REAL NOT NULL DEFAULT 0,"
            "  training_stress_score REAL NOT NULL DEFAULT 0"
            ")"));
    if (!ok) {
        if (error)
            *error = q.lastError().text();
        return false;
    }

    // The columns after total_descent were all added after this table was
    // already in use
    // on-device (same lesson as PairedWatchStore's model column bug) -
    // CREATE TABLE IF NOT EXISTS is a no-op against an existing table, so a
    // pre-existing database needs these added explicitly. SQLite has no
    // "ADD COLUMN IF NOT EXISTS", so just attempt each and ignore the
    // "duplicate column" error - which is exactly what happens, harmlessly,
    // on a fresh database where the CREATE TABLE above already included them.
    static const QStringList kMigrationColumns = {
        QStringLiteral("ALTER TABLE workouts ADD COLUMN max_speed REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN energy_consumption REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN step_count INTEGER NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN avg_heart_rate REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN max_heart_rate REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN epoc REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN peak_training_effect REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN recovery_time REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN max_vo2 REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN training_load REAL NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE workouts ADD COLUMN training_stress_score REAL NOT NULL DEFAULT 0"),
    };
    for (const QString &statement : kMigrationColumns) {
        QSqlQuery migrate(db);
        migrate.exec(statement); // failure here just means the column already exists
    }

    QSqlQuery routes(db);
    if (!routes.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS workout_routes ("
            "  key TEXT PRIMARY KEY,"
            "  points BLOB NOT NULL"
            ")"))) {
        if (error)
            *error = routes.lastError().text();
        return false;
    }

    QSqlQuery laps(db);
    if (!laps.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS workout_laps ("
            "  key TEXT PRIMARY KEY,"
            "  laps TEXT NOT NULL"
            ")"))) {
        if (error)
            *error = laps.lastError().text();
        return false;
    }

    QSqlQuery series(db);
    if (!series.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS workout_series ("
            "  key TEXT PRIMARY KEY,"
            "  series TEXT NOT NULL"
            ")"))) {
        if (error)
            *error = series.lastError().text();
        return false;
    }

    // The upload inputs plus the outcome. uploaded_key stays NULL until the
    // cloud has taken it; see WorkoutStore::saveSmlSources().
    QSqlQuery sml(db);
    if (!sml.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS workout_sml ("
            "  key TEXT PRIMARY KEY,"
            "  data BLOB,"
            "  summary BLOB,"
            "  uploaded_key TEXT"
            ")"))) {
        if (error)
            *error = sml.lastError().text();
        return false;
    }

    // This table first held a finished `zip` column; the rows it left
    // behind carry a payload built by the old, broken writer, so they are
    // dropped rather than migrated - the data is re-fetchable from the
    // watch, and keeping them would silently offer a bad upload.
    {
        QSqlQuery legacy(db);
        if (legacy.exec(QStringLiteral("SELECT zip FROM workout_sml LIMIT 1"))) {
            legacy.exec(QStringLiteral("DROP TABLE workout_sml"));
            legacy.exec(QStringLiteral(
                    "CREATE TABLE workout_sml ("
                    "  key TEXT PRIMARY KEY,"
                    "  data BLOB,"
                    "  summary BLOB,"
                    "  uploaded_key TEXT"
                    ")"));
        }
    }

    QSqlQuery details(db);
    if (!details.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS workout_details ("
            "  key TEXT PRIMARY KEY,"
            "  fields TEXT NOT NULL"
            ")"))) {
        if (error)
            *error = details.lastError().text();
        return false;
    }

    // Added after the table was in use, so it needs its own ALTER - and it
    // starts empty for every row already there. A full re-fetch fills it
    // in; nothing breaks before that, the identifier is simply unknown.
    QSqlQuery addWorkoutKey(db);
    addWorkoutKey.exec(QStringLiteral("ALTER TABLE workouts ADD COLUMN workout_key TEXT"));

    // Whole cloud responses that belong to the account rather than to any
    // one workout - the personal records so far. Kept so the page they
    // feed works without a network, which for a list of all-time bests is
    // the normal case: they change a few times a year.
    QSqlQuery cache(db);
    if (!cache.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS cloud_cache ("
            "  kind TEXT PRIMARY KEY,"
            "  json TEXT NOT NULL,"
            "  fetched_at INTEGER NOT NULL"
            ")"))) {
        if (error)
            *error = cache.lastError().text();
        return false;
    }

    // What has been handed to the Endurain server, by workout key. Its own
    // table rather than a column on workout_sml because that column family is
    // the Suunto cloud's - "uploaded" there means one thing - and a second
    // destination is the first of several that were said to be coming.
    // state is 'sent' (the server has it) or 'baseline' (it was already on
    // the phone when the account was first switched on, and is not to be
    // sent unless the person asks).
    QSqlQuery endurain(db);
    if (!endurain.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS endurain_uploads ("
            "  key TEXT PRIMARY KEY,"
            "  state TEXT NOT NULL,"
            "  server_id TEXT,"
            "  at INTEGER NOT NULL"
            ")"))) {
        if (error)
            *error = endurain.lastError().text();
        return false;
    }

    return true;
}

namespace {
// A workout the phone holds the raw recording of, which is what a file can
// be written from: watch workouts ('ble') and imported FIT files ('fit').
// Cloud workouts keep only a summary.
const char kEndurainEligible[] =
        " FROM workout_sml s JOIN workouts w ON w.key = s.key"
        " WHERE s.data IS NOT NULL AND w.source IN ('ble', 'fit')";
}

QVector<QString> WorkoutStore::keysPendingEndurain() const
{
    QVector<QString> keys;
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    // Oldest first, so the server lists them in the order they happened.
    if (!q.exec(QStringLiteral("SELECT s.key") + QLatin1String(kEndurainEligible)
                + QStringLiteral(" AND s.key NOT IN (SELECT key FROM endurain_uploads)"
                                 " ORDER BY w.start_time ASC"))) {
        return keys;
    }
    while (q.next())
        keys.append(q.value(0).toString());
    return keys;
}

bool WorkoutStore::markEndurain(const QString &key, const QString &state,
                                const QString &serverId, qint64 atMs, QString *error)
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO endurain_uploads (key, state, server_id, at)"
                              " VALUES (?, ?, ?, ?)"));
    q.addBindValue(key);
    q.addBindValue(state);
    q.addBindValue(serverId.isEmpty() ? QVariant() : QVariant(serverId));
    q.addBindValue(atMs);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QString WorkoutStore::sourceOf(const QString &key) const
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral("SELECT source FROM workouts WHERE key = ?"));
    q.addBindValue(key);
    return (q.exec() && q.next()) ? q.value(0).toString() : QString();
}

QString WorkoutStore::endurainState(const QString &key) const
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral("SELECT state FROM endurain_uploads WHERE key = ?"));
    q.addBindValue(key);
    return (q.exec() && q.next()) ? q.value(0).toString() : QString();
}

int WorkoutStore::baselineEndurain(qint64 atMs)
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    if (!q.exec(QStringLiteral("INSERT OR IGNORE INTO endurain_uploads (key, state, at)"
                                " SELECT s.key, 'baseline', ") + QString::number(atMs)
                + QLatin1String(kEndurainEligible))) {
        return 0;
    }
    return q.numRowsAffected();
}

int WorkoutStore::endurainBaselineCount() const
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    // Counted against what still exists: a workout that was deleted since
    // is not one that could be sent.
    if (!q.exec(QStringLiteral("SELECT COUNT(*) FROM endurain_uploads e JOIN workout_sml s"
                                " ON s.key = e.key WHERE e.state = 'baseline'"
                                " AND s.data IS NOT NULL")) || !q.next()) {
        return 0;
    }
    return q.value(0).toInt();
}

int WorkoutStore::releaseEndurainBaseline()
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    if (!q.exec(QStringLiteral("DELETE FROM endurain_uploads WHERE state = 'baseline'")))
        return 0;
    return q.numRowsAffected();
}

bool WorkoutStore::clearEndurain()
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    return q.exec(QStringLiteral("DELETE FROM endurain_uploads"));
}

bool WorkoutStore::saveCloudCache(const QString &kind, const QByteArray &json, qint64 fetchedAtMs,
                                   QString *error)
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral(
            "INSERT INTO cloud_cache (kind, json, fetched_at) VALUES (?, ?, ?) "
            "ON CONFLICT(kind) DO UPDATE SET json = excluded.json, "
            "fetched_at = excluded.fetched_at"));
    q.addBindValue(kind);
    q.addBindValue(QString::fromUtf8(json));
    q.addBindValue(fetchedAtMs);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QByteArray WorkoutStore::loadCloudCache(const QString &kind, qint64 *fetchedAtMs) const
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral("SELECT json, fetched_at FROM cloud_cache WHERE kind = ?"));
    q.addBindValue(kind);
    if (!q.exec() || !q.next())
        return QByteArray();
    if (fetchedAtMs)
        *fetchedAtMs = q.value(1).toLongLong();
    return q.value(0).toString().toUtf8();
}

bool WorkoutStore::saveLaps(const QString &key, const QByteArray &json, QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
            "INSERT INTO workout_laps (key, laps) VALUES (?, ?) "
            "ON CONFLICT(key) DO UPDATE SET laps = excluded.laps"));
    q.addBindValue(key);
    q.addBindValue(QString::fromUtf8(json));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QByteArray WorkoutStore::loadLaps(const QString &key) const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT laps FROM workout_laps WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec() || !q.next())
        return QByteArray();
    return q.value(0).toString().toUtf8();
}

bool WorkoutStore::saveSeries(const QString &key, const QByteArray &json, QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
            "INSERT INTO workout_series (key, series) VALUES (?, ?) "
            "ON CONFLICT(key) DO UPDATE SET series = excluded.series"));
    q.addBindValue(key);
    q.addBindValue(QString::fromUtf8(json));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QByteArray WorkoutStore::loadSeries(const QString &key) const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT series FROM workout_series WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec() || !q.next())
        return QByteArray();
    return q.value(0).toString().toUtf8();
}

bool WorkoutStore::updateTrainingMetrics(const QString &key, double epoc,
                                          double peakTrainingEffect, double recoveryTime,
                                          QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
            "UPDATE workouts SET epoc = ?, peak_training_effect = ?, recovery_time = ? "
            "WHERE key = ?"));
    q.addBindValue(epoc);
    q.addBindValue(peakTrainingEffect);
    q.addBindValue(recoveryTime);
    q.addBindValue(key);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool WorkoutStore::saveDetails(const QString &key, const QByteArray &json, QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
            "INSERT INTO workout_details (key, fields) VALUES (?, ?) "
            "ON CONFLICT(key) DO UPDATE SET fields = excluded.fields"));
    q.addBindValue(key);
    q.addBindValue(QString::fromUtf8(json));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QByteArray WorkoutStore::loadDetails(const QString &key) const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT fields FROM workout_details WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec() || !q.next())
        return QByteArray();
    return q.value(0).toString().toUtf8();
}

bool WorkoutStore::saveRoute(const QString &key, const QByteArray &packedPoints, QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
            "INSERT INTO workout_routes (key, points) VALUES (?, ?) "
            "ON CONFLICT(key) DO UPDATE SET points = excluded.points"));
    q.addBindValue(key);
    q.addBindValue(packedPoints);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QByteArray WorkoutStore::loadRoute(const QString &key) const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT points FROM workout_routes WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec() || !q.next())
        return QByteArray();
    return q.value(0).toByteArray();
}

QVector<Workout> WorkoutStore::loadAll(QString *error) const
{
    QVector<Workout> result;
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral(
            // The join is what tells the list whether the cloud has taken a
            // watch workout. A LEFT JOIN rather than a per-row
            // isSmlUploaded() call, because the list redraws whole and one
            // query beats one-per-workout.
            "SELECT w.key, w.source, w.activity_id, w.start_time, w.stop_time, w.total_time, "
            "w.total_distance, w.total_ascent, w.total_descent, w.max_speed, w.energy_consumption, "
            "w.step_count, w.avg_heart_rate, w.max_heart_rate, w.epoc, w.peak_training_effect, "
            "w.recovery_time, w.max_vo2, w.training_load, w.training_stress_score, "
            "s.uploaded_key, w.workout_key FROM workouts w "
            "LEFT JOIN workout_sml s ON s.key = w.key "
            "ORDER BY w.start_time DESC"))) {
        if (error)
            *error = q.lastError().text();
        return result;
    }

    while (q.next()) {
        Workout w;
        w.key = q.value(0).toString();
        w.source = q.value(1).toString();
        w.activityId = q.value(2).toInt();
        w.startTime = q.value(3).toLongLong();
        w.stopTime = q.value(4).toLongLong();
        w.totalTime = q.value(5).toDouble();
        w.totalDistance = q.value(6).toDouble();
        w.totalAscent = q.value(7).toDouble();
        w.totalDescent = q.value(8).toDouble();
        w.maxSpeed = q.value(9).toDouble();
        w.energyConsumption = q.value(10).toDouble();
        w.stepCount = q.value(11).toInt();
        w.avgHeartRate = q.value(12).toDouble();
        w.maxHeartRate = q.value(13).toDouble();
        w.epoc = q.value(14).toDouble();
        w.peakTrainingEffect = q.value(15).toDouble();
        w.recoveryTime = q.value(16).toDouble();
        w.maxVo2 = q.value(17).toDouble();
        w.trainingLoad = q.value(18).toDouble();
        w.trainingStressScore = q.value(19).toDouble();
        w.uploadedToCloud = !q.value(20).isNull();
        w.workoutKey = q.value(21).toString();
        result.append(w);
    }
    return result;
}

bool WorkoutStore::upsert(const Workout &workout, QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
            "INSERT INTO workouts (key, workout_key, source, activity_id, start_time, stop_time, "
            "total_time, total_distance, total_ascent, total_descent, max_speed, "
            "energy_consumption, step_count, avg_heart_rate, max_heart_rate, epoc, "
            "peak_training_effect, recovery_time, max_vo2, training_load, "
            "training_stress_score) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
            "ON CONFLICT(key) DO UPDATE SET workout_key = excluded.workout_key, "
            "source = excluded.source, "
            "activity_id = excluded.activity_id, start_time = excluded.start_time, "
            "stop_time = excluded.stop_time, total_time = excluded.total_time, "
            "total_distance = excluded.total_distance, total_ascent = excluded.total_ascent, "
            "total_descent = excluded.total_descent, max_speed = excluded.max_speed, "
            "energy_consumption = excluded.energy_consumption, "
            "step_count = excluded.step_count, avg_heart_rate = excluded.avg_heart_rate, "
            "max_heart_rate = excluded.max_heart_rate, epoc = excluded.epoc, "
            "peak_training_effect = excluded.peak_training_effect, "
            "recovery_time = excluded.recovery_time, max_vo2 = excluded.max_vo2, "
            "training_load = excluded.training_load, "
            "training_stress_score = excluded.training_stress_score"));
    q.addBindValue(workout.key);
    q.addBindValue(workout.workoutKey);
    q.addBindValue(workout.source);
    q.addBindValue(workout.activityId);
    q.addBindValue(workout.startTime);
    q.addBindValue(workout.stopTime);
    q.addBindValue(workout.totalTime);
    q.addBindValue(workout.totalDistance);
    q.addBindValue(workout.totalAscent);
    q.addBindValue(workout.totalDescent);
    q.addBindValue(workout.maxSpeed);
    q.addBindValue(workout.energyConsumption);
    q.addBindValue(workout.stepCount);
    q.addBindValue(workout.avgHeartRate);
    q.addBindValue(workout.maxHeartRate);
    q.addBindValue(workout.epoc);
    q.addBindValue(workout.peakTrainingEffect);
    q.addBindValue(workout.recoveryTime);
    q.addBindValue(workout.maxVo2);
    q.addBindValue(workout.trainingLoad);
    q.addBindValue(workout.trainingStressScore);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool WorkoutStore::saveSmlSources(const QString &key, const QByteArray &data,
                                   const QByteArray &summary, QString *error)
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    // Not INSERT OR REPLACE: that would drop uploaded_key and let a re-sync
    // offer an already-uploaded workout again.
    q.prepare(QStringLiteral(
            "INSERT INTO workout_sml (key, data, summary) VALUES (?, ?, ?) "
            "ON CONFLICT(key) DO UPDATE SET data = excluded.data,"
            " summary = excluded.summary"));
    q.addBindValue(key);
    q.addBindValue(data);
    q.addBindValue(summary.isEmpty() ? QVariant(QVariant::ByteArray) : QVariant(summary));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool WorkoutStore::loadSmlSources(const QString &key, QByteArray *data,
                                   QByteArray *summary) const
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral("SELECT data, summary FROM workout_sml WHERE key = ?"));
    q.addBindValue(key);
    if (!q.exec() || !q.next())
        return false;
    if (data)
        *data = q.value(0).toByteArray();
    if (summary)
        *summary = q.value(1).toByteArray();
    return !q.value(0).toByteArray().isEmpty();
}

bool WorkoutStore::markSmlUploaded(const QString &key, const QString &cloudKey, QString *error)
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral("UPDATE workout_sml SET uploaded_key = ? WHERE key = ?"));
    q.addBindValue(cloudKey);
    q.addBindValue(key);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QHash<QString, QString> WorkoutStore::uploadedCloudKeys() const
{
    QHash<QString, QString> out;
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    if (!q.exec(QStringLiteral(
            "SELECT key, uploaded_key FROM workout_sml WHERE uploaded_key IS NOT NULL")))
        return out;
    while (q.next())
        out.insert(q.value(0).toString(), q.value(1).toString());
    return out;
}

bool WorkoutStore::isSmlUploaded(const QString &key) const
{
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    q.prepare(QStringLiteral(
            "SELECT uploaded_key FROM workout_sml WHERE key = ? AND uploaded_key IS NOT NULL"));
    q.addBindValue(key);
    return q.exec() && q.next();
}

bool WorkoutStore::remove(const QString &key, QString *error)
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName);
    static const char *const tables[] = {
        "workout_routes", "workout_laps", "workout_series",
        "workout_sml", "workout_details", "endurain_uploads", "workouts",
    };
    // The row in `workouts` goes last: if one of the others fails, the
    // workout is still listed and the failure is visible rather than
    // leaving an invisible workout with orphaned rows behind it.
    for (const char *table : tables) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("DELETE FROM %1 WHERE key = ?").arg(QLatin1String(table)));
        q.addBindValue(key);
        if (!q.exec()) {
            if (error)
                *error = q.lastError().text();
            return false;
        }
    }
    return true;
}

QVector<QString> WorkoutStore::keysWithEmptyDecode() const
{
    QVector<QString> keys;
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    if (!q.exec(QStringLiteral(
            "SELECT w.key FROM workouts w"
            " JOIN workout_sml s ON s.key = w.key"
            " WHERE w.source = 'ble' AND s.data IS NOT NULL"
            "   AND w.total_time = 0 AND w.total_distance = 0 AND w.avg_heart_rate = 0"
            " ORDER BY w.start_time ASC"))) {
        return keys;
    }
    while (q.next())
        keys.append(q.value(0).toString());
    return keys;
}

QVector<QString> WorkoutStore::keysPendingUpload() const
{
    QVector<QString> keys;
    QSqlQuery q(QSqlDatabase::database(m_connectionName));
    // Joined against workouts so the ordering is by when the workout
    // happened rather than by key, which is only incidentally sortable.
    if (!q.exec(QStringLiteral(
            "SELECT s.key FROM workout_sml s"
            " LEFT JOIN workouts w ON w.key = s.key"
            " WHERE s.uploaded_key IS NULL AND s.data IS NOT NULL"
            " ORDER BY w.start_time ASC"))) {
        return keys;
    }
    while (q.next())
        keys.append(q.value(0).toString());
    return keys;
}
