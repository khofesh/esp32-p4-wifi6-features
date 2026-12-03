# Contract: Machine-Readable Result Lines

Consumers: the `pytest_hw_verify.py` harness, CI log parsers, and humans. These lines are
printed with `printf` + `fflush(stdout)`, never through `ESP_LOGx`. Log-level, timestamp and color
settings therefore cannot change them. Every line is a single line, at most 255 bytes, and ends
with `\n`.

## Result line (one per check per run, FR-003)

```text
HWC:RESULT run=<run_id> check=<name> result=<RESULT> duration_ms=<uint> reason=<token>[ detail="<text>"]
```

| Field | Values |
|-------|--------|
| `run_id` | Decimal. 1 for the boot run, then +1 per console `run`. |
| `name` | `storage` \| `wifi` \| `audio` |
| `RESULT` | `PASS` \| `FAIL` \| `PLAYED` \| `SKIPPED` |
| `duration_ms` | Decimal. `0` for SKIPPED. |
| `reason` | `none`, or a token from [data-model.md § Reason codes](../data-model.md#reason-codes-hwc_reason_t-stable-tokens-printed-in-result-lines). |
| `detail` | Optional. Double-quoted. `"` and `\` are escaped with `\`. Never contains the password. |

Regex (harness):

```text
^HWC:RESULT run=(\d+) check=(storage|wifi|audio) result=(PASS|FAIL|PLAYED|SKIPPED) duration_ms=(\d+) reason=([a-z_]+)(?: detail="((?:[^"\\]|\\.)*)")?$
```

### Examples

```text
HWC:RESULT run=1 check=storage result=PASS duration_ms=812 reason=none detail="SD SDHC SU32G 31.9GB 40MHz 4-bit"
HWC:RESULT run=1 check=wifi result=FAIL duration_ms=3 reason=not_provisioned detail="use 'wifi_set' in your own terminal"
HWC:RESULT run=1 check=audio result=PLAYED duration_ms=4710 reason=none detail="volume=60 confirm sound was heard"
HWC:RESULT run=2 check=wifi result=PASS duration_ms=4210 reason=none detail="ip=192.168.1.42 rssi=-51 ch=36 band=5GHz auth=WPA3_PSK phy=11ax"
```

## Summary block (FR-005)

```text
HWC:SUMMARY:BEGIN run=<run_id> trigger=<boot|console> checks=<n>
HWC:SUMMARY check=<name> result=<RESULT> duration_ms=<uint> reason=<token>
...                                    (one line per check in the run, registry order)
HWC:SUMMARY:END run=<run_id> total_ms=<uint> pass=<n> fail=<n> played=<n> skipped=<n>
```

A human-readable table may follow `HWC:SUMMARY:END`. Parsers must ignore it.

## Readiness marker

After the boot summary, and after every console command completes, the firmware prints:

```text
HWC:READY
```

The harness waits for this line before it sends the next command.

## Supplementary lines (informational, stable prefix)

| Line | When |
|------|------|
| `HWC:INFO coproc_fw=<maj.min.patch>` or `HWC:INFO coproc_fw=unavailable` | Startup (FR-026) |
| `HWC:INFO cred_state=<unavailable\|not_provisioned\|provisioned> ssid="<ssid>"` | Startup and `status` (the SSID appears only when provisioned) |
| `HWC:INFO stack_hwm task=<name> bytes=<n>` | After each run |

## Compatibility

Field order is fixed. New optional fields may be appended before `detail`. Existing tokens are
never renamed. Any break bumps a `HWC:INFO proto=<n>` line (current `proto=1`), which is printed
at startup.
