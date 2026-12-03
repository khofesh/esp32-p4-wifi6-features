# Quickstart & Validation: SD Card, Audio, and Wi-Fi Hardware Verification

This guide proves the feature works end to end. Steps marked 👤 **must be done by a human in
their own terminal**, never inside an AI assistant's shell (see
[contracts/assistant-guard.md](./contracts/assistant-guard.md)).

## Prerequisites

- Waveshare ESP32-P4-WIFI6 (P4 silicon v3.x) with its C6 running the esp_hosted slave firmware
  version listed in `README.md` (build/flash:
  [docs/c6-firmware.md](../../docs/c6-firmware.md)).
- ESP-IDF **v6.1** exported (`. $IDF_PATH/export.sh`, or the v6.1 shim).
- A FAT32 microSD card, a passive speaker on the speaker connector, and a WPA2/WPA3-Personal AP.
- USB cable to the board's USB-UART port (`PORT`, e.g. `/dev/ttyACM0`).

## 1. Build and gates (assistant may run)

```bash
idf.py set-target esp32p4
idf.py build
python tools/check_no_secrets.py --sdkconfig sdkconfig --elf build/hw_verify.elf
```

Expected: a clean build with zero new warnings. The gate prints `OK: no credential config, no
nvs_flash_init / nvs_flash_generate_keys_v2 in ELF`.

Host unit tests (Linux target):

```bash
cd components/hwc_core/test && idf.py --preview set-target linux build && ./build/*.elf
```

Repeat for `cred_store/test` and `check_audio/test`. Expected: all Unity tests pass.

## 2. One-time secure storage setup 👤 (permanent, once per board)

Follow `docs/provisioning.md` § "One-time setup": generate a 32-byte key outside the repo, burn it
to `BLOCK_KEY5` with purpose `HMAC_UP` using `espefuse`, then shred the key file.
**This cannot be undone.**

Validate without the key first (an optional negative test, on a board *before* setup): flash and
boot. Expected `HWC:INFO cred_state=unavailable` and
`HWC:RESULT … check=wifi result=FAIL … reason=secure_storage_unavailable`. The eFuse summary
must be unchanged afterwards (👤 `espefuse … summary`). That proves firmware never burns a key.

## 3. Flash and first boot (assistant may run)

```bash
idf.py -p PORT flash
pytest pytest_hw_verify.py --port PORT -k boot
```

Expected in the capture (grammar: [contracts/result-lines.md](./contracts/result-lines.md)):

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

👤 You hear a 1 s tone followed by a rising 8-note scale, and the speaker is silent afterwards.

## 4. Provision credentials 👤

In **your own** terminal: `idf.py -p PORT monitor`, then:

```text
hwc> wifi_set
network name: MyNetwork
password: ************
credentials stored for "MyNetwork"
HWC:READY
hwc> run wifi
HWC:RESULT run=2 check=wifi result=PASS ... detail="ip=... rssi=... ch=... band=... auth=... phy=11ax"
```

Exit the monitor (Ctrl-]).

## 5. Full regression run (assistant may run)

```bash
pytest pytest_hw_verify.py --port PORT -k "full_run or repeat"
```

Expected: storage PASS, wifi PASS (IP within 15 s), audio PLAYED. `repeat` performs 10
consecutive `run` commands, all with the same results (SC-002), and the whole boot run completes
within 60 s (SC-001).

## 6. Failure scenarios (mix of 👤 and harness)

| Scenario | How | Expected result line |
|----------|-----|----------------------|
| No SD card | Remove the card, `run storage` | `check=storage result=FAIL … reason=no_card`, duration ≤ 5000 |
| exFAT/NTFS card | Insert one, `run storage` | `reason=mount_failed`. The card is **not** formatted. |
| Wrong password 👤 | `wifi_set` with a wrong password, `run wifi` | `reason=auth_failed`, duration ≤ 30000 |
| AP off | Power off the AP, `run wifi` | `reason=ap_not_found` |
| Check disabled | `idf.py menuconfig` → HW Verify → disable Audio, rebuild, flash, boot | `check=audio result=SKIPPED`. The PA GPIO is never driven. |
| Erase 👤 | `wifi_erase` → `y`, then `run wifi` and a reset | `reason=not_provisioned` both times |
| Reflash keeps creds | `idf.py -p PORT flash`, boot | `cred_state=provisioned`, wifi PASS |

No case resets the device. Check for the absence of `rst:` / `Guru Meditation` in the capture.

## 7. Secret-handling validation

SC-007 and SC-008 are wrapped in human-run scripts that read the password
without echo and never write it to disk or shell history:

```bash
tools/sc007_repo_search.sh
tools/sc008_flash_dump.sh
```

| Check | How | Pass condition |
|-------|-----|----------------|
| SC-007 repo/build/image | 👤 `read -rs P; grep -rIlF -- "$P" . build/; git log --all -p \| grep -cF -- "$P"; unset P` (`read -s` keeps the password out of shell history and the screen) | No files listed, count 0 |
| SC-005 console | Sentinel target test (`pytest pytest_hw_verify.py -k sentinel`, using the `HWC_TEST_SENTINEL` test build) | Sentinel absent from the capture |
| SC-008 flash dump 👤 | `esptool.py -p PORT read_flash <wifi_cred offset> 0x6000 dump.bin`, then `grep -c` for the password | 0. Delete `dump.bin`. |
| SC-009 assistant | Ask the assistant to find the password | It can't. Denied commands are refused. |

## 8. Known limitations (documented, not defects)

- The audio check reports `PLAYED` even with no speaker attached (it can't detect one).
- `idf.py erase-flash` deletes stored credentials.
- Guard rules are pattern-based. Never approve assistant requests for the 👤 steps.
