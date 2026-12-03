# Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification

All Technical Context unknowns are resolved below. Sources: ESP-IDF v6.1 sources at
`$IDF_PATH` (tag `v6.1`), the sibling reference examples
`ESP32-P4-Platform/examples/esp-idf/{09_sdmmc,10_wifistation,12_I2SCodec}`, and
`ESP32-P4-Platform/docs/{P4_C6_HOSTED_WIFI,ESP32P4_REVISION_CONFIG}.md`.

---

## R1. ESP-IDF version and silicon profile

- **Decision**: ESP-IDF `v6.1` (exact tag), default P4 profile `rev3_x`
  (`CONFIG_ESP32P4_SELECTS_REV_LESS_V3=n`, `REV_MIN_300=y`). Record both in README and CI.
- **Rationale**: Constitution I requires a pinned IDF. The reference examples are validated on
  6.1 with the rev3 profile.
- **Alternatives**: A rev1.3 legacy profile is possible later through a separate
  `sdkconfig.defaults.rev1_3`. It is not shipped now (YAGNI).

## R2. Encrypted credential storage without auto-burning eFuse

- **Finding**: With `CONFIG_NVS_ENCRYPTION=y` and `CONFIG_NVS_SEC_KEY_PROTECT_USING_HMAC=y`,
  `nvs_flash_init()` first calls `nvs_flash_read_security_cfg_v2()`. If that fails (no
  `HMAC_UP` key in the configured block), it calls `nvs_flash_generate_keys_v2()`, which in
  `nvs_sec_provider.c::generate_keys_hmac()` **generates a random key and burns it with
  `esp_efuse_write_key()`**. That is a permanent eFuse write performed by firmware, which
  FR-049 forbids.
  `read_security_cfg_hmac()` by contrast returns `ESP_ERR_NVS_SEC_HMAC_KEY_NOT_FOUND` and writes
  nothing.
- **Decision**:
  1. `sdkconfig.defaults`: `CONFIG_NVS_ENCRYPTION=y`, `CONFIG_NVS_SEC_KEY_PROTECT_USING_HMAC=y`,
     `CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID` set to a fixed block (default **KEY5**; the block is
     exposed through the board Kconfig and documented in `docs/provisioning.md`).
  2. Credentials live in a dedicated partition `wifi_cred` (type `data`, subtype `nvs`,
     24 KiB). `cred_store` opens it with `nvs_sec_provider_register_hmac()` →
     `nvs_flash_read_security_cfg_v2()` → `nvs_flash_secure_init_partition("wifi_cred", …)`.
     Before that, it checks `esp_efuse_get_key_purpose(block) == ESP_EFUSE_KEY_PURPOSE_HMAC_UP`.
     If the check fails, the store reports `SECURE_STORAGE_UNAVAILABLE` ("one-time setup not
     done"), and nothing is written or burned.
  3. The application **never calls `nvs_flash_init()`** or `nvs_flash_generate_keys*()`. The
     default `nvs` partition, if any component needs it, is opened with
     `nvs_flash_init_partition("nvs")`, which is the unencrypted path.
  4. **Build gate** (`tools/check_no_secrets.py --elf`): fail the build if the linked ELF
     contains the symbols `nvs_flash_init` or `nvs_flash_generate_keys_v2`. The linker drops
     unreferenced functions (`--gc-sections`), so their presence proves something could run the
     auto-burn path.
- **Fallback (if a managed component calls `nvs_flash_init()`)**: switch to
  `CONFIG_NVS_SEC_KEY_PROTECT_NONE` and register a project-owned, read-only HMAC scheme in
  `cred_store` (`nvs_flash_register_security_scheme()` with a `read` callback that uses
  `esp_hmac_calculate()`, and a `generate` callback that returns an error). This keeps the gate
  green by construction.
- **Rationale**: Meets FR-043 (flash dump yields only XTS ciphertext; key derivation happens in
  hardware from a fuse key software cannot read) and FR-044/FR-049 (no fallback, no burn).
- **Alternatives**: Flash-encryption-protected NVS keys (rejected by Clarification Q1). The
  ESP32-P4 Key Management Unit (unnecessary here, since the HMAC path is the IDF-supported NVS
  scheme on P4).

## R3. One-time eFuse setup (manual, human-only)

- **Decision**: `docs/provisioning.md` instructs the human to run, in their own terminal:
  `espefuse.py --chip esp32p4 -p PORT burn_key BLOCK_KEY5 hmac_key.bin HMAC_UP`. The key is made
  with `openssl rand -out hmac_key.bin 32` in a private temporary directory outside the
  repository and is then securely deleted (`shred -u`). The guide states that the step is
  permanent, that the key block becomes read-protected, and that losing the key file afterwards
  is fine (the board never needs it again).
- **Rationale**: FR-049. No script in the repo invokes `espefuse`, and the assistant guard denies
  it.
- **Alternatives**: Letting firmware burn a random key on first boot. That is simplest, but
  forbidden by FR-049.

## R4. SD card (storage check)

- **Decision**: SDMMC slot 0, 4-bit, IOMUX pins CLK 43, CMD 44, D0–D3 39–42, powered by
  on-chip LDO channel 4 (`sd_pwr_ctrl_new_on_chip_ldo`), internal pull-ups enabled, default
  20 MHz with high-speed attempted (`SDMMC_FREQ_HIGHSPEED`). Mount with
  `format_if_mount_failed = CONFIG_HWC_STORAGE_FORMAT_IF_MOUNT_FAILED` (default `n`; Kconfig help
  warns it erases all data). Test sequence: write `/sdcard/hwc_test.txt` (512 bytes of a
  deterministic pattern plus the run counter), rename it to `hwc_test.ren`, read it back,
  `memcmp`, delete it, unmount, delete the LDO handle.
- **Card-detect**: The board has no CD pin. "No card" is identified by
  `sdmmc_card_init` returning `ESP_ERR_TIMEOUT` / `ESP_ERR_NOT_FOUND` (≤ 5 s) and is mapped
  to the `no card detected` reason. Write-protect is detected from the `EROFS`/`EACCES` errno
  of the write. A full card is detected from `ENOSPC`.
- **exFAT**: `CONFIG_FATFS_EXFAT` is left off. An exFAT card fails to mount → reason
  `mount failed / unsupported filesystem`.
- **Rationale**: Mirrors `09_sdmmc` but routes pins through the board component.

## R5. Audio (codec + amplifier)

- **Decision**: Use `esp_codec_dev` (ES8311 codec interface + I2S data interface) with the new
  I2C master driver and the I2S standard driver, without the Waveshare BSP. Pins (from
  `12_I2SCodec/main/example_config.h`, verified against the Waveshare schematic during
  implementation): I2C SCL 8, SDA 7; I2S0 MCLK 13, BCLK 12, WS 10, DOUT 9, DIN 11; PA enable
  GPIO 53 (active high). 16 kHz, 16-bit, mono duplicated to stereo, MCLK = 256 × fs.
- **Codec detection**: Probe the ES8311 at I2C address 0x18 with
  `i2c_master_probe()` (timeout 50 ms) before opening the codec. A failure maps to `codec not
  detected`. An amplifier GPIO configuration failure maps to `amplifier init failed`.
- **Test sound** (FR-031 / Clarification Q3): generated at runtime in 20 ms frames into a small
  DMA-capable buffer. The sequence is a 1 kHz sine for 1.0 s at −6 dBFS, 150 ms of silence, then
  a C-major scale (C5…C6, 8 notes × 400 ms, each with a 10 ms attack/release ramp to avoid
  clicks), for a total of about 4.4 s. A pure, deterministic generator `hwc_tone_*` is
  unit-tested on the Linux host (frequency by zero-crossing count, peak amplitude, no
  discontinuity at note boundaries).
- **Volume**: `CONFIG_HWC_AUDIO_VOLUME` 0–100 (default 60) → `esp_codec_dev_set_out_vol`. The
  value is logged.
- **Release**: After playback, PA GPIO → 0, `esp_codec_dev_close/delete`, I2S channel disable
  and delete, I2C bus delete.
- **Alternatives**: The Waveshare BSP (rejected, see the plan's Complexity Tracking). Embedding
  `canon.pcm` (rejected by Clarification Q3).

## R6. Wi-Fi through esp_hosted (SDIO to the ESP32-C6)

- **Decision**: `espressif/esp_wifi_remote` `>=1.6,<2.0` and `espressif/esp_hosted`
  `>=2.12,<3.0` (same lanes as `10_wifistation`). Use the SDIO transport with the esp_hosted P4
  default pins for this board class (CLK 18, CMD 19, D0–D3 14–17, C6 reset GPIO 54). These are
  declared in the board component and verified against the Waveshare schematic. The C6 slave
  firmware version required by the resolved `esp_hosted` is recorded in README and
  `docs/pinmap.md`. At startup, `esp_hosted_get_coprocessor_fwversion()` is logged (FR-026). If
  the call fails or times out (3 s), the reason is `co-processor unavailable`.
- **Connection state machine** (`esp_event` handlers + `EventGroup`, no polling): IDLE →
  STARTING → CONNECTING → (GOT_IP | RETRY_WAIT → CONNECTING | FAILED). Disconnect reasons are
  mapped as follows:
  `WIFI_REASON_NO_AP_FOUND*` → `access point not found`;
  `AUTH_FAIL / 4WAY_HANDSHAKE_TIMEOUT / HANDSHAKE_TIMEOUT / AUTH_EXPIRE / ASSOC_FAIL with SAE` →
  `authentication failed`; associated with no IP within 10 s → `address not obtained`.
- **Retry/backoff** (resolves the outstanding spec item about retries vs. the 30 s cap): the
  delays are 0.5, 1, 2, 4, 4 s (doubling, capped at 4 s). The limit is
  `CONFIG_HWC_WIFI_MAX_RETRY` (default 5). A hard **30 s overall deadline** wins over the retry
  count. If the deadline ends the retries early, the failure reason is the last mapped reason.
  The pure schedule function is host-tested.
- **Security**: `threshold.authmode` = `CONFIG_HWC_WIFI_MIN_AUTHMODE` (default
  `WIFI_AUTH_WPA2_PSK`), `sae_pwe_h2e = WPA3_SAE_PWE_BOTH`, `pmf_cfg.capable = true`. With these
  settings the driver selects WPA3 when the AP offers it.
- **Reporting on PASS**: IP, RSSI (`esp_wifi_sta_get_ap_info`), channel, auth mode, and the
  negotiated PHY from `wifi_ap_record_t.phy_11ax/11n/11g/11b` plus the band (2.4 or 5 GHz from
  the channel). Holds `PASS` at the time of GOT_IP. Later disconnects are logged only.
- **Teardown**: After reporting, stay connected until the next run (cheap), but on `run wifi`
  disconnect and reconnect, so every run is a fresh association.

## R7. Serial console and non-echoed password entry

- **Decision**: `esp_console` REPL on the default console UART (the board's USB-UART bridge,
  `CONFIG_ESP_CONSOLE_UART_DEFAULT`). Commands: `run [storage|wifi|audio]`, `status`, `wifi_set`,
  `wifi_erase`, `help`. `wifi_set` takes **no arguments**, so the password can never come from
  the command line or linenoise history. It prompts for the SSID (echoed) and then the password,
  read character by character from stdin with echo off. Each character prints `*`, backspace is
  supported, and Enter ends input. The buffer is zeroed (`explicit_bzero` equivalent via a
  volatile memset) after storing. Linenoise history is disabled for the whole REPL
  (`max_history_len = 0`), and the history file is not used.
- **Rationale**: FR-041/FR-045. Arguments to `wifi_set` would land in the REPL echo and in
  terminal scrollback.
- **Alternatives**: `wifi_set <ssid> <password>` (rejected because it echoes).

## R8. Write-only password API

- **Decision**: The `cred_store` public API is `cred_store_open()`, `cred_store_set(ssid, pass)`,
  `cred_store_erase()`, `cred_store_status(&status)` (returns SSID and `password_set` bool), and
  `cred_store_apply_to_wifi_config(wifi_config_t *)`. The last copies the password straight into
  the driver config and wipes the stack copy. There is no function that returns the password.
  The record is stored as **one NVS blob** (`cred`: version, SSID, password). NVS writes the
  new blob completely before it erases the old entry, which gives "complete new or previous" on
  power loss. Separate keys would not, because each key commits on its own. Stack copies are
  wiped after use.
- **Log hygiene**: the component never passes the password to `ESP_LOGx`. The Wi-Fi driver's
  own logs do not print the PSK. A `-DHWC_TEST_SENTINEL` target test provisions a known sentinel
  password, and the harness asserts that it never appears in the serial capture (SC-005).

## R9. Result line and summary format

- **Decision**: Defined in [contracts/result-lines.md](./contracts/result-lines.md). One line per
  check, prefixed `HWC:RESULT`, key=value, single line, printed with `printf` (not `ESP_LOG`, so
  log-level settings and colors can't hide it). The summary is framed by `HWC:SUMMARY:BEGIN` and
  `HWC:SUMMARY:END`.

## R10. AI-assistant guard

- **Decision**: `.claude/settings.json` `permissions.deny` rules (see
  [contracts/assistant-guard.md](./contracts/assistant-guard.md)) block `idf.py … monitor`,
  terminal programs on serial devices, `espefuse*`, `esptool … read_flash/read-flash/dump_mem`,
  `parttool … read_partition`, `nvs_partition_*` decode, and any pytest invocation other than
  the committed harness file. Build and flash are allowed. The repo also ships an equivalent
  `.opencode` permission file, because that directory is already present in the repo.
- **Limits** (documented in `docs/provisioning.md`): deny rules are pattern-based and are
  defense in depth only. The primary protection is that the secret never exists on the host and
  the device never returns it.

## R11. Tasks, memory and watchdog

- **Decision**:
  - `app_main` (main task, 10 KiB stack, prio 1, CPU0) does the boot run and then starts the REPL.
  - The REPL task (`esp_console`, 8 KiB, prio 2, CPU0) executes `run` synchronously in its own
    context, so checks never run concurrently. A mutex guards the runner anyway.
  - The audio writer runs inline with blocking `esp_codec_dev_write` in 20 ms frames, so the
    task watchdog is fed by blocking I/O.
  - Wi-Fi uses `esp_event` with the default loop task.
  - Stack high-water marks for main/REPL are logged after each run (Constitution IV).
  - DMA audio/SD buffers come from `heap_caps_malloc(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)`,
    cache-line aligned (128 B on P4 L2).

## R12. Shared SDMMC controller (SD card slot 0 + esp_hosted SDIO slot 1)

- **Problem**: The ESP32-P4 has one SDMMC host controller with two slots. The SD card uses slot 0
  (R4) and esp_hosted uses slot 1 (R6). `esp_vfs_fat_sdmmc_mount()` calls the host `init`, and
  `esp_vfs_fat_sdcard_unmount()` calls the host `deinit`. Deinit tears down the whole controller,
  which would cut the C6 link. If esp_hosted has already initialised the host, the storage
  check's init returns `ESP_ERR_INVALID_STATE`.
- **Decision**: The host controller is initialised once per boot and never de-initialised. Only
  slots are initialised and released per check.
  1. `board_sdmmc_host_acquire()` in `board_esp32p4_wifi6` initialises the host on first call.
     It treats `ESP_ERR_INVALID_STATE` (already initialised by esp_hosted) as success.
  2. `check_storage` builds its `sdmmc_host_t` with `.init` set to that acquire function and
     `.deinit` replaced by a slot-only release (`sdmmc_host_deinit_slot(0)` or the IDF 6.1
     equivalent; the deinit-arg variant goes through `SDMMC_HOST_FLAG_DEINIT_ARG`).
  3. Verify before implementing: (a) the exact IDF 6.1 slot-deinit API; (b) whether esp_hosted's
     SDIO transport tolerates the host being initialised by someone else, and whether it uses the
     legacy `sdmmc_host` driver or the new SD host driver. If the two drivers can't share the
     controller, fall back to running the hosted transport over SPI or UART, and record that as a
     deviation in plan.md Complexity Tracking.
- **Verification**: Boot order is hosted init (T046) → storage → wifi → audio, then
  `run storage` → `run wifi` → `run storage` → `run wifi` (harness `-k interleave`). Every result
  is PASS and there are no `sdmmc`/`H_SDIO` errors.
