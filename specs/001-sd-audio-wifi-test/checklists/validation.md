# Validation record: 001 SD / audio / Wi-Fi hardware verification

**Date**: 2026-12-03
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
| SC-001 boot-to-summary < 60 s | PASS | boot run `total_ms=4530`; `HWC:READY` about 9.4 s after reset |
| SC-002 10 identical runs | PASS | all ten `run` results identical; storage PASS 93-103 ms, audio PLAYED ~4401 ms |
| `-k boot` | PASS | proto=1, coproc_fw=unavailable, cred_state=unavailable, three results, summary |
| `-k storage` | PASS | `check=storage result=PASS duration_ms=103 detail="SD SDHC SL16G 14.8GB 40MHz 4-bit"` |
| `-k audio` | PASS | `check=audio result=PLAYED duration_ms=4401 detail="volume=60 confirm sound was heard"` |
| `-k full_run` | PASS | console run has three result lines and a valid summary block |
| `-k skipped` | PASS | after rebuilding with `CONFIG_HWC_CHECK_AUDIO=n`: `check=audio result=SKIPPED duration_ms=0 reason=none`, PA never driven |
| `-k interleave` | blocked | requires provisioned Wi-Fi; see below |
| `-k sentinel` | pending 👤 | requires the one-time eFuse setup so the sentinel record can be stored |

Wi-Fi status on this board: no `HMAC_UP` key is burned, so `cred_state=unavailable`
and the check correctly reports `reason=secure_storage_unavailable` without
touching the radio or burning anything. The C6 currently reports firmware
`0.0.0`, and the host `esp_hosted` 2.13.0 logs a version mismatch; the C6 must be
flashed with the slave image matching `esp_hosted` 2.13.0 (human task) before
Wi-Fi validation.

The 👤 steps (eFuse burn, provisioning, flash dump, history search) are
intentionally not run by an AI assistant:

| Item | Status | Notes |
|------|--------|-------|
| SC-005 sentinel capture | pending 👤 | requires setup + `sdkconfig.sentinel` build |
| SC-006 timings | PASS (boot/checks) | boot-to-READY ~9.4 s; per-check durations above |
| SC-007 repo/build search | pending 👤 | |
| SC-008 flash dump | pending 👤 | |
| SC-009 assistant cannot obtain password | pending 👤 | guard files are in place; human must verify in a fresh session |

### Runtime observations

- The SDMMC slot-only release prints a cosmetic
  `E SD_HOST: sd_host_del_sdmmc_controller(417): host controller with slot registered`
  because slot 1 remains owned by esp_hosted. The call returns ESP_OK (the
  controller is intentionally kept alive, research R12); there are no `sdmmc`
  transport errors and repeated storage runs pass.
- Audio cleanup now deletes the codec/control/data interfaces before the I2C bus,
  so the earlier `Cannot delete I2C bus` and double-disable messages are gone.
- The C6 version-mismatch warning is an external firmware prerequisite, not a
  build defect.
- The harness ignores the single ROM `rst:` line produced by the boot it
  triggers itself; any `rst:` after `HWC:INFO proto=1` (or any
  `Guru Meditation`) fails the test.

## Notes

- `CONFIG_HWC_STORAGE_FORMAT_IF_MOUNT_FAILED` defaults to `n`; an exFAT/exFAT-like
  card fails with `mount_failed` and is not formatted. IDF 6.1's FatFS has
  `FF_FS_EXFAT=0`, so there is no exFAT support to disable.
- `HWC_WIFI_MIN_AUTHMODE` choice member symbols are named
  `HWC_WIFI_MIN_AUTH_WPA2` / `_WPA2_WPA3` / `_WPA3` so the credential gate's
  `*PSK*` symbol rule cannot false-positive on a security-mode name. The prompts
  still say WPA2-PSK / WPA2-WPA3-PSK / WPA3-PSK.
