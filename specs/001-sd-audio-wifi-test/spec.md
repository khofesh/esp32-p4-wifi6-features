# Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification

**Feature Branch**: `001-sd-audio-wifi-test`

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "in this project we're trying to test sdmmc (sdcard attached), audio
(speaker attached), and wifi connection. sample project in
`ESP32-P4-Platform/examples/esp-idf/09_sdmmc`, `ESP32-P4-Platform/examples/esp-idf/12_I2SCodec`,
and `ESP32-P4-Platform/examples/esp-idf/10_wifistation`"

## Overview

A developer working with the Waveshare ESP32-P4-WIFI6 board needs to confirm three on-board
capabilities work: the SD card slot (with a card inserted), audio playback through the on-board
codec to an attached speaker, and Wi-Fi connection through the on-board wireless co-processor.
One firmware image runs each check and reports a clear PASS/FAIL result for each over the serial
console, so a board can be brought up or regression-tested in minutes.

The three reference examples (SDMMC, I2S codec, Wi-Fi station) are behavioral references only.
This feature reproduces the checks they demonstrate, follows the project constitution, and makes
the results machine-readable.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Verify SD Card Storage (Priority: P1)

A developer inserts an SD card, flashes the firmware and watches the serial console. The firmware
detects the card and reports its identity and capacity. It then writes a test file, renames it,
reads it back, checks the content matches, deletes it and safely releases the card. It finishes
with one PASS/FAIL line for the storage check.

**Why this priority**: Storage is the simplest check that is fully self-contained and needs no
network or external equipment. It also proves the board's power, pin mapping and filesystem
support work, which later features rely on.

**Independent Test**: Run only the storage check with a FAT-formatted card inserted, and confirm a
PASS result with card details. Then run it with no card and confirm a FAIL result with a clear
reason.

**Acceptance Scenarios**:

1. **Given** a FAT-formatted SD card is inserted, **When** the storage check runs, **Then** the
   console shows the card name, type, speed and capacity, and the check reports PASS.
2. **Given** a card is inserted, **When** the storage check writes, renames and reads back a test
   file, **Then** the content read back matches what was written byte for byte, and the test files
   are removed afterwards.
3. **Given** no card is inserted, **When** the storage check runs, **Then** it reports FAIL with
   the reason "no card detected" within 5 seconds and the firmware keeps running the remaining
   checks.
4. **Given** a card that is not FAT-formatted, **When** the storage check runs with default
   settings, **Then** the card is NOT formatted, and the check reports FAIL with the reason "mount
   failed / unsupported filesystem".

---

### User Story 2 - Verify Wi-Fi Connection (Priority: P2)

A developer configures the access point name and password at build time, flashes the firmware and
watches the console. The firmware brings up the wireless co-processor, connects to the access
point and gets a network address. It reports the address, signal strength and negotiated Wi-Fi
standard (to confirm whether Wi-Fi 6 was used), then reports PASS/FAIL for the Wi-Fi check.

**Why this priority**: Wi-Fi is the board's headline capability. It ranks below storage because it
needs an external access point and depends on the co-processor firmware.

**Independent Test**: Run only the Wi-Fi check against a known access point and confirm PASS with
an assigned address. Then run it with a wrong password and confirm FAIL after the configured number
of retries.

**Acceptance Scenarios**:

1. **Given** valid credentials for a reachable access point, **When** the Wi-Fi check runs,
   **Then** the board gets a network address within 15 seconds and the console shows the address,
   signal strength (RSSI), channel and the negotiated Wi-Fi standard (e.g., 802.11ax/n/g), with
   PASS.
2. **Given** an incorrect password, **When** the Wi-Fi check runs, **Then** it retries up to the
   configured limit (default 5) and reports FAIL with the reason "authentication failed".
3. **Given** the configured access point is not in range, **When** the Wi-Fi check runs, **Then**
   it reports FAIL with the reason "access point not found".
4. **Given** the wireless co-processor does not respond, **When** the Wi-Fi check runs, **Then** it
   reports FAIL with the reason "co-processor unavailable" and does not hang.
5. **Given** any outcome, **When** the console log is reviewed, **Then** the Wi-Fi password never
   appears in it.

---

### User Story 3 - Verify Audio Playback (Priority: P3)

A developer connects a speaker to the board's speaker output, flashes the firmware and listens. The
firmware initializes the on-board audio codec and amplifier and plays a short built-in test sound
at a configured volume. It reports whether initialization and playback finished without errors.
Because only a person can confirm that sound was actually heard, the result is "PLAYED" (no errors)
or FAIL (an error occurred), and the operator confirms audibility.

**Why this priority**: Audio needs a speaker and a person listening, so it is the least automatable
check. It is still required to confirm the codec, the amplifier and the speaker wiring work.

**Independent Test**: Run only the audio check with a speaker attached and confirm a recognizable
sound is heard and the console reports PLAYED. Then run it with the codec unreachable (e.g.,
simulated failure) and confirm FAIL.

**Acceptance Scenarios**:

1. **Given** a speaker is attached, **When** the audio check runs, **Then** a recognizable test
   sound (a sine tone, then a short music clip) plays clearly for no more than 10 seconds, and the
   console reports PLAYED.
2. **Given** the audio codec does not respond during initialization, **When** the audio check runs,
   **Then** it reports FAIL with the reason "codec not detected" and the remaining checks still run.
3. **Given** a configured volume level, **When** the test sound plays, **Then** playback uses that
   volume and the console reports the level used.
4. **Given** playback has finished, **When** the check ends, **Then** the amplifier is switched off
   so the speaker makes no noise while idle.

---

### User Story 4 - Run All Checks and Get a Summary (Priority: P4)

A developer flashes the firmware once and gets all three checks in a fixed order (storage → Wi-Fi →
audio), followed by a summary table with each check's result, duration and failure reason. Each
check can also be turned on or off at build time.

**Why this priority**: The summary is a convenience on top of the three independent checks. It
makes bring-up and automated regression runs faster but adds no new hardware coverage.

**Independent Test**: Flash with all checks enabled and confirm one summary block appears that
lists every enabled check with its result. Then disable one check and confirm it is reported as
SKIPPED.

**Acceptance Scenarios**:

1. **Given** all checks are enabled, **When** the firmware boots, **Then** each check runs once in
   order and a summary lists each check as PASS, FAIL, PLAYED or SKIPPED, with its duration.
2. **Given** one check fails, **When** the run continues, **Then** the other checks still run and
   the summary reflects the failure.
3. **Given** the summary is printed, **When** an automated test harness reads the serial output,
   **Then** it can find each check's result from fixed, documented result-line markers.
4. **Given** a check is disabled at build time, **When** the firmware runs, **Then** that check is
   reported as SKIPPED and its hardware is not initialized.

---

### Edge Cases

- The SD card is removed during the read/write sequence: the check reports FAIL with an I/O error
  reason and does not crash or reboot.
- The SD card is write-protected or full: the check reports FAIL with the specific reason.
- The SD card is larger than 32 GB (SDXC) or an older SDSC card: detection and capacity reporting
  still work. If the filesystem is exFAT and that is unsupported, the check reports this clearly.
- Wi-Fi credentials are left at their placeholder defaults: the Wi-Fi check reports FAIL with the
  reason "credentials not configured" without trying to connect.
- The access point supports only WPA3, or only 5 GHz: the check reports the actual negotiated band
  and security, or a clear failure reason if they are unsupported.
- The connection drops right after an address is assigned: PASS is recorded at the moment the
  address is obtained, and the later disconnect is logged but does not change the result.
- The SD card and the audio or Wi-Fi functions compete for shared pins or power: each check must
  succeed both alone and when all are enabled in the same run.
- No speaker is attached: the audio check may still report PLAYED, because the firmware cannot
  detect a missing speaker. This limitation is documented.

## Requirements *(mandatory)*

### Functional Requirements

**General**

- **FR-001**: The firmware MUST run on the Waveshare ESP32-P4-WIFI6 board and provide three
  independent hardware checks: SD card storage, Wi-Fi connection and audio playback.
- **FR-002**: Each check MUST be enabled or disabled through build-time configuration. All three
  MUST be enabled by default.
- **FR-003**: Each check MUST print a single result line in a fixed, documented format with the
  check name, the result (PASS / FAIL / PLAYED / SKIPPED), the duration and, on failure, the reason.
- **FR-004**: A failure in one check MUST NOT stop the other checks from running, and MUST NOT
  reset or crash the device.
- **FR-005**: After all enabled checks finish, the firmware MUST print a summary of all results and
  then stay idle (no automatic reboot loop).
- **FR-006**: Each check MUST finish (pass or fail) within a bounded time: storage ≤ 10 s, Wi-Fi ≤
  30 s including retries, audio ≤ 15 s.

**SD Card Storage**

- **FR-010**: The storage check MUST detect an inserted card and report its name, type, bus speed
  and capacity.
- **FR-011**: The storage check MUST write a test file, rename it, read it back and verify the
  content matches exactly. It MUST then delete its test files.
- **FR-012**: The storage check MUST NOT format the card by default. Formatting MUST happen only if
  explicitly enabled in build configuration, and the configuration MUST warn that formatting erases
  all data.
- **FR-013**: The storage check MUST safely unmount and power down the card interface when
  finished.
- **FR-014**: The storage check MUST report a distinct failure reason for: no card, mount failure,
  write failure, read failure and data mismatch.

**Wi-Fi Connection**

- **FR-020**: The Wi-Fi check MUST connect in station mode to an access point whose name and
  password are set at build time. The credentials MUST NOT be hard-coded in source code.
- **FR-021**: The Wi-Fi check MUST report PASS only once a network address has been assigned. It
  MUST log the address, RSSI, channel, security mode and negotiated Wi-Fi standard.
- **FR-022**: The Wi-Fi check MUST retry failed connections up to a configurable limit (default 5)
  with increasing delay between attempts.
- **FR-023**: The Wi-Fi check MUST report distinct failure reasons for: credentials not configured,
  co-processor unavailable, access point not found, authentication failed and address not obtained.
- **FR-024**: The Wi-Fi password MUST NOT appear in any log output.
- **FR-025**: The minimum accepted security level MUST be configurable, with WPA2-Personal as the
  default. WPA3-Personal MUST be used when the access point offers it.
- **FR-026**: At startup the firmware MUST log the wireless co-processor's firmware version, so
  that version mismatches can be diagnosed.

**Audio Playback**

- **FR-030**: The audio check MUST initialize the on-board audio codec and speaker amplifier and
  report FAIL if either cannot be initialized.
- **FR-031**: The audio check MUST play a built-in test sound: a 1 kHz sine tone of about 1 second,
  followed by a short music clip of no more than 8 seconds. The sound MUST be stored in the firmware
  image and MUST NOT depend on the SD card or the network.
- **FR-032**: The playback volume MUST be configurable at build time (default 60%) and logged.
- **FR-033**: The audio check MUST switch off the amplifier and release the audio interface when it
  finishes.
- **FR-034**: The audio check MUST report PLAYED when playback finishes without errors, and its
  log line MUST tell the operator to confirm the sound was heard.

### Key Entities

- **Check**: one hardware verification unit (Storage, Wi-Fi or Audio). Attributes: name, enabled
  flag, result, duration and failure reason.
- **Check Result**: the outcome of a check. One of PASS, FAIL, PLAYED (audio only: playback had no
  errors, a person must confirm it was heard) or SKIPPED.
- **Run Summary**: the ordered collection of check results from one boot, printed when the run
  ends.
- **Test Configuration**: build-time settings covering which checks are enabled, the Wi-Fi
  credentials, minimum security level, retry limit, audio volume and the format-on-failure option
  (off by default).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A developer can go from a freshly flashed board to a complete result summary for all
  three checks in under 60 seconds.
- **SC-002**: With working hardware and a reachable access point, 10 consecutive runs on the same
  board each report PASS for storage and Wi-Fi and PLAYED for audio (100% repeatability).
- **SC-003**: Each failure scenario listed in the acceptance criteria (no card, wrong password,
  access point absent, codec failure) produces its documented failure reason in 100% of trials,
  with no device reset.
- **SC-004**: An automated harness reading only the serial output can determine every check's
  result without a person reading the log.
- **SC-005**: No Wi-Fi password, and no data from the card beyond the test files it creates, ever
  appears in the console output.
- **SC-006**: A developer new to the project can configure the credentials, build and run the
  checks by following the project documentation, in under 15 minutes.

## Assumptions

- The target hardware is the Waveshare ESP32-P4-WIFI6 board with its on-board ESP32-C6 already
  running compatible Wi-Fi co-processor firmware. Updating the C6 firmware is out of scope.
- Pin assignments for the SD slot, audio codec, amplifier and Wi-Fi transport come from the
  Waveshare board documentation and the vendor board support package used by the reference
  examples. They are not invented by this feature.
- The SD card is formatted as FAT32 (or FAT16) by the user before testing.
- The on-board audio codec is the one used by the reference I2S codec example (ES8311 class), and a
  passive speaker is connected to the board's speaker output.
- A 2.4 GHz (and optionally 5 GHz, if supported by the co-processor) access point with WPA2 or WPA3
  Personal security is available. Enterprise Wi-Fi is out of scope.
- Microphone recording/echo testing, playing audio files from the SD card, network throughput
  testing, BLE and SD card performance benchmarking are out of scope for this feature and may be
  specified later.
- Results are reported over the USB serial console only; no display or network reporting is
  required.
- Behavior is modelled on the reference examples `09_sdmmc`, `12_I2SCodec` and `10_wifistation` in
  the sibling `ESP32-P4-Platform` repository. Their code is a reference, not a dependency to copy
  verbatim.
