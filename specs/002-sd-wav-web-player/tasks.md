---

description: "Task list for SD Card WAV Web Player"
---

# Tasks: SD Card WAV Web Player

**Input**: Design documents from `/specs/002-sd-wav-web-player/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/http-api.md, quickstart.md

**Tests**: Included. plan.md (Constitution V) requires Unity host tests (`linux` target) for the pure
logic (WAV parser, path rules, JSON writer, player state, Wi-Fi backoff, run hooks) and one target
test app per new component. Host tests are written first and must fail before the implementation.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested
independently.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: US1–US4 from spec.md
- Paths are relative to the repository root

## Conventions (apply to every task)

- C (GNU dialect), ESP-IDF v6.1.x; each component has `CMakeLists.txt` with
  `idf_component_register`, explicit `REQUIRES`/`PRIV_REQUIRES`, and
  `target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)` for target builds.
- Pure-logic files build for both `linux` and `esp32p4`; follow the `if("${IDF_TARGET}" STREQUAL
  "linux")` split used in `components/check_audio/CMakeLists.txt`.
- Host test projects follow `components/hwc_core/test/` (`CMakeLists.txt`, `sdkconfig.defaults`,
  `main/test_main.c` + `main/test_*.c`). Target test apps follow `components/check_storage/test_apps/`.
- Pins come from `board.h` (`board_pin_get(...)`) in `components/board_esp32p4_wifi6/`; never
  hardcode GPIOs.
- Check every `esp_err_t`; `ESP_ERROR_CHECK` only at init. Large buffers in PSRAM via
  `heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`, DMA buffers with `MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL`;
  allocate at start, never in the audio path.
- Document stack, priority and core next to every `xTaskCreatePinnedToCore` (values in plan.md
  "Tasks (FreeRTOS)") and log the stack high-water mark.
- Never log Wi-Fi credentials.

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Component skeletons and build configuration

- [X] T001 Add to `sdkconfig.defaults`: `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FATFS_API_ENCODING_UTF_8=y`, `CONFIG_HTTPD_MAX_URI_LEN=2048`, `CONFIG_HTTPD_MAX_REQ_HDR_LEN=1024`, `CONFIG_LWIP_MAX_SOCKETS=10` (research R1, R4); add a comment that an existing `sdkconfig` must be regenerated
- [X] T002 [P] Create component skeleton `components/sd_card/` (`CMakeLists.txt`, `include/sd_card.h` with header guard, empty `sd_card.c`), PRIV_REQUIRES `board_esp32p4_wifi6 fatfs sdmmc esp_driver_sdmmc`
- [X] T003 [P] Create component skeleton `components/audio_out/` (`CMakeLists.txt`, `include/audio_out.h`, empty `audio_out.c`), PRIV_REQUIRES `board_esp32p4_wifi6 esp_driver_i2c esp_driver_i2s esp_driver_gpio espressif__esp_codec_dev`
- [X] T004 [P] Create component skeleton `components/wav_player/` (`CMakeLists.txt` building `wav_parse.c` + `player_state.c` on `linux` and adding `player.c` on target; `include/wav_parse.h`, `include/player_state.h`, `include/wav_player.h`)
- [X] T005 [P] Create component skeleton `components/web_player/` (`CMakeLists.txt` building `path.c` + `json.c` on `linux` and adding `http.c`, `listing.c` and `EMBED_TXTFILES www/index.html www/app.js www/style.css` on target; `include/web_player.h`, `include/wp_path.h`, `include/wp_json.h`; empty `www/` files)
- [X] T006 [P] Add `components/web_player/Kconfig` with `menu "Web Player"`, `config WEB_PLAYER_ENABLE` (bool, default y, FR-004) and `config WEB_PLAYER_PORT` (int, default 80)
- [X] T007 Move `config HWC_AUDIO_VOLUME` from `components/check_audio/Kconfig` to `components/audio_out/Kconfig` (same name, range, default 60) so it stays defined when `CONFIG_HWC_CHECK_AUDIO` is off (plan Risks); leave `components/check_audio/Kconfig` with only remaining symbols or delete it if empty
- [X] T008 [P] Create host test project skeletons `components/wav_player/test/` and `components/web_player/test/` (copy structure of `components/hwc_core/test/`: `CMakeLists.txt` with `set(COMPONENTS main)` + `EXTRA_COMPONENT_DIRS` pointing at the component, `sdkconfig.defaults` with `CONFIG_IDF_TARGET="linux"`, `main/test_main.c` running `unity_run_all_tests`)

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Shared SD/audio bring-up extracted from the checks, self-test hooks, Wi-Fi link

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

### Tests (write first, must fail)

- [X] T009 [P] Add `components/hwc_core/test/main/test_hwc_hooks.c`: before-run and after-run hooks fire once each, in order, around `hwc_run_all` and `hwc_run_one`; after-run fires even when a check fails; hooks receive the trigger; registering NULL clears the hook
- [X] T010 [P] Add `test_wifi_link_backoff` cases to `components/check_wifi/test/main/test_wifi_logic.c` for a new pure function `hwc_wifi_link_backoff_ms(uint32_t attempt)` returning 1000, 2000, 4000, 8000, 16000, 30000, then 30000 for every later attempt including `UINT32_MAX` (research R11, FR-005)

### Implementation

- [X] T011 Implement `sd_card` in `components/sd_card/sd_card.c` + `include/sd_card.h`: `esp_err_t sd_card_mount(void)`, `esp_err_t sd_card_unmount(void)`, `bool sd_card_is_mounted(void)`, `esp_err_t sd_card_ensure(void)` (if not mounted, mount; if mounted, `sdmmc_get_status()` and on failure unmount and remount once; research R5, FR-016), `const char *sd_card_mount_point(void)` (`"/sdcard"`), `const char *sd_card_fatfs_drive(void)` (e.g. `"0:"`), `sdmmc_card_t *sd_card_handle(void)`, `esp_err_t sd_card_lock(TickType_t wait)` / `void sd_card_unlock(void)` holding the card mounted (`sd_card_unmount()` takes the same lock, so it waits for in-flight users); move the host/slot setup from `components/check_storage/check_storage.c` (`board_sdmmc_host_acquire`, `sdmmc_host_deinit_slot`, slot 0 config, format-if-mount-failed flag) here; guard state with a mutex
- [X] T012 Refactor `components/check_storage/check_storage.c` to call `sd_card_mount`/`sd_card_unmount`/`sd_card_handle` instead of its own mount code; add `sd_card` to PRIV_REQUIRES in `components/check_storage/CMakeLists.txt`; reported details and reasons must stay byte-identical
- [X] T013 Implement `audio_out` in `components/audio_out/audio_out.c` + `include/audio_out.h`: `esp_err_t audio_out_open(uint32_t rate_hz, uint8_t channels)` (I2C + I2S0 + ES8311 via `esp_codec_dev`, MCLK = 256 × fs, research R7), `esp_err_t audio_out_write(const void *pcm, size_t bytes)`, `esp_err_t audio_out_set_volume(uint8_t pct)`, `void audio_out_pa(bool on)` (`BOARD_PIN_PA_ENABLE`), `void audio_out_close(void)` (PA off, close/delete codec and interfaces, idempotent); move the bring-up and `release()` logic from `components/check_audio/check_audio.c`
- [X] T014 Refactor `components/check_audio/check_audio.c` to use `audio_out_*`; add `audio_out` to PRIV_REQUIRES in `components/check_audio/CMakeLists.txt`; reported details must stay identical
- [X] T015 Add run hooks to `components/hwc_core/include/hwc.h` and `components/hwc_core/hwc_runner.c`: `typedef void (*hwc_run_hook_fn)(hwc_trigger_t trigger, void *ctx)`, `void hwc_set_run_hooks(hwc_run_hook_fn before, hwc_run_hook_fn after, void *ctx)`; call `before` synchronously before the first check and `after` after the summary in both `hwc_run_all` and `hwc_run_one` (research R6: every run including `run storage|wifi|audio`); makes T009 pass
- [X] T016 Add `hwc_wifi_link_backoff_ms()` to `components/check_wifi/include/wifi_logic.h` and `components/check_wifi/wifi_logic.c`; makes T010 pass
- [X] T017 Implement `wifi_link` in `components/check_wifi/wifi_link.c` + `components/check_wifi/include/wifi_link.h`: `esp_err_t wifi_link_start(void (*on_ip)(const esp_ip4_addr_t *ip))`, `void wifi_link_suspend(void)`, `void wifi_link_resume(void)`; event-driven on `WIFI_EVENT_STA_DISCONNECTED`/`IP_EVENT_STA_GOT_IP`, one-shot `esp_timer` with `hwc_wifi_link_backoff_ms`, credentials re-read via `cred_store_apply_to_wifi_config()` on every attempt, reset attempt counter on got-IP, no reconnects while suspended; `wifi_link_resume()` resets the attempt counter and calls `esp_wifi_connect()` immediately, because the Wi-Fi check always ends disconnected (research R11); add `wifi_link.c` to target SRCS in `components/check_wifi/CMakeLists.txt`
- [ ] T017a Handle C6 co-processor reset in `components/check_wifi/wifi_link.c`: via `ESP_HOSTED_EVENT` (`esp_hosted_event.h`): on `ESP_HOSTED_EVENT_TRANSPORT_DOWN`/`_FAILURE` mark the link down and cancel the reconnect timer; on `ESP_HOSTED_EVENT_CP_INIT` (log `coproc_reset reason=%d` from `esp_hosted_event_init_t`) or `_TRANSPORT_UP`, re-apply the station config from `cred_store`, call `esp_wifi_start()` and resume the `hwc_wifi_link_backoff_ms` schedule (bounded, cap 30 s); if `esp_wifi_start()` fails, retry on the same schedule. Verify on target by resetting the C6 (`esp_hosted_cp_gpio_reset_pin` or power-cycling) while playing (Constitution VI)
- [ ] T018 Re-run `pytest_hw_verify.py` against the refactored firmware and confirm storage, wifi and audio results are unchanged (plan Risks)
- [X] T018a [P] Add target test app `components/sd_card/test_apps/`: `sd_card_ensure` on an unmounted card mounts it; `sd_card_ensure` on a mounted card succeeds; a task holding `sd_card_lock` delays `sd_card_unmount` until `sd_card_unlock`; unmount, remount; prints pass/fail per step

**Checkpoint**: Feature 001 self-test still passes; shared components and hooks ready

---

## Phase 3: User Story 1 - Browse SD Card Contents from a Browser (Priority: P1) 🎯 MVP

**Goal**: The board prints its URL and serves a page that lists the SD card with folder navigation.

**Independent Test**: Boot with a known card, open the printed `web_url`, confirm the listing matches the card (hidden entries absent), navigate into a folder and back; with no card, see "SD card not available" (quickstart scenarios 1, 2, 11).

### Tests for User Story 1 (write first, must fail)

- [X] T019 [P] [US1] Write `components/web_player/test/main/test_wp_path.c`: accepted `/`, `/music/a.wav`, UTF-8 names with spaces; rejected per `data-model.md` "Path rules" (no leading `/`, `.`/`..` segment, empty segment, `\`, `:`, control chars, > 511 bytes after decoding); percent-decoding incl. `%2F`, invalid `%zz`, `%00`; join with mount point
- [X] T020 [P] [US1] Write `components/web_player/test/main/test_wp_json.c`: string escaping of `"`, `\`, control chars as `\u00XX`, UTF-8 passed through; entry formatting for a folder and a file per `data-model.md` Card Entry; error object format per contracts/http-api.md "Errors"; output truncation returns an error instead of overflowing
- [X] T021 [P] [US1] Write `components/web_player/test/main/test_wp_filter.c` for pure helpers `wp_is_hidden(name, attrib)` and `wp_is_playable(name, is_dir)`

### Implementation for User Story 1

- [X] T022 [P] [US1] Implement `components/web_player/path.c` + `include/wp_path.h`: `esp_err_t wp_path_decode(const char *in, char *out, size_t out_len)` (percent-decoding), `bool wp_path_valid(const char *p)` enforcing `data-model.md` "Path rules", `esp_err_t wp_path_to_fs(const char *p, const char *mount, char *out, size_t out_len)`; makes T019 pass (FR-011, FR-015)
- [X] T023 [P] [US1] Implement `components/web_player/json.c` + `include/wp_json.h`: fixed-buffer writer `wp_json_t` with `wp_json_str`, `wp_json_u64`, `wp_json_bool`, `wp_json_raw`, `wp_json_error(code, message)`; makes T020 pass (research R3)
- [X] T024 [US1] Add `wp_is_hidden()` (excludes `AM_HID`, `AM_SYS`, names starting with `.`) and `wp_is_playable()` (file whose extension is `.wav`, any case) to `components/web_player/path.c`, implementing `data-model.md` `CardEntry.playable` and the Card Entry exclusion rule; makes T021 pass (FR-012, FR-013)
- [X] T025 [US1] Implement `components/web_player/listing.c`: `esp_err_t wp_list_send(httpd_req_t *req, const char *path)` using FatFs `f_opendir`/`f_readdir` on the path prefixed with `sd_card_fatfs_drive()`, holding `sd_card_lock` from `f_opendir` to `f_closedir` (including error paths), emitting one chunk per entry via `httpd_resp_send_chunk`; each entry carries `data-model.md` `CardEntry.name` (skip and `ESP_LOGW` names that do not fit the 255-byte buffer, research R4), `CardEntry.dir`, `CardEntry.size` (files only) and `CardEntry.playable`; filter with `wp_is_hidden`; response shape per contracts/http-api.md `GET /api/list`; `FR_NO_PATH`/`FR_NO_FILE` → 404 `not_found`, other FatFs errors → 503 `sd_unavailable`
- [X] T026 [US1] Implement `components/web_player/http.c` + `include/web_player.h`: `esp_err_t web_player_start(void)` starting `esp_http_server` on `CONFIG_WEB_PLAYER_PORT` with `lru_purge_enable = true`, `max_uri_handlers` ≥ 10, stack 8 KiB, priority 3, core 0 (plan table); handlers `GET /`, `/app.js`, `/style.css` from embedded assets with correct content types; `GET /api/list` decoding `path` query (default `/`), validating with `wp_path_valid` (400 `bad_path`), calling `sd_card_ensure()` (503 `sd_unavailable`, FR-016) then `wp_list_send`; a shared `send_error(req, http_status, code, message)` helper using `wp_json_error`
- [X] T027 [US1] Add self-test gating to `components/web_player/http.c`: `void web_player_set_selftest(bool running)`; while set, `GET /api/list` returns 503 `selftest_running`
- [X] T028 [P] [US1] Write `components/web_player/www/index.html` and `components/web_player/www/style.css`: breadcrumb with current path, "Up" button (hidden at `/`), entry table (name, size in human units, playable marker), banner area for errors; no external URLs (FR-002); responsive for phone widths
- [X] T029 [US1] Write listing logic in `components/web_player/www/app.js`: `fetch('/api/list?path=' + encodeURIComponent(p))`, client-side sort (folders first, then name), human-readable sizes (B/KB/MB/GB), folder click → navigate, Up → parent (never above `/`), `sd_unavailable` → "SD card not available" banner, other errors → their `message`; keep current path in `location.hash`
- [X] T030 [US1] Wire startup in `main/app_main.c` under `#if CONFIG_WEB_PLAYER_ENABLE`, after `hwc_run_all(HWC_TRIGGER_BOOT, ...)` and before `hwc_console_start()` (research R13): if `!CONFIG_HWC_CHECK_WIFI`, call `wifi_hosted_init_once()` first; `sd_card_mount()` (log failure, continue), `web_player_start()`, `wifi_link_start(on_ip)` where `on_ip` prints `hwc_print_info("web_url=http://" IPSTR "/", ...)` on every (re)connect (FR-001, FR-005, contracts "Serial"); add `web_player`, `sd_card`, `check_wifi` to `main/CMakeLists.txt` REQUIRES
- [X] T031 [US1] Register hwc run hooks in `main/app_main.c`: before-run calls `web_player_set_selftest(true)`, `wifi_link_suspend()`, `sd_card_unmount()`; after-run calls `sd_card_mount()`, `wifi_link_resume()`, `web_player_set_selftest(false)` (research R6)
- [X] T032 [US1] Add target test app `components/web_player/test_apps/` (structure of `components/check_storage/test_apps/`): mounts the card via `sd_card`, starts `web_player`, and checks `GET /api/list?path=/` returns 200 JSON and `path=/../x` returns 400, and `DELETE /api/list`, `PUT /api/list` and `POST /api/upload` return 404 or 405 (FR-014), using `esp_http_client` against `127.0.0.1`

**Checkpoint**: US1 works standalone — browse the card from a browser, URL printed on (re)connect

---

## Phase 4: User Story 2 - Play and Stop a WAV File on the Board's Speaker (Priority: P2)

**Goal**: Play a `.wav` on the speaker, show "Playing"/"Stopped", stop within 1 s, reject unsupported files with a clear reason; self-test takes priority.

**Independent Test**: Play a known file at each supported rate (correct pitch), press Stop (silence within 1 s), play a 24-bit file (message shown), type `run` while playing (playback stops, stays Stopped) — quickstart scenarios 3, 5, 6, 9.

### Tests for User Story 2 (write first, must fail)

- [X] T034 [P] [US2] Write `components/wav_player/test/main/test_wav_parse.c` with in-memory RIFF buffers: PCM 16-bit mono/stereo at each rate in `data-model.md` `AudioFileInfo.rate` accepted; `WAVE_FORMAT_EXTENSIBLE` with PCM subformat accepted; 24-bit, 96 kHz, float (tag 3), ADPCM, 3 channels rejected with the actual format reported; missing `fmt `/`data`, non-RIFF, truncated header → corrupt; unknown chunks (`LIST`) skipped incl. odd-size padding; `data` length larger than file clamped and rounded down to whole frames; `duration_ms` value; a 64 KiB `LIST` chunk before `fmt ` returns `WAV_NEED_MORE` with `next_offset` just past it
- [X] T035 [P] [US2] Write `components/wav_player/test/main/test_player_state.c` for the Play/Stop/end/failure/self-test rows of the `data-model.md` "Transitions" table: play ok from every state → playing; play rejected → error with code and PA-off action; invalid path → unchanged; stop from playing/paused/error → stopped; end of data → stopped; read/card/codec failure → error; self-test start → stopped; any non-volume command during self-test → `selftest_running`

### Implementation for User Story 2

- [X] T036 [P] [US2] Implement `components/wav_player/wav_parse.c` + `include/wav_parse.h`: `wav_result_t wav_parse(const uint8_t *buf, size_t len, uint64_t buf_offset, uint64_t file_size, wav_info_t *out, uint64_t *next_offset)` walking RIFF chunks (research R10); on `WAV_NEED_MORE` it sets `*next_offset` to the file offset of the next chunk header so the caller can seek past large chunks (`LIST`, `id3 `) without reading them; `wav_info_t` fields and acceptance rules per `data-model.md` `AudioFileInfo.format tag`, `AudioFileInfo.channels`, `AudioFileInfo.bits`, `AudioFileInfo.rate`, `AudioFileInfo.data_offset`, `AudioFileInfo.data_bytes`, `AudioFileInfo.duration_ms`; `void wav_format_desc(const wav_info_t *, char *out, size_t len)` producing e.g. `24-bit / 96 kHz` for the `unsupported_format` message (FR-021); results `WAV_OK`, `WAV_UNSUPPORTED`, `WAV_CORRUPT`, `WAV_NEED_MORE`; makes T034 pass
- [X] T037 [P] [US2] Implement `components/wav_player/player_state.c` + `include/player_state.h` as a pure reducer: `player_state_t` holding `data-model.md` `PlayerState.state`, `PlayerState.file`, `PlayerState.position_ms`, `PlayerState.duration_ms`, `PlayerState.volume`, `PlayerState.error`, `PlayerState.selftest` (not `PlayerState.card`, which T043 reads from `sd_card`); `player_event_t` enum; `player_err_t player_state_apply(player_state_t *, const player_event_t *, player_action_t *out)` returning the result code and the side effects to perform (open file, close file, PA off, codec close); implements the Play/Stop/end/failure/self-test transitions; makes T035 pass
- [X] T038 [US2] Implement the player task in `components/wav_player/player.c` + `include/wav_player.h`: `esp_err_t wav_player_start(void)` allocating at start a 256 KiB PSRAM `StreamBuffer` and a 4 KiB internal DMA block via `heap_caps_aligned_alloc(CONFIG_CACHE_L1_CACHE_LINE_SIZE, 4096, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)` (research R7, Constitution IV), a command queue, and creating the player task (6 KiB, prio 5, core 1) and reader task (6 KiB, prio 4, core 1) per plan table; `esp_err_t wav_player_cmd(const wav_cmd_t *cmd, wav_cmd_result_t *res, TickType_t wait)` that queues `data-model.md` Playback Command and blocks for the result (research R9); `void wav_player_get_state(player_state_t *out)` returning a snapshot under a short critical section
- [X] T039 [US2] Implement Play in `components/wav_player/player.c`: `sd_card_ensure()` (fail → `sd_unavailable`), `stat` (missing → `not_found`), open file, read 512 bytes into a stack buffer and call `wav_parse`; on `WAV_NEED_MORE` `fseek` to `next_offset` and read again, at most 16 iterations (else `corrupt_file`); (→ `unsupported_format`/`corrupt_file`), stop and close any current file first (FR-022), `audio_out_open(rate, 2)` (fail → `audio_failed`), set volume, PA on, start reader; writer loop copies stream-buffer data into the DMA block, duplicates mono to stereo, calls `audio_out_write`, and advances `position_ms` by frames written (FR-023); the reader holds `sd_card_lock` only around each `fread`, so `wav_player_suspend()` (which runs before unmount) is never blocked
- [X] T040 [US2] Implement Stop, end-of-data and failures in `components/wav_player/player.c`: Stop signals the reader, drains the stream buffer, PA off, `audio_out_close()`, closes the file, within one 4 KiB block (SC-003); reader EOF → stopped; read error or `sd_card_ensure` failure → error `sd_unavailable`; codec write error → error `audio_failed`; PA off and codec closed in every case (FR-027, FR-030)
- [X] T041 [US2] Implement internal `suspend`/`release` commands in `components/wav_player/player.c`: `wav_player_suspend()` stops any playback synchronously, closes the file and audio, sets `PlayerState.selftest = true`; `wav_player_release()` clears it; state stays `stopped` (FR-029)
- [X] T042 [US2] Log every command in `components/wav_player/player.c` with `ESP_LOGI(TAG, "cmd=%s file=\"%s\" result=%s", ...)` (FR-032); log reader/writer stack high-water marks at Stop
- [X] T043 [US2] Add `POST /api/play`, `POST /api/stop` and `GET /api/state` to `components/web_player/http.c`: reject missing `X-Player: 1` with 403 `forbidden` (research R12); read the raw UTF-8 body (≤ 511 bytes, else 400 `bad_request`), validate with `wp_path_valid` (400 `bad_path`); map `wav_cmd_result_t` codes to HTTP status per contracts/http-api.md "Errors"; success returns the state object; add `wp_json_state(wp_json_t *, const player_state_t *, bool card)` to `components/web_player/json.c` producing the `GET /api/state` shape, with `data-model.md` `PlayerState.card` filled from `sd_card_is_mounted()` at read time; add `wav_player` to web_player PRIV_REQUIRES
- [X] T044 [US2] Add a `test_wp_json_state` case to `components/web_player/test/main/test_wp_json.c` for stopped, playing and error states (`error` null vs object)
- [X] T045 [US2] Update `main/app_main.c`: call `wav_player_start()` before `web_player_start()`; extend the before-run hook with `wav_player_suspend()` (first, before unmounting the card) and the after-run hook with `wav_player_release()` (last)
- [X] T046 [US2] Add Play/Stop UI to `components/web_player/www/app.js`, `index.html`, `style.css`: Play button on playable rows (POST with `X-Player: 1`, body = full path), status bar with state and file name, Stop button; poll `GET /api/state` every 1 s (research R2) and render state; show `error.message` for `error` state and command failures; disable controls and show "Self-test running" when `selftest` is true
- [X] T047 [US2] Add target test app `components/wav_player/test_apps/`: generates a 2 s 1 kHz 16-bit stereo 48 kHz WAV on the card, plays it via `wav_player_cmd`, checks `playing` then `stopped` after end; plays again and stops after 500 ms, asserting `stopped` within 1 s
- [X] T048 [P] [US2] Add target test app `components/audio_out/test_apps/`: opens at each of the six rates, writes 500 ms of tone, sets volume, closes; prints per-rate result (research R7 "To verify")

**Checkpoint**: US1 + US2 work — browse, play, stop, errors shown, self-test priority enforced

---

## Phase 5: User Story 3 - Pause and Resume Playback (Priority: P3)

**Goal**: Pause keeps the position; Resume continues from it; all open pages converge.

**Independent Test**: Play a long file, pause 10 s, resume (continues from same point); Stop while paused then Play restarts; second browser shows changes within 3 s (quickstart scenarios 4, 10).

### Tests for User Story 3 (write first, must fail)

- [X] T049 [P] [US3] Add Pause/Resume cases to `components/wav_player/test/main/test_player_state.c` per `data-model.md` "Transitions": playing + Pause → paused; paused + Resume → playing; paused + Play of the same file → playing (no restart); paused + Play of another file → playing new file; Pause when not playing and Resume when not paused → `invalid_state`, state unchanged

### Implementation for User Story 3

- [X] T050 [US3] Add Pause/Resume transitions to `components/wav_player/player_state.c`; makes T049 pass
- [X] T051 [US3] Implement Pause/Resume in `components/wav_player/player.c` (research R8): Pause stops the writer after the current block, PA off, keeps file, stream buffer and codec open, `position_ms` = frames handed to the codec; Resume PA on and restarts the writer; Play of the paused file maps to Resume
- [X] T052 [US3] Add `POST /api/pause` and `POST /api/resume` to `components/web_player/http.c` (empty body, `X-Player` check, 409 `invalid_state` mapping)
- [X] T053 [US3] Add Pause/Resume buttons to `components/web_player/www/app.js` and `index.html`: show Pause while playing, Resume while paused, Stop in both; driven only by the polled state so all pages converge (FR-025)

**Checkpoint**: US1–US3 work independently

---

## Phase 6: User Story 4 - See Playback Progress and Volume (Priority: P4)

**Goal**: Elapsed/total time display and a volume control.

**Independent Test**: Play a file of known length; elapsed advances, total matches; change volume and hear the difference; other pages show the new volume (quickstart scenario 10).

### Tests for User Story 4 (write first, must fail)

- [X] T054 [P] [US4] Add Set Volume cases to `components/wav_player/test/main/test_player_state.c`: accepted in every state including during self-test; value outside `data-model.md` `PlayerState.volume` range → `bad_request`; default equals the configured value

### Implementation for User Story 4

- [X] T055 [US4] Add the Set Volume event to `components/wav_player/player_state.c` honouring `data-model.md` `PlayerState.volume` (default `CONFIG_HWC_AUDIO_VOLUME`, kept until reboot, FR-026); makes T054 pass
- [X] T056 [US4] Apply volume in `components/wav_player/player.c`: on Set Volume call `audio_out_set_volume()` immediately if the codec is open, otherwise store for the next open
- [X] T057 [US4] Add `POST /api/volume` to `components/web_player/http.c`: parse body as integer 0–100 with `strtol` and full-string check (else 400 `bad_request`)
- [X] T058 [US4] Add progress and volume UI to `components/web_player/www/app.js`, `index.html`, `style.css`: `m:ss / m:ss` from `position_ms`/`duration_ms` while playing or paused, progress bar, volume slider (0–100) sending on `change` and reflecting polled `volume` when not being dragged

**Checkpoint**: All user stories functional

---

## Phase 7: Polish & Cross-Cutting Concerns

- [X] T059 [P] Write `docs/web-player.md`: enabling/disabling (`CONFIG_WEB_PLAYER_ENABLE`), finding `web_url`, supported WAV formats and conversion hint, API summary linking `specs/002-sd-wav-web-player/contracts/http-api.md`, and the no-authentication / trusted-LAN-only limitation (FR-031)
- [X] T060 [P] Update `docs/pinmap.md` owner columns: SDMMC slot 0 pins → `sd_card`, I2S0/I2C/PA pins → `audio_out` (Constitution VII)
- [X] T061 [P] Update `README.md` with a short web player section linking `docs/web-player.md`
- [X] T062 Add the new host test projects (`components/wav_player/test`, `components/web_player/test`) and test apps (`components/{sd_card,audio_out,wav_player,web_player}/test_apps`) to `.github/workflows/build.yml`
- [X] T063 Build with `CONFIG_WEB_PLAYER_ENABLE=n`, with `CONFIG_HWC_CHECK_AUDIO=n`, and with `CONFIG_HWC_CHECK_WIFI=n` to confirm all three configurations compile cleanly with `-Werror`
- [X] T064 Run all host tests and build all test apps per `specs/002-sd-wav-web-player/quickstart.md` "Build and test"
- [ ] T065 Execute quickstart scenarios 1–13 on hardware; record results and measured stack high-water marks; adjust task stack sizes in `components/wav_player/player.c` and `components/web_player/http.c` if margins are < 1 KiB
- [X] T065a Run `clang-format --dry-run --Werror` (repo `.clang-format`) on all new/changed `.c`/`.h` files under `components/{sd_card,audio_out,wav_player,web_player,check_wifi,check_storage,check_audio,hwc_core}` and `main/`; fix violations
- [X] T065b Run `idf.py size-components` before and after the feature; record any component whose footprint changes by more than 5%, with a justification, in `specs/002-sd-wav-web-player/plan.md` under a new "Size Review" heading
- [X] T065c Draft the change description noting the `sdkconfig.defaults` additions from T001 (constitution "Development Workflow")
- [X] T066 Run `graphify update .` to refresh `graphify-out/`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: none
- **Foundational (Phase 2)**: after Setup; blocks all stories
- **US1 (Phase 3)**: after Foundational
- **US2 (Phase 4)**: after Foundational; UI and HTTP tasks (T043, T046) extend US1 files, so run after US1 in practice; player core (T034–T042) can proceed in parallel with US1
- **US3 (Phase 5)**: after US2 (extends the player and its UI)
- **US4 (Phase 6)**: after US2; independent of US3
- **Polish (Phase 7)**: after desired stories

### Within Each Story

- Host tests before implementation (must fail first)
- Pure logic (`path.c`, `json.c`, `wav_parse.c`, `player_state.c`) before tasks/handlers
- `player.c` before HTTP endpoints; endpoints before UI
- `main/app_main.c` wiring last in each story

### Key Task Dependencies

- T011 → T012, T018a, T025, T026, T039; T013 → T014, T039; T015 → T031; T016 → T017 → T017a → T030
- T065 → T065a, T065b, T065c → T066
- T022, T023, T024 → T025 → T026 → T027 → T030 → T031
- T036, T037 → T038 → T039 → T040 → T041 → T043 → T045 → T046
- T050 → T051 → T052 → T053; T055 → T056 → T057 → T058

---

## Parallel Examples

### Phase 1
```text
T002 sd_card skeleton | T003 audio_out skeleton | T004 wav_player skeleton | T005 web_player skeleton | T006 Kconfig | T008 test projects
```

### Phase 2
```text
T009 hook tests | T010 backoff tests
then: T011 sd_card | T013 audio_out | T015 hooks | T016 backoff  (different components)
then: T018a sd_card test app
```

### User Story 1
```text
T019 path tests | T020 json tests | T021 filter tests
T022 path.c | T023 json.c | T028 index.html + style.css
```

### User Story 2
```text
T034 wav_parse tests | T035 player_state tests | T048 audio_out test app
T036 wav_parse.c | T037 player_state.c
```

### User Story 3 / 4
```text
T049 (US3 tests) | T054 (US4 tests)  — same file, so write sequentially if done by one person
```

---

## Implementation Strategy

### MVP (User Story 1)

1. Phase 1 + Phase 2 (re-verify feature 001 with T018)
2. Phase 3: browse the card from a browser
3. Validate with quickstart scenarios 1, 2, 7 (listing part), 8 (URL reprint), 11

### Incremental Delivery

1. + US2 → play/stop demo (quickstart 3, 5, 6, 9)
2. + US3 → pause/resume, multi-client convergence (quickstart 4, 10)
3. + US4 → progress and volume
4. Polish → docs, CI, full quickstart run (12)

---

## Notes

- 2026-12-04: T017a, T018 and T065 still need the board. All host tests pass, the
  firmware builds with `-Werror` in the default, `CONFIG_WEB_PLAYER_ENABLE=n`,
  `CONFIG_HWC_CHECK_AUDIO=n` and `CONFIG_HWC_CHECK_WIFI=n` configurations, and
  every target test app builds. The C6-reset path is implemented but has not
  been exercised by resetting the co-processor.
- Host tests need the libbsd headers (`libbsd-dev` / `libbsd-devel`).
- Prototype the remount path (T011 `sd_card_ensure`) under hosted Wi-Fi traffic early; it shares the SDMMC controller with the C6 link (research R5, plan Risks)
- Regenerate `sdkconfig` after T001 (`idf.py fullclean` or delete `sdkconfig`)
- Commit after each task or logical group