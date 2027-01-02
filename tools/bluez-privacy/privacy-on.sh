#!/bin/sh
# Turns Bluetooth LE privacy on, so that BlueZ hands a watch the phone's
# identity key (IRK) while pairing. See "A watch that keeps losing its pairing"
# in the README for what this is for, what it breaks, and how to undo it.
#
#   devel-su sh privacy-on.sh <adapter index>
#
# The index is the number after `hci` in `btmgmt info` (0 or 1 on the devices
# tried). Safe to run twice. Not part of the application: it edits
# /etc/bluetooth/main.conf and restarts bluetoothd, which needs root.
set -eu

IDX=${1:?usage: privacy-on.sh <adapter index, from btmgmt info>}

# Overridable so the script can be tried against a scratch directory.
BTMGMT=${BTMGMT:-btmgmt}
SYSTEMCTL=${SYSTEMCTL:-systemctl}
CONF=${CONF:-/etc/bluetooth/main.conf}
STATE=${STATE:-/var/lib/bluetooth}
BAK=$CONF.bak-privacy

INFO=$($BTMGMT --index "$IDX" info)
ADDR=$(printf '%s\n' "$INFO" | awk '/addr/ {print $2; exit}')
[ -n "$ADDR" ] || { echo "cannot read the adapter's address - wrong index?" >&2; exit 1; }
printf '%s\n' "$INFO" | grep -q 'supported settings:.*privacy' ||
    { echo "this adapter does not support LE privacy; nothing to do" >&2; exit 1; }
[ -d "$STATE/$ADDR" ] || { echo "no $STATE/$ADDR - wrong index?" >&2; exit 1; }

echo "== 1. $CONF"
[ -e "$BAK" ] || cp -a "$CONF" "$BAK"
if grep -q -E '^Privacy[[:space:]]*=' "$CONF"; then
    echo "already has a Privacy line:"; grep -E '^Privacy' "$CONF"
else
    TMP=$(mktemp)
    if grep -q '^\[General\]' "$CONF"; then
        awk '{print} /^\[General\]/ && !done {print "Privacy = device"; done=1}' "$CONF" > "$TMP"
    else
        { echo '[General]'; echo 'Privacy = device'; cat "$CONF"; } > "$TMP"
    fi
    cat "$TMP" > "$CONF"      # keeps the file's owner and mode
    rm -f "$TMP"
    echo "added: Privacy = device"
fi

# Without this file bluetoothd tries to generate the key itself, needs the
# kernel's AF_ALG crypto interface for it, and the Sailfish kernels tried so
# far (5.0 and 5.2) do not have it: the journal says "Failed to open crypto"
# and privacy silently stays off. bluetoothd reads this file instead.
echo "== 2. identity key"
ID=$STATE/$ADDR/identity
if [ -e "$ID" ]; then
    echo "already exists - left alone"
else
    IRK=$(head -c 16 /dev/urandom | od -An -tx1 | tr -d ' \n')
    printf '[General]\nIdentityResolvingKey=%s\n' "$IRK" > "$ID"
    chmod 600 "$ID"
    echo "written (the key is not shown)"
fi

echo "== 3. restart bluetoothd"
# Privacy can only be set while the adapter is powered off.
$BTMGMT --index "$IDX" power off || true
$SYSTEMCTL restart bluetooth
sleep "${SETTLE:-8}"

echo "== 4. result"
NOW=$($BTMGMT --index "$IDX" info | grep 'current settings' || true)
echo "$NOW"
case $NOW in
    *privacy*) echo "Privacy is ON. Forget the watch on the phone AND on the watch, then pair it again." ;;
    *) echo "Privacy is still OFF - see: journalctl -u bluetooth | grep -i -E 'irk|privacy|crypto'" >&2; exit 1 ;;
esac
