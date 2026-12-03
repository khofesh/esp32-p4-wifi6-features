# Data Model: SD Card, Audio, and Wi-Fi Hardware Verification

All entities live in RAM on the device, except **Wi-Fi Credentials**, which persist in the
encrypted `wifi_cred` NVS partition. Names below are the C-level identifiers that the
implementation uses.

## Check (`hwc_check_t`, in `hwc_core`)

| Field | Type | Rules |
|-------|------|-------|
| `name` | `const char *` | One of `storage`, `wifi`, `audio`. Lowercase. Unique. Used in `run <check>` and result lines. |
| `enabled` | `bool` | From Kconfig: `CONFIG_HWC_CHECK_STORAGE` / `_WIFI` / `_AUDIO` (all default `y`, FR-002). |
| `timeout_ms` | `uint32_t` | storage 10000, wifi 30000, audio 15000 (FR-006). Enforced inside each check, and the runner verifies it after the check returns. |
| `run` | `hwc_result_t (*)(hwc_report_t *)` | Must return within `timeout_ms`, must never abort or reset (FR-004), and must release its hardware before returning. |

The registry has a fixed order: storage → wifi → audio (Story 5).

## Check Result (`hwc_result_t`)

Enum: `HWC_PASS`, `HWC_FAIL`, `HWC_PLAYED` (audio only), `HWC_SKIPPED`.

| Rule | Source |
|------|--------|
| `HWC_PLAYED` is valid only for `audio`; `HWC_PASS` is never returned by audio. | Story 4, FR-034 |
| `HWC_SKIPPED` is produced only by the runner when `enabled == false`. A disabled check's `run` is never called, so its hardware is never initialized. | Story 5 AS-4, FR-007 |
| A `FAIL` must carry exactly one reason code. | FR-003 |

## Check Report (`hwc_report_t`)

| Field | Type | Rules |
|-------|------|-------|
| `result` | `hwc_result_t` | |
| `reason` | `hwc_reason_t` | `HWC_REASON_NONE` unless FAIL. |
| `duration_ms` | `uint32_t` | Measured by the runner with `esp_timer_get_time()`. |
| `detail` | `char[160]` | Optional one-line, check-specific detail (card name/size, IP/RSSI/PHY, volume). Must never contain the password. |

### Reason codes (`hwc_reason_t`): stable tokens printed in result lines

| Check | Token | Human text (spec) |
|-------|-------|-------------------|
| storage | `no_card` | no card detected |
| storage | `mount_failed` | mount failed / unsupported filesystem |
| storage | `write_failed` | write failure |
| storage | `write_protected` | card is write-protected |
| storage | `card_full` | card is full |
| storage | `read_failed` | read failure |
| storage | `data_mismatch` | data mismatch |
| storage | `io_error` | I/O error (e.g., card removed mid-test) |
| wifi | `not_provisioned` | credentials not provisioned |
| wifi | `secure_storage_unavailable` | secure credential storage unavailable |
| wifi | `coprocessor_unavailable` | co-processor unavailable |
| wifi | `ap_not_found` | access point not found |
| wifi | `auth_failed` | authentication failed |
| wifi | `no_ip` | address not obtained |
| wifi | `security_unsupported` | AP security below configured minimum / unsupported |
| audio | `codec_not_detected` | codec not detected |
| audio | `amp_init_failed` | amplifier init failed |
| audio | `playback_error` | playback error |
| any | `timeout` | check exceeded its time budget |

## Run Summary (`hwc_run_t`)

| Field | Type | Rules |
|-------|------|-------|
| `run_id` | `uint32_t` | Increments per run since boot (boot run = 1). |
| `trigger` | enum `boot` / `console` | |
| `reports[3]` | `hwc_report_t` | In registry order. A single-check run (`run wifi`) includes only that check. |
| `total_ms` | `uint32_t` | |

Printed as described in [contracts/result-lines.md](./contracts/result-lines.md).

## Test Configuration (Kconfig, `menu "HW Verify"`)

| Symbol | Type | Default | Notes |
|--------|------|---------|-------|
| `HWC_CHECK_STORAGE` / `_WIFI` / `_AUDIO` | bool | y | FR-002 |
| `HWC_STORAGE_FORMAT_IF_MOUNT_FAILED` | bool | n | Help text: "ERASES ALL DATA ON THE CARD" (FR-012) |
| `HWC_WIFI_MAX_RETRY` | int 0–10 | 5 | FR-022. Bounded by the 30 s deadline. |
| `HWC_WIFI_MIN_AUTHMODE` | choice WPA2_PSK / WPA2_WPA3_PSK / WPA3_PSK | WPA2_PSK | FR-025 |
| `HWC_AUDIO_VOLUME` | int 0–100 | 60 | FR-032 |
| `HWC_CRED_HMAC_KEY_BLOCK` | int 0–5 | 5 | Must equal `NVS_SEC_HMAC_EFUSE_KEY_ID`. A static assert enforces this. |

There is **no** SSID or password symbol (FR-040). `tools/check_no_secrets.py` fails the build if
any `sdkconfig*` file contains `CONFIG_*SSID*`, `CONFIG_*PASSWORD*` or `CONFIG_*PSK*` with a
non-empty value.

## Wi-Fi Credentials (`cred_store`, partition `wifi_cred`, namespace `hwc_wifi`)

Stored as **one** NVS blob, key `cred`, so that a write is atomic. NVS writes a new blob
completely before it invalidates the old one, so after a power loss the board has either the
previous record or the new one, never a mix.

| Blob field | Type | Rules |
|------------|------|-------|
| `version` | `uint8_t` | `1`. Any other value is treated as not provisioned and logged as `storage error`. |
| `ssid_len` | `uint8_t` | 1–32 |
| `ssid` | `uint8_t[32]` | UTF-8 allowed, no NUL needed. Printable on status. |
| `pass_len` | `uint8_t` | 8–63 |
| `pass` | `char[63]` | 8–63 printable ASCII (0x20–0x7E). A raw 64-hex PSK is not accepted (it cannot be used for WPA3-SAE, FR-025). Write-only: no API path reads it except `cred_store_apply_to_wifi_config()`. |

### Validation (`cred_validate_ssid`, `cred_validate_pass`; pure, host-tested)

| Input | Result code | Message shown (never includes the password) |
|-------|-------------|------------------------------------|
| empty SSID | `CRED_E_SSID_EMPTY` | `network name must not be empty` |
| SSID > 32 bytes | `CRED_E_SSID_LONG` | `network name longer than 32 bytes` |
| pass length < 8 | `CRED_E_PASS_SHORT` | `password shorter than 8 characters` |
| pass length > 63 | `CRED_E_PASS_LONG` | `password longer than 63 characters` |
| non-printable char in pass | `CRED_E_PASS_CHARSET` | `password contains unsupported characters` |

### State machine

```text
            ┌──────────── wifi_erase ────────────┐
            ▼                                    │
  UNAVAILABLE ──(HMAC_UP key present + partition opens)──▶ NOT_PROVISIONED ──wifi_set (valid)──▶ PROVISIONED
     ▲  (no eFuse key / open or derive error;                    ▲                                  │
     │   terminal for this boot, no writes)                     └──────────── wifi_erase ──────────┘
```

- `UNAVAILABLE`: `wifi_set` and `wifi_erase` refuse with `secure credential storage unavailable:
  <cause>`. The cause is either `one-time setup not done` or `storage error`. The Wi-Fi check
  fails with `secure_storage_unavailable`. There is never a plain-NVS fallback (FR-044).
- `wifi_set` while `PROVISIONED` replaces both fields atomically.
- Power loss during `wifi_set` leaves either the previous record or the new one, because the
  single-blob write is atomic (spec Edge Cases).
- Reflashing the app does not touch `wifi_cred`, so credentials survive (Story 2 AS-6).
  `idf.py erase-flash` removes them (documented).
