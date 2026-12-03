#!/usr/bin/env bash
# SC-008: dump the encrypted wifi_cred NVS partition and search it for the
# provisioned Wi-Fi password. Human-run: esptool reads flash and the password
# is read without echo and is never written to disk or shell history.
set -u

PORT="${1:-/dev/ttyACM0}"
DUMP="$(mktemp --suffix=.bin /tmp/opencode/wifi_cred_dump.XXXXXX)"

read -rsp "Wi-Fi password (not echoed): " P
printf '\n'

if [ -z "${P:-}" ]; then
    echo "P is empty - nothing checked" >&2
    rm -f "$DUMP"
    exit 2
fi
trap 'unset P; rm -f "$DUMP"' EXIT

python -m esptool --chip esp32p4 -p "$PORT" \
    read-flash 0x410000 0x6000 "$DUMP"

SIZE="$(stat -c %s "$DUMP")"
if [ "$SIZE" -ne 24576 ]; then
    echo "unexpected dump size: $SIZE (expected 24576)" >&2
    exit 3
fi

echo "== plaintext match count in wifi_cred dump (expect 0) =="
grep -cF -- "$P" "$DUMP" || true
