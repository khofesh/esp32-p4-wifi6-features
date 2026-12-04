# Implementation Plan: SD Card WAV Web Player

**Branch**: `002-sd-wav-web-player` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

## Summary
The board serves a LAN web page that lists the SD card and controls WAV playback on its speaker:
`esp_http_server` with 1 s state polling, a single player task, a PSRAM-buffered PCM pipeline, and
self-test hooks so feature 001 takes priority ([research.md](research.md)).

## Technical Context
**Language/Version**: C (GNU dialect), ESP-IDF v6.1.x; plain HTML/CSS/JS assets

**Primary Dependencies**: `esp_http_server`, `fatfs`, `sdmmc`, `esp_driver_i2s`/`i2c`/`gpio`,
`esp_codec_dev`, `esp_wifi_remote` + `esp_hosted`. No new managed components.

**Storage**: FAT SD card (read-only use by this feature); credentials via `cred_store`

**Testing**: Unity on `linux` host (pure logic), target test apps, manual scenarios in
[quickstart.md](quickstart.md)

**Target Platform**: Waveshare ESP32-P4-WIFI6

**Project Type**: Embedded firmware with embedded web UI

**Performance Goals**: listing <= 3 s (500 entries <= 5 s); Play/Pause/Stop <= 1 s; no dropouts at
192 KB/s

**Constraints**: buffers allocated at start; large buffers in PSRAM; self-test results unchanged

**Scale/Scope**: >= 3 browsers, one player

## Constitution Check
| Principle | Status | Note |
|---|---|---|
| I. IDF v6.1 native | PASS | IDF and already-declared components only |
| II. Disciplined C | PASS | C, `-Werror`, checked errors. Web assets are not application C |
| III. Components, Kconfig | PASS | `CONFIG_WEB_PLAYER_ENABLE`, default y |
| IV. Hardware-aware | PASS | Internal DMA buffer; tasks documented below; Wi-Fi via hosted |
| V. Verifiable | PASS | Host tests for parser, path, JSON, state, backoff; test app per new component; firmware is the demo |
| VI. Observability | PASS | Event-driven reconnect, capped backoff, no secrets logged. The 1 s polling is in the browser |
| VII. Board abstraction | PASS | Pins from `board.h`; update owners in `docs/pinmap.md` |

Post-design re-check: PASS. No deviations.

## Project Structure
```text
specs/002-sd-wav-web-player/
├── plan.md, research.md, data-model.md, quickstart.md
└── contracts/http-api.md

components/
├── sd_card/       # NEW: mount, unmount, presence (from check_storage); test_apps/
├── audio_out/     # NEW: codec + PA open/write/volume/close (from check_audio); test_apps/
├── wav_player/    # NEW: wav_parse.c, player_state.c (pure), player.c; test/, test_apps/
├── web_player/    # NEW: http.c, listing.c, path.c, json.c (pure), www/; Kconfig, test/, test_apps/
├── check_storage/ # use sd_card
├── check_audio/   # use audio_out
├── check_wifi/    # add wifi_link.c + backoff test
└── hwc_core/      # add run hooks + test
main/app_main.c    # start player, link and server after boot run; register hooks
sdkconfig.defaults # UTF-8 FATFS names, URI length
docs/web-player.md # usage and no-authentication limitation (FR-031)
```

**Structure Decision**: Existing component layout; shared hardware code is extracted so it exists
once.

## Tasks (FreeRTOS)
Starting values; confirm with stack high-water marks.

| Task | Stack | Prio | Core | Reason |
|---|---|---|---|---|
| player (commands + codec writer) | 6 KiB | 5 | 1 | Audio deadline |
| player reader | 6 KiB | 4 | 1 | FATFS reads, below writer |
| httpd | 16 KiB | 3 | 0 | Listing and JSON (8 KiB measured too tight) |

## Risks
- Card remount while the C6 link shares the SDMMC controller (research R5): prototype first.
- Refactoring the checks: re-run `pytest_hw_verify.py` afterwards.
- `CONFIG_HWC_AUDIO_VOLUME` must remain defined when the audio check is disabled.
- `sdkconfig.defaults` changes do not update an existing `sdkconfig`; regenerate it.
- Names longer than 255 UTF-8 bytes (about 85 CJK characters) are skipped and logged (spec edge case, research R4).

## Complexity Tracking
None.

## Size Review

Measured with `idf.py size` / `idf.py size-components` on the same tree before
(HEAD `8ff826a`, feature 001) and after this feature. Same target and
optimisation settings; the new `sdkconfig.defaults` values only enable FATFS
LFN/UTF-8, a larger URI limit and one more socket.

| Component | Before | After | Delta | Note |
|---|---:|---:|---:|---|
| `web_player` | — | 19,366 B | new | embedded page/CSS/JS (12.8 KiB rodata) + handlers |
| `wav_player` | — | 7,218 B | new | parser, reducer, tasks |
| `sd_card` | — | 1,668 B | new | mount/unmount extracted from the check |
| `audio_out` | — | 1,914 B | new | codec bring-up extracted from the check |
| `check_storage` | 2,356 B | 2,034 B | -14% | now calls `sd_card` |
| `check_audio` | 2,748 B | 1,468 B | -47% | now calls `audio_out` |
| `check_wifi` | 3,208 B | 5,011 B | +56% | new `wifi_link` reconnect loop |
| `hwc_core` | 3,047 B | 3,131 B | +2.8% | run hooks |

Total image: 879,558 B → 970,496 B (+90,938 B, +10.3%). DIRAM: 109,048 B →
109,554 B (+506 B). Justification: the feature is a new application (web UI +
player); the two >5% component changes are the extracted shared drivers, where
the code moved to `sd_card`/`audio_out` and the checks shrank.

### Change description (for review)

Adds an optional LAN web player (`CONFIG_WEB_PLAYER_ENABLE`, default `y`) that
lists the FAT card, streams WAV files to the ES8311 speaker, pauses/resumes,
shows progress and changes volume, and reprints `web_url` after every Wi-Fi
reconnect. It extracts `sd_card` and `audio_out` from the 001 checks, adds
before/after run hooks to `hwc_core`, and adds `wifi_link` with a 1-2-4-8-16-30 s
capped backoff and C6-reset recovery. `sdkconfig.defaults` gains FATFS
LFN/UTF-8, `HTTPD_MAX_URI_LEN=2048`, `HTTPD_MAX_REQ_HDR_LEN=1024` and
`LWIP_MAX_SOCKETS=10`; an existing `sdkconfig` must be regenerated
(`idf.py fullclean` or delete `sdkconfig`). No credential symbols are added.
