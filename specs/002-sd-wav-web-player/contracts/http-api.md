# Contract: HTTP API

Port 80. JSON is UTF-8. No authentication (trusted LAN only).

## Static
`GET /`, `GET /app.js`, `GET /style.css`

## GET /api/list?path=<percent-encoded, default "/">
```json
{"path":"/","entries":[{"name":"music","dir":true},{"name":"a.wav","dir":false,"size":1048576,"playable":true}]}
```
Errors: 400 `bad_path`, 404 `not_found`, 503 `sd_unavailable`, 503 `selftest_running`.

## GET /api/state
```json
{"state":"playing","file":"/a.wav","position_ms":1200,"duration_ms":60000,"volume":60,"selftest":false,"card":true,"error":null}
```
`error` is `{"code":"...","message":"..."}` when `state` is `error`.

## POST commands
Require header `X-Player: 1` (else 403). Success: 200 with the state object.

| URI | Body (`text/plain`) |
|---|---|
| `/api/play` | file path, raw UTF-8 |
| `/api/pause` | empty |
| `/api/resume` | empty |
| `/api/stop` | empty |
| `/api/volume` | integer 0-100 |

## Errors
`{"error":{"code":"...","message":"..."}}`

| HTTP | code | message example |
|---|---|---|
| 400 | `bad_path`, `bad_request` | Invalid path |
| 403 | `forbidden` | Missing X-Player header |
| 404 | `not_found` | File not found |
| 409 | `invalid_state` | Nothing is playing |
| 415 | `unsupported_format` | Unsupported format: 24-bit / 96 kHz |
| 415 | `corrupt_file` | Not a valid WAV file |
| 500 | `audio_failed` | Speaker could not be started |
| 503 | `sd_unavailable` | SD card not available |
| 503 | `selftest_running` | Self-test running |

## Serial
`HWC:INFO web_url=http://<ipv4>/` on start (if connected) and on every (re)connect.
