# Web player

The board lists the FAT card over HTTP and plays 16-bit PCM WAV files on its
own speaker. The page is embedded in the firmware, so it works without a card.

## Enable and find the URL

`CONFIG_WEB_PLAYER_ENABLE` (menu **Web Player**) defaults to `y`. Disable it to
leave the server, player and reconnect loop out of the image.

After the boot self-test completes, the serial console prints the address on
every association and re-association:

```text
HWC:INFO web_url=http://192.168.1.50/
```

Open that URL from any browser on the same LAN. The port is
`CONFIG_WEB_PLAYER_PORT` (80 by default).

## Supported WAV files

| Property | Accepted |
|----------|----------|
| Container | RIFF/WAVE |
| Format | PCM (`0x0001`) or `WAVE_FORMAT_EXTENSIBLE` with a PCM subformat |
| Bit depth | 16-bit |
| Channels | mono or stereo |
| Sample rates | 8000, 16000, 22050, 32000, 44100, 48000 Hz |

Mono files are duplicated to both channels. Other bit depths, float/ADPCM
files, rates outside the list and 3+ channel files are rejected with a message
such as `Unsupported format: 24-bit / 96 kHz`.

Convert with ffmpeg, for example:

```bash
ffmpeg -i input.flac -ar 44100 -ac 2 -sample_fmt s16 output.wav
```

The card should be FAT32. Long UTF-8 names need `CONFIG_FATFS_LFN_HEAP=y` and
`CONFIG_FATFS_API_ENCODING_UTF_8=y`, both set in `sdkconfig.defaults`. Names
longer than 255 UTF-8 bytes are skipped and logged.

## API

The contract is [`specs/002-sd-wav-web-player/contracts/http-api.md`](../specs/002-sd-wav-web-player/contracts/http-api.md).
Summary:

| Method and URI | Purpose |
|---|---|
| `GET /` | Embedded page |
| `GET /app.js`, `GET /style.css` | Embedded assets |
| `GET /api/list?path=/` | Folder listing (default `/`) |
| `GET /api/state` | Player state, position, volume |
| `POST /api/play` | Body: absolute card path |
| `POST /api/pause`, `/api/resume`, `/api/stop` | Transport |
| `POST /api/volume` | Body: integer 0-100 |

All POSTs require `X-Player: 1`. A blind cross-site form cannot set that
header, so other web pages cannot start playback. Success returns the state
object; failures return `{"error":{"code":...,"message":...}}`.

## Self-test priority

The hardware self-test owns the SD card and the codec. A `run` command, from
the console or the boot run, stops playback, releases the audio output,
unmounts the card and pauses Wi-Fi reconnects. The browser shows
`Self-test running`; commands are rejected until the run finishes.

## Limitations

- **No authentication.** Anyone who can reach the board can control it. Use it
  only on a trusted LAN.
- The listing is read-only: no upload, delete or download.
- The player keeps the volume until reboot.
- Wi-Fi credentials come from feature 001 (`wifi_set`); the player never reads
  or logs them.
