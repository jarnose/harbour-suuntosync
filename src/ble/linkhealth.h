#pragma once

#include <cstdint>

// Whether the watch has quietly forgotten the pairing the phone still holds.
//
// Measured, not guessed: a Suunto 5 that refused every connection was
// captured with btmon (2026-11-14). The phone opened the link, started
// encryption with the key it had stored, and the watch answered
// "PIN or Key Missing" (0x06); BlueZ then hung up with "Authentication
// Failure" (0x05), about 100 ms after the connection began. Nothing was
// wrong with the radio and the phone still read Paired=true. The watch had
// lost its half of the bond (a reset, an update, or being paired to another
// phone), and BlueZ deliberately never deletes a bond because of a failed
// encryption - anything nearby could otherwise provoke that. Only a person
// can repair it, by removing the watch in Settings > Bluetooth and pairing
// it again.
//
// The app cannot see the HCI reason. What it can see over D-Bus is the
// shape: a connection that comes up and is gone again within moments, and
// never resolves its services. A watch that is merely out of range never
// connects at all, so it is not mistaken for this; and one good connection
// wipes the count.
class LinkHealth
{
public:
    // A connection shorter than this that never resolved its services was
    // not a connection anyone got to use. The captured one lasted 0.1 s.
    static constexpr int64_t kFlapMs = 3000;
    // In a row. One is a watch at the edge of its range; three is a pattern.
    static constexpr int kThreshold = 3;

    // Connected changed. `nowMs` is any monotonic millisecond clock.
    void connectedChanged(bool up, int64_t nowMs)
    {
        if (up) {
            m_up = true;
            m_since = nowMs;
            m_resolved = false;
            return;
        }
        if (m_up && !m_resolved && nowMs - m_since < kFlapMs)
            ++m_flaps;
        m_up = false;
    }

    // ServicesResolved changed. Resolved means the link was good, which
    // proves the bond, so the count starts again.
    void servicesResolvedChanged(bool resolved)
    {
        if (!resolved)
            return;
        m_resolved = true;
        m_flaps = 0;
    }

    // A different watch, or none: what was counted belongs to the old one.
    void reset()
    {
        m_up = false;
        m_resolved = false;
        m_flaps = 0;
    }

    int flaps() const { return m_flaps; }
    bool pairingLikelyLost() const { return m_flaps >= kThreshold; }

private:
    bool m_up = false;
    bool m_resolved = false;
    int64_t m_since = 0;
    int m_flaps = 0;
};
