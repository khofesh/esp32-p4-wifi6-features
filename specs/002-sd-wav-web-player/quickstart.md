# Quickstart: validation

Prerequisites: board with speaker, FAT card, Wi-Fi provisioned (`docs/provisioning.md`), a LAN, ESP-IDF v6.1.

## Build and test
```bash
idf.py build flash monitor
for app in components/*/test; do (cd "$app" && idf.py --preview set-target linux build && ./build/*.elf); done
for app in components/*/test_apps; do (cd "$app" && idf.py set-target esp32p4 build); done
```

## Card contents
WAV files at each supported rate, mono and stereo; one 24-bit/96 kHz; one truncated; one non-ASCII
and one long name; a nested folder; a hidden file; a folder of 500 files; one file of 10 minutes or
more; one file over 1 GB.

## Scenarios
API and states: [contracts/http-api.md](contracts/http-api.md), [data-model.md](data-model.md).

| # | Action | Expected | Covers |
|---|---|---|---|
| 1 | Boot, open `web_url` | Listing within 3 s; hidden entries absent | US1, SC-004 |
| 2 | Open the 500-file folder | Within 5 s | SC-004 |
| 3 | Play each rate, mono and stereo | Correct pitch, sound within 1 s | US2, R7 |
| 4 | Pause 10 s, resume; Stop and Pause 20 times | Same position; silent within 1 s | US3, SC-003 |
| 5 | Play 24-bit and truncated files | Clear message; board keeps running | FR-021, FR-030 |
| 6 | 10-minute file while refreshing; play the 1 GB file | No dropouts, no memory failure | SC-002, FR-023 |
| 7 | Remove card while playing; reinsert; refresh (10 times) | Message, then listing; Wi-Fi stays up; no reboot | FR-016, R5 |
| 8 | Power off router while playing; restore | Audio continues; URL reprinted within about 30 s of AP return | FR-005, FR-028 |
| 9 | `run` while playing; press Play during run | Playback stops; "Self-test running"; checks pass; stays Stopped | FR-029 |
| 10 | Two browsers plus one phone; change volume | States converge within 3 s | FR-003, FR-025, FR-026 |
| 11 | `curl 'http://<ip>/api/list?path=/../x'` | 400 `bad_path` | FR-015 |
| 12 | 1 hour mixed use; check logged stack high-water marks | Responsive | SC-006 |
| 13 | Reset the C6 while playing | Audio continues; `coproc_reset` logged; URL reprinted after reconnect | FR-005, Constitution VI |
