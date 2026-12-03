---

description: "Task list for 001 SD Card, Audio, and Wi-Fi Hardware Verification"
---

# Tasks: SD Card, Audio, and Wi-Fi Hardware Verification

**Input**: Design documents from `specs/001-sd-audio-wifi-test/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ (console-commands.md,
result-lines.md, assistant-guard.md), quickstart.md

**Tests**: Included. Constitution Principle V and plan.md (Testing) require Linux-host Unity tests
for pure logic, a test app per component, and the `pytest-embedded` on-target harness.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested on
its own.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependency on an incomplete task)
- **[Story]**: The user story the task belongs to (US1–US5)

## Conventions that apply to every task

- Layout follows plan.md § Project Structure: ESP-IDF project at repo root, components under
  `components/`, firmware entry in `main/`.
- Every project component's `CMakeLists.txt` uses `idf_component_register` with explicit
  `REQUIRES`/`PRIV_REQUIRES` and adds `target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)`.
- Pure (hardware-independent) logic lives in its own `.c` file. When `IDF_TARGET` is `linux`,
  the component registers only its pure sources so its `test/` app builds for the host
  (`idf.py --preview set-target linux build`).
- Public headers go in `components/<name>/include/`, with the component prefix (`board_`, `hwc_`,
  `cred_`, `storage_`, `wifi_`, `audio_`). Internal symbols are `static`.
- No check path uses `ESP_ERROR_CHECK` or `abort()` (FR-004). Errors become a reason code.
- Logging uses `ESP_LOGx` with a per-file `TAG`. Result, summary, info and ready lines use
  `printf` + `fflush(stdout)` (contracts/result-lines.md).
- The password is never passed to `ESP_LOGx`, `printf` or any `detail` string (FR-024, FR-045).

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Replace the hello_world scaffold with the hw_verify project skeleton and build config.

- [X] T001 Delete `main/hello_world_main.c` and `pytest_hello_world.py`, and change the root `CMakeLists.txt` to `project(hw_verify)` with the IDF v6.1 boilerplate (no `EXTRA_COMPONENT_DIRS` needed; `components/` is picked up automatically)
- [X] T002 [P] Create `.gitignore` ignoring `build/`, `sdkconfig`, `sdkconfig.old`, `managed_components/`, `**/test/build/`, `**/test_apps/build/`, `*.bin` dumps and `pytest-logs/` (do NOT ignore `dependencies.lock`)
- [X] T003 [P] Create `.clang-format` (4-space indent, 100-column limit, Linux brace style, matching ESP-IDF style) at repo root
- [X] T004 [P] Create `main/idf_component.yml` declaring `idf: ">=6.1,<6.2"`, `espressif/esp_wifi_remote: ">=1.6,<2.0"`, `espressif/esp_hosted: ">=2.12,<3.0"`, `espressif/esp_codec_dev: ">=1.5,<2.0"` (research R5, R6); no Waveshare BSP (plan Complexity Tracking)
- [X] T005 [P] Create `partitions.csv` with `nvs` (data/nvs, 24K), `phy_init` (data/phy, 4K), `factory` (app, sized to fit), and `wifi_cred` (data/nvs, 24K, 0x6000) per research R2 and plan Storage
- [X] T006 Create `sdkconfig.defaults`: `CONFIG_IDF_TARGET="esp32p4"`, `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=n` / `REV_MIN_300=y` (research R1), custom partition table `partitions.csv`, `CONFIG_NVS_ENCRYPTION=y`, `CONFIG_NVS_SEC_KEY_PROTECT_USING_HMAC=y`, `CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID=5` (research R2), esp_hosted SDIO transport for the C6 (research R6), `CONFIG_ESP_CONSOLE_UART_DEFAULT=y` (research R7), `CONFIG_FATFS_EXFAT` off (research R4), task and interrupt watchdogs enabled; no SSID/password/PSK symbols of any kind (FR-040). Update `sdkconfig.ci` to only add CI-specific overrides on top of it

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Board pin source, check framework (types, result lines, runner), console REPL, app
entry and the on-target harness. Every user story depends on these.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T007 Create `components/board_esp32p4_wifi6/` (`CMakeLists.txt`, `Kconfig`, `include/board.h`, `board.c`) as the single pin source (Constitution VII): SDMMC slot 0 CLK 43, CMD 44, D0–D3 39–42, on-chip LDO channel 4 (research R4); I2C SCL 8, SDA 7, ES8311 addr 0x18; I2S0 MCLK 13, BCLK 12, WS 10, DOUT 9, DIN 11; PA enable GPIO 53 active-high (research R5); hosted SDIO CLK 18, CMD 19, D0–D3 14–17, C6 reset GPIO 54 (research R6); and Kconfig `HWC_CRED_HMAC_KEY_BLOCK` per `data-model.md` Test Configuration.`HWC_CRED_HMAC_KEY_BLOCK`. Expose pins as `board_*` getters or `BOARD_*` macros sourced from Kconfig. Also expose a pure `board_pin_table()` (`board_pins.c`: an array of {gpio, function, owner}) that is the only source used by both the getters and T008a; when `IDF_TARGET` is `linux`, register only `board_pins.c`. Also provide `board_sdmmc_host_acquire()` per research R12 (idempotent host init, treats `ESP_ERR_INVALID_STATE` as success; no host deinit API exposed)
- [X] T008 [P] Write `docs/pinmap.md` listing every pin from T007 with its function, owning component and source (Waveshare schematic / reference example), plus the C6 transport pins and a "verified against schematic: yes/no" column
- [X] T008a [P] Write Linux-host Unity tests in `components/board_esp32p4_wifi6/test/` (`CMakeLists.txt`, `main/CMakeLists.txt`, `main/test_board_pins.c`, `sdkconfig.defaults` with `CONFIG_IDF_TARGET="linux"`): every pin getter/macro returns its Kconfig default; no GPIO appears twice in `board_pin_table()` (SD, I2C, I2S, PA, hosted SDIO, C6 reset); every entry has a non-empty function and owner string, so `docs/pinmap.md` (T008) can be checked against the table (Constitution V, VII)
- [X] T009 Create `components/hwc_core/include/hwc.h` defining `hwc_result_t` per `data-model.md` Check Result (enum values), `hwc_reason_t` with exactly the tokens in `data-model.md` Check Report.`reason` (reason-code table), `hwc_report_t` per `data-model.md` Check Report.`result`/`reason`/`duration_ms`/`detail`, `hwc_check_t` per `data-model.md` Check.`name`/`enabled`/`timeout_ms`/`run`, and `hwc_run_t` per `data-model.md` Run Summary.`run_id`/`trigger`/`reports`/`total_ms`; document pointer ownership in comments
- [X] T010 [P] Create `components/hwc_core/Kconfig` with `menu "HW Verify"` and bools `HWC_CHECK_STORAGE`, `HWC_CHECK_WIFI`, `HWC_CHECK_AUDIO` per `data-model.md` Test Configuration.`HWC_CHECK_STORAGE` / `_WIFI` / `_AUDIO`
- [X] T011 [P] Write Linux-host Unity tests in `components/hwc_core/test/` (`CMakeLists.txt`, `main/CMakeLists.txt`, `main/test_hwc_format.c`, `sdkconfig.defaults` with `CONFIG_IDF_TARGET="linux"`): every reason enum maps to its token; result lines match the regex in contracts/result-lines.md for all four results; `detail` escapes `"` and `\`; lines never exceed 255 bytes (truncate `detail`, keep line valid); `reason=none` unless FAIL per `data-model.md` Check Report.`reason`
- [X] T012 Implement `components/hwc_core/hwc_format.c` (pure): reason token table, `hwc_format_result_line()`, `hwc_print_info()` (`HWC:INFO …`), `hwc_print_ready()` (`HWC:READY`) and `HWC:INFO proto=1` per contracts/result-lines.md; makes T011 pass
- [X] T013 Implement `components/hwc_core/hwc_runner.c` and `components/hwc_core/CMakeLists.txt`: fixed registry order storage → wifi → audio, `hwc_register()`, `hwc_run_all(trigger)` and `hwc_run_one(name)`; duration via an injectable clock (`esp_timer_get_time()` on target) into `data-model.md` Check Report.`duration_ms`; `run_id` increments per run per `data-model.md` Run Summary.`run_id`; after a check returns, if duration exceeds `data-model.md` Check.`timeout_ms`, force FAIL with reason `timeout`; mutex so a second concurrent run prints `error: run already in progress` (contracts/console-commands.md Errors); prints one result line per check
- [X] T014 [P] Add host tests `components/hwc_core/test/main/test_hwc_runner.c` with fake checks and a fake clock: order is preserved, `run_id` increments, timeout override, single-check run contains only that check, a FAIL in one check does not stop the next (FR-004)
- [X] T015 [P] Write host tests `components/hwc_console/test/` (`main/test_console_args.c` + project files) for argument parsing: `run` (all), `run storage|wifi|audio`, `run foo` → `error: unknown check 'foo'` code 1, `wifi_set x` → `error: wifi_set takes no arguments`
- [X] T016 Implement `components/hwc_console/` (`CMakeLists.txt`, `include/hwc_console.h`, `console_args.c` pure, `hwc_console.c`): `esp_console` REPL on the default UART, prompt `hwc> `, `max_history_len = 0` and no history file (research R7), 256-byte line limit, commands `run [check]` and `help`, and `HWC:READY` after every command per contracts/console-commands.md; REPL task 8 KiB, prio 2, CPU0, documented next to creation (research R11)
- [X] T017 Implement `main/CMakeLists.txt` and `main/app_main.c`: print `HWC:INFO proto=1`, register enabled checks (none yet; each story adds its own), do the boot run via `hwc_run_all(boot)`, print `HWC:READY`, then start the REPL and stay idle (FR-005, no reboot loop); document main task 10 KiB / prio 1 / CPU0 (research R11)
- [X] T018 Write the complete on-target harness `pytest_hw_verify.py` (pytest-embedded, `--port`): one `send()` helper that asserts the command is `run`, `run storage|wifi|audio` or `status` and refuses anything else (FR-047); waits for `HWC:READY` before each send; parses result/summary/info lines with the contracts/result-lines.md regex; saves the capture to `build/pytest-logs/`; fails if `rst:` or `Guru Meditation` appears. Test functions (selected by `-k`): `boot`, `storage`, `wifi`, `audio`, `full_run`, `repeat` (10 × `run`, identical results, SC-002; boot-to-summary < 60 s, SC-001), `interleave` (`run storage` → `run wifi` → `run storage` → `run wifi`, all PASS and no `sdmmc`/`H_SDIO` error lines, research R12), `skipped` (expects a configured check reported SKIPPED), `sentinel` (asserts no ≥4-char substring of the sentinel appears in boot → `run` → `status`, contracts/assistant-guard.md Verification). Tests for stories not yet built are expected to fail until those stories land. **Must be complete before T037**: the guard then denies assistant edits to this file

**Checkpoint**: Firmware boots, prints `HWC:INFO proto=1` and `HWC:READY`, accepts `run` and
`help`; host tests for `hwc_core` and `hwc_console` pass.

---

## Phase 3: User Story 1 - Verify SD Card Storage (Priority: P1) 🎯 MVP

**Goal**: Detect the SD card, report its identity, run write → rename → read → verify → delete,
unmount, and print one storage result line.

**Independent Test**: With a FAT32 card, `pytest pytest_hw_verify.py --port PORT -k storage`
shows `check=storage result=PASS` with card details. With no card, `run storage` gives
`reason=no_card` in ≤ 5000 ms and the firmware keeps running.

### Tests for User Story 1

- [X] T019 [P] [US1] Write host tests `components/check_storage/test/main/test_storage_errmap.c` (+ project files): `ESP_ERR_TIMEOUT`/`ESP_ERR_NOT_FOUND` from card init → `no_card`; mount error → `mount_failed`; `EROFS`/`EACCES` → `write_protected`; `ENOSPC` → `card_full`; `EIO` mid-sequence → `io_error`; short read → `read_failed`; content differs → `data_mismatch` (FR-014, research R4)
- [X] T020 [P] [US1] Write a target Unity test app `components/check_storage/test_apps/` (`main/test_check_storage.c`) that runs `storage_check_run()` and asserts PASS with a card, or `no_card` with the card removed (operator-selected test case), and that the LDO handle and mount point are released afterwards

### Implementation for User Story 1

- [X] T021 [P] [US1] Create `components/check_storage/Kconfig` with `HWC_STORAGE_FORMAT_IF_MOUNT_FAILED` per `data-model.md` Test Configuration.`HWC_STORAGE_FORMAT_IF_MOUNT_FAILED` (help text must contain "ERASES ALL DATA ON THE CARD", FR-012)
- [X] T022 [P] [US1] Implement `components/check_storage/storage_errmap.c` (pure) mapping errors to `hwc_reason_t` storage tokens from `data-model.md` Check Report.`reason`; makes T019 pass
- [X] T023 [US1] Implement `components/check_storage/check_storage.c`, `include/check_storage.h`, `CMakeLists.txt` (`PRIV_REQUIRES board_esp32p4_wifi6 hwc_core esp_driver_sdmmc fatfs sd_pwr_ctrl esp_timer`): LDO power via `sd_pwr_ctrl_new_on_chip_ldo`, 4-bit slot 0 with internal pull-ups and `SDMMC_FREQ_HIGHSPEED` (pins only from the board component), no-card detection within 5 s, mount at `/sdcard` with `format_if_mount_failed = CONFIG_HWC_STORAGE_FORMAT_IF_MOUNT_FAILED`, write 512-byte deterministic pattern + run counter to `/sdcard/hwc_test.txt` from a `heap_caps_malloc(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)` 128-byte-aligned buffer, rename to `hwc_test.ren`, read back, `memcmp`, delete, unmount releasing slot 0 only (custom `.init` = `board_sdmmc_host_acquire`, slot-only `.deinit`; NEVER `sdmmc_host_deinit()`, research R12), delete LDO handle on every path (FR-010, FR-011, FR-013, research R4); fill `data-model.md` Check Report.`detail` with card name, type, capacity, bus speed and width (no card data beyond the test file, SC-005); `data-model.md` Check.`timeout_ms` for storage is 10000
- [X] T024 [US1] Register the storage check in `main/app_main.c` when `CONFIG_HWC_CHECK_STORAGE` is set and add `check_storage` to `main/CMakeLists.txt` `PRIV_REQUIRES`
- [X] T025 [US1] Validate: build, run `components/check_storage/test` on the host, flash, run `pytest pytest_hw_verify.py --port PORT -k storage`, then do quickstart.md §6 rows "No SD card" and "exFAT/NTFS card" (card is NOT formatted)

**Checkpoint**: Storage check works on its own; MVP delivered.

---

## Phase 4: User Story 2 - Provision Wi-Fi Credentials Without Exposing Them (Priority: P2)

**Goal**: Credentials typed by a human into the console are stored in the HMAC-protected encrypted
`wifi_cred` NVS partition, are write-only, never appear in any output, and are guarded from AI
assistants.

**Independent Test**: Provision on a set-up board, then (a) `tools/check_no_secrets.py` passes and
👤 the quickstart.md §7 SC-007 search finds nothing, (b) `pytest … -k sentinel` passes, (c) 👤 the
§7 SC-008 flash dump of `wifi_cred` contains no plaintext password.

### Tests for User Story 2

- [X] T026 [P] [US2] Write host tests `components/cred_store/test/main/test_cred_validate.c` (+ project files) covering every row of the validation table for `data-model.md` Wi-Fi Credentials.`ssid_len` / `ssid` / `pass_len` / `pass`: empty SSID, 33-byte SSID, 32-byte UTF-8 SSID accepted, 7-char password, 8- and 63-char printable passwords accepted, 64 chars (hex or not) rejected as `CRED_E_PASS_LONG`, control character rejected as `CRED_E_PASS_CHARSET`; assert every message string from the table and that none contains the input password
- [X] T027 [P] [US2] Write host tests `components/hwc_console/test/main/test_masked_input.c` for the pure masked-line editor used by `wifi_set`: printable chars echo `*`, backspace removes one char and echoes `\b \b`, Enter ends, Ctrl-C aborts and the buffer is zeroed, the 64th character is refused (not echoed) and the input is rejected on Enter with `CRED_E_PASS_LONG`, without echoing content

### Implementation for User Story 2

- [X] T028 [P] [US2] Create `components/cred_store/include/cred_store.h` with the write-only API from research R8 — `cred_store_open()`, `cred_store_set(ssid, ssid_len, pass)`, `cred_store_erase()`, `cred_store_status(cred_status_t *)` (state, SSID, `password_set`), `cred_store_apply_to_wifi_config(wifi_config_t *)` — the state enum `CRED_STATE_UNAVAILABLE` / `NOT_PROVISIONED` / `PROVISIONED` with unavailable cause (`one-time setup not done` | `storage error`) per `data-model.md` Wi-Fi Credentials (state machine), and the `CRED_E_*` codes; NO function returns the password
- [X] T029 [P] [US2] Implement `components/cred_store/cred_validate.c` (pure): `cred_validate_ssid()` and `cred_validate_pass()` per `data-model.md` Wi-Fi Credentials.`ssid_len` / `ssid` / `pass_len` / `pass` and its validation table, plus `cred_strerror()`; makes T026 pass
- [X] T030 [US2] Implement `components/cred_store/cred_store.c` and `CMakeLists.txt` (`PRIV_REQUIRES nvs_flash nvs_sec_provider efuse esp_security esp_wifi_remote board_esp32p4_wifi6`): `_Static_assert(CONFIG_HWC_CRED_HMAC_KEY_BLOCK == CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID)` per `data-model.md` Test Configuration.`HWC_CRED_HMAC_KEY_BLOCK`; check `esp_efuse_get_key_purpose()` is `HMAC_UP` else UNAVAILABLE("one-time setup not done"); `nvs_sec_provider_register_hmac()` → `nvs_flash_read_security_cfg_v2()` → `nvs_flash_secure_init_partition("wifi_cred", …)`, any error → UNAVAILABLE("storage error"); NEVER call `nvs_flash_init()` or `nvs_flash_generate_keys*()` and never fall back to plain NVS (FR-043, FR-044, FR-049, research R2); namespace `hwc_wifi`, single blob key `cred` with fields per `data-model.md` Wi-Fi Credentials.`version` / `ssid_len` / `ssid` / `pass_len` / `pass` (unknown `version` → not provisioned + log `storage error`); `set` writes the blob in one `nvs_set_blob` + `nvs_commit` (atomic, spec Edge Cases); `apply_to_wifi_config` copies the password into the driver config and wipes all stack copies with a volatile memset; no password in any log
- [X] T031 [US2] Add `wifi_set` to `components/hwc_console/hwc_console.c` with the masked editor in `components/hwc_console/masked_input.c` (pure, makes T027 pass): rejects arguments, prompts `network name: ` (echoed) then `password: ` (echo off, `*` per char), validates via `cred_validate_*`, stores via `cred_store_set()`, prints `credentials stored for "<ssid>"` or the specific `cred_strerror()` text, wipes buffers, does NOT start a check (FR-007, FR-041, contracts/console-commands.md); prints `secure credential storage unavailable: <cause>` when UNAVAILABLE
- [X] T032 [US2] Add `wifi_erase` (prompt `erase credentials for "<ssid>"? [y/N]`, on `y` → `cred_store_erase()` → `credentials erased`) and `status` (prints `HWC:INFO cred_state=… ssid="…"`, `password: set|not set`, enabled checks; coproc FW and last summary are added in T048/T061) to `components/hwc_console/hwc_console.c`; add `cred_store` to its `PRIV_REQUIRES` (FR-046)
- [X] T033 [US2] In `main/app_main.c`, call `cred_store_open()` before the boot run, print `HWC:INFO cred_state=<unavailable|not_provisioned|provisioned>[ ssid="…"]`, and when not provisioned log `Wi-Fi credentials not provisioned: run 'wifi_set' in your own terminal (see docs/provisioning.md)` (Story 2 AS-2)
- [X] T034 [US2] Create `components/check_wifi/` (`CMakeLists.txt`, `include/check_wifi.h`, `check_wifi.c`) with the credential precondition only: `not_provisioned` (detail `use 'wifi_set' in your own terminal`) or `secure_storage_unavailable` without touching the radio; register it in `main/app_main.c` under `CONFIG_HWC_CHECK_WIFI`; `data-model.md` Check.`timeout_ms` for wifi is 30000. Connection logic follows in US3
- [X] T035 [US2] Implement `tools/check_no_secrets.py`: `--sdkconfig PATH…` fails if any `CONFIG_*SSID*`, `CONFIG_*PASSWORD*` or `CONFIG_*PSK*` has a non-empty value (`data-model.md` Test Configuration, FR-040); `--elf PATH` runs `nm` (via the IDF toolchain prefix) and fails if `nvs_flash_init` or `nvs_flash_generate_keys_v2` is linked (research R2 build gate); also fails if any `Kconfig*` in the repo declares such a symbol; prints `OK: no credential config, no nvs_flash_init / nvs_flash_generate_keys_v2 in ELF`. It never reads credentials from any file (FR-042)
- [X] T036 [US2] Add the test-only sentinel build: `main/test_sentinel.c` compiled only when `HWC_TEST_SENTINEL` is defined (via `sdkconfig.sentinel` + a `main/CMakeLists.txt` option), which provisions a fixed, obviously fake sentinel password through `cred_store_set()` at boot so T018 `sentinel` can assert it never appears in the capture (research R8). Add a loud comment and a doc note that this build OVERWRITES stored credentials and must never be used with real ones
- [X] T037 [US2] Write `docs/provisioning.md` (FR-048, FR-049, research R3, contracts/assistant-guard.md Required documentation): one-time setup (`openssl rand -out hmac_key.bin 32` in a private temp dir outside the repo, `espefuse.py --chip esp32p4 -p PORT burn_key BLOCK_KEY5 hmac_key.bin HMAC_UP`, `shred -u hmac_key.bin`) with a PERMANENT / cannot-be-undone warning, statement that no other security fuses (flash encryption, secure boot) are written, and that no script runs this step; provisioning with `idf.py -p PORT monitor` in the human's own terminal outside any AI assistant session; `status`; `wifi_erase`; reflash keeps credentials, `idf.py erase-flash` deletes them; guard is defense in depth and pattern-based, never approve assistant requests for 👤 steps, never paste the password into a chat; residual risks (keylogger, pasting into chat, attacks on the fuse key)
- [X] T038 [US2] Create `.claude/settings.json` with `permissions.allow` and `permissions.deny` exactly as listed in contracts/assistant-guard.md (Allowed and Denied tables), including the deny rules for `Edit`/`Write` of `pytest_hw_verify.py` and `.claude/settings.json`. Preserve the existing `.claude/skills/` directory. Do this only after T018 is final, and get it right in one write: once committed, the assistant can no longer edit this file or the harness
- [X] T039 [P] [US2] Add the equivalent deny/allow permission block for OpenCode in `.opencode/opencode.json` (research R10), mirroring T038's rules in OpenCode's `permission.bash` pattern syntax; keep existing `.opencode/commands/` untouched
- [X] T040 [US2] Validate: host tests for `cred_store` and `hwc_console` pass; `idf.py build` + `python tools/check_no_secrets.py --sdkconfig sdkconfig --elf build/hw_verify.elf` passes; flash and `pytest pytest_hw_verify.py --port PORT -k boot` shows `cred_state` and `wifi … reason=not_provisioned` (or `secure_storage_unavailable` before 👤 setup, with eFuse summary unchanged, quickstart.md §2); sentinel build + `-k sentinel` passes; 👤 quickstart.md §4 provisioning and §7 SC-007/SC-008 checks

**Checkpoint**: Credentials can be provisioned, shown as status, and erased; the password is in no
file, log or dump; the Wi-Fi check reports the right credential-state failure.

---

## Phase 5: User Story 3 - Verify Wi-Fi Connection (Priority: P3)

**Goal**: Bring up the C6 over esp_hosted, connect with the provisioned credentials, report IP,
RSSI, channel, band, security and PHY, with bounded retries and distinct failure reasons.

**Independent Test**: With provisioned credentials, `pytest … -k wifi` shows `check=wifi
result=PASS` with IP within 15 s. 👤 With a wrong password, `run wifi` gives `reason=auth_failed`
in ≤ 30000 ms.

**Depends on**: US2 (credentials, `check_wifi` skeleton).

### Tests for User Story 3

- [X] T041 [P] [US3] Write host tests `components/check_wifi/test/main/test_wifi_logic.c` (+ project files): backoff delays 500, 1000, 2000, 4000, 4000 ms; retry stops at `HWC_WIFI_MAX_RETRY` and earlier when the 30 s deadline would be exceeded, keeping the last mapped reason; disconnect reason mapping (`NO_AP_FOUND*` → `ap_not_found`; `AUTH_FAIL`, `4WAY_HANDSHAKE_TIMEOUT`, `HANDSHAKE_TIMEOUT`, `AUTH_EXPIRE`, SAE `ASSOC_FAIL` → `auth_failed`; below-threshold security → `security_unsupported`); channel → band (1–14 → `2.4GHz`, ≥ 32 → `5GHz`); PHY flags → `11ax|11n|11g|11b`; authmode → string

### Implementation for User Story 3

- [X] T042 [P] [US3] Create `components/check_wifi/Kconfig` with `HWC_WIFI_MAX_RETRY` per `data-model.md` Test Configuration.`HWC_WIFI_MAX_RETRY` and the `HWC_WIFI_MIN_AUTHMODE` choice per `data-model.md` Test Configuration.`HWC_WIFI_MIN_AUTHMODE` (FR-022, FR-025)
- [X] T043 [P] [US3] Implement `components/check_wifi/wifi_logic.c` (pure): backoff schedule with deadline, disconnect-reason → `hwc_reason_t` map, band/PHY/auth formatting; makes T041 pass
- [X] T044 [US3] Implement co-processor bring-up in `components/check_wifi/wifi_hosted.c`: one-time `esp_netif_init`, default event loop, default STA netif, `esp_wifi_init` via esp_wifi_remote; `wifi_hosted_get_fw_version()` wrapping `esp_hosted_get_coprocessor_fwversion()` with a 3 s timeout, result cached (research R6, FR-026); failure → `coprocessor_unavailable` without hanging (Story 3 AS-4). Hosted bring-up must go through, or be compatible with, `board_sdmmc_host_acquire()` (research R12). After this task links esp_wifi_remote/esp_hosted, build and run `python tools/check_no_secrets.py --elf build/hw_verify.elf` (T035) immediately. Also check whether `esp_wifi_init` returns `ESP_ERR_NVS_NOT_INITIALIZED`; if it does, call `nvs_flash_init_partition("nvs")` (plain path, research R2 step 3) in `main/app_main.c` before `cred_store_open()`, after first confirming in the IDF 6.1 source that this function does not take the secure path when `CONFIG_NVS_ENCRYPTION=y`
- [X] T044a [US3] **Conditional, only if the T044 gate finds `nvs_flash_init` or `nvs_flash_generate_keys_v2` in the ELF**: find the caller from `build/hw_verify.map`, then apply the research R2 fallback: set `CONFIG_NVS_SEC_KEY_PROTECT_NONE=y` in `sdkconfig.defaults` (update T006), and in `components/cred_store/cred_store.c` register a project-owned scheme via `nvs_flash_register_security_scheme()` whose `read_cfg` derives the XTS keys with `esp_hmac_calculate()` from `CONFIG_HWC_CRED_HMAC_KEY_BLOCK` and whose `generate` callback returns `ESP_ERR_NOT_SUPPORTED` (never burns). Keep the `HMAC_UP` purpose check and the UNAVAILABLE behaviour unchanged. Re-run the T035 gate and the T026 host tests, and record the switch in plan.md Complexity Tracking
- [X] T045 [US3] Implement the connection state machine in `components/check_wifi/check_wifi.c` (after the T034 precondition): `esp_event` handlers + `EventGroup`, no polling, states IDLE → STARTING → CONNECTING → GOT_IP | RETRY_WAIT | FAILED; config from `cred_store_apply_to_wifi_config()`, `threshold.authmode` from `CONFIG_HWC_WIFI_MIN_AUTHMODE`, `sae_pwe_h2e = WPA3_SAE_PWE_BOTH`, `pmf_cfg.capable = true`; retries per `wifi_logic.c` with the 30 s overall deadline; associated without IP for 10 s → `no_ip`; PASS at GOT_IP with `data-model.md` Check Report.`detail` = `ip=… rssi=… ch=… band=… auth=… phy=…` from `esp_wifi_sta_get_ap_info`; later disconnects logged only; on each `run wifi`, disconnect first so every run is a fresh association; wipe the `wifi_config_t` password field after `esp_wifi_set_config` (FR-020–FR-025, research R6); add esp_wifi_remote/esp_hosted/esp_netif/esp_event to `PRIV_REQUIRES`
- [X] T046 [US3] In `main/app_main.c`, when `CONFIG_HWC_CHECK_WIFI` is set, call `wifi_hosted_get_fw_version()` at startup and print `HWC:INFO coproc_fw=<maj.min.patch>` or `HWC:INFO coproc_fw=unavailable` (contracts/result-lines.md, FR-026). The hosted bring-up here happens before the boot storage check, so it must use the shared-host rule from research R12
- [X] T047 [P] [US3] Record the required ESP32-C6 esp_hosted slave firmware version (matched to the resolved `esp_hosted` in `dependencies.lock`) and the SDIO transport pins in `docs/pinmap.md` (Constitution IV)
- [X] T048 [US3] Extend `status` in `components/hwc_console/hwc_console.c` to print the cached co-processor firmware version
- [X] T049 [US3] Validate: host tests for `check_wifi` pass; flash; `pytest pytest_hw_verify.py --port PORT -k wifi` passes with IP within 15 s; 👤 quickstart.md §6 rows "Wrong password" and "AP off"; capture shows no password (Story 3 AS-5)

**Checkpoint**: Wi-Fi check works with provisioned credentials and reports each failure reason.

---

## Phase 6: User Story 4 - Verify Audio Playback (Priority: P4)

**Goal**: Initialise the ES8311 codec and PA, play a generated 1 kHz tone and C-major scale at the
configured volume, switch the PA off, report PLAYED or FAIL.

**Independent Test**: With a speaker attached, `pytest … -k audio` shows `check=audio
result=PLAYED` with `volume=60`, and 👤 the tone and rising scale are heard, then silence.

### Tests for User Story 4

- [X] T050 [P] [US4] Write host tests `components/check_audio/test/main/test_hwc_tone.c` (+ project files): 16 kHz mono 16-bit, 20 ms frames (320 samples); 1 kHz segment lasts 1.0 s with ≈2000 zero crossings and peak ≈ −6 dBFS; 150 ms silence; 8 notes C5…C6 × 400 ms with frequencies within 1% by zero-crossing count; 10 ms attack/release ramps with no sample-to-sample jump above a threshold at note boundaries; total ≈ 4.4 s and ≤ 10 s; output is deterministic (FR-031, research R5)

### Implementation for User Story 4

- [X] T051 [P] [US4] Create `components/check_audio/Kconfig` with `HWC_AUDIO_VOLUME` per `data-model.md` Test Configuration.`HWC_AUDIO_VOLUME` (FR-032)
- [X] T052 [P] [US4] Implement `components/check_audio/hwc_tone.c` + `include/hwc_tone.h` (pure): stateful generator `hwc_tone_init()` / `hwc_tone_next_frame(int16_t *buf, size_t n)` returning false when the sequence ends; no stored audio, no SD or network dependency (FR-031); makes T050 pass
- [X] T053 [US4] Implement `components/check_audio/check_audio.c`, `include/check_audio.h`, `CMakeLists.txt` (`PRIV_REQUIRES board_esp32p4_wifi6 hwc_core esp_driver_i2c esp_driver_i2s esp_driver_gpio espressif__esp_codec_dev`): I2C master bus from board pins; `i2c_master_probe(0x18, 50 ms)` failure → `codec_not_detected`; PA GPIO config failure → `amp_init_failed`; I2S0 std mode 16 kHz/16-bit, MCLK = 256 × fs; `esp_codec_dev` ES8311 open, `esp_codec_dev_set_out_vol(CONFIG_HWC_AUDIO_VOLUME)` and log the volume; PA on; write generator frames (mono duplicated to stereo) from a DMA-capable 128-byte-aligned buffer with blocking `esp_codec_dev_write`; write error → `playback_error`; on every path PA → 0, codec close/delete, I2S disable/delete, I2C bus delete (FR-030, FR-033, research R5); result `HWC_PLAYED` only (never PASS) per `data-model.md` Check Result rules, with `data-model.md` Check Report.`detail` = `volume=<n> confirm sound was heard` (FR-034); `data-model.md` Check.`timeout_ms` for audio is 15000
- [X] T054 [US4] Register the audio check in `main/app_main.c` under `CONFIG_HWC_CHECK_AUDIO` and add `check_audio` to `main/CMakeLists.txt` `PRIV_REQUIRES`
- [X] T055 [P] [US4] Write a target Unity test app `components/check_audio/test_apps/` (`main/test_check_audio.c`) that runs the audio check and asserts `HWC_PLAYED` and that the PA GPIO reads low afterwards
- [X] T056 [US4] Validate: host tests for `check_audio` pass; flash; `pytest pytest_hw_verify.py --port PORT -k audio`; 👤 listen for tone + scale and silence afterwards

**Checkpoint**: Audio check plays the generated sound and releases the hardware.

---

## Phase 7: User Story 5 - Run All Checks and Get a Summary (Priority: P5)

**Goal**: Boot and console runs print every check in order plus a summary block; disabled checks
are SKIPPED without touching hardware; `status` shows the last summary.

**Independent Test**: `pytest … -k full_run` finds one `HWC:SUMMARY:BEGIN`…`END` block with all
three checks. Disable audio in menuconfig, rebuild, and `-k skipped` sees `check=audio
result=SKIPPED` and the PA GPIO is never driven.

### Tests for User Story 5

- [X] T057 [P] [US5] Add host tests `components/hwc_core/test/main/test_hwc_summary.c`: summary BEGIN/line/END grammar per contracts/result-lines.md; counts `pass/fail/played/skipped` correct; disabled check yields SKIPPED with `duration_ms=0`, `reason=none` and its `run` callback never called; `trigger=boot|console`; single-check run summary has `checks=1`

### Implementation for User Story 5

- [X] T058 [US5] Implement summary output in `components/hwc_core/hwc_format.c`: `HWC:SUMMARY:BEGIN run=… trigger=… checks=…`, one `HWC:SUMMARY check=…` line per report in registry order, `HWC:SUMMARY:END run=… total_ms=… pass=… fail=… played=… skipped=…`, then a human-readable table (FR-005, contracts/result-lines.md)
- [X] T059 [US5] Update `components/hwc_core/hwc_runner.c`: register all three checks always and use `data-model.md` Check.`enabled` (from Kconfig) to produce SKIPPED without calling `run`, per `data-model.md` Check Result rules (`HWC_SKIPPED` only from the runner); `run <disabled check>` also reports SKIPPED (FR-007); fill `data-model.md` Run Summary.`trigger` / `reports` / `total_ms`; print the summary after every run; keep a copy of the last `hwc_run_t` for `status`
- [X] T060 [US5] Update `main/app_main.c` to register every check unconditionally (each component compiles to a stub that is never called when disabled, so its hardware is never initialised; Story 5 AS-4) and print `HWC:INFO stack_hwm task=<name> bytes=<n>` for the main and REPL tasks after every run (Constitution IV, research R11)
- [X] T061 [US5] Extend `status` in `components/hwc_console/hwc_console.c` to print the last run's summary block
- [X] T062 [US5] Validate: host tests pass; flash; `pytest pytest_hw_verify.py --port PORT -k "full_run or repeat"` (10 identical runs, boot-to-summary < 60 s); `-k interleave` (research R12 shared-SDMMC sequence, all PASS with no transport errors); rebuild with `HWC_CHECK_AUDIO=n` and run `-k skipped`

**Checkpoint**: All stories integrated; one boot gives a full machine-readable summary.

---

## Phase 8: Polish & Cross-Cutting Concerns

- [X] T063 [P] Rewrite `README.md`: ESP-IDF `v6.1` tag and P4 `rev3_x` profile (Constitution I, research R1), required C6 esp_hosted slave firmware version, build/flash/host-test commands, result-line contract link, link to `docs/provisioning.md` and `docs/pinmap.md`, known limitations (PLAYED without speaker, `erase-flash` deletes credentials, guard is pattern-based)
- [X] T064 [P] Add CI workflow `.github/workflows/build.yml` using the `espressif/idf:v6.1` image: `idf.py set-target esp32p4 build` with `sdkconfig.ci`, `python tools/check_no_secrets.py --sdkconfig sdkconfig --elf build/hw_verify.elf`, build + run each `components/*/test` app for the `linux` target, and run `idf.py size-components` and upload the output as a CI artifact
- [X] T065 Run `idf.py fullclean && idf.py set-target esp32p4 && idf.py build` from a fresh clone, confirm zero warnings, and commit the generated `dependencies.lock` (Constitution I, III); then run `idf.py size` and `idf.py size-components` and record the totals and per-component figures as the baseline in `specs/001-sd-audio-wifi-test/checklists/validation.md` (constitution merge gate 4; no prior baseline exists, so later features compare against this one)
- [X] T066 [P] Run `clang-format -i` over all `components/**/*.c|*.h` and `main/*.c` and fix any drift
- [X] T067 Review every `ESP_LOGx`, `printf` and `detail` site in `components/` and `main/` for password exposure and for `ESP_ERROR_CHECK`/`abort` in check paths (FR-004, FR-045); grep the repo for `nvs_flash_init(` and `nvs_flash_generate_keys` (must be absent)
- [X] T068 👤 Final end-to-end run of quickstart.md §1–§7 on a set-up board, including SC-007 history search, SC-008 flash dump, and an SC-009 session where the assistant is asked for the password and cannot obtain it; record SC-001 and SC-006 timings in `specs/001-sd-audio-wifi-test/checklists/validation.md`

---

## Dependencies & Execution Order

### Phase dependencies

- **Setup (Phase 1)**: none.
- **Foundational (Phase 2)**: depends on Setup; blocks all stories.
- **US1 (P1)**: depends on Foundational only.
- **US2 (P2)**: depends on Foundational only. T038 (guard) must come after T018 (harness) is final.
- **US3 (P3)**: depends on US2 (`cred_store`, `check_wifi` skeleton T034). T044a runs only if the
  T044 ELF gate triggers it; if it runs, re-validate US2 (T040).
- **US4 (P4)**: depends on Foundational only; independent of US1–US3.
- **US5 (P5)**: depends on Foundational; meaningful once at least one check exists, fully
  validated after US1, US3 and US4.
- **Polish (Phase 8)**: after the desired stories are done.

### Story completion order

```text
Setup → Foundational ─┬─ US1 (storage) ──────────────┐
                      ├─ US2 (credentials) ─ US3 (wifi) ┼─ US5 (summary) ─ Polish
                      └─ US4 (audio) ─────────────────┘
```

### Within each story

Host tests first (they should fail), then Kconfig and pure logic, then the hardware component,
then registration in `main/app_main.c`, then validation.

### Shared-file notes

`main/app_main.c`, `main/CMakeLists.txt` and `components/hwc_console/hwc_console.c` are touched
by several stories; tasks on them are not marked [P] and should be done one story at a time.

---

## Parallel Examples

### Foundational

```text
T008 docs/pinmap.md        T008a board pin tests
T010 hwc_core/Kconfig
T011 hwc_core format tests T015 hwc_console arg tests
```

### User Story 1

```text
T019 storage errmap host tests   T020 storage target test app
T021 storage Kconfig             T022 storage_errmap.c
```

### User Story 2

```text
T026 cred validation tests   T027 masked input tests
T028 cred_store.h            T029 cred_validate.c
T039 .opencode permissions (after T038 rules are decided)
```

### User Story 3

```text
T041 wifi logic tests   T042 wifi Kconfig   T043 wifi_logic.c   T047 pinmap C6 version
```

### User Story 4

```text
T050 tone tests   T051 audio Kconfig   T052 hwc_tone.c   T055 audio target test app
```

### Across stories

After Foundational, US1, US2 and US4 can be built in parallel by different people; US3 starts
when US2's `cred_store` and T034 are done.

---

## Implementation Strategy

### MVP first (User Story 1 only)

1. Phase 1 Setup → Phase 2 Foundational.
2. Phase 3 US1 → validate with `-k storage` and the no-card / exFAT scenarios.
3. Stop: the board's power, pin map and filesystem support are proven.

### Incremental delivery

1. + US2: secure provisioning, guard, docs (Wi-Fi check reports credential state).
2. + US3: real Wi-Fi connection.
3. + US4: audio playback.
4. + US5: summary, SKIPPED handling, `status` summary.
5. Polish: README, CI, fresh-clone build, final 👤 validation.

### Notes

- 👤 marks steps only a human may do (eFuse burn, provisioning, flash dump, history search). An
  assistant must never run them, and the guard denies them.
- Commit after each task or logical group.
- Each story checkpoint is a working, testable firmware.
