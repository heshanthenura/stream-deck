# Stream Deck

A DIY stream deck: an ESP8266 with 4 buttons and a rotary encoder, plus a Windows desktop app that runs actions when you press them.

![Stream Deck app](docs/screenshot.png)

[Watch the demo video](https://www.facebook.com/share/v/1NLa89bMsj/)

```
ESP8266 (websocket server)  <--- ws://<deck-ip>:81 --->  StreamDeckGUI (Wails app, client)
```

## Projects

| Folder | What it is |
|---|---|
| `StreamDeckFirmware/` | PlatformIO firmware for a NodeMCU v2 (ESP8266). |
| `StreamDeckGUI/` | Wails v3 app: Go backend, Svelte frontend. |

## Ports

| Port | Used by | Notes |
|---|---|---|
| `81` | Deck websocket server | The app connects to `ws://<deck-ip>:81`. Change it in Settings. |
| `9245` | Vite dev server | Only for `wails3 dev`. Override with `WAILS_VITE_PORT`. |

## Run

Firmware: set your WiFi credentials (see `wifimanager.cpp`), then upload with PlatformIO. The deck prints its IP on start.

App:

```bash
cd StreamDeckGUI
wails3 dev
```

Open Settings, enter the deck IP and port, then press Connect. "Connect when the app starts" is on by default.

## Websocket messages

All messages are single-line JSON text frames. The deck is the server and the app is the client.

### Deck to app

| Message | Payload | When |
|---|---|---|
| `hello` | `{"t":"hello"}` | Sent once when the app connects. |
| `btn` | `{"t":"btn","id":0,"s":1}` | A button went down (`s` is 1) or up (`s` is 0). |
| `enc` | `{"t":"enc","d":"+"}` | The encoder turned one step. `d` is `+` (clockwise) or `-`. |

Fields:

| Field | Type | Meaning |
|---|---|---|
| `t` | string | Message type: `hello`, `btn` or `enc`. |
| `id` | number | Button index, 0 to 3. Matches the key's position in `deck.json`. |
| `s` | number | Button state: 1 pressed, 0 released. |
| `d` | string | Encoder direction: `+` or `-`. |

### App to deck

Nothing is sent yet. The deck logs anything it receives.

## Config

Key layout is saved to `%AppData%\StreamDeckGUI\deck.json` and created from `StreamDeckGUI/internal/config/default.json` on first run. To reset it, close the app and delete the file.

```json
{ "keys": [ { "name": "Mute", "action": "mute", "value": "", "cap": "Sky", "enabled": true } ] }
```

| Field | Meaning |
|---|---|
| `name` | Label on the key. |
| `action` | `""` (none), `mute` or `fkey`. Other options in the UI are not implemented yet. |
| `value` | Action argument, for example `F13` for `fkey`. |
| `cap` | Key colour. |
| `enabled` | Disabled keys can't be edited and ignore presses. |

Key `i` in the array is button `id: i`.

## Actions

| Action | Does |
|---|---|
| `mute` | Toggles the system volume mute. |
| `fkey` | Presses a function key, F1 to F24 (Windows only). |
| Encoder | Changes the system volume by 2 per step. |

## Wiring (NodeMCU v2)

| Part | Pins |
|---|---|
| Buttons 0 to 3 | D1, D2, D3, D7 (to ground, internal pull-up) |
| Encoder CLK, DT | D5, D6 |
