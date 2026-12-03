# ESP32-C6 esp_hosted slave firmware

The Wi-Fi stack is split across two chips:

- the **host** is this repository's ESP32-P4 firmware;
- the **slave** is the `esp_hosted` network-adapter firmware on the on-board
  ESP32-C6.

Both sides must be built from the same `espressif/esp_hosted` release. This
repository resolves **2.13.0**; check `dependencies.lock` and
`managed_components/espressif__esp_hosted/main/idf_component.yml` before
building the C6 image.

The host prints the slave version at boot:

```text
HWC:INFO coproc_fw=2.13.0
```

`coproc_fw=unavailable`, `0.0.0`, or a version-mismatch warning means the C6 is
blank, held in reset, or running firmware from another release.

## Build the C6 image

Prerequisites: ESP-IDF **v6.1** exported and ESP32-C6 target support installed.

Build in a temporary copy. `managed_components/` is managed by the component
manager and may be replaced on the next `idf.py reconfigure`; do not leave build
outputs there.

```bash
# from the repository root
HOSTED=managed_components/espressif__esp_hosted
test -d "$HOSTED/slave" || idf.py reconfigure

rm -rf /tmp/esp-hosted-slave
cp -r "$HOSTED" /tmp/esp-hosted-slave
cd /tmp/esp-hosted-slave/slave

idf.py set-target esp32c6
idf.py build
```

The image is built for the ESP32-C6 with the slave project's defaults
(4 MB flash, SDIO host interface, streaming mode, high speed). Confirm the
transport settings:

```bash
grep -E \
  'CONFIG_ESP_SDIO_HOST_INTERFACE=y|CONFIG_ESP_SDIO_STREAMING_MODE=y|CONFIG_ESP_SDIO_HIGH_SPEED=y|CONFIG_ESP_SDIO_GPIO_RESET=-1|CONFIG_ESPTOOLPY_FLASHSIZE="4MB"' \
  sdkconfig
```

Expected output includes:

```text
CONFIG_ESPTOOLPY_FLASHSIZE="4MB"
CONFIG_ESP_SDIO_HOST_INTERFACE=y
CONFIG_ESP_SDIO_STREAMING_MODE=y
CONFIG_ESP_SDIO_HIGH_SPEED=y
CONFIG_ESP_SDIO_GPIO_RESET=-1
```

Stage the four artifacts in the repository's ignored `build/` directory:

```bash
cd /path/to/esp32-p4-wifi6-features
mkdir -p build/c6-slave-2.13.0
cp /tmp/esp-hosted-slave/slave/build/bootloader/bootloader.bin \
   /tmp/esp-hosted-slave/slave/build/partition_table/partition-table.bin \
   /tmp/esp-hosted-slave/slave/build/ota_data_initial.bin \
   /tmp/esp-hosted-slave/slave/build/network_adapter.bin \
   build/c6-slave-2.13.0/
```

If the resolved `esp_hosted` version changes, use the matching component and a
matching directory name; never mix a C6 image from one release with the host
stack from another.

## Flash the C6

The C6 is not on the P4 USB-UART port. Put it in download mode and use a 3.3 V
USB-TTL adapter on the C6 UART:

1. Power the board off.
2. Short **C6_IO9** to **GND** (C6 download mode).
3. Hold the P4 **BOOT** button.
4. Connect the USB-TTL adapter: TTL TX -> C6 RXD, TTL RX -> C6 TXD,
   GND -> GND. Do not connect the adapter's VCC; the board is powered.
5. Power the board on while holding P4 **BOOT**.
6. Flash from the repository root (replace `/dev/ttyUSB0` with the adapter's
   port):

```bash
python -m esptool --chip esp32c6 -p /dev/ttyUSB0 -b 115200 \
  --before no-reset --after no-reset write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x0     build/c6-slave-2.13.0/bootloader.bin \
  0x8000  build/c6-slave-2.13.0/partition-table.bin \
  0xd000  build/c6-slave-2.13.0/ota_data_initial.bin \
  0x10000 build/c6-slave-2.13.0/network_adapter.bin
```

7. Remove the **C6_IO9-GND** short, release P4 **BOOT**, and power-cycle the
   board.

`115200` is the tested rate on this board. `--before no-reset` and
`--after no-reset` keep the C6 in the download mode you forced with `C6_IO9`;
the adapter's reset lines are not assumed to be wired.

The offsets are the slave project's partition table, not the P4's:

| Offset | Image |
|--------|-------|
| `0x0` | C6 bootloader |
| `0x8000` | C6 partition table |
| `0xd000` | OTA data initial image |
| `0x10000` | `network_adapter.bin` (the esp_hosted application) |

## Verify from the P4

Flash this repository's normal P4 firmware and boot it:

```bash
idf.py -p /dev/ttyACM0 flash
pytest pytest_hw_verify.py --port /dev/ttyACM0 -k boot
```

Expected:

```text
HWC:INFO coproc_fw=2.13.0
```

and no version-mismatch warning. If the value is still `unavailable` or
`0.0.0`, the C6 did not enter download mode, the UART wiring is wrong, or the
board is still holding the C6 in reset.

## Troubleshooting

| Symptom | Check |
|---------|-------|
| `esptool` cannot connect | `C6_IO9` shorted to GND, P4 `BOOT` held, TX/RX crossed, adapter is 3.3 V logic |
| Flash succeeds but version stays `0.0.0` | Power-cycle after removing the `IO9` short; confirm the `0x10000` image was written |
| Version mismatch warning | Rebuild the C6 from the `esp_hosted` version in `dependencies.lock`; do not reuse an older image |
| Wi-Fi cannot initialise | Confirm the C6 image used the SDIO defaults shown above, then check the SDIO pins in [`pinmap.md`](pinmap.md) |
