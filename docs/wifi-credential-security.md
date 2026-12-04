# Wi-Fi Credential Security: TrustZone (STM32) and ESP-AT

## Q1: Is it safe to store Wi-Fi credentials in TrustZone? (assume STM32 Cortex-M33 or above)

**Yes, it's safer than plain flash, but TrustZone alone doesn't make it safe.** What you gain depends on the threat you care about and on how the credential gets used.

### What TrustZone protects against
- Bugs or compromise in non-secure code (app, network stack, RTOS) reading the PSK. This is the main benefit.
- Non-secure DMA or peripherals reading secure SRAM or flash, provided GTZC/SAU/IDAU/MPCBB are configured correctly.

### What it does not protect against
| Threat | Mitigation needed |
|---|---|
| Flash dump over SWD/JTAG | RDP level 2 (L5/U5), or product state Closed/Locked (H5) |
| Offline flash read or chip-off | Encrypt the credential with a key derived from the HUK (DHUK via SAES on U5/H5); TF-M ITS/PS does this |
| Replaced or malicious secure image | Secure boot (STiRoT/OEMiRoT/TF-M BL2) plus a locked option bytes/watermark |
| Fault injection or side channels | STM32 gives limited resistance; use a secure element (e.g. STSAFE-A) if this matters |
| Poorly written secure APIs (NSC veneers) | Validate NS pointers with `cmse_check_address_range`, and never expose a "get PSK" call |

### The weak spot: the credential has to leave the secure world
- **External Wi-Fi module** (the usual case on STM32: ESP-AT, MXCHIP, Murata, CYW43): the PSK goes over SPI, UART or SDIO in plaintext, and the module usually stores it in its own flash. TrustZone on the MCU does nothing for this. Check the module's own flash encryption and secure boot, or provision credentials straight into the module.
- **Supplicant on the MCU in the non-secure world**: the PSK or PMK ends up in NS RAM, which defeats the isolation. Better options:
  - Keep the PSK/PMK in the secure world and do PBKDF2 and the 4-way handshake KDF there, exporting only the PTK/GTK. The session keys are still exposed, but the long-term secret isn't.
  - Or use PSA Crypto with opaque key handles, where the NS side holds only a key ID.

### Recommended setup
1. TF-M on U5/H5/L5 with the credential in Internal Trusted Storage (encrypted with a HUK-derived key and bound to the device).
2. Secure boot and RDP 2 or Locked state in production.
3. Use the credential through a secure service, never return it to NS.
4. If the radio is external, treat the bus and the module as the real attack surface.

Bottom line: for protection against software compromise, TrustZone with ITS is good. For protection against physical access, you also need lockdown, secure boot and HUK encryption. If the Wi-Fi chip is external, the module usually ends up being the weakest point.

## Q2: Does ESP-AT support secure boot or flash encryption?

**Yes, but only if you build ESP-AT yourself.** The prebuilt ESP-AT binaries from Espressif ship with secure boot and flash encryption turned off. ESP-AT is built on ESP-IDF, so you enable both through `menuconfig` when you compile it. Espressif's ESP-AT docs have a page on enabling secure boot and flash encryption.

### What to enable
- **Secure boot V2.** Supported on ESP32 ECO3 and later, and on C2, C3, C6 and S3. The original ESP32 only has V1.
- **Flash encryption in Release mode.** Development mode lets the flash be reflashed in plaintext, so it doesn't protect anything.
- **NVS encryption.** Flash encryption does not cover NVS, and that's where `AT+CWJAP` saves credentials. You need a separate `nvs_keys` partition, or HMAC/eFuse-based NVS encryption on C3, C6 and S3.
- **Lock down debug access.** Disable JTAG, and disable UART download mode or set it to secure download.
- **Sign OTA images.** With secure boot on, AT OTA images must be signed with your key.

### Credential handling specific to ESP-AT
- `AT+SYSSTORE=0` stops `AT+CWJAP` from saving credentials to NVS. The host then has to send them on every boot.
- That brings back the earlier problem: the PSK still crosses UART or SPI in plaintext. ESP-AT has no encrypted host link. If you want the PSK off the bus entirely, provision it once into encrypted NVS on the module and have the host just send `AT+CWJAP` without arguments to reconnect.

### Caveats
- The eFuse settings are permanent, so test on spare modules first.
- Fault-injection attacks on the original ESP32's secure boot and flash encryption have been published. The C3, C6 and S3 are more resistant, but none of them are certified against physical attacks.
