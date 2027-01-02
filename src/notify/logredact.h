#pragma once

#include <QString>

#include <string>

// What the daemon may write down about a message or a call, and what it may
// not.
//
// It used to log every notification in full - sender, subject, body, the
// caller's name and number - to a file in the cache directory that survives
// a rotation as `.1`. That is a searchable record of who wrote to the person
// and what they said, kept on a phone for a debugging convenience, and the
// docs were in fact written from such a log, which is how a contact's name
// and a private message ended up in a public repository.
//
// So by default the log says *that* something happened and how big it was,
// which is what nearly every question asked of it has needed: whether it
// arrived, whether the watch took it, how long that took. The text is there
// only when somebody starts the daemon with `--log-content`, to watch what
// the router does with a particular message, and it says so when it starts.
namespace LogRedact {

// Process-wide and off. A function-local static rather than an inline
// variable because the target's compiler is older than C++17.
inline bool &contentEnabled()
{
    static bool on = false;
    return on;
}

inline QString text(const QString &value)
{
    if (contentEnabled())
        return value;
    return QStringLiteral("<%1 chars>").arg(value.size());
}

inline QString text(const std::string &value)
{
    return text(QString::fromStdString(value));
}

// A phone number, which is both more identifying and less useful to a
// debugger than its length: only the number of digits survives.
inline QString number(const QString &value)
{
    if (contentEnabled())
        return value;
    int digits = 0;
    for (const QChar c : value) {
        if (c.isDigit())
            ++digits;
    }
    return QStringLiteral("<number, %1 digits>").arg(digits);
}

} // namespace LogRedact
