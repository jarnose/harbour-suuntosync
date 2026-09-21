#pragma once

#include <QString>

// The watch the user has chosen within this app (BlueZ-level "Connect()"
// target). Separate from BlueZ's own pairing/bonding state - see
// BluezAdapter's class comment for why this app relies on Settings >
// Bluetooth for the actual pairing step.
struct PairedWatch
{
    QString address;    // e.g. "AA:BB:CC:11:22:33"
    QString objectPath; // e.g. "/org/bluez/hci0/dev_AA_BB_CC_11_22_33"
    QString name;       // e.g. "Suunto Race 2352D0001234"
    QString model;      // "Race", "9 Baro", ... - free text for now (Phase 8)

    bool isValid() const { return !address.isEmpty(); }
};
