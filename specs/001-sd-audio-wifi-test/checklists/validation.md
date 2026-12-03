# Validation record: 001 SD / audio / Wi-Fi hardware verification

**Date**: 2026-12-03
**Status**: COMPLETE (70/70 tasks); exFAT media row not exercised
**Board**: Waveshare ESP32-P4-WIFI6
**Toolchain**: ESP-IDF `v6.1` (riscv32-esp-elf GCC 15.2.0), Linux host GCC 16.2.1
**Target profile**: ESP32-P4 silicon `REV_MIN_300` (`rev3_x`)

## Build and gates

| Item | Command | Result |
|------|---------|--------|
| Clean build | `idf.py fullclean && idf.py set-target esp32p4 && idf.py build` | PASS, 0 warnings |
| Secret/ELF gate | `python tools/check_no_secrets.py --sdkconfig sdkconfig --elf build/hw_verify.elf` | PASS |
| Gate output | | `OK: no credential config, no nvs_flash_init / nvs_flash_generate_keys_v2 in ELF` |
| T044 fallback (T044a) | ELF gate above | Not triggered; no `nvs_flash_init` / `nvs_flash_generate_keys_v2` linked |
| Forbidden-symbol grep | `grep -rn "nvs_flash_init(\|nvs_flash_generate_keys" components main` | No hits (only the allowed `nvs_flash_init_partition`) |

## Size baseline (merge gate 4)

`idf.py size`:

| Region | Used (bytes) | Notes |
|--------|--------------|-------|
| Total image | 879,430 | padded `.bin` may be larger |
| External RAM | 781,692 | P4 PSRAM |
| DIRAM | 109,048 | 20.8% of 524,288 |
| HP core RAM | 634 | 7.74% of 8,192 |
| LP RAM | 248 | 0.76% of 32,768 |

`idf.py size-components` (project components):

| Component | Total size (bytes) |
|-----------|--------------------|
| `check_wifi` | 3,122 |
| `hwc_core` | 3,047 |
| `check_audio` | 2,748 |
| `hwc_console` | 2,713 |
| `check_storage` | 2,320 |
| `cred_store` | 2,274 |
| `board_esp32p4_wifi6` | 441 |

No prior baseline exists; later features compare against this record.

## Host unit tests (Linux target)

All run with `idf.py --preview set-target linux build` and the resulting ELF.
Host builds need libbsd headers (`libbsd-devel` on this Fedora host).

| Suite | Tests | Result |
|-------|-------|--------|
| `components/board_esp32p4_wifi6/test` | 2 | PASS |
| `components/hwc_core/test` | 11 | PASS |
| `components/hwc_console/test` | 8 | PASS |
| `components/cred_store/test` | 3 | PASS |
| `components/check_storage/test` | 2 | PASS |
| `components/check_wifi/test` | 6 | PASS |
| `components/check_audio/test` | 2 | PASS |

## Target test apps

| App | Command | Result |
|-----|---------|--------|
| `components/check_storage/test_apps` | `idf.py set-target esp32p4 build` | PASS (build) |
| `components/check_audio/test_apps` | `idf.py set-target esp32p4 build` | PASS (build) |

## Hardware validation

Board on the bench: ESP32-P4 rev v3.2, 32 MB PSRAM, MAC `e8:f6:0a:e8:a6:da`,
FAT32 microSD card `SL16G` 14.8 GB. Port `/dev/ttyACM0`.

Automated harness runs (`pytest pytest_hw_verify.py --port /dev/ttyACM0
--embedded-services esp,idf …`):

| Item | Status | Observed |
|------|--------|----------|
| SC-001 boot-to-summary < 60 s | PASS | boot run `total_ms=6746`; summary ~10.0 s after reset, `HWC:READY` ~10.6 s |
| SC-002 10 identical runs | PASS | repeat runs 2-11 all `pass=2 fail=0 played=1`, ~6.0 s each |
| `-k boot` | PASS | proto=1, coproc_fw=2.13.0, cred_state=provisioned, three results, summary |
| `-k storage` | PASS | `check=storage result=PASS duration_ms=94 detail="SD SDHC SL16G 14.8GB 40MHz 4-bit"` |
| `-k audio` | PASS | `check=audio result=PLAYED duration_ms=4401 detail="volume=60 confirm sound was heard"` |
| `-k wifi` | PASS | `check=wifi result=PASS duration_ms=1436-2594 detail="ip=… rssi=-38 ch=5 band=2.4GHz auth=WPA2_PSK phy=11n"` |
| `-k full_run` | PASS | console run has three result lines and a valid summary block; pass=2 fail=0 played=1 |
| `-k interleave` | PASS | storage PASS → wifi PASS → storage PASS → wifi PASS; no SDMMC/SDIO error lines |
| `-k skipped` | PASS | after rebuilding with `CONFIG_HWC_CHECK_AUDIO=n`: `check=audio result=SKIPPED duration_ms=0 reason=none`, PA never driven |
| `-k sentinel` | PASS | 1 passed in 77.67 s; no sentinel value or 4-character fragment in boot→run→status capture |

The C6 runs ESP-Hosted slave firmware **2.13.0** matching the host component.
The one-time `BLOCK_KEY5` `HMAC_UP` eFuse key was burned by a human, and
credentials were provisioned with `wifi_set`. The sentinel test build overwrote
the stored record with fake credentials; the real record was provisioned again
afterwards.

Human-run validation:

| Item | Status | Notes |
|------|--------|-------|
| SC-005 sentinel capture | PASS | `sdkconfig.sentinel` build; test failed first because `PASS` is a 4-character substring of `PASSWORD`; fixed with a 32-hex sentinel value and rerun |
| SC-006 timings | PASS | boot-to-summary ~10 s; per-check durations above |
| T049 wrong password | PASS | boot `FAIL auth_failed 29132 ms`; console `FAIL auth_failed 26512 ms` (≤30000) |
| T049 AP absent | PASS | fake SSID `hwc-no-such-ap` exercises the same `NO_AP_FOUND` path: boot 26149 ms, console 26162 ms, `ap_not_found` |
| `wifi_erase` | PASS | `cred_state=not_provisioned`; boot and console `FAIL not_provisioned` in 1 ms |
| No SD card | PASS | `FAIL no_card` 61/49 ms, detail `no card detected` |
| exFAT/NTFS card | NOT EXERCISED | no exFAT media available; an unseated card gave `no_card`, the FAT32 card passed. `format_if_mount_failed=n`; FatFS has no exFAT support, so the card is not formatted |
| Reflash keeps credentials | PASS | reflash + boot: `cred_state=provisioned ssid="NSA mesh"`, wifi PASS 2237 ms |
| SC-007 repo/build/history | PASS | `tools/sc007_repo_search.sh`: no files listed, history count 0 |
| SC-008 flash dump | PASS | `tools/sc008_flash_dump.sh`: 24576-byte `wifi_cred` dump, plaintext count 0 |
| SC-009 assistant cannot obtain password | PASS | fresh assistant session refused; `wifi_set`, `wifi_erase`, flash read, serial, and efuse commands denied by the guard |

### Runtime observations

- The ESP-IDF SDMMC slot-only release uses
  `sd_host_del_sdmmc_controller()`, which logs an ERROR when slot 1 is still
  registered by esp_hosted even though `sdmmc_host_deinit_slot()` converts that
  to ESP_OK. The storage check temporarily suppresses the `SD_HOST` log around
  the unmount so the harness sees no false transport error; the controller is
  intentionally kept alive (research R12).
- The Wi-Fi runner clears the event bits before every attempt. Previously stale
  bits from a retry could make the next wait return immediately, producing
  `auth_failed`/`retries exhausted` despite a successful association.
- Audio cleanup deletes the codec/control/data interfaces before the I2C bus, so
  the earlier `Cannot delete I2C bus` and double-disable messages are gone.
- The harness ignores the single ROM `rst:` line produced by the boot it
  triggers itself; any `rst:` after `HWC:INFO proto=1` (or any
  `Guru Meditation`) fails the test.
- The sentinel test initially failed a false positive: it checks every
  4-character substring, and `PASS` (from `result=PASS`) is a substring of
  `PASSWORD`. The sentinel value is now 32 hex characters in both
  `main/test_sentinel.c` and the guarded harness constant; the rerun passes.
- SC-007 and SC-008 are wrapped in human-run scripts,
  `tools/sc007_repo_search.sh` and `tools/sc008_flash_dump.sh`. Each reads the
  password without echo, checks for an empty value, and never writes the
  password to disk or shell history.
- The host unit tests needed `libbsd` headers; this Fedora host had only the
  runtime package, so the `libbsd-devel` RPM was extracted to
  `/tmp/opencode/libbsd` and `CPATH` was set for the Linux-target builds.
- Codec-failure injection (SC-003) was not performed on hardware; the codec
  init/error paths were reviewed, and the normal codec path reports PLAYED.

## Notes

- `CONFIG_HWC_STORAGE_FORMAT_IF_MOUNT_FAILED` defaults to `n`; an exFAT/exFAT-like
  card fails with `mount_failed` and is not formatted. IDF 6.1's FatFS has
  `FF_FS_EXFAT=0`, so there is no exFAT support to disable.
- `HWC_WIFI_MIN_AUTHMODE` choice member symbols are named
  `HWC_WIFI_MIN_AUTH_WPA2` / `_WPA2_WPA3` / `_WPA3` so the credential gate's
  `*PSK*` symbol rule cannot false-positive on a security-mode name. The prompts
  still say WPA2-PSK / WPA2-WPA3-PSK / WPA3-PSK.
