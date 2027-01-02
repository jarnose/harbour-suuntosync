#!/bin/sh
# Undoes privacy-on.sh: puts main.conf back, removes the stored identity key and
# restarts bluetoothd so that LE privacy goes off again.
#
#   devel-su sh privacy-off.sh <adapter index>
#
# Other LE devices (a heart-rate strap, a ring, a newer watch) that stopped
# reconnecting while privacy was on start working again; a watch that was
# paired *with* the identity key keeps working too - see the README.
set -eu

IDX=${1:?usage: privacy-off.sh <adapter index, from btmgmt info>}

BTMGMT=${BTMGMT:-btmgmt}
SYSTEMCTL=${SYSTEMCTL:-systemctl}
CONF=${CONF:-/etc/bluetooth/main.conf}
STATE=${STATE:-/var/lib/bluetooth}
BAK=$CONF.bak-privacy

ADDR=$($BTMGMT --index "$IDX" info | awk '/addr/ {print $2; exit}')
[ -n "$ADDR" ] || { echo "cannot read the adapter's address - wrong index?" >&2; exit 1; }

if [ -e "$BAK" ]; then
    cat "$BAK" > "$CONF"
    echo "main.conf restored from $BAK"
else
    echo "no $BAK - main.conf left as it is; remove the 'Privacy = device' line by hand" >&2
fi
rm -f "$STATE/$ADDR/identity" && echo "identity key removed"

$BTMGMT --index "$IDX" power off || true
$SYSTEMCTL restart bluetooth
sleep "${SETTLE:-8}"
$BTMGMT --index "$IDX" info | grep 'current settings' || true
