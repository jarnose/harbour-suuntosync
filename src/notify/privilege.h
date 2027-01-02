#pragma once

#include <unistd.h>

#include <cstdlib>

// The daemon's one privilege, held only while it is being used.
//
// The binary is installed setgid `privileged` so that it can read the
// phone's address book and put a name on a ringing call (see
// contactlookup.h). A setgid binary starts with that group as its
// *effective* gid for the whole of its life, and everything it does - open a
// log file, open a database, create a directory at a path somebody handed it
// on the command line - it does with that group's access. Anyone who can run
// the binary could therefore have it create, append to and rotate files that
// only group `privileged` may write, with `--log` choosing which.
//
// The fix is not to filter the paths but to not hold the group at all, except
// around the two calls that need it. setgid leaves the group as the saved
// gid as well, so a process may step down to its real gid and step back up
// again; glibc applies either to every thread.
namespace Privilege {

namespace detail {
inline gid_t &elevated()
{
    static gid_t gid = static_cast<gid_t>(-1);
    return gid;
}
} // namespace detail

// First thing in main(), before anything opens a file. A binary that is not
// setgid (a development run, a build on a desktop) has nothing to drop and
// nothing to raise later. Returns false only if it is setgid and could not
// step down, which the caller should treat as fatal rather than go on holding
// the group.
inline bool dropToRealGroup()
{
    const gid_t real = getgid();
    const gid_t effective = getegid();
    if (real == effective)
        return true;
    detail::elevated() = effective;
    return setegid(real) == 0;
}

// True if there is a group to raise to.
inline bool available()
{
    return detail::elevated() != static_cast<gid_t>(-1);
}

// Holds the elevated group for exactly the lifetime of the object. Nests
// harmlessly: an inner one finds the group already raised and leaves it to
// the outer.
class Raised
{
public:
    Raised()
    {
        if (available() && getegid() != detail::elevated())
            m_raised = (setegid(detail::elevated()) == 0);
    }
    ~Raised()
    {
        // Failing to step back down leaves the process holding the group for
        // the rest of its life, which is the one outcome this class exists to
        // prevent. It cannot fail in practice (the real gid is always
        // permitted), so if it ever does, stop rather than carry on.
        if (m_raised && setegid(getgid()) != 0)
            std::abort();
    }
    Raised(const Raised &) = delete;
    Raised &operator=(const Raised &) = delete;

private:
    bool m_raised = false;
};

} // namespace Privilege
