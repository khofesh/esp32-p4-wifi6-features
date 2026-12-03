<!--
Sync Impact Report
==================
Version change: (template, unversioned) → 1.0.0
Bump rationale: Initial ratification; all placeholders replaced with concrete governance.

Modified principles (template placeholder → new title):
  - [PRINCIPLE_1_NAME] → I. ESP-IDF v6.1 Native
  - [PRINCIPLE_2_NAME] → II. Disciplined C
  - [PRINCIPLE_3_NAME] → III. CMake + Ninja Component Builds
  - [PRINCIPLE_4_NAME] → IV. Hardware-Aware Design (ESP32-P4 + Wi-Fi 6 Co-processor)
  - [PRINCIPLE_5_NAME] → V. Verifiable on Host and Target
Added principles:
  - VI. Observability & Fail-Safe Behavior
Added sections:
  - Technology Stack & Constraints (was [SECTION_2_NAME])
  - Development Workflow & Quality Gates (was [SECTION_3_NAME])
Removed sections: none

Templates requiring updates:
  - .specify/templates/plan-template.md      ⚠ not modified by this command (reads constitution at runtime)
  - .specify/templates/spec-template.md      ⚠ not modified by this command (reads constitution at runtime)
  - .specify/templates/tasks-template.md     ⚠ not modified by this command (reads constitution at runtime)

Follow-up TODOs: none. RATIFICATION_DATE set to first adoption date (2026-12-03).
This report is scratch material for review; remove it before committing.
-->

# ESP32-P4 Wi-Fi 6 Features Constitution

## Core Principles

### I. ESP-IDF v6.1 Native

- All firmware MUST target **ESP-IDF v6.1.x** exclusively. The exact IDF version (tag or commit)
  MUST be recorded in the repository (e.g., README and CI configuration) and every build MUST be
  reproducible against it.
- Functionality MUST be built on official ESP-IDF APIs and drivers (FreeRTOS as shipped by IDF,
  `esp_netif`, `esp_event`, `esp_wifi`/`esp_wifi_remote`, NVS, etc.). Arduino cores, alternative
  RTOSes, and direct register access that bypasses an available IDF driver are prohibited unless
  justified in the plan's Complexity Tracking.
- External components MUST be declared through the IDF Component Manager (`idf_component.yml`)
  with explicit version constraints; `dependencies.lock` MUST be committed.
- Deprecated IDF APIs MUST NOT be introduced; existing uses MUST be migrated when an upgrade
  within the 6.1.x line removes them.

Rationale: A single pinned framework version removes "works on my machine" drift and keeps the
project aligned with Espressif's supported ESP32-P4 and Wi-Fi 6 stack.

### II. Disciplined C

- Application code MUST be written in **C** using the GNU C dialect selected by the ESP-IDF v6.1
  toolchain. C++ sources MUST NOT be added without a constitutional amendment.
- Project components MUST compile cleanly with IDF's default warning set; new warnings are treated
  as errors (`-Werror`) for code owned by this repository.
- Every fallible call MUST have its `esp_err_t` checked. `ESP_ERROR_CHECK()` is permitted only in
  initialization paths where abort-on-failure is the intended behavior; runtime paths MUST
  propagate or handle errors (`ESP_RETURN_ON_ERROR`, `ESP_GOTO_ON_ERROR`, or explicit handling).
- Public APIs MUST live in a component's `include/` directory, use a component-specific prefix,
  and document ownership/lifetime of pointers. Internal symbols MUST be `static`.
- Dynamic allocation MUST NOT occur in ISRs or time-critical paths; allocations MUST specify
  capabilities (`heap_caps_malloc`) when memory region matters.
- Code MUST be formatted consistently with a committed `.clang-format` (or `astyle` config as used
  by ESP-IDF) so formatting is mechanically checkable.

Rationale: Embedded C failures are silent and costly; strict error handling, scoping and warnings
make defects visible at compile time instead of in the field.

### III. CMake + Ninja Component Builds

- The build system MUST be ESP-IDF's CMake build driven by **Ninja** (`idf.py build`, or
  `cmake -G Ninja` + `ninja` for advanced use). Hand-written Makefiles and other generators are
  prohibited.
- Each feature MUST be packaged as an IDF component (`components/<name>/` with
  `idf_component_register`) with explicit `REQUIRES` / `PRIV_REQUIRES`; relying on implicit
  transitive dependencies is not allowed.
- Configuration MUST be expressed via Kconfig (`Kconfig` / `Kconfig.projbuild`) and committed
  `sdkconfig.defaults` (plus `sdkconfig.defaults.esp32p4` where target-specific). The generated
  `sdkconfig` and `build/` directories MUST NOT be committed.
- `idf.py fullclean && idf.py set-target esp32p4 && idf.py build` MUST succeed from a fresh
  clone with no manual steps.

Rationale: Components with explicit dependencies keep features isolated, reusable and
independently testable, and a clean-build requirement guarantees reproducibility.

### IV. Hardware-Aware Design (ESP32-P4 + Wi-Fi 6 Co-processor)

- The ESP32-P4 has no integrated radio. Wi-Fi 6 functionality MUST be accessed through the
  supported co-processor path (e.g., ESP32-C6 via `esp_hosted` + `esp_wifi_remote`), and the
  transport (SDIO/SPI/UART), pin mapping and co-processor firmware version MUST be documented per
  board in Kconfig and docs.
- Features MUST state which Wi-Fi 6 capabilities they depend on (e.g., 802.11ax HE rates, TWT,
  OFDMA, BSS coloring) and MUST degrade gracefully or fail with a clear error when the
  co-processor or AP does not support them.
- Memory placement MUST be deliberate: DMA buffers MUST be DMA-capable and cache-aligned, ISR code
  MUST be in IRAM (`IRAM_ATTR`), and large buffers SHOULD use PSRAM only when latency allows.
- Every FreeRTOS task MUST have a justified stack size, priority and core affinity documented next
  to its creation; stack high-water marks MUST be checked during verification.

Rationale: The split host/co-processor architecture and the P4's memory hierarchy are the main
sources of integration bugs; making them explicit prevents hidden coupling.

### V. Verifiable on Host and Target

- Hardware-independent logic MUST have Unity unit tests runnable on the `linux` host target where
  IDF supports it.
- Each component MUST provide a test app (`components/<name>/test_apps/` or `test/`) using IDF's
  Unity framework; on-target tests SHOULD be automated with `pytest-embedded`.
- Every feature MUST ship with a runnable example or demo app that builds in CI for `esp32p4`.
- Bug fixes MUST include a test (host or target) that reproduces the defect before the fix.

Rationale: Wi-Fi behavior is environment-dependent; isolating pure logic for host tests and
keeping on-target tests automated provides fast feedback and regression protection.

### VI. Observability & Fail-Safe Behavior

- Logging MUST use `ESP_LOGx` with a per-file `TAG`; default log levels MUST be configurable via
  Kconfig, and no secrets (passwords, PSKs, keys) may be logged.
- Asynchronous state (Wi-Fi, IP, co-processor link) MUST be handled through `esp_event` handlers
  with explicit state machines; busy-wait polling is prohibited.
- Task and interrupt watchdogs MUST remain enabled in release configurations. Link loss,
  co-processor reset and reconnect MUST be handled with bounded retry/backoff.
- Credentials and persistent configuration MUST be stored in NVS (encrypted NVS when flash
  encryption is enabled), never hard-coded in sources.

Rationale: Field devices cannot be debugged interactively; structured logs, event-driven state and
recoverable failure paths keep them diagnosable and online.

## Technology Stack & Constraints

- **Target SoC**: ESP32-P4 (`idf.py set-target esp32p4`), with a Wi-Fi 6 capable co-processor
  (ESP32-C6 or successor) for wireless connectivity.
- **Framework**: ESP-IDF v6.1.x (pinned), FreeRTOS as bundled with IDF.
- **Language**: C (GNU dialect of the IDF v6.1 toolchain); Python only for tooling and tests.
- **Build**: CMake (minimum version required by ESP-IDF v6.1) with the Ninja generator via
  `idf.py`.
- **Dependencies**: IDF Component Manager with pinned versions and committed lock file.
- **Testing**: Unity (host and target), `pytest-embedded` for target automation.
- **Security**: Secure Boot v2 and flash encryption SHOULD be enabled for production builds;
  WPA3-SAE MUST be preferred over WPA2 where the AP supports it.

## Development Workflow & Quality Gates

- Work proceeds through the Spec Kit flow: specify → clarify (as needed) → plan → tasks →
  implement. Each plan MUST include a Constitution Check against Principles I–VI.
- Every change MUST pass these gates before merge:
  1. Clean build for `esp32p4` with zero new warnings (`idf.py build`).
  2. Host unit tests pass; affected target test apps build (and pass when hardware is available).
  3. Formatting check passes against the committed formatter configuration.
  4. `idf.py size` / `size-components` reviewed for changes exceeding 5% of a component's
     footprint, with justification recorded.
- Changes to `sdkconfig.defaults`, partition tables, or co-processor transport settings MUST be
  called out explicitly in the change description.
- Commits SHOULD be small and focused, using Conventional Commit style
  (`feat:`, `fix:`, `docs:`, `build:`, `test:`).

## Governance

- This constitution supersedes conflicting practices, templates and ad-hoc conventions in this
  repository.
- Amendments MUST be made by editing `.specify/memory/constitution.md` in a dedicated change that
  states the rationale, the version bump, and any migration required for existing code.
- Versioning follows semantic versioning:
  - **MAJOR**: removal or incompatible redefinition of a principle (e.g., changing the IDF major
    version or permitting C++).
  - **MINOR**: a new principle or section, or materially expanded guidance.
  - **PATCH**: clarifications and wording fixes with no change in obligations.
- Every plan and code review MUST verify compliance with the Core Principles. Any deviation MUST
  be recorded in the plan's Complexity Tracking with a justification and the simpler alternative
  that was rejected.
- Compliance is reviewed whenever the pinned ESP-IDF version is changed within the 6.1.x line.

**Version**: 1.0.0 | **Ratified**: 2026-12-03 | **Last Amended**: 2026-12-03
