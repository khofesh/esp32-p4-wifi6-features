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
| httpd | 8 KiB | 3 | 0 | Listing and JSON |

## Risks
- Card remount while the C6 link shares the SDMMC controller (research R5): prototype first.
- Refactoring the checks: re-run `pytest_hw_verify.py` afterwards.
- `CONFIG_HWC_AUDIO_VOLUME` must remain defined when the audio check is disabled.
- `sdkconfig.defaults` changes do not update an existing `sdkconfig`; regenerate it.
- Names longer than 255 UTF-8 bytes (about 85 CJK characters) are skipped and logged (spec edge case, research R4).

## Complexity Tracking
None.
