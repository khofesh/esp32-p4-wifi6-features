# Contract: Serial Console Commands

Transport: the default console UART at 115200 8N1, through the board's USB-UART bridge. The
prompt is `hwc> `. Linenoise history is disabled (no command is remembered or recallable). Each
command ends by printing `HWC:READY` (see [result-lines.md](./result-lines.md)).

| Command | Who may run it | Args | Effect |
|---------|----------------|------|--------|
| `run` | human, harness, assistant (via harness) | none | Runs all enabled checks in order and prints result lines + summary (FR-007). |
| `run <check>` | human, harness | `storage` \| `wifi` \| `audio` | Runs one check. A check disabled at build time is reported as `SKIPPED`. An unknown name prints `error: unknown check '<x>'` and returns code 1. |
| `status` | human, harness | none | Prints `HWC:INFO cred_state=…`, `password: set` or `password: not set`, the co-processor firmware version, enabled checks, and the last run's summary. Never prints any part of the password (FR-045/046). |
| `wifi_set` | **human only** (guard-denied for assistants) | **none**; extra arguments are rejected with `error: wifi_set takes no arguments` | Interactive: `network name: ` (echoed) → `password: ` (each char echoed as `*`, backspace supported, Ctrl-C aborts and wipes the buffer). Validates per [data-model.md](../data-model.md#validation-cred_validate_ssid-cred_validate_pass-pure-host-tested). On success prints `credentials stored for "<ssid>"`. On failure prints a specific reason without the password. Does **not** start a check. |
| `wifi_erase` | **human only** | none | Asks `erase credentials for "<ssid>"? [y/N]`. On `y`, erases the `cred` blob and prints `credentials erased`. Afterwards, `run wifi` reports `not_provisioned`. |
| `help` | anyone | none | Lists the commands above. |

## Errors

| Condition | Output |
|-----------|--------|
| Secure storage unavailable (no HMAC eFuse key, or partition error) | `wifi_set`/`wifi_erase` print `secure credential storage unavailable: <one-time setup not done \| storage error>`. Nothing is stored. |
| `run` while a run is in progress (not possible from a single REPL, but guarded) | `error: run already in progress` |
| Input line longer than 256 bytes | Truncated and rejected by the REPL. |

## Non-goals

- No command returns, hashes, length-reveals or partially reveals the password. `status` shows
  only `password: set`.
- No file or host import of credentials (FR-042).
- No command writes eFuses (FR-049).
