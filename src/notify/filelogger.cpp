#include "filelogger.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QStandardPaths>
#include <QTextStream>

#include <cstdio>

namespace FileLogger {

namespace {

// Small enough not to matter on a phone, large enough to hold a day of a
// quiet daemon and the whole of a noisy incident.
const qint64 kMaxBytes = 256 * 1024;

const QFile::Permissions kOwnerOnly = QFile::ReadOwner | QFile::WriteOwner;

QMutex g_mutex;
QString g_path;
QtMessageHandler g_previous = nullptr;

const char *levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:    return "debug";
    case QtInfoMsg:     return "info";
    case QtWarningMsg:  return "warning";
    case QtCriticalMsg: return "critical";
    case QtFatalMsg:    return "fatal";
    }
    return "?";
}

void rotateIfNeeded()
{
    if (QFileInfo(g_path).size() < kMaxBytes)
        return;
    // One previous generation, overwritten. Two would need a policy and this
    // does not deserve one.
    const QString previous = g_path + QStringLiteral(".1");
    QFile::remove(previous);
    QFile::rename(g_path, previous);
}

void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    // stderr as well, always: running the daemon by hand must still show
    // everything, and systemd will take this to the journal for whatever
    // that is worth here.
    if (g_previous)
        g_previous(type, context, message);

    QMutexLocker locker(&g_mutex);
    rotateIfNeeded();
    // A rotation leaves no file behind, so the next message creates one, and
    // a created file gets the process's umask - group-readable here.
    const bool created = !QFile::exists(g_path);
    QFile file(g_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return;
    if (created)
        file.setPermissions(kOwnerOnly);
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
        << QLatin1Char(' ') << QLatin1Char('[') << levelName(type) << QLatin1Char(']')
        << QLatin1Char(' ') << message << QLatin1Char('\n');
}

} // namespace

QString defaultPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    return QDir(dir).filePath(QStringLiteral("suuntosync-notifyd.log"));
}

bool install(const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile probe(path);
    if (!probe.open(QIODevice::WriteOnly | QIODevice::Append))
        return false;
    // Whatever the mode it was created with on an earlier run, and the
    // rotated generation beside it: this file holds a record of the phone's
    // activity, and nothing but its owner has a reason to read it.
    probe.setPermissions(kOwnerOnly);
    probe.close();
    QFile::setPermissions(path + QStringLiteral(".1"), kOwnerOnly);

    g_path = path;
    g_previous = qInstallMessageHandler(handler);
    return true;
}

} // namespace FileLogger
