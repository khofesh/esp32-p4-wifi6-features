# Graph Report - esp32-p4-wifi6-features  (2026-12-04)

## Corpus Check
- 165 files · ~113,795 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 36 file(s) not represented in the graph (top: .defaults 16, (none) 9, .lock 5)

## Summary
- 1262 nodes · 2254 edges · 74 communities (66 shown, 8 thin omitted)
- Extraction: 87% EXTRACTED · 13% INFERRED · 0% AMBIGUOUS · INFERRED: 304 edges (avg confidence: 0.87)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `88e724b2`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- cred_store.c
- opencode.json
- Research: SD Card WAV Web Player
- common.sh
- steps
- markdown_sections.py
- hwc.h
- Harness
- Tasks: SD Card, Audio, and Wi-Fi Hardware Verification
- Tasks: [FEATURE NAME]
- speckit-analyze/SKILL.md
- speckit.analyze.md
- Tasks: SD Card WAV Web Player
- Implementation for User Story 1
- stdint
- hwc.h
- player.c
- Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification
- Execution Steps
- Execution Steps
- wifi_link.c
- test_web_player.c
- app_main.c
- string
- Core Principles
- Feature Specification: [FEATURE NAME]
- speckit-plan/SKILL.md
- speckit-specify/SKILL.md
- speckit-tasks/SKILL.md
- speckit.plan.md
- speckit.specify.md
- speckit.tasks.md
- Core Principles
- test_hwc_runner.c
- dependencies
- ESP32-P4-WIFI6 hardware verification firmware
- Quickstart & Validation: SD Card, Audio, and Wi-Fi Hardware Verification
- README.md
- Implementation Plan: [FEATURE]
- app.js
- speckit-checklist/SKILL.md
- speckit.checklist.md
- Validation record: 001 SD / audio / Wi-Fi hardware verification
- hwc_tone.c
- speckit-clarify/SKILL.md
- speckit-implement/SKILL.md
- Provisioning and credential safety
- speckit.clarify.md
- speckit.implement.md
- Contract: AI-Assistant Guard (FR-047, Clarification Q4)
- Contract: Machine-Readable Result Lines
- Data Model: SD Card, Audio, and Wi-Fi Hardware Verification
- speckit-constitution/SKILL.md
- dependencies
- speckit.constitution.md
- [CHECKLIST TYPE] Checklist: [FEATURE NAME]
- AGENTS.md
- Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification
- test_wav_player.c
- Implementation for User Story 1
- test_wav_parse.c
- Parallel Examples
- board_sdmmc_host_acquire
- Contract: Serial Console Commands
- Q1: Is it safe to store Wi-Fi credentials in TrustZone? (assume STM32 Cortex-M33 or above)
- Dependencies & Execution Order
- dependencies
- dependencies
- dependencies
- Contract: HTTP API
- ESP32-C6 esp_hosted slave firmware
- sc007_repo_search.sh
- sc008_flash_dump.sh

## God Nodes (most connected - your core abstractions)
1. `Implementation for User Story 1` - 22 edges
2. `Harness` - 20 edges
3. `hwc_report_t` - 17 edges
4. `storage_check_run()` - 16 edges
5. `wp_list_send()` - 16 edges
6. `app_main()` - 15 edges
7. `cred_store_open()` - 14 edges
8. `player_state_apply()` - 14 edges
9. `wifi_check_run()` - 14 edges
10. `Tasks: SD Card WAV Web Player` - 14 edges

## Surprising Connections (you probably didn't know these)
- `Implementation for User Story 4` --references--> `audio_out_set_volume()`  [INFERRED]
  specs/002-sd-wav-web-player/tasks.md → components/audio_out/audio_out.c
- `Tests for User Story 1` --references--> `storage_check_run()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/check_storage/check_storage.c
- `Phase dependencies` --references--> `check_wifi()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/hwc_core/test/main/test_hwc_runner.c
- `Notes` --references--> `sd_card_ensure()`  [INFERRED]
  specs/002-sd-wav-web-player/tasks.md → components/sd_card/sd_card.c
- `Implementation for User Story 2` --references--> `wav_player_start()`  [INFERRED]
  specs/002-sd-wav-web-player/tasks.md → components/wav_player/player.c

## Import Cycles
- None detected.

## Communities (74 total, 8 thin omitted)

### Community 0 - "cred_store.c"
Cohesion: 0.08
Nodes (42): wifi_hosted_fw_version(), cred_store_apply_to_wifi_config(), cred_store_erase(), cred_store_open(), cred_store_set(), cred_store_status(), refresh_from_blob(), set_unavailable() (+34 more)

### Community 2 - "Research: SD Card WAV Web Player"
Cohesion: 0.04
Nodes (42): Content Quality, Feature Readiness, Notes, Requirement Completeness, Specification Quality Checklist: SD Card WAV Web Player, Complexity Tracking, Constitution Check, Implementation Plan: SD Card WAV Web Player (+34 more)

### Community 3 - "common.sh"
Cohesion: 0.12
Nodes (32): check-prerequisites.sh script, check_dir(), check_file(), find_specify_root(), format_speckit_command(), get_current_branch(), get_feature_paths(), get_invoke_separator() (+24 more)

### Community 4 - "steps"
Cohesion: 0.05
Nodes (37): args, inputs, integration, spec, speckit_review_plan_verdict, speckit_review_spec_verdict, default, prompt (+29 more)

### Community 5 - "markdown_sections.py"
Cohesion: 0.05
Nodes (29): container, runs-on, steps, jobs, build, name, on, pull_request (+21 more)

### Community 6 - "hwc.h"
Cohesion: 0.06
Nodes (48): fail(), fail(), elapsed_ms_since(), ensure_events(), fail(), fill_success(), wifi_check_run(), wifi_event_handler() (+40 more)

### Community 7 - "Harness"
Cohesion: 0.19
Nodes (11): Harness, hwc(), test_audio(), test_boot(), test_full_run(), test_interleave(), test_repeat(), test_sentinel() (+3 more)

### Community 8 - "Tasks: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.13
Nodes (14): Conventions that apply to every task, Format: `[ID] [P?] [Story] Description`, Implementation for User Story 5, Implementation Strategy, Incremental delivery, MVP first (User Story 1 only), Notes, Phase 1: Setup (Shared Infrastructure) (+6 more)

### Community 9 - "Tasks: [FEATURE NAME]"
Cohesion: 0.07
Nodes (26): Dependencies & Execution Order, Format: `[ID] [P?] [Story] Description`, Implementation for User Story 1, Implementation for User Story 2, Implementation for User Story 3, Implementation Strategy, Incremental Delivery, MVP First (User Story 1 Only) (+18 more)

### Community 10 - "speckit-analyze/SKILL.md"
Cohesion: 0.08
Nodes (25): 1. Initialize Analysis Context, 2. Load Artifacts (Progressive Disclosure), 3. Build Semantic Models, 4. Detection Passes (Token-Efficient Analysis), 5. Severity Assignment, 6. Produce Compact Analysis Report, 7. Provide Next Actions, 8. Offer Remediation (+17 more)

### Community 11 - "speckit.analyze.md"
Cohesion: 0.08
Nodes (25): 1. Initialize Analysis Context, 2. Load Artifacts (Progressive Disclosure), 3. Build Semantic Models, 4. Detection Passes (Token-Efficient Analysis), 5. Severity Assignment, 6. Produce Compact Analysis Report, 7. Provide Next Actions, 8. Offer Remediation (+17 more)

### Community 12 - "Tasks: SD Card WAV Web Player"
Cohesion: 0.06
Nodes (30): Conventions (apply to every task), Dependencies & Execution Order, Format: `[ID] [P?] [Story] Description`, Implementation for User Story 3, Implementation for User Story 4, Implementation Strategy, Incremental Delivery, Key Task Dependencies (+22 more)

### Community 13 - "Implementation for User Story 1"
Cohesion: 0.19
Nodes (22): sd_card_fatfs_drive(), wp_json_t, put_bytes(), reserve(), wp_json_bool(), wp_json_entry(), wp_json_error(), wp_json_init() (+14 more)

### Community 17 - "player.c"
Cohesion: 0.08
Nodes (49): audio_out_close(), audio_out_is_open(), audio_out_last_error(), audio_out_last_failure(), audio_out_open(), audio_out_pa(), audio_out_set_volume(), audio_out_write() (+41 more)

### Community 18 - "Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.06
Nodes (30): Content Quality, Feature Readiness, Notes, Requirement Completeness, Specification Quality Checklist: SD Card, Audio, and Wi-Fi Hardware Verification, Complexity Tracking, Constitution Check, Documentation (this feature) (+22 more)

### Community 19 - "Execution Steps"
Cohesion: 0.12
Nodes (15): 1. Initialize Convergence Context, 2. Load Artifacts (Progressive Disclosure), 3. Build the Intent Inventory, 4. Assess the Codebase and Classify Findings, 5. Assign Severity, 6. Present the In-Session Findings Summary, 7. Append Convergence Tasks (or report converged), 8. Provide Next Actions (Handoff) (+7 more)

### Community 20 - "Execution Steps"
Cohesion: 0.12
Nodes (15): 1. Initialize Convergence Context, 2. Load Artifacts (Progressive Disclosure), 3. Build the Intent Inventory, 4. Assess the Codebase and Classify Findings, 5. Assign Severity, 6. Present the In-Session Findings Summary, 7. Append Convergence Tasks (or report converged), 8. Provide Next Actions (Handoff) (+7 more)

### Community 21 - "wifi_link.c"
Cohesion: 0.14
Nodes (14): wifi_hosted_init_once(), wifi_hosted_refresh_fw_version(), apply_config(), create_timer(), event_handler(), reconnect_timer_cb(), restart_after_coprocessor_reset(), schedule_reconnect() (+6 more)

### Community 24 - "string"
Cohesion: 0.16
Nodes (3): hwc_console_parse_run(), hwc_console_selection_name(), hwc_check_selection_t

### Community 25 - "Core Principles"
Cohesion: 0.15
Nodes (12): Core Principles, Development Workflow & Quality Gates, ESP32-P4 Wi-Fi 6 Features Constitution, Governance, I. ESP-IDF v6.1 Native, II. Disciplined C, III. CMake + Ninja Component Builds, IV. Hardware-Aware Design (Waveshare ESP32-P4-WIFI6) (+4 more)

### Community 26 - "Feature Specification: [FEATURE NAME]"
Cohesion: 0.15
Nodes (12): Assumptions, Edge Cases, Feature Specification: [FEATURE NAME], Functional Requirements, Key Entities *(include if feature involves data)*, Measurable Outcomes, Requirements *(mandatory)*, Success Criteria *(mandatory)* (+4 more)

### Community 27 - "speckit-plan/SKILL.md"
Cohesion: 0.18
Nodes (10): Completion Report, Done When, Key rules, Mandatory Post-Execution Hooks, Outline, Phase 0: Outline & Research, Phase 1: Design & Contracts, Phases (+2 more)

### Community 28 - "speckit-specify/SKILL.md"
Cohesion: 0.18
Nodes (10): Completion Report, Done When, For AI Generation, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, Quick Guidelines, Section Requirements (+2 more)

### Community 29 - "speckit-tasks/SKILL.md"
Cohesion: 0.18
Nodes (10): Checklist Format (REQUIRED), Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Phase Structure, Pre-Execution Checks, Task Generation Rules (+2 more)

### Community 30 - "speckit.plan.md"
Cohesion: 0.18
Nodes (10): Completion Report, Done When, Key rules, Mandatory Post-Execution Hooks, Outline, Phase 0: Outline & Research, Phase 1: Design & Contracts, Phases (+2 more)

### Community 31 - "speckit.specify.md"
Cohesion: 0.18
Nodes (10): Completion Report, Done When, For AI Generation, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, Quick Guidelines, Section Requirements (+2 more)

### Community 32 - "speckit.tasks.md"
Cohesion: 0.18
Nodes (10): Checklist Format (REQUIRED), Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Phase Structure, Pre-Execution Checks, Task Generation Rules (+2 more)

### Community 33 - "Core Principles"
Cohesion: 0.18
Nodes (10): Core Principles, Governance, [PRINCIPLE_1_NAME], [PRINCIPLE_2_NAME], [PRINCIPLE_3_NAME], [PRINCIPLE_4_NAME], [PRINCIPLE_5_NAME], [PROJECT_NAME] Constitution (+2 more)

### Community 34 - "test_hwc_runner.c"
Cohesion: 0.23
Nodes (12): append_order(), check_audio(), check_never(), check_storage(), check_wifi(), Size baseline (merge gate 4), Implementation for User Story 3, Phase 5: User Story 3 - Verify Wi-Fi Connection (Priority: P3) (+4 more)

### Community 35 - "dependencies"
Cohesion: 0.20
Nodes (9): dependencies, espressif/esp_codec_dev, espressif/esp_hosted, espressif/esp_wifi_remote, idf, version, version, version (+1 more)

### Community 36 - "ESP32-P4-WIFI6 hardware verification firmware"
Cohesion: 0.17
Nodes (12): Build, CI, Console, ESP32-P4-WIFI6 hardware verification firmware, Flash and run, Host unit tests, image, Known limitations (+4 more)

### Community 37 - "Quickstart & Validation: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.20
Nodes (10): 1. Build and gates (assistant may run), 2. One-time secure storage setup 👤 (permanent, once per board), 3. Flash and first boot (assistant may run), 4. Provision credentials 👤, 5. Full regression run (assistant may run), 6. Failure scenarios (mix of 👤 and harness), 7. Secret-handling validation, 8. Known limitations (documented, not defects) (+2 more)

### Community 38 - "README.md"
Cohesion: 0.24
Nodes (3): ESP32-C6 slave firmware, Notes, Pin map: Waveshare ESP32-P4-WIFI6

### Community 39 - "Implementation Plan: [FEATURE]"
Cohesion: 0.22
Nodes (8): Complexity Tracking, Constitution Check, Documentation (this feature), Implementation Plan: [FEATURE], Project Structure, Source Code (repository root), Summary, Technical Context

### Community 40 - "app.js"
Cohesion: 0.11
Nodes (29): applyState(), banner, bar, clearError(), command(), elapsed, emptyLine, entriesBody (+21 more)

### Community 41 - "speckit-checklist/SKILL.md"
Cohesion: 0.25
Nodes (7): Anti-Examples: What NOT To Do, Checklist Purpose: "Unit Tests for English", Example Checklist Types & Sample Items, Execution Steps, Post-Execution Checks, Pre-Execution Checks, User Input

### Community 42 - "speckit.checklist.md"
Cohesion: 0.25
Nodes (7): Anti-Examples: What NOT To Do, Checklist Purpose: "Unit Tests for English", Example Checklist Types & Sample Items, Execution Steps, Post-Execution Checks, Pre-Execution Checks, User Input

### Community 43 - "Validation record: 001 SD / audio / Wi-Fi hardware verification"
Cohesion: 0.25
Nodes (7): Build and gates, Hardware validation, Host unit tests (Linux target), Notes, Runtime observations, Target test apps, Validation record: 001 SD / audio / Wi-Fi hardware verification

### Community 44 - "hwc_tone.c"
Cohesion: 0.21
Nodes (8): envelope(), hwc_tone_init(), hwc_tone_next_frame(), next_sample(), generate(), Implementation for User Story 4, Phase 6: User Story 4 - Verify Audio Playback (Priority: P4), Tests for User Story 4

### Community 45 - "speckit-clarify/SKILL.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 46 - "speckit-implement/SKILL.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 47 - "Provisioning and credential safety"
Cohesion: 0.25
Nodes (7): Erasing, One-time setup (once per board), Persistence, Provisioning and credential safety, Provisioning (in your own terminal), Validation, What the guard does and does not do

### Community 48 - "speckit.clarify.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 49 - "speckit.implement.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 50 - "Contract: AI-Assistant Guard (FR-047, Clarification Q4)"
Cohesion: 0.40
Nodes (5): Allowed (an assistant may do these), Contract: AI-Assistant Guard (FR-047, Clarification Q4), Denied (`permissions.deny`), Required documentation (in `docs/provisioning.md`), Verification

### Community 51 - "Contract: Machine-Readable Result Lines"
Cohesion: 0.29
Nodes (7): Compatibility, Contract: Machine-Readable Result Lines, Examples, Readiness marker, Result line (one per check per run, FR-003), Summary block (FR-005), Supplementary lines (informational, stable prefix)

### Community 52 - "Data Model: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.29
Nodes (7): Check (`hwc_check_t`, in `hwc_core`), Check Report (`hwc_report_t`), Check Result (`hwc_result_t`), Data Model: SD Card, Audio, and Wi-Fi Hardware Verification, Reason codes (`hwc_reason_t`): stable tokens printed in result lines, Run Summary (`hwc_run_t`), Test Configuration (Kconfig, `menu "HW Verify"`)

### Community 53 - "speckit-constitution/SKILL.md"
Cohesion: 0.33
Nodes (5): Outline, Post-Execution Checks, Pre-Execution Checks, Scope Guard, User Input

### Community 54 - "dependencies"
Cohesion: 0.33
Nodes (5): dependencies, espressif/esp_codec_dev, idf, version, version

### Community 55 - "speckit.constitution.md"
Cohesion: 0.33
Nodes (5): Outline, Post-Execution Checks, Pre-Execution Checks, Scope Guard, User Input

### Community 56 - "[CHECKLIST TYPE] Checklist: [FEATURE NAME]"
Cohesion: 0.40
Nodes (4): [Category 1], [Category 2], [CHECKLIST TYPE] Checklist: [FEATURE NAME], Notes

### Community 57 - "AGENTS.md"
Cohesion: 0.22
Nodes (8): ast-grep, Code Style, Context Retrieval Policy, graphify, Graphify - Codebase context & knowledge graph protocol, Response Style, RTK commands example, RTK (Rust Token Killer) - Token-Optimized CLI

### Community 58 - "Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.18
Nodes (11): Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification, R10. AI-assistant guard, R11. Tasks, memory and watchdog, R1. ESP-IDF version and silicon profile, R2. Encrypted credential storage without auto-burning eFuse, R3. One-time eFuse setup (manual, human-only), R4. SD card (storage check), R5. Audio (codec + amplifier) (+3 more)

### Community 59 - "test_wav_player.c"
Cohesion: 0.28
Nodes (4): put16(), put32(), send_play(), write_test_wav()

### Community 60 - "Implementation for User Story 1"
Cohesion: 0.07
Nodes (59): board_pin_get(), board_pin_table(), board_sd_ldo_channel(), board_pin_id_t, board_pin_t, fill_pattern(), format_card_detail(), storage_check_run() (+51 more)

### Community 61 - "test_wav_parse.c"
Cohesion: 0.24
Nodes (14): wav_info_t, wav_result_t, append_chunk_header(), append_list_chunk(), build_wav(), parse_ok(), put16(), put32() (+6 more)

### Community 62 - "Parallel Examples"
Cohesion: 0.29
Nodes (7): Across stories, Foundational, Parallel Examples, User Story 1, User Story 2, User Story 3, User Story 4

### Community 63 - "board_sdmmc_host_acquire"
Cohesion: 0.33
Nodes (5): board_sdmmc_host_acquire(), R12. Shared SDMMC controller (SD card slot 0 + esp_hosted SDIO slot 1), Implementation for User Story 1, Phase 3: User Story 1 - Verify SD Card Storage (Priority: P1) 🎯 MVP, Tests for User Story 1

### Community 64 - "Contract: Serial Console Commands"
Cohesion: 0.67
Nodes (3): Contract: Serial Console Commands, Errors, Non-goals

### Community 65 - "Q1: Is it safe to store Wi-Fi credentials in TrustZone? (assume STM32 Cortex-M33 or above)"
Cohesion: 0.18
Nodes (10): Caveats, Credential handling specific to ESP-AT, Q1: Is it safe to store Wi-Fi credentials in TrustZone? (assume STM32 Cortex-M33 or above), Q2: Does ESP-AT support secure boot or flash encryption?, Recommended setup, The weak spot: the credential has to leave the secure world, What it does not protect against, What to enable (+2 more)

### Community 66 - "Dependencies & Execution Order"
Cohesion: 0.40
Nodes (5): Dependencies & Execution Order, Phase dependencies, Shared-file notes, Story completion order, Within each story

### Community 69 - "dependencies"
Cohesion: 0.33
Nodes (5): dependencies, espressif/esp_codec_dev, idf, version, version

### Community 71 - "dependencies"
Cohesion: 0.33
Nodes (5): dependencies, espressif/esp_codec_dev, idf, version, version

### Community 72 - "dependencies"
Cohesion: 0.33
Nodes (5): dependencies, espressif/esp_codec_dev, idf, version, version

### Community 73 - "Contract: HTTP API"
Cohesion: 0.07
Nodes (24): API, Enable and find the URL, Limitations, Self-test priority, Supported WAV files, Web player, Contract: HTTP API, Errors (+16 more)

### Community 74 - "ESP32-C6 esp_hosted slave firmware"
Cohesion: 0.40
Nodes (5): Build the C6 image, ESP32-C6 esp_hosted slave firmware, Flash the C6, Troubleshooting, Verify from the P4

## Knowledge Gaps
- **8 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Phase 2: Foundational (Blocking Prerequisites)` connect `Implementation for User Story 1` to `cred_store.c`, `hwc.h`, `Harness`, `Tasks: SD Card, Audio, and Wi-Fi Hardware Verification`, `board_sdmmc_host_acquire`?**
  _High betweenness centrality (0.102) - this node is a cross-community bridge._
- **Are the 21 inferred relationships involving `Implementation for User Story 1` (e.g. with `wifi_hosted_init_once()` and `wifi_link_resume()`) actually correct?**
  _`Implementation for User Story 1` has 21 INFERRED edges - model-reasoned connections that need verification._
- **Should `cred_store.c` be split into smaller, more focused modules?**
  _Cohesion score 0.07769423558897243 - nodes in this community are weakly interconnected._
- **Why does `Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification` connect `Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification` to `cred_store.c`, `README.md`, `board_sdmmc_host_acquire`?**
  _High betweenness centrality (0.053) - this node is a cross-community bridge._
- **Should `Research: SD Card WAV Web Player` be split into smaller, more focused modules?**
  _Cohesion score 0.043478260869565216 - nodes in this community are weakly interconnected._
- **Why does `check_wifi()` connect `test_hwc_runner.c` to `Dependencies & Execution Order`, `Implementation for User Story 1`, `hwc.h`?**
  _High betweenness centrality (0.052) - this node is a cross-community bridge._
- **Should `common.sh` be split into smaller, more focused modules?**
  _Cohesion score 0.1241565452091768 - nodes in this community are weakly interconnected._