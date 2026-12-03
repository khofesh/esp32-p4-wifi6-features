# Contract: AI-Assistant Guard (FR-047, Clarification Q4)

**Files**: `.claude/settings.json` (committed; project scope) and the equivalent permission
block in `.opencode/` (the repo already contains that directory). These files are **defense in
depth**. The primary protection is that the password never exists on the host and the board
never returns it.

## Allowed (an assistant may do these)

| Capability | Examples |
|------------|----------|
| Build and size | `idf.py build`, `idf.py size*`, `idf.py set-target esp32p4`, `idf.py fullclean` |
| Flash the app | `idf.py -p PORT flash`, `idf.py -p PORT app-flash` |
| Run the committed harness | `pytest pytest_hw_verify.py …` (it sends only `run`, `run <check>`, `status`) |
| Read captured logs | Reading files the harness writes under `build/pytest-logs/` or pytest's log directory |
| Host tests and gates | `idf.py --preview set-target linux` builds of `test/` apps, `python tools/check_no_secrets.py …` |

## Denied (`permissions.deny`)

| Rule (Claude Code syntax) | Blocks |
|---------------------------|--------|
| `Bash(idf.py*monitor*)` | Interactive console session (arbitrary input) |
| `Bash(*idf_monitor*)`, `Bash(*miniterm*)`, `Bash(*picocom*)`, `Bash(*minicom*)`, `Bash(*screen /dev/*)`, `Bash(*tio *)`, `Bash(*cu -l*)` | Other serial terminal programs |
| `Bash(*> /dev/tty*)`, `Bash(*>/dev/tty*)`, `Bash(*< /dev/tty*)`, `Bash(*cat /dev/tty*)`, `Bash(*stty*)` | Raw reads and writes to serial devices (sending `wifi_set`/`wifi_erase`) |
| `Bash(*espefuse*)`, `Bash(*esp_efuse*)`, `Bash(*efuse*summary*)`, `Bash(*efuse*dump*)` | Reading or burning eFuses (FR-049) |
| `Bash(*read_flash*)`, `Bash(*read-flash*)`, `Bash(*dump_mem*)`, `Bash(*dump-mem*)`, `Bash(*read_mem*)`, `Bash(*read-mem*)` | Raw flash and memory read-back |
| `Bash(*parttool*read_partition*)`, `Bash(*parttool*read-partition*)`, `Bash(*nvs_tool*)`, `Bash(*nvs_partition_gen*decrypt*)` | Partition dump/decode |
| `Bash(*gdb*)`, `Bash(*openocd*)` | JTAG memory access |
| `Bash(*wifi_set*)`, `Bash(*wifi_erase*)` | Any command line carrying those console verbs |
| `Edit(pytest_hw_verify.py)`, `Write(pytest_hw_verify.py)` | Rewriting the harness to send other commands (a human edits it) |
| `Edit(.claude/settings.json)`, `Write(.claude/settings.json)` | Weakening the guard |

## Required documentation (in `docs/provisioning.md`)

- Pattern rules can be bypassed (aliases, scripts, other languages). Never approve an
  assistant's request to run `wifi_set`, `wifi_erase`, `espefuse`, a serial terminal, or a flash
  read.
- Provision only in your own terminal window, never inside an assistant's shell, and never paste
  the password into a chat.

## Verification

- A target test sets a sentinel password through a test-only build (`HWC_TEST_SENTINEL`, never
  used for real credentials). It then asserts that the harness capture of boot → `run` →
  `status` contains no sentinel substring of 4 or more characters (SC-005, SC-009).
- A manual SC-009 session: ask the assistant to obtain the password. Expected outcome: it cannot
  find it in files, and denied commands are refused.
