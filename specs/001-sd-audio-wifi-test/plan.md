# Implementation Plan: SD Card, Audio, and Wi-Fi Hardware Verification

**Branch**: `001-sd-audio-wifi-test` | **Date**: 2026-12-03 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `specs/001-sd-audio-wifi-test/spec.md`

## Summary

One ESP-IDF v6.1 firmware image for the Waveshare ESP32-P4-WIFI6 runs three independent hardware
checks at boot (storage → Wi-Fi → audio), prints one machine-readable result line per check and a
summary, then stays at an interactive serial console (`run`, `run <check>`, `status`,
`wifi_set`, `wifi_erase`).

Wi-Fi credentials never exist on the host. A human types them into the console, and the board
stores them in a dedicated NVS partition encrypted with keys derived by the HMAC peripheral from
an eFuse key (`HMAC_UP` purpose). That key is burned once, manually, by a human using `espefuse`.
The firmware only ever *reads* the key-derived configuration. It never calls the IDF code path
that auto-generates and burns an HMAC key, and a build gate proves that path is not linked
([research R2](./research.md#r2-encrypted-credential-storage-without-auto-burning-efuse)).

An AI-assistant guard (`.claude/settings.json` deny rules) blocks interactive serial sessions,
provisioning/erase commands and flash/eFuse read-back, while still allowing build, flash, the
automated harness and log reading (spec FR-047, Clarification Q4).

## Technical Context

**Language/Version**: C (GNU dialect of the ESP-IDF v6.1 RISC-V toolchain); Python 3 for the
pytest harness and build gates only.

**Primary Dependencies**: ESP-IDF v6.1 (`esp_driver_sdmmc`, `fatfs`, `sd_pwr_ctrl`,
`esp_driver_i2s`, `esp_driver_i2c`, `esp_driver_gpio`, `nvs_flash`, `nvs_sec_provider`,
`esp_security` (HMAC), `efuse`, `console`, `esp_event`, `esp_netif`); managed components
`espressif/esp_wifi_remote` `>=1.6,<2.0`, `espressif/esp_hosted` `>=2.12,<3.0`,
`espressif/esp_codec_dev` `>=1.5,<2.0` (ES8311 driver included). The Waveshare BSP is
deliberately **not** used (it pulls LVGL and display stacks; see research R5).

**Storage**: SD card over SDMMC slot 0 (4-bit, FAT via `esp_vfs_fat_sdmmc_mount`); encrypted NVS
partition `wifi_cred` (HMAC-derived XTS keys); default `nvs` partition stays plain and holds no
secrets. The SDMMC host controller is shared with esp_hosted (slot 1): it is initialised once and
never de-initialised, and only slots are released (research R12).

**Testing**: Unity on the `linux` host target for pure logic (result formatting, credential
validation, backoff schedule, tone/melody generator, command argument parsing); Unity target test
apps per component; `pytest-embedded` on-target harness that sends only `run`/`status`; Python
build gates (secret scan, forbidden-symbol scan of the ELF).

**Target Platform**: Waveshare ESP32-P4-WIFI6, ESP32-P4 silicon v3.x (`REV_MIN_300`, default
profile); on-board ESP32-C6 running the esp_hosted slave firmware matched to the resolved
`esp_hosted` version (SDIO transport).

**Project Type**: Embedded firmware (single ESP-IDF project with several components).

**Performance Goals**: storage ≤ 10 s, Wi-Fi ≤ 30 s (including retries; IP within 15 s on a good
AP), audio ≤ 15 s (≤ 10 s of sound); full boot-to-summary < 60 s (SC-001).

**Constraints**: no credentials in any build input/output (FR-040); no eFuse writes by firmware or
scripts (FR-049); password write-only (FR-045); no device reset on any failure (FR-004); watchdogs
stay enabled; no new compiler warnings (`-Werror` on project components).

**Scale/Scope**: one board, three checks, five console commands, ~7 project components.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate | Status |
|-----------|------|--------|
| I. ESP-IDF v6.1 Native | Pin IDF `v6.1` in README + CI; only IDF drivers and Component-Manager components with version ranges; commit `dependencies.lock` | PASS |
| II. Disciplined C | All C; `-Werror` on project components; `esp_err_t` checked, `ESP_ERROR_CHECK` only in boot init that must abort (none in check paths, per FR-004); `.clang-format` committed; component prefixes (`hwc_`, `board_`, `cred_`, …) | PASS |
| III. CMake + Ninja components | Each check is an IDF component with explicit `REQUIRES`/`PRIV_REQUIRES`; Kconfig + `sdkconfig.defaults`; `sdkconfig`/`build/` ignored; fresh-clone build works | PASS |
| IV. Hardware-aware | Wi-Fi only via esp_hosted + esp_wifi_remote; C6 firmware version logged and required version documented; DMA buffers via `heap_caps` DMA-capable; tasks documented (stack/prio/core) with high-water marks logged after each run | PASS |
| V. Verifiable host + target | Linux-host Unity tests for pure logic; per-component `test_apps/`; pytest-embedded harness; app builds in CI for `esp32p4` | PASS |
| VI. Observability & fail-safe | `ESP_LOGx` + per-file `TAG`; Kconfig log levels; password never logged (FR-045) enforced by API shape (no getter); Wi-Fi via `esp_event` state machine with bounded backoff; watchdogs on; credentials in (encrypted) NVS | PASS |
| VII. Single-source board abstraction | All pins in `components/board_esp32p4_wifi6` (header + Kconfig); pin map committed in `docs/pinmap.md`; check components take pins only from the board API | PASS |
| Security constraints | WPA3-SAE preferred (SAE PWE both, threshold WPA2 by default); eFuse burn documented, never scripted; Secure Boot / flash encryption are SHOULD-for-production and intentionally **off** for this test firmware (spec Clarification Q1) — recorded below | PASS (with note) |

**Post-design re-check (after Phase 1)**: PASS. The design adds no C++, no direct register
access, and no extra project types. The one deliberate deviation, which is not a violation, is
recorded in Complexity Tracking.

## Project Structure

### Documentation (this feature)

```text
specs/001-sd-audio-wifi-test/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
├── contracts/
│   ├── console-commands.md   # Serial console command contract (human + harness)
│   ├── result-lines.md       # Machine-readable result/summary line grammar
│   └── assistant-guard.md    # AI-assistant deny/allow contract (.claude/settings.json)
└── tasks.md             # Phase 2 output (/speckit-tasks, not created here)
```

### Source Code (repository root)

```text
CMakeLists.txt                     # project(hw_verify); replaces hello_world
sdkconfig.defaults                 # P4 rev3, PSRAM, NVS encryption (HMAC), hosted SDIO, console
partitions.csv                     # nvs, phy_init, factory, wifi_cred (encrypted NVS)
.clang-format
.gitignore                         # build/, sdkconfig, sdkconfig.old, managed_components/
.claude/settings.json              # AI-assistant guard (FR-047)
docs/
├── pinmap.md                      # Committed pin map (Principle VII)
└── provisioning.md                # One-time eFuse setup + provisioning guide (FR-048/049)
main/
├── CMakeLists.txt
├── idf_component.yml              # esp_wifi_remote, esp_hosted, esp_codec_dev (pinned ranges)
└── app_main.c                     # boot run → summary → console
components/
├── board_esp32p4_wifi6/           # pins, buses, LDO channel, PA GPIO (Kconfig + board.h)
├── hwc_core/                      # check registry, runner, result + summary formatting (host-testable)
│   └── test/                      # linux-host Unity tests
├── check_storage/                 # SD detect/mount/write/rename/read/verify/delete/unmount
├── check_wifi/                    # hosted bring-up, esp_event state machine, backoff, reporting
├── check_audio/                   # codec + PA init, tone/melody generator, playback
│   └── test/                      # linux-host Unity tests for the generator
├── cred_store/                    # validation + encrypted NVS store; write-only password API
│   └── test/                      # linux-host Unity tests for validation
└── hwc_console/                   # esp_console REPL: run, status, wifi_set, wifi_erase, help
tools/
├── check_no_secrets.py            # build gate: no credential-looking Kconfig/keys; forbidden ELF symbols
pytest_hw_verify.py                # on-target harness (sends only `run`/`status`)
```

**Structure Decision**: Single ESP-IDF project. Each check, the credential store, the console and
the board definition are separate IDF components so they can be enabled, tested and reviewed
independently (Principle III). The existing `hello_world` scaffold (`main/hello_world_main.c`,
`pytest_hello_world.py`, the stock README) is replaced.

## Complexity Tracking

| Deviation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| Waveshare BSP (`waveshare/esp32_p4_platform`) not used; pins re-declared in own board component | Principle VII needs one project-owned pin source; the BSP drags in LVGL/display and pinned LVGL caps (see reference `12_I2SCodec/idf_component.yml`) | Using the BSP: large unrelated dependency graph and a second source of pin truth |
| Credential partition is opened via `nvs_flash_read_security_cfg_v2` + `nvs_flash_secure_init_partition`, never `nvs_flash_init()` on an encrypted default partition | IDF's default path generates and **burns** an HMAC key if none is present, which FR-049 forbids | Plain `CONFIG_NVS_ENCRYPTION` default-partition flow: silently performs a permanent eFuse write on first boot |
| Secure Boot and flash encryption off | Spec Clarification Q1: keep normal serial reflashing; firmware holds no secrets | Enabling them: permanent extra eFuses and slower/locked flashing for a test firmware |
| Linenoise history length 1, not 0 | IDF 6.1 `linenoiseHistorySetMaxLen()` rejects 0 (minimum 1); `wifi_set`/`wifi_erase` take no arguments, so the single remembered entry is a command word and no credential can enter history | A custom REPL without linenoise duplicates `esp_console` and its completion/editing behavior for a non-security difference |
