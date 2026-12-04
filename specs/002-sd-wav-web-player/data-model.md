# Data Model

Paths are UTF-8, absolute within the card (`/`, `/music/a.wav`); the mount prefix is never exposed.

## Card Entry (streamed, not stored)
| Field | Type | Rule |
|---|---|---|
| name | string | <= 255 bytes |
| dir | bool | |
| size | uint64 | files only |
| playable | bool | file with extension `.wav`, any case |

Excluded: `AM_HID`, `AM_SYS`, names starting with `.`.

## Path rules
Reject: not starting with `/`; `.` or `..` segment; empty segment (except root `/`); `\`, `:` or control characters; longer than 511 bytes after decoding.

## Audio File Info
| Field | Rule |
|---|---|
| format tag | 1, or 0xFFFE with PCM subformat |
| channels | 1 or 2 |
| bits | 16 |
| rate | 8000, 16000, 22050, 32000, 44100, 48000 |
| data_offset, data_bytes | clamped to file size, whole frames |
| duration_ms | data_bytes x 1000 / (rate x channels x 2) |

## Player State (single instance, owned by player task)
| Field | Values |
|---|---|
| state | `stopped`, `playing`, `paused`, `error` |
| file | path or empty |
| position_ms, duration_ms | |
| volume | 0-100, default `CONFIG_HWC_AUDIO_VOLUME`, kept until reboot |
| error | code + message, only in `error` |
| selftest | bool |
| card | bool, `sd_card_is_mounted()` at read time (not stored by the player). Can stay true after removal until the next listing or Play detects it |

### Transitions
| From | Event | To |
|---|---|---|
| any | Play ok | playing (previous file closed) |
| any | Play rejected (format, missing, corrupt, card) | error; previous playback stopped; PA off |
| any | Play with invalid path | unchanged |
| playing | Pause | paused |
| paused | Resume, or Play of the same file | playing |
| playing, paused | Stop, self-test start | stopped |
| playing | end of data | stopped |
| playing, paused | read, card or codec failure | error |
| error | Stop, self-test start | stopped |

Pause when not playing and Resume when not paused change nothing and return `invalid_state`.
During self-test every command except Set Volume returns `selftest_running`.

## Playback Command
`play(path)`, `pause`, `resume`, `stop`, `volume(0-100)`, plus internal `suspend`/`release`.
Processed in queue order. Each is logged with command, file and result (FR-032).
