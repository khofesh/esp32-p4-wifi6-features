# Provisioning and credential safety

This is the human-only setup guide for the Wi-Fi credentials used by the
`001-sd-audio-wifi-test` firmware. Read it fully before touching eFuses.

> **The one-time eFuse step is permanent and cannot be undone.** No script in this
> repository runs it. An AI assistant must never run it, or any command in this
> document, for you.

## One-time setup (once per board)

Do this in **your own terminal**, with no AI assistant session attached. You need
`espefuse` from the ESP-IDF v6.1 environment.

1. Create a random 32-byte key in a private temporary directory outside the
   repository:

   ```bash
   mkdir -p "$HOME/.hwc-private" && chmod 700 "$HOME/.hwc-private"
   openssl rand -out "$HOME/.hwc-private/hmac_key.bin" 32
   ```

2. Burn it into `BLOCK_KEY5` with purpose `HMAC_UP`:

   ```bash
   espefuse --chip esp32p4 -p /dev/ttyACM0 \
       burn-key BLOCK_KEY5 "$HOME/.hwc-private/hmac_key.bin" HMAC_UP
   ```

   Replace the port. The command asks for confirmation; read it, then type
   `BURN`. This burns an eFuse, makes the key block read-protected, and cannot
   be reversed. Older IDF installations expose the same operation as
   `espefuse.py … burn_key …`; the new `espefuse … burn-key …` spelling is
   preferred.

3. Shred the key file. The board never needs it again:

   ```bash
   shred -u "$HOME/.hwc-private/hmac_key.bin"
   ```

No other security fuses are written by this project. Secure Boot and flash
encryption are intentionally **off** for this test firmware (spec Clarification
Q1). The only eFuse this feature uses is the HMAC_UP key above.

The firmware only *reads* the key-derived configuration. It never calls
`nvs_flash_init()` or any key-generation function, and `tools/check_no_secrets.py
--elf` fails the build if those symbols are linked. That is why a board without
the one-time setup boots with `cred_state=unavailable` and never burns a key.

## Provisioning (in your own terminal)

Never provision inside an AI assistant's shell and never paste the password
into a chat. The password is typed only on the board's serial console, where it
is echoed as `*` and stored in the encrypted `wifi_cred` NVS partition.

```bash
idf.py -p /dev/ttyACM0 monitor
```

At the `hwc> ` prompt:

```text
hwc> wifi_set
network name: MyNetwork
password: ************
credentials stored for "MyNetwork"
HWC:READY
hwc> status
HWC:INFO cred_state=provisioned ssid="MyNetwork"
password: set
...
HWC:READY
hwc> run wifi
HWC:RESULT run=2 check=wifi result=PASS duration_ms=4210 reason=none detail="ip=... rssi=... ch=... band=... auth=... phy=11ax"
```

Exit the monitor with Ctrl-].

### Web player address

After provisioning and a reboot, the boot log also prints the web player URL:

```text
HWC:INFO web_url=http://192.168.x.x/
```

Open it from a browser on the same LAN. See
[`web-player.md`](web-player.md) for flash/provision steps, the HTTP API,
supported WAV formats and troubleshooting when the URL is missing.

### Erasing

```text
hwc> wifi_erase
erase credentials for "MyNetwork"? [y/N] y
credentials erased
HWC:READY
```

`run wifi` then reports `reason=not_provisioned`.

### Persistence

- Reflashing the application (`idf.py -p PORT flash`) does **not** touch
  `wifi_cred`, so credentials survive.
- `idf.py erase-flash` removes the whole flash, including the encrypted
  credentials. Reprovision afterwards.

## What the guard does and does not do

`.claude/settings.json` and `.opencode/opencode.json` deny AI assistants:
interactive serial monitors, terminal programs on serial devices, `espefuse`,
flash/memory read-back, partition/NVS decoding, JTAG tools, and any command line
carrying `wifi_set`/`wifi_erase`. They also deny edits to the harness and to the
Claude guard file.

The rules are **pattern-based defense in depth**, not a security boundary. They
can be bypassed with aliases, scripts, other languages or a different tool.
Never approve an assistant's request to run `wifi_set`, `wifi_erase`,
`espefuse`, a serial terminal or a flash read. The primary protection is that
the password never exists on the host and the board never returns it.

Residual risks to accept deliberately:

- a keylogger or screen capture on the host while you type the password;
- pasting the password into a chat, a file or a shell (never do it);
- an attacker with physical access to the board and the HMAC key block.

## Validation

1. **SC-007 (repo/build/image):** in your own shell, read the password without
   echo and search the working tree and history, then unset it:

   ```bash
   read -rs P
   grep -rIlF -- "$P" . build/
   git log --all -p | grep -cF -- "$P"
   unset P
   ```

   Expected: no files listed, count `0`.

2. **SC-008 (flash dump):** read the `wifi_cred` partition and grep it for the
   password. The XTS ciphertext must not contain it. Delete the dump afterwards.

3. **SC-005 (console):** build and flash the sentinel test image and run the
   harness sentinel test:

   ```bash
   idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.sentinel" build
   idf.py -p /dev/ttyACM0 flash
   pytest pytest_hw_verify.py --port /dev/ttyACM0 -k sentinel
   ```

   The sentinel build overwrites stored credentials with a fake record. It must
   never be used with real credentials. Rebuild normally afterwards.
