// The pairing-lost detector, against the sequence that was actually captured
// (Suunto 5, 2026-11-14: connect, encryption refused with 0x06, hang up
// 100 ms later) and against the ordinary ways a link comes and goes, which it
// must not be mistaken for.
#include "../src/ble/linkhealth.h"

#include <cstdio>
#include <cstdlib>

namespace {

int checks = 0;
void check(bool ok, const char *what)
{
    ++checks;
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        std::exit(1);
    }
}

// One refused connection, the way bluetoothd reports it.
void flap(LinkHealth &h, int64_t at, int64_t lasts = 100)
{
    h.connectedChanged(true, at);
    h.connectedChanged(false, at + lasts);
}

} // namespace

int main()
{
    {
        LinkHealth h;
        check(!h.pairingLikelyLost(), "starts clean");
        flap(h, 1000);
        flap(h, 6000);
        check(h.flaps() == 2 && !h.pairingLikelyLost(), "two flaps is not yet a pattern");
        flap(h, 11000);
        check(h.pairingLikelyLost(), "three flaps in a row is");
    }
    {
        // A watch out of range never connects: nothing to count however
        // often something tries.
        LinkHealth h;
        for (int i = 0; i < 20; ++i)
            h.connectedChanged(false, i * 5000);
        check(h.flaps() == 0, "a disconnect with no connection before it is nothing");
    }
    {
        // A good link, however short, proves the bond.
        LinkHealth h;
        flap(h, 1000);
        flap(h, 6000);
        h.connectedChanged(true, 11000);
        h.servicesResolvedChanged(true);
        h.connectedChanged(false, 11500);
        check(h.flaps() == 0, "a resolved connection wipes the count");
        flap(h, 20000);
        check(h.flaps() == 1, "and counting starts again");
    }
    {
        // The watch hanging up after its idle minute (0x13) or the range
        // giving out (0x08) happens long after the services resolved - and
        // even a link that never resolved but lasted is not this.
        LinkHealth h;
        h.connectedChanged(true, 0);
        h.servicesResolvedChanged(true);
        h.connectedChanged(false, 65 * 60 * 1000);
        check(h.flaps() == 0, "an idle hang-up is not a flap");
        h.connectedChanged(true, 70 * 60 * 1000);
        h.connectedChanged(false, 70 * 60 * 1000 + LinkHealth::kFlapMs);
        check(h.flaps() == 0, "a link that lasted the limit is not a flap");
        h.connectedChanged(true, 80 * 60 * 1000);
        h.connectedChanged(false, 80 * 60 * 1000 + LinkHealth::kFlapMs - 1);
        check(h.flaps() == 1, "one millisecond under is");
    }
    {
        // Connected arriving twice must not double-count, and a flap after
        // a stale "up" restarts the clock.
        LinkHealth h;
        h.connectedChanged(true, 0);
        h.connectedChanged(true, 100000);
        h.connectedChanged(false, 100100);
        check(h.flaps() == 1, "a repeated Connected=true restarts the clock");
        h.connectedChanged(false, 100200);
        check(h.flaps() == 1, "and a repeated Connected=false counts nothing");
    }
    {
        LinkHealth h;
        flap(h, 0);
        flap(h, 5000);
        flap(h, 10000);
        h.reset();
        check(!h.pairingLikelyLost() && h.flaps() == 0, "reset forgets the old watch");
    }
    std::printf("linkhealth: %d checks passed\n", checks);
    return 0;
}
