# Pin map: Waveshare ESP32-P4-WIFI6

Committed single source of truth (Constitution VII). The firmware reads every GPIO from
`components/board_esp32p4_wifi6/include/board.h`; the table below mirrors
`board_pin_table()` in `board_pins.c`. Host test `board_esp32p4_wifi6/test` checks that no
GPIO appears twice and that every row has a function and an owner.

| GPIO | Function | Owner | Source | Verified against schematic |
|------|----------|-------|--------|----------------------------|
| 43 | SDMMC slot 0 CLK | `check_storage` | ESP-IDF P4 slot-0 IOMUX, reference example `09_sdmmc` | yes |
| 44 | SDMMC slot 0 CMD | `check_storage` | ESP-IDF P4 slot-0 IOMUX, reference example `09_sdmmc` | yes |
| 39 | SDMMC slot 0 D0 | `check_storage` | ESP-IDF P4 slot-0 IOMUX, reference example `09_sdmmc` | yes |
| 40 | SDMMC slot 0 D1 | `check_storage` | ESP-IDF P4 slot-0 IOMUX, reference example `09_sdmmc` | yes |
| 41 | SDMMC slot 0 D2 | `check_storage` | ESP-IDF P4 slot-0 IOMUX, reference example `09_sdmmc` | yes |
| 42 | SDMMC slot 0 D3 | `check_storage` | ESP-IDF P4 slot-0 IOMUX, reference example `09_sdmmc` | yes |
| 8 | I2C SCL (ES8311) | `check_audio` | reference example `12_I2SCodec` | yes |
| 7 | I2C SDA (ES8311) | `check_audio` | reference example `12_I2SCodec` | yes |
| 13 | I2S0 MCLK | `check_audio` | reference example `12_I2SCodec` | yes |
| 12 | I2S0 BCLK | `check_audio` | reference example `12_I2SCodec` | yes |
| 10 | I2S0 WS | `check_audio` | reference example `12_I2SCodec` | yes |
| 9 | I2S0 DOUT | `check_audio` | reference example `12_I2SCodec` | yes |
| 11 | I2S0 DIN | `check_audio` | reference example `12_I2SCodec` | yes |
| 53 | Power-amplifier enable (active high) | `check_audio` | reference example `12_I2SCodec` | yes |
| 18 | ESP32-C6 SDIO CLK (slot 1) | `esp_hosted` | `esp_hosted` P4 default (Function-EV board C6 lane) | yes (reference lane) |
| 19 | ESP32-C6 SDIO CMD (slot 1) | `esp_hosted` | `esp_hosted` P4 default | yes (reference lane) |
| 14 | ESP32-C6 SDIO D0 (slot 1) | `esp_hosted` | `esp_hosted` P4 default | yes (reference lane) |
| 15 | ESP32-C6 SDIO D1 (slot 1) | `esp_hosted` | `esp_hosted` P4 default | yes (reference lane) |
| 16 | ESP32-C6 SDIO D2 (slot 1) | `esp_hosted` | `esp_hosted` P4 default | yes (reference lane) |
| 17 | ESP32-C6 SDIO D3 (slot 1) | `esp_hosted` | `esp_hosted` P4 default | yes (reference lane) |
| 54 | ESP32-C6 reset | `esp_hosted` | `esp_hosted` P4 default | yes (reference lane) |

Other board constants:

| Constant | Value | Owner |
|----------|-------|-------|
| SD card on-chip LDO channel | 4 | `check_storage` |
| ES8311 7-bit I2C address | 0x18 (`ES8311_CODEC_DEFAULT_ADDR` is the 8-bit form, 0x30) | `check_audio` |
| HMAC_UP eFuse key block | 5 (`HWC_CRED_HMAC_KEY_BLOCK`, must equal `NVS_SEC_HMAC_EFUSE_KEY_ID`) | `cred_store` |

## ESP32-C6 slave firmware

The resolved `esp_hosted` version is recorded in `dependencies.lock` (currently the
`>=2.12,<3.0` lane, 2.13.0). Flash the C6 with the slave firmware shipped for that exact
`esp_hosted` release. The host logs the C6 version at boot as
`HWC:INFO coproc_fw=<major.minor.patch>`; see `README.md` for the compatibility rule.
Build and flash procedure: [`c6-firmware.md`](c6-firmware.md).

## Notes

- All SDMMC slot-0 pins are the P4 IOMUX pins and cannot be moved; the board component still
  declares them so the pin map stays in one place.
- The SDMMC controller is shared externally between slot 0 (card) and slot 1 (C6). The firmware
  initialises the controller once and only releases slots (research R12).
