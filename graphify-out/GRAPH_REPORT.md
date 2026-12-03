# Graph Report - esp32-p4-wifi6-features  (2026-12-03)

## Corpus Check
- 114 files · ~88,673 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 25 file(s) not represented in the graph (top: .defaults 10, (none) 8, .lock 2)

## Summary
- 920 nodes · 1382 edges · 58 communities (53 shown, 5 thin omitted)
- Extraction: 89% EXTRACTED · 11% INFERRED · 0% AMBIGUOUS · INFERRED: 149 edges (avg confidence: 0.86)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `9b588bec`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- cred_store.c
- bash
- hwc_report_t
- common.sh
- steps
- markdown_sections.py
- hwc_runner.c
- Harness
- Tasks: SD Card, Audio, and Wi-Fi Hardware Verification
- Tasks: [FEATURE NAME]
- speckit-analyze/SKILL.md
- speckit.analyze.md
- check_wifi.c
- Feature Specification: SD Card WAV Web Player
- check_audio.c
- app_main.c
- steps
- Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification
- Execution Steps
- Execution Steps
- test_hwc_tone.c
- check_storage.c
- hwc_console.c
- hwc.h
- Core Principles
- Feature Specification: [FEATURE NAME]
- speckit-plan/SKILL.md
- speckit-specify/SKILL.md
- speckit-tasks/SKILL.md
- speckit.plan.md
- speckit.specify.md
- speckit.tasks.md
- Core Principles
- Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification
- dependencies
- ESP32-P4-WIFI6 hardware verification firmware
- Quickstart & Validation: SD Card, Audio, and Wi-Fi Hardware Verification
- result-lines.md
- Implementation Plan: [FEATURE]
- Specification Quality Checklist: SD Card, Audio, and Wi-Fi Hardware Verification
- speckit-checklist/SKILL.md
- speckit.checklist.md
- Validation record: 001 SD / audio / Wi-Fi hardware verification
- Implementation Plan: SD Card, Audio, and Wi-Fi Hardware Verification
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

## God Nodes (most connected - your core abstractions)
1. `bash` - 36 edges
2. `Harness` - 20 edges
3. `hwc_report_t` - 15 edges
4. `create-new-feature.sh script` - 14 edges
5. `wifi_check_run()` - 14 edges
6. `cred_store_open()` - 14 edges
7. `Tasks: SD Card, Audio, and Wi-Fi Hardware Verification` - 14 edges
8. `Tasks: [FEATURE NAME]` - 13 edges
9. `Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification` - 13 edges
10. `storage_check_run()` - 12 edges

## Surprising Connections (you probably didn't know these)
- `Phase dependencies` --references--> `check_wifi()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/hwc_core/test/main/test_hwc_runner.c
- `Implementation for User Story 3` --references--> `board_sdmmc_host_acquire()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/board_esp32p4_wifi6/board.c
- `Tests for User Story 1` --references--> `storage_check_run()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/check_storage/check_storage.c
- `Phase 2: Foundational (Blocking Prerequisites)` --references--> `hwc_format_result_line()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/hwc_core/hwc_format.c
- `Phase 2: Foundational (Blocking Prerequisites)` --references--> `hwc_print_info()`  [INFERRED]
  specs/001-sd-audio-wifi-test/tasks.md → components/hwc_core/hwc_format.c

## Import Cycles
- None detected.

## Communities (58 total, 5 thin omitted)

### Community 0 - "cred_store.c"
Cohesion: 0.08
Nodes (39): cred_store_apply_to_wifi_config(), cred_store_erase(), cred_store_open(), cred_store_set(), cred_store_status(), refresh_from_blob(), set_unavailable(), wipe() (+31 more)

### Community 1 - "bash"
Cohesion: 0.05
Nodes (42): *cat /dev/tty*, *cu -l*, *> /dev/tty*, *dump_mem*, *efuse*dump*, *efuse*summary*, *esp_efuse*, *espefuse* (+34 more)

### Community 2 - "hwc_report_t"
Cohesion: 0.09
Nodes (31): board_sdmmc_host_acquire(), board_es8311_i2c_addr(), board_pin_get(), board_pin_table(), board_sd_ldo_channel(), board_pin_t, audio_check_run(), fail() (+23 more)

### Community 3 - "common.sh"
Cohesion: 0.12
Nodes (32): check-prerequisites.sh script, check_dir(), check_file(), find_specify_root(), format_speckit_command(), get_current_branch(), get_feature_paths(), get_invoke_separator() (+24 more)

### Community 4 - "steps"
Cohesion: 0.05
Nodes (37): args, inputs, integration, spec, speckit_review_plan_verdict, speckit_review_spec_verdict, default, prompt (+29 more)

### Community 5 - "markdown_sections.py"
Cohesion: 0.09
Nodes (13): _anchor(), _link_labels(), _main(), replace_section(), SectionCandidate, SectionDiagnostic, SectionReplacementError, validate_section_selector() (+5 more)

### Community 6 - "hwc_runner.c"
Cohesion: 0.12
Nodes (20): hwc_format_result_line(), hwc_format_summary(), hwc_print_result_line(), hwc_print_summary(), hwc_reason_token(), hwc_result_token(), trigger_token(), execute_check() (+12 more)

### Community 7 - "Harness"
Cohesion: 0.19
Nodes (11): Harness, hwc(), test_audio(), test_boot(), test_full_run(), test_interleave(), test_repeat(), test_sentinel() (+3 more)

### Community 8 - "Tasks: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.07
Nodes (28): Across stories, Conventions that apply to every task, Dependencies & Execution Order, Format: `[ID] [P?] [Story] Description`, Foundational, Implementation for User Story 5, Implementation Strategy, Incremental delivery (+20 more)

### Community 9 - "Tasks: [FEATURE NAME]"
Cohesion: 0.07
Nodes (26): Dependencies & Execution Order, Format: `[ID] [P?] [Story] Description`, Implementation for User Story 1, Implementation for User Story 2, Implementation for User Story 3, Implementation Strategy, Incremental Delivery, MVP First (User Story 1 Only) (+18 more)

### Community 10 - "speckit-analyze/SKILL.md"
Cohesion: 0.08
Nodes (25): 1. Initialize Analysis Context, 2. Load Artifacts (Progressive Disclosure), 3. Build Semantic Models, 4. Detection Passes (Token-Efficient Analysis), 5. Severity Assignment, 6. Produce Compact Analysis Report, 7. Provide Next Actions, 8. Offer Remediation (+17 more)

### Community 11 - "speckit.analyze.md"
Cohesion: 0.08
Nodes (25): 1. Initialize Analysis Context, 2. Load Artifacts (Progressive Disclosure), 3. Build Semantic Models, 4. Detection Passes (Token-Efficient Analysis), 5. Severity Assignment, 6. Produce Compact Analysis Report, 7. Provide Next Actions, 8. Offer Remediation (+17 more)

### Community 12 - "check_wifi.c"
Cohesion: 0.15
Nodes (14): elapsed_ms_since(), ensure_events(), fail(), fill_success(), wifi_check_run(), wifi_event_handler(), wipe(), hwc_wifi_phy_flags_t (+6 more)

### Community 13 - "Feature Specification: SD Card WAV Web Player"
Cohesion: 0.10
Nodes (19): Content Quality, Feature Readiness, Notes, Requirement Completeness, Specification Quality Checklist: SD Card WAV Web Player, Assumptions, Edge Cases, Feature Specification: SD Card WAV Web Player (+11 more)

### Community 16 - "app_main.c"
Cohesion: 0.17
Nodes (4): wifi_hosted_fw_version(), wifi_hosted_init_once(), wifi_hosted_refresh_fw_version(), app_main()

### Community 17 - "steps"
Cohesion: 0.12
Nodes (16): container, runs-on, steps, jobs, build, name, on, pull_request (+8 more)

### Community 18 - "Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.12
Nodes (17): Assumptions, Clarifications, Edge Cases, Feature Specification: SD Card, Audio, and Wi-Fi Hardware Verification, Functional Requirements, Key Entities, Measurable Outcomes, Overview (+9 more)

### Community 19 - "Execution Steps"
Cohesion: 0.12
Nodes (15): 1. Initialize Convergence Context, 2. Load Artifacts (Progressive Disclosure), 3. Build the Intent Inventory, 4. Assess the Codebase and Classify Findings, 5. Assign Severity, 6. Present the In-Session Findings Summary, 7. Append Convergence Tasks (or report converged), 8. Provide Next Actions (Handoff) (+7 more)

### Community 20 - "Execution Steps"
Cohesion: 0.12
Nodes (15): 1. Initialize Convergence Context, 2. Load Artifacts (Progressive Disclosure), 3. Build the Intent Inventory, 4. Assess the Codebase and Classify Findings, 5. Assign Severity, 6. Present the In-Session Findings Summary, 7. Append Convergence Tasks (or report converged), 8. Provide Next Actions (Handoff) (+7 more)

### Community 21 - "test_hwc_tone.c"
Cohesion: 0.17
Nodes (8): envelope(), hwc_tone_init(), hwc_tone_next_frame(), next_sample(), generate(), Implementation for User Story 4, Phase 6: User Story 4 - Verify Audio Playback (Priority: P4), Tests for User Story 4

### Community 23 - "hwc_console.c"
Cohesion: 0.20
Nodes (7): hwc_console_parse_run(), hwc_console_selection_name(), cmd_help(), cmd_run(), hwc_console_start(), register_command(), hwc_check_selection_t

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

### Community 34 - "Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.18
Nodes (11): Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification, R10. AI-assistant guard, R11. Tasks, memory and watchdog, R1. ESP-IDF version and silicon profile, R2. Encrypted credential storage without auto-burning eFuse, R3. One-time eFuse setup (manual, human-only), R4. SD card (storage check), R5. Audio (codec + amplifier) (+3 more)

### Community 35 - "dependencies"
Cohesion: 0.20
Nodes (9): dependencies, espressif/esp_codec_dev, espressif/esp_hosted, espressif/esp_wifi_remote, idf, version, version, version (+1 more)

### Community 36 - "ESP32-P4-WIFI6 hardware verification firmware"
Cohesion: 0.20
Nodes (10): Build, CI, Console, ESP32-P4-WIFI6 hardware verification firmware, Flash and run, Host unit tests, Known limitations, One-time secure storage setup (+2 more)

### Community 37 - "Quickstart & Validation: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.20
Nodes (10): 1. Build and gates (assistant may run), 2. One-time secure storage setup 👤 (permanent, once per board), 3. Flash and first boot (assistant may run), 4. Provision credentials 👤, 5. Full regression run (assistant may run), 6. Failure scenarios (mix of 👤 and harness), 7. Secret-handling validation, 8. Known limitations (documented, not defects) (+2 more)

### Community 38 - "result-lines.md"
Cohesion: 0.28
Nodes (3): Contract: Serial Console Commands, Errors, Non-goals

### Community 39 - "Implementation Plan: [FEATURE]"
Cohesion: 0.22
Nodes (8): Complexity Tracking, Constitution Check, Documentation (this feature), Implementation Plan: [FEATURE], Project Structure, Source Code (repository root), Summary, Technical Context

### Community 40 - "Specification Quality Checklist: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.22
Nodes (5): Content Quality, Feature Readiness, Notes, Requirement Completeness, Specification Quality Checklist: SD Card, Audio, and Wi-Fi Hardware Verification

### Community 41 - "speckit-checklist/SKILL.md"
Cohesion: 0.25
Nodes (7): Anti-Examples: What NOT To Do, Checklist Purpose: "Unit Tests for English", Example Checklist Types & Sample Items, Execution Steps, Post-Execution Checks, Pre-Execution Checks, User Input

### Community 42 - "speckit.checklist.md"
Cohesion: 0.25
Nodes (7): Anti-Examples: What NOT To Do, Checklist Purpose: "Unit Tests for English", Example Checklist Types & Sample Items, Execution Steps, Post-Execution Checks, Pre-Execution Checks, User Input

### Community 43 - "Validation record: 001 SD / audio / Wi-Fi hardware verification"
Cohesion: 0.25
Nodes (7): Build and gates, Hardware validation, Host unit tests (Linux target), Notes, Runtime observations, Target test apps, Validation record: 001 SD / audio / Wi-Fi hardware verification

### Community 44 - "Implementation Plan: SD Card, Audio, and Wi-Fi Hardware Verification"
Cohesion: 0.25
Nodes (8): Complexity Tracking, Constitution Check, Documentation (this feature), Implementation Plan: SD Card, Audio, and Wi-Fi Hardware Verification, Project Structure, Source Code (repository root), Summary, Technical Context

### Community 45 - "speckit-clarify/SKILL.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 46 - "speckit-implement/SKILL.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 47 - "Provisioning and credential safety"
Cohesion: 0.29
Nodes (7): Erasing, One-time setup (once per board), Persistence, Provisioning and credential safety, Provisioning (in your own terminal), Validation, What the guard does and does not do

### Community 48 - "speckit.clarify.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 49 - "speckit.implement.md"
Cohesion: 0.29
Nodes (6): Completion Report, Done When, Mandatory Post-Execution Hooks, Outline, Pre-Execution Checks, User Input

### Community 50 - "Contract: AI-Assistant Guard (FR-047, Clarification Q4)"
Cohesion: 0.29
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

## Knowledge Gaps
- **5 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Phase 2: Foundational (Blocking Prerequisites)` connect `hwc_report_t` to `cred_store.c`, `Tasks: SD Card, Audio, and Wi-Fi Hardware Verification`, `hwc_runner.c`, `Harness`?**
  _High betweenness centrality (0.095) - this node is a cross-community bridge._
- **Should `cred_store.c` be split into smaller, more focused modules?**
  _Cohesion score 0.07896575821104122 - nodes in this community are weakly interconnected._
- **Why does `Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification` connect `Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification` to `Specification Quality Checklist: SD Card, Audio, and Wi-Fi Hardware Verification`, `cred_store.c`, `hwc_report_t`?**
  _High betweenness centrality (0.057) - this node is a cross-community bridge._
- **Should `bash` be split into smaller, more focused modules?**
  _Cohesion score 0.046511627906976744 - nodes in this community are weakly interconnected._
- **Why does `R12. Shared SDMMC controller (SD card slot 0 + esp_hosted SDIO slot 1)` connect `hwc_report_t` to `Phase 0 Research: SD Card, Audio, and Wi-Fi Hardware Verification`?**
  _High betweenness centrality (0.035) - this node is a cross-community bridge._
- **Should `hwc_report_t` be split into smaller, more focused modules?**
  _Cohesion score 0.09176788124156546 - nodes in this community are weakly interconnected._
- **Should `common.sh` be split into smaller, more focused modules?**
  _Cohesion score 0.1241565452091768 - nodes in this community are weakly interconnected._