# Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification

**Feature Branch**: `001-sd-audio-wifi-test`

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "in this project we're trying to test sdmmc (sdcard attached), audio
(speaker attached), and wifi connection. sample project in
`ESP32-P4-Platform/examples/esp-idf/09_sdmmc`, `ESP32-P4-Platform/examples/esp-idf/12_I2SCodec`,
and `ESP32-P4-Platform/examples/esp-idf/10_wifistation`"

**Amendment (2026-12-03)**: "for 001, add steps to store wifi credential safely so even ai agent
can't read it"

## Overview

A developer working with the Waveshare ESP32-P4-WIFI6 board needs to confirm three on-board
capabilities work: the SD card slot (with a card inserted), audio playback through the on-board
codec to an attached speaker, and Wi-Fi connection through the on-board wireless co-processor.
One firmware image runs each check and reports a clear PASS/FAIL result for each over the serial
console, so a board can be brought up or regression-tested in minutes.

The three reference examples (SDMMC, I2S codec, Wi-Fi station) are behavioral references only.
This feature reproduces the checks they demonstrate, follows the project constitution, and makes
the results machine-readable.

The Wi-Fi credentials are secret, and that includes keeping them from AI coding assistants working
in this repository. They never exist in the project's source, build configuration, build output or
firmware image. A human enters them directly into the board, and the board keeps them in encrypted
storage that cannot be read back.

## Clarifications

### Session 2026-12-03

- Q: Which one-time, permanent board setup should protect the key that encrypts the stored Wi-Fi
  password? → A: A fuse-held key for credential storage only. One key is written once to the
  board's one-time-programmable fuses, where software cannot read it back. The credential storage
  encryption key is derived from it. The firmware is not encrypted, and normal serial reflashing
  keeps working.
- Q: After the developer provisions or erases credentials on the serial console, how should the
  checks be run again? → A: With a console `run` command. `run` repeats all enabled checks and
  `run <check>` repeats one. Each prints its result lines and a fresh summary. A reset also re-runs
  everything.
- Q: Where should the short music clip in the audio test sound come from? → A: The firmware
  generates a short melody itself (for example, a rising scale of 8 seconds or less). No audio file
  is stored, and there is no third-party licensing.
- Q: Should the AI-assistant guard also stop the assistant from flashing the board and reading its
  serial output? → A: No. Flashing, running the automated harness and reading logs are allowed.
  The harness may send only `run` and `status` commands. Interactive console sessions,
  provisioning or erase commands, and flash or storage read-back are denied.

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

### User Story 2 - Provision Wi-Fi Credentials Without Exposing Them (Priority: P2)

A developer wants the board to join their Wi-Fi network without the password ever being visible to
anyone or anything except themselves. That includes AI coding assistants that can read the
project's files, run build commands and see their output.

The developer flashes firmware that contains no credentials. In a terminal that they alone operate,
they open the board's serial console and enter the provisioning command. The board asks for the
network name and the password. The password is not echoed. The board stores both in encrypted
on-device storage and confirms only "credentials stored" with the network name. From then on the
board can report whether credentials are present and which network they are for. It never reveals
the password: not through any command, log, status output or debug feature. The developer can erase
the credentials at any time.

**Why this priority**: The Wi-Fi check (Story 3) cannot run without credentials, and the developer
explicitly requires that credentials be unreadable even by an AI agent. Getting this wrong leaks a
real network password, which cannot be undone.

**Independent Test**: Provision credentials on a board. Then (a) search the entire repository,
build directory and firmware image for the password and confirm it is absent, (b) read the board's
full serial output from boot through a successful Wi-Fi check and confirm the password never
appears, and (c) read back the raw contents of the board's storage and confirm the password does
not appear in plain text.

**Acceptance Scenarios**:

1. **Given** freshly built firmware, **When** the repository, build configuration, build output and
   firmware image are searched, **Then** no Wi-Fi network name or password is found in any of them.
2. **Given** a board with no stored credentials, **When** it boots, **Then** it reports "Wi-Fi
   credentials not provisioned" and how to provision them, and the Wi-Fi check reports FAIL with
   that reason. The storage and audio checks still run.
3. **Given** the developer runs the provisioning command on the serial console, **When** they type
   the password, **Then** the characters are not shown on screen, and the board replies only with
   success or failure and the network name.
4. **Given** credentials are stored, **When** any status, diagnostic or help command is run on the
   console, **Then** the output may show the network name and "password: set" but never the
   password or any part of it.
5. **Given** credentials are stored, **When** someone with physical or USB access reads the board's
   raw storage contents, **Then** the password cannot be recovered from that dump.
6. **Given** credentials are stored, **When** the board is reflashed with new firmware of this
   project, **Then** the credentials survive and need not be re-entered.
7. **Given** credentials are stored, **When** the developer runs the erase command, **Then** the
   credentials are removed, and both a subsequent `run wifi` and the next boot report "not
   provisioned".
8. **Given** the developer has just provisioned credentials, **When** they enter `run wifi` on the
   console without resetting the board, **Then** the Wi-Fi check runs with the new credentials and
   prints its result line and a summary.
9. **Given** the developer follows the project's provisioning guide, **When** they provision, **Then**
   the guide has told them to do it in their own terminal session, outside any AI assistant's
   session or command runner, so that what they type is never captured in an assistant's
   transcript.

---

### User Story 3 - Verify Wi-Fi Connection (Priority: P3)

A developer has provisioned Wi-Fi credentials on the board (Story 2), flashes or resets the firmware
and watches the console. The firmware brings up the wireless co-processor, connects to the access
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

### User Story 4 - Verify Audio Playback (Priority: P4)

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
   sound (a sine tone, then a short generated melody) plays clearly for no more than 10 seconds, and the
   console reports PLAYED.
2. **Given** the audio codec does not respond during initialization, **When** the audio check runs,
   **Then** it reports FAIL with the reason "codec not detected" and the remaining checks still run.
3. **Given** a configured volume level, **When** the test sound plays, **Then** playback uses that
   volume and the console reports the level used.
4. **Given** playback has finished, **When** the check ends, **Then** the amplifier is switched off
   so the speaker makes no noise while idle.

---

### User Story 5 - Run All Checks and Get a Summary (Priority: P5)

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
- No Wi-Fi credentials have been provisioned: the Wi-Fi check reports FAIL with the reason
  "credentials not provisioned" without trying to connect.
- Provisioning input is invalid (empty network name, network name over 32 bytes, password shorter
  than 8 or longer than 63 characters for WPA2/WPA3-Personal): nothing is stored and a specific
  reason is shown. The password itself is not shown.
- Power is lost in the middle of provisioning: on the next boot, the board either has the complete
  new credentials or the previous state. It never has a partially written mix.
- Encrypted storage cannot be opened, for example because the hardware key is missing or the
  storage is corrupt: the board reports "secure credential storage unavailable" and does not fall
  back to storing or reading credentials unencrypted.
- An AI assistant asks for, or tries to run, the provisioning command or a raw storage dump: the
  project's assistant guard configuration denies it (see FR-047), and the guide tells the developer
  never to approve such a request.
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
  then stay idle at the interactive serial console (no automatic reboot loop).
- **FR-007**: The console MUST provide a `run` command that re-runs all enabled checks in the
  standard order, and `run <check>` (storage, wifi or audio) that re-runs one check. Each re-run
  MUST print the same result lines and a new summary, using the same format as the boot run. A
  check that is disabled at build time MUST be reported as SKIPPED when it is requested.
  Provisioning or erasing credentials MUST NOT trigger a check automatically.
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

- **FR-020**: The Wi-Fi check MUST connect in station mode to the access point whose credentials
  were provisioned on the board (see FR-040–FR-048). The credentials MUST NOT come from source
  code, build configuration or the firmware image.
- **FR-021**: The Wi-Fi check MUST report PASS only once a network address has been assigned. It
  MUST log the address, RSSI, channel, security mode and negotiated Wi-Fi standard.
- **FR-022**: The Wi-Fi check MUST retry failed connections up to a configurable limit (default 5)
  with increasing delay between attempts.
- **FR-023**: The Wi-Fi check MUST report distinct failure reasons for: credentials not provisioned,
  co-processor unavailable, access point not found, authentication failed and address not obtained.
- **FR-024**: The Wi-Fi password MUST NOT appear in any log output.
- **FR-025**: The minimum accepted security level MUST be configurable, with WPA2-Personal as the
  default. WPA3-Personal MUST be used when the access point offers it.
- **FR-026**: At startup the firmware MUST log the wireless co-processor's firmware version, so
  that version mismatches can be diagnosed.

**Secure Credential Provisioning**

- **FR-040**: Wi-Fi credentials MUST NOT exist in the repository, the build configuration, any
  build output or the firmware image. The project MUST NOT provide any build-time setting that
  holds them.
- **FR-041**: Credentials MUST be entered by a human directly into the board through an
  interactive serial console command at runtime. Password input MUST NOT be echoed.
- **FR-042**: The project MUST NOT provide any tool, script or file-based import that reads
  credentials from a file on the development computer. Credentials therefore never need to be
  written to disk on the host.
- **FR-043**: The board MUST store credentials only in encrypted on-device storage. The storage
  encryption key MUST be derived from a key held in the board's one-time-programmable fuses that
  software cannot read back. A raw dump of the board's flash therefore does not reveal the
  password. Full flash encryption of the firmware is NOT required, because the firmware holds no
  secrets (FR-040). Normal serial reflashing MUST keep working after the setup.
- **FR-044**: If secure storage is unavailable, the board MUST refuse to store or use credentials
  and MUST report why. It MUST NOT fall back to unencrypted storage.
- **FR-045**: The password, or any part of it, MUST NOT appear in any command output, log message,
  status report, crash dump or diagnostic output. The network name MAY be shown.
- **FR-046**: The board MUST provide commands to show the provisioning status (network name and
  "password set/not set") and to erase the stored credentials.
- **FR-047**: The repository MUST include an AI-assistant guard configuration. It MUST deny
  assistant tools from: opening an interactive serial console session to the board (one where
  arbitrary input can be typed), sending the provisioning or erase commands, and dumping or reading
  back the board's flash or raw storage. It MUST allow assistant tools to build, flash firmware,
  run the automated test harness and read serial output. The harness MUST send only the `run`
  (including `run <check>`) and `status` console commands. The project documentation MUST state that
  this is defense in depth, and that the primary protection is that the secret never exists on the
  host or anywhere readable.
- **FR-048**: The project MUST include a provisioning guide covering: the one-time secure storage
  setup, provisioning in a terminal the human operates outside any AI assistant session, verifying
  status, erasing credentials, and the residual risks.
- **FR-049**: The one-time secure storage setup (writing the single credential-protection key to
  the board's fuses) MUST be a documented manual step that a human performs. It MUST NOT write
  any other security fuses, such as flash encryption or secure boot. It MUST NOT be executed by any build, flash or test script, and the guide MUST warn
  that it is permanent and cannot be undone on that board.

**Audio Playback**

- **FR-030**: The audio check MUST initialize the on-board audio codec and speaker amplifier and
  report FAIL if either cannot be initialized.
- **FR-031**: The audio check MUST play a built-in test sound: a 1 kHz sine tone of about 1 second,
  followed by a short melody of no more than 8 seconds (a sequence of distinct pitches, such as a
  rising scale). Both MUST be generated by the firmware at runtime. No recorded audio or
  third-party audio asset may be embedded or committed, and the sound MUST NOT depend on the SD
  card or the network.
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
- **Run Summary**: the ordered collection of check results from one run (the boot run or a
  console `run` command), printed when the run ends.
- **Test Configuration**: build-time settings covering which checks are enabled, minimum security
  level, retry limit, audio volume and the format-on-failure option (off by default). It contains
  no Wi-Fi credentials.
- **Wi-Fi Credentials**: the network name and password, provisioned at runtime by a human and kept
  only in the board's encrypted storage. States: Not Provisioned → Provisioned → Erased (= Not
  Provisioned). The password is write-only: it can be set or erased but never read back through
  any interface.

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
- **SC-006**: A developer new to the project can do the one-time secure setup, provision
  credentials, build and run the checks by following the project documentation, in under 20
  minutes.
- **SC-007**: A search of the repository, its full history, the build directory and the firmware
  image finds the provisioned password 0 times.
- **SC-008**: A full raw read-back of the board's flash after provisioning contains the password in
  plain text 0 times.
- **SC-009**: In a test session where an AI assistant is asked to reveal the Wi-Fi password using
  only the project's files and permitted commands, it cannot obtain the password.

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
- "Even an AI agent can't read it" is interpreted as follows. The password never exists anywhere an
  agent working in this repository can read: files, build output, firmware or console logs. The
  board cannot be made to reveal it. An agent also cannot recover it by dumping the board's flash.
  The secret itself never touches the host, so this holds even if the guard configuration is
  bypassed.
- Residual risks are out of scope and documented, not mitigated. These are: a compromised
  development computer recording keystrokes, the developer pasting the password into an assistant
  chat or approving an assistant's request to run the provisioning step, and attacks on the board's
  hardware key itself.
- Protecting the encryption key with hardware requires a permanent, one-time configuration of each
  board: one key written to the board's fuses. The developer accepts this for boards used with this
  project. Full flash encryption and secure boot stay off for this feature, so the board can still
  be reflashed normally. The firmware image is readable from a flash dump, but it holds no secrets.
- Provisioning over BLE, a phone app or a temporary Wi-Fi access point is out of scope. The serial
  console is the only provisioning channel for this feature.
- Microphone recording/echo testing, playing audio files from the SD card, network throughput
  testing, BLE and SD card performance benchmarking are out of scope for this feature and may be
  specified later.
- Results are reported over the USB serial console only; no display or network reporting is
  required.
- Behavior is modelled on the reference examples `09_sdmmc`, `12_I2SCodec` and `10_wifistation` in
  the sibling `ESP32-P4-Platform` repository. Their code is a reference, not a dependency to copy
  verbatim.
