# ESP32-P4-WIFI6 hardware verification firmware

One ESP-IDF **v6.1** firmware image for the Waveshare ESP32-P4-WIFI6. It runs
three hardware checks at boot, prints one machine-readable line per check and a
summary, then stays at a serial console.

| Check     | What it proves                                                       | Success         |
| --------- | -------------------------------------------------------------------- | --------------- |
| `storage` | SD card, FAT mount, write/rename/read/verify/delete                  | `result=PASS`   |
| `wifi`    | ESP32-C6 over esp_hosted, WPA2/WPA3 association, IP, RSSI, band, PHY | `result=PASS`   |
| `audio`   | ES8311 codec, I2S0, 1 kHz tone + C-major scale, PA off afterwards    | `result=PLAYED` |

Wi-Fi credentials never exist on the host. A human types them at the board's
console with `wifi_set`; they are stored in a dedicated NVS partition encrypted
with keys derived from an `HMAC_UP` eFuse key. See
[`docs/provisioning.md`](docs/provisioning.md).

## Required versions

- **ESP-IDF `v6.1`** (exact tag; CI uses `espressif/idf:v6.1`).
- **ESP32-P4 silicon v3.x** profile: `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=n`,
  `CONFIG_ESP32P4_REV_MIN_300=y`.
- **ESP32-C6 esp_hosted slave firmware 2.13.0**, matching the resolved host
  component `espressif/esp_hosted` 2.13.0 in `dependencies.lock`. The C6 image
  and host stack are one compatibility unit: do not mix them. The host logs the
  C6 version at boot as `HWC:INFO coproc_fw=<major.minor.patch>`. Build and
  flash it with [`docs/c6-firmware.md`](docs/c6-firmware.md).
- Dependencies are pinned in `dependencies.lock` and must stay committed.

## Build

```bash
idf.py set-target esp32p4
idf.py build
python tools/check_no_secrets.py --sdkconfig sdkconfig --elf build/hw_verify.elf
```

The gate must print:

```text
OK: no credential config, no nvs_flash_init / nvs_flash_generate_keys_v2 in ELF
```

## Host unit tests

`components/*/test` are Linux-target Unity apps. They need the host `libbsd`
headers (`libbsd-dev` on Debian/Ubuntu, `libbsd-devel` on Fedora).

```bash
for app in components/*/test; do
  (cd "$app" && idf.py --preview set-target linux build && ./build/*.elf)
done
```

Results are printed by Unity; the process exits non-zero on a failed test.

## Flash and run

```bash
idf.py -p PORT flash
pytest pytest_hw_verify.py --port PORT -k boot
pytest pytest_hw_verify.py --port PORT -k "full_run or repeat"
```

Expected boot capture:

```text
HWC:INFO proto=1
HWC:INFO coproc_fw=<x.y.z>
HWC:INFO cred_state=not_provisioned
HWC:RESULT run=1 check=storage result=PASS ...
HWC:RESULT run=1 check=wifi result=FAIL ... reason=not_provisioned ...
HWC:RESULT run=1 check=audio result=PLAYED ... detail="volume=60 confirm sound was heard"
HWC:SUMMARY:END run=1 ... pass=1 fail=1 played=1 skipped=0
HWC:READY
```

The machine-readable grammar is
[`specs/001-sd-audio-wifi-test/contracts/result-lines.md`](specs/001-sd-audio-wifi-test/contracts/result-lines.md);
console commands are in
[`contracts/console-commands.md`](specs/001-sd-audio-wifi-test/contracts/console-commands.md).

### Console

| Command                                  | Purpose                                                               |
| ---------------------------------------- | --------------------------------------------------------------------- |
| `run`                                    | Run all enabled checks, print results + summary                       |
| `run storage` / `run wifi` / `run audio` | Run one check                                                         |
| `status`                                 | Credential state, co-processor firmware, enabled checks, last summary |
| `wifi_set`                               | Store credentials (human only; no arguments)                          |
| `wifi_erase`                             | Erase stored credentials (human only)                                 |
| `help`                                   | List commands                                                         |

History is disabled, so `wifi_set` and `wifi_erase` are never remembered.

## Web player

The same image can list the SD card and play WAV files from a browser on the
LAN. After the boot self-test, the console prints
`HWC:INFO web_url=http://<ip>/`. Enable it with `CONFIG_WEB_PLAYER_ENABLE`
(default `y`) and see [`docs/web-player.md`](docs/web-player.md) for supported
formats, the HTTP API and the no-authentication limitation. The self-test always
takes priority: a `run` stops playback and releases the card and codec first.

## One-time secure storage setup

Follow [`docs/provisioning.md`](docs/provisioning.md). The eFuse burn is permanent
and must be done by a human in their own terminal. The firmware never burns a
key and never falls back to plain NVS.

## Pin map

Every GPIO assignment is in
[`docs/pinmap.md`](docs/pinmap.md) and in
`components/board_esp32p4_wifi6/include/board.h`. Feature components never
hard-code a pin.

## CI

`.github/workflows/build.yml` builds for `esp32p4` with `sdkconfig.ci`, runs the
secret/ELF gate, builds and runs all Linux host tests, builds the target test
apps, and uploads `idf.py size-components` output as an artifact.

## Known limitations

- The audio check reports `PLAYED` even when no speaker is attached; it cannot
  detect a speaker. A human confirms the sound.
- `idf.py erase-flash` deletes stored credentials. Reflashing the app preserves
  them.
- The AI-assistant guard is pattern-based defense in depth, not a security
  boundary. Never approve assistant requests for the human-only steps.
- Secure Boot and flash encryption are intentionally off for this test
  firmware. The only eFuse used is the HMAC_UP key block (5).

## image

![](./the_board.jpeg)
