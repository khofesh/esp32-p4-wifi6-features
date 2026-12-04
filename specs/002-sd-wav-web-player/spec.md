# Feature Specification: SD Card WAV Web Player

**Feature Branch**: `002-sd-wav-web-player`

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "we also already added several .wav files. if possible we could add a
simple web server that lists sd-card contents, play, pause and stop .wav files"

## Overview

The SD card in the Waveshare ESP32-P4-WIFI6 board already holds several `.wav` files. With this
feature, someone on the same local network opens a simple web page served by the board. The page
lists what is on the SD card and lets them play, pause, resume and stop a `.wav` file. The sound
comes out of the speaker attached to the board, not out of the browser.

This feature builds on feature `001-sd-audio-wifi-test`. It reuses three capabilities that feature
verifies: mounting the SD card, joining Wi-Fi and playing audio on the speaker. It turns them into
an interactive end-to-end demo.

## Clarifications

### Session 2026-12-04

- Q: If the `run` console command (feature 001 self-test) is typed while a WAV file is playing, what happens? → A: Playback stops, the self-test runs, then web commands are accepted again; the player stays "Stopped".
- Q: If the SD card is removed and re-inserted while the board is running, is it picked up without a reboot? → A: Yes; the next page load or refresh tries the card again and shows its contents.
- Q: If Wi-Fi fails at boot or drops later, how long does the board keep reconnecting for the web player? → A: Indefinitely, with increasing delays capped at 30 s; the address is printed again on each reconnect.
- Q: Are all the WAV files on the card 16-bit uncompressed PCM at 48 kHz or lower? → A: Yes, or any that are not will be converted on a computer; the supported formats stay as written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Browse SD Card Contents from a Browser (Priority: P1)

After the board boots and joins Wi-Fi, it prints its web address on the serial console. A user on
the same network opens that address in a desktop or phone browser and sees a list of the files and
folders on the SD card, with each file's name and size. `.wav` files are clearly marked as
playable. The user can open a folder to see what is inside and go back up.

**Why this priority**: The listing proves that the web server, Wi-Fi and SD card all work together.
Playback controls build on top of it. On its own, it is already a useful remote view of the card.

**Independent Test**: Boot the board with a card holding a known set of files and folders, open
the printed address, and confirm the listing matches the card exactly, including folder navigation.

**Acceptance Scenarios**:

1. **Given** the board is connected to Wi-Fi with a card inserted, **When** the user opens the
   board's address in a browser, **Then** a page loads within 3 seconds listing every file and
   folder in the card's top-level folder, with names and sizes.
2. **Given** the listing is shown, **When** the user selects a folder, **Then** that folder's
   contents are listed, and a control to go back up to the parent folder is available.
3. **Given** the card holds both `.wav` and other files, **When** the listing is shown, **Then**
   `.wav` files (any letter case, e.g. `.WAV`) are visibly marked as playable and other files are
   not.
4. **Given** no card is inserted or the card cannot be read, **When** the user opens the page,
   **Then** the page shows a clear "SD card not available" message instead of an empty list or an
   error page.
5. **Given** the board has just obtained a network address, **When** the user watches the serial
   console, **Then** the full web address (e.g., `http://<address>/`) is printed.

---

### User Story 2 - Play and Stop a WAV File on the Board's Speaker (Priority: P2)

From the listing, the user picks a `.wav` file and presses Play. The file plays through the board's
speaker. The page shows the name of the file now playing. The user presses Stop and the sound stops
at once. Choosing another file while one is playing stops the current file and starts the new one.

**Why this priority**: Play and stop are the core of the request and the main value of the demo.
They depend on the listing from Story 1.

**Independent Test**: With the listing open, play a known `.wav` file, confirm by ear that it plays
correctly (right speed and pitch, no distortion) and that the page shows it as playing. Then press
Stop and confirm silence within 1 second.

**Acceptance Scenarios**:

1. **Given** a supported `.wav` file is listed, **When** the user presses Play for it, **Then**
   audio starts on the board's speaker within 1 second and the page shows that file as "Playing".
2. **Given** a file is playing, **When** the user presses Stop, **Then** the audio stops within 1
   second, the page shows "Stopped", and pressing Play again starts the file from the beginning.
3. **Given** a file is playing, **When** the user plays a different file, **Then** the first file
   stops and the second starts from its beginning.
4. **Given** a file plays to its end, **When** playback finishes, **Then** the status changes to
   "Stopped" on its own and the speaker amplifier is switched off.
5. **Given** a `.wav` file in an unsupported format (see FR-021) or a corrupt file, **When** the
   user presses Play, **Then** nothing is played, the page shows a clear reason (e.g.,
   "Unsupported format: 24-bit / 96 kHz"), and the player stays ready for another file.

---

### User Story 3 - Pause and Resume Playback (Priority: P3)

While a file is playing, the user presses Pause. The sound stops but the position is kept. Pressing
Play (or Resume) continues from where it paused. The page always shows the current state (Playing,
Paused or Stopped) and the file name.

**Why this priority**: Pause/resume was explicitly asked for, but it refines play/stop rather than
adding new capability.

**Independent Test**: Play a long file, pause it partway through, wait 10 seconds, and resume.
Confirm playback continues from about the same point rather than restarting.

**Acceptance Scenarios**:

1. **Given** a file is playing, **When** the user presses Pause, **Then** the audio goes silent
   within 1 second and the page shows "Paused" with the file name.
2. **Given** a file is paused, **When** the user presses Resume, **Then** playback continues within
   0.5 seconds of audio of the paused position, with no restart.
3. **Given** a file is paused, **When** the user presses Stop, **Then** the state becomes "Stopped"
   and the next Play starts from the beginning.
4. **Given** two browser tabs or devices have the page open, **When** one of them changes the
   playback state, **Then** the other shows the new state within 3 seconds without a manual reload.

---

### User Story 4 - See Playback Progress and Volume (Priority: P4)

While a file plays, the page shows the elapsed and total time and lets the user change the speaker
volume.

**Why this priority**: These make the demo more pleasant to use but are not required by the
original request.

**Independent Test**: Play a file of known length and confirm the elapsed time advances and the
total time matches. Change the volume and confirm the loudness changes audibly.

**Acceptance Scenarios**:

1. **Given** a file is playing, **When** the user views the page, **Then** the elapsed time and
   total duration are shown, and the elapsed time updates at least every 2 seconds.
2. **Given** any playback state, **When** the user changes the volume, **Then** the speaker
   loudness changes within 1 second and the new level is kept until the board reboots.

---

### Edge Cases

- The SD card is removed while a file is playing: playback stops, the page shows "SD card not
  available", and the board does not crash or reboot.
- The SD card is inserted again (or inserted after boot): the next page load or refresh shows its
  contents without a reboot. Playback does not resume automatically.
- Wi-Fi drops while a file is playing: playback continues uninterrupted, and the page works again
  once Wi-Fi reconnects.
- Wi-Fi fails to connect at boot (e.g., the router is off): the board keeps retrying, and the page
  becomes reachable once it connects, without a reboot.
- Folders with many entries (e.g., 500 files): the listing still loads, within 5 seconds.
- File names with spaces, non-ASCII characters (e.g., Chinese or accented names) or long names up
  to 255 UTF-8 bytes: they are shown correctly and can be played. Longer names are left out of the
  listing and logged on the serial console.
- Hidden or system entries on the card (e.g., "System Volume Information", names starting with
  "."): they are hidden from the listing.
- A request uses a path that points outside the card (e.g., containing `..`): it is rejected and
  nothing outside the card's folder tree can be listed or played.
- Very large `.wav` files (e.g., over 1 GB, or over an hour long): they play without running out
  of memory.
- Several users send conflicting commands at nearly the same time: the most recent command wins
  and every page converges to the same state.
- Play is pressed repeatedly in quick succession: only one file plays at a time, with no
  overlapping audio.
- The hardware self-test from feature 001 is running (at boot or via the `run` console command):
  the web player does not accept playback commands until the self-test has finished.
- `run` is typed while a file is playing or paused: playback stops before the self-test starts, and
  the player stays "Stopped" afterwards.

## Requirements *(mandatory)*

### Functional Requirements

**Web Access**

- **FR-001**: Once connected to Wi-Fi, the board MUST serve a web page reachable from browsers on
  the same local network, and MUST print its address on the serial console.
- **FR-005**: While the web player is enabled, the board MUST keep trying to connect or reconnect
  to Wi-Fi indefinitely, with increasing delays of at most 30 seconds between attempts, and MUST
  print the web address again after each reconnect. The feature 001 Wi-Fi check keeps its own
  retry limit.
- **FR-002**: The page MUST work in current versions of common desktop and mobile browsers
  (Chrome, Firefox, Safari, Edge) without plugins or an internet connection. All page assets MUST
  be served by the board itself.
- **FR-003**: The web server MUST support at least 3 browsers connected at the same time.
- **FR-004**: The web player MUST be enabled or disabled through build-time configuration, and MUST
  be enabled by default.

**SD Card Listing**

- **FR-010**: The page MUST list the files and folders of the current folder on the SD card, with
  the name, the type (file or folder) and, for files, the size in human-readable units.
- **FR-011**: Users MUST be able to open folders and go back up to the parent folder. They MUST NOT
  be able to go above the card's top-level folder.
- **FR-012**: `.wav` files (any letter case) MUST be identified as playable. Other files MUST be
  listed but not playable.
- **FR-013**: Hidden and system entries MUST be left out of the listing.
- **FR-014**: The listing MUST be read-only. This feature MUST NOT provide a way to upload, delete,
  rename or download files.
- **FR-015**: Any request with a path that leads outside the SD card's folder tree MUST be rejected.

- **FR-016**: If the card is unavailable, each page load or refresh MUST try the card again, so that
  an inserted or re-inserted card is usable without a reboot.

**Playback**

- **FR-020**: Users MUST be able to Play, Pause, Resume and Stop a selected `.wav` file. Audio MUST
  come out of the board's speaker.
- **FR-021**: The player MUST support uncompressed PCM `.wav` files that are 16-bit, mono or stereo,
  at sample rates of 8, 16, 22.05, 32, 44.1 and 48 kHz. Any other format MUST be rejected with a
  message naming the actual format.
- **FR-022**: Only one file MUST play at a time. Starting a new file MUST stop the current one.
- **FR-023**: Files MUST be played as they are read from the card, so that file size is limited
  only by the card and not by the board's memory.
- **FR-024**: The page MUST show the current playback state (Playing / Paused / Stopped / Error),
  the current file name and, while playing or paused, the elapsed and total time.
- **FR-025**: Every open page MUST show changes to the playback state within 3 seconds, without the
  user reloading the page.
- **FR-026**: Users MUST be able to set the speaker volume from 0–100%. The default MUST be the same
  as the volume configured for feature 001.
- **FR-027**: When playback stops, finishes or fails, the speaker amplifier MUST be switched off.
- **FR-028**: Playback MUST continue uninterrupted if Wi-Fi disconnects or the browser page is
  closed.

- **FR-029**: The feature 001 self-test MUST take priority over the web player: it MUST stop any
  playing or paused file before it starts, and the player MUST reject playback commands with a
  "self-test running" message until it finishes. Playback MUST NOT resume automatically.

**Robustness & Security**

- **FR-030**: Errors such as a missing card, an unreadable file or an unsupported format MUST be
  shown to the user as plain-language messages, and MUST NOT crash or reboot the board.
- **FR-031**: The web player MUST be reachable only on the local network the board joined. Access
  without a password is acceptable for this demo feature, and this limitation MUST be documented.
- **FR-032**: The serial console MUST log each playback command it receives (the command, the file
  name and the result) for troubleshooting.

### Key Entities

- **Card Entry**: a file or folder on the SD card. Attributes: name, path relative to the card's
  top-level folder, type (file/folder), size, and whether it is playable.
- **Player State**: the single, board-wide playback status. Attributes: state (Playing / Paused /
  Stopped / Error), current file, position, duration, volume and last error message.
- **Playback Command**: a user request: Play (file), Pause, Resume, Stop or Set Volume (level).
  Commands are applied in the order they arrive. The most recent command wins.
- **Audio File Info**: the format details read from a `.wav` file. Attributes: sample rate,
  bit depth, channel count and duration. Used to decide whether the file is supported and to show
  the total time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A user can go from opening the board's address to hearing a chosen `.wav` file in
  under 10 seconds, using at most 3 clicks or taps.
- **SC-002**: Supported files play at the correct speed and pitch with no audible dropouts for a
  full 10-minute playback, while one browser is refreshing the page.
- **SC-003**: Stop and Pause make the speaker silent within 1 second in 100% of 20 trials.
- **SC-004**: The card listing exactly matches the card's contents (excluding hidden/system
  entries) in 100% of checks, including for folders of 500 entries.
- **SC-005**: When the card is removed, Wi-Fi drops, the file is unsupported or the path is
  invalid, the board shows the expected message and keeps running in 100% of trials, with no
  reboot.
- **SC-006**: After 1 hour of mixed browsing and playback, the board is still responsive and needs
  no restart.

## Assumptions

- The `.wav` files the user "already added" are on the SD card inserted in the board. They are not
  bundled into the firmware. The card is FAT-formatted, the same as in feature 001.
- The `.wav` files to be played are uncompressed PCM, 16-bit, mono or stereo, at the sample rates
  in FR-021. The user converts any file that is not on a computer. Other encodings (24/32-bit,
  float, ADPCM, µ-law) and higher sample rates are out of scope and get a clear "unsupported"
  message.
- "Play" means playing on the board's speaker. Streaming audio to the browser for playback on the
  user's device is out of scope.
- The board joins Wi-Fi using the station credentials configured for feature 001. Running its own
  access point or a provisioning UI is out of scope.
- The board is used on a trusted home or lab network. User accounts, passwords and encrypted
  (HTTPS) access are out of scope for this demo and can be added in a later feature.
- Uploading, deleting, renaming or downloading files, playlists, shuffle/repeat, and formats other
  than WAV (MP3, FLAC, etc.) are out of scope.
- The user reaches the board by the IP address printed on the serial console. A friendly local
  name (e.g., `esp32p4.local`) is a nice-to-have and is not required.
- This feature depends on feature `001-sd-audio-wifi-test` having verified the SD card, Wi-Fi and
  audio paths on the board.
