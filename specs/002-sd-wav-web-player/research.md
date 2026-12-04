# Research: SD Card WAV Web Player

## R1. Web server
- **Decision**: `esp_http_server`; assets embedded with `EMBED_TXTFILES`; `lru_purge_enable`; `CONFIG_HTTPD_MAX_URI_LEN=2048`.
- **Rationale**: Official, no new dependency. Its default 7 sockets cover FR-003 within `LWIP_MAX_SOCKETS=10`. Percent-encoded non-ASCII paths can exceed the 512-byte default.
- **Alternatives**: HTTPS server (out of scope); card-hosted assets (page must work without a card).

## R2. State updates
- **Decision**: Pages poll `GET /api/state` every 1 s.
- **Rationale**: Meets FR-025 (3 s) and the 2 s elapsed-time update; no per-client state.
- **Alternatives**: WebSocket, SSE: hold sockets and add reconnect logic.

## R3. JSON
- **Decision**: Small writer with string escaping; listing sent chunked, one entry at a time; client sorts.
- **Rationale**: Constant memory for 500 entries; no new component.
- **Alternatives**: cJSON managed component: builds the whole tree in RAM.

## R4. Directory listing and names
- **Decision**: FatFs `f_opendir`/`f_readdir`; `CONFIG_FATFS_API_ENCODING_UTF_8=y`.
- **Rationale**: FR-013 needs the `AM_HID`/`AM_SYS` attributes, which `readdir()` does not expose. UTF-8 is needed for non-ASCII names.
- **Limit**: `FF_LFN_BUF` is 255 bytes (about 85 CJK characters). Longer names are expected to be unusable; skip and log them. To verify on target.
- **Config**: Requires `CONFIG_FATFS_LFN_HEAP=y`; the IDF default is no LFN (8.3 names only), and UTF-8 encoding has no effect without it.
- **Alternatives**: POSIX `readdir` with name-only filtering: misses hidden/system attributes.

## R5. Card presence and re-insertion
- **Decision**: Keep the card mounted. Before a listing or Play, mount if unmounted; otherwise `sdmmc_get_status()` and on failure unmount and remount once. A lock keeps the card mounted while a listing or read is in progress; unmount waits for it. A read error during playback stops with "SD card not available".
- **Rationale**: Satisfies FR-016 without a detect task.
- **Risk**: Slot 0 shares the SDMMC controller with the C6 link (slot 1). Remount under hosted traffic must be verified on target.
- **Alternatives**: Mount per request: slow, conflicts with an open playback file.

## R6. Sharing SD and audio with the self-test
- **Decision**: Extract `sd_card` and `audio_out` components from the two checks; checks and player both use them. `hwc_core` gains before-run/after-run hooks; the before hook synchronously stops playback, releases audio, unmounts the card and pauses Wi-Fi reconnect.
- **Rationale**: Checks create and destroy these peripherals, so the player must fully release them (FR-029). One copy of the bring-up code.
- **Scope**: Hooks fire for every run, including `run storage|wifi|audio`.
- **Alternatives**: Duplicate bring-up code; make the checks borrow the player's handles (changes what they verify).

## R7. Playback pipeline
- **Decision**: Reader task fills a 256 KiB PSRAM stream buffer; writer copies 4 KiB blocks to an internal DMA buffer and calls `esp_codec_dev_write`. Mono is duplicated to stereo. The codec is reopened per file at its sample rate.
- **Rationale**: About 1.36 s of cushion at 48 kHz stereo (SC-002); Pause/Stop act within one block.
- **To verify**: ES8311 at all six rates with MCLK = 256 x fs.
- **Alternatives**: Single read-write loop: no cushion. Audio player frameworks: heavy for PCM only.

## R8. Pause
- **Decision**: Writer stops, PA off; file stays open. Position = frames handed to the codec.
- **Rationale**: Settles the amplifier question left open by clarification; position error is one DMA queue.

## R9. Command handling
- **Decision**: One player task owns state; HTTP handlers and the self-test hook queue commands and wait for the result.
- **Rationale**: Arrival order gives "most recent wins" without shared locks.

## R10. WAV parsing
- **Decision**: Pure parser walking RIFF chunks; accepts PCM (tag 1) and `WAVE_FORMAT_EXTENSIBLE` with PCM subformat; data length clamped to file size.
- **Rationale**: Host-testable; extensible headers are common from desktop converters.

## R11. Wi-Fi reconnect
- **Decision**: `wifi_link` in `check_wifi`: event-driven, one-shot `esp_timer` backoff 1, 2, 4, 8, 16, 30 s (cap 30), credentials re-read from `cred_store` on each attempt. Suspended during self-test runs.
- **Rationale**: FR-005 and Constitution VI. Re-reading picks up `wifi_set`/`wifi_erase`.
- **Co-processor reset**: `ESP_HOSTED_EVENT_TRANSPORT_DOWN`/`_FAILURE` pause reconnects; `ESP_HOSTED_EVENT_CP_INIT`/`_TRANSPORT_UP` restart Wi-Fi and resume the capped backoff (Constitution VI). Whether `esp_wifi_init` must also be repeated after a C6 reset is to be verified on target.
- **Alternatives**: Raising the check's retry limit: contradicts FR-005.

## R12. Request protection
- **Decision**: No password (FR-031). POSTs require header `X-Player: 1`.
- **Rationale**: Blocks blind cross-site POSTs from other web pages at no user cost.

## R13. Boot order
- **Decision**: Web player starts after the boot self-test run.
- **Rationale**: No commands can arrive during the boot run.
