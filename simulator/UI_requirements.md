# UI simulator interface

## 1. Purpose and scope

The UI simulator is a standalone Python 3 program using Tkinter for its GUI. It implements the UI simulator TCP protocol described in [`UI_client.md`](UI_client.md). It displays the drawing commands received from a piDrum UI client, provides controls for the six normal buttons, and sends MIDI `NOTE_ON` commands to a connected MIDI client.

The simulator is a development aid; it does not add TCP support to the C++ piDrum application. The repository's current C++ UI code uses a serial link, so drawing-protocol tests must use a scripted TCP client unless a separate TCP adapter is supplied. The C++ simulator build can connect to the MIDI listener as its MIDI client.

It also opens a second TCP listener on `portMidi`. That listener accepts one client at a time, resumes listening after the client disconnects, and sends raw three-byte MIDI `NOTE_ON` messages to the connected client.

The following scope decisions are normative for this version:

- Use Python 3 and Tkinter; no other GUI framework is required.
- Each TCP listener accepts one client connection at a time.
- Use a fixed logical drawing canvas of **160 × 128 pixels**, with `(0, 0)` at the top-left.
- The canvas may be displayed at an integer scale for readability, but scaling must not change protocol coordinates.
- Provide the six normal buttons and the MIDI `NOTE_ON` controls below them. Do not provide direct-button or debug-string controls in this version.
- Use a fixed-width, monochrome ASCII bitmap font without anti-aliasing.
- Reset the canvas, drawing state, and partial protocol/text state when a client connects again.
- Log and recover from malformed input rather than terminating the program.

## 2. Configuration and startup

### Configuration file

The default configuration file is `simulator/ui_simulator.json`, relative to the repository root. An alternative path may be supplied with `--config`.

One JSON file contains the TCP settings, the optional GUI scale, and the font-size table. For example:

```json
{
  "host": "127.0.0.1",
  "port": 5000,
  "portMidi": 5001,
  "drumkits": "../config/drumkits.xml",
  "display": {
    "scale": 3
  },
  "fonts": {
    "1": { "height": 8, "advance": 6 },
    "2": { "height": 16, "advance": 12 },
    "4": { "height": 32, "advance": 24 }
  }
}
```

Fields have the following meaning:

| Field | Required | Meaning |
| --- | --- | --- |
| `host` | No | Address on which both TCP listeners bind. Default: `127.0.0.1`. |
| `port` | Yes | UI TCP listening port, from 1 through 65535. There is no implicit port fallback; the configured value must be used. The value `5000` in the example is not a protocol default. |
| `portMidi` | Yes | MIDI TCP listening port, from 1 through 65535. It must use the same host as `port` and must differ from it. |
| `drumkits` | No | Path to `drumkits.xml`. Default: the repository's `config/drumkits.xml`. A relative override is resolved beside the selected JSON file. |
| `display.scale` | No | Positive integer used only to enlarge the Tkinter canvas. Default: `1`. The logical canvas remains 160 × 128. |
| `fonts` | No | Mapping from the decimal `SC_TEXT_SIZE` value to the font's pixel `height` and fixed character `advance`. If omitted, the default table below is used. Entries in the file override the corresponding defaults. |

The default font table is:

| `SC_TEXT_SIZE` | Height | Character advance |
| ---: | ---: | ---: |
| `1` | 8 logical pixels | 6 logical pixels |
| `2` | 16 logical pixels | 12 logical pixels |
| `4` | 32 logical pixels | 24 logical pixels |

These metrics correspond to a fixed 5 × 7 ASCII bitmap font with one pixel of spacing, scaled by 1, 2, and 4 respectively. The glyph shapes are implementation details, but every character must have the configured fixed advance and the rendering must not use anti-aliasing. Additional font IDs may be added to the JSON table.

Invalid JSON, missing/invalid required fields, invalid font metrics, an unreadable or invalid `drumkits.xml`, or an unavailable listening address must produce a clear error and a nonzero startup exit. The program must not silently use a different port or omit notes that cannot be assigned a valid MIDI code.

A typical invocation is:

```sh
python3 simulator/ui_simulator.py --config simulator/ui_simulator.json
```

## 3. GUI and connection lifecycle

### Layout

The main window has the following areas:

- **Top:** a Tkinter canvas on which all received drawing commands are rendered.
- **Bottom:** buttons labeled `ENTER`, `ESC`, `LEFT`, `RIGHT`, `PLUS`, and `MINUS`, operable by mouse or keyboard.
- **Below the existing buttons:** a note dropdown, a MIDI velocity textbox, and a `Send NOTE_ON` button, followed by a small MIDI connection/status indication.

### Keyboard controls

The simulator window must bind the following keys to the same button interactions as the on-screen controls:

| Button | Keyboard key |
| --- | --- |
| `ENTER` | `Return` (Enter) |
| `ESC` | `Escape` |
| `LEFT` | `Left` (left arrow) |
| `RIGHT` | `Right` (right arrow) |
| `PLUS` | `Up` (up arrow) |
| `MINUS` | `Down` (down arrow) |

Keyboard interactions use the same push, repeat, and release behavior as mouse interactions. Pressing a mapped key sends `BTN_PUSH` immediately and starts the 200 ms repeat timer; releasing that key sends `BTN_PRESSED` once and stops the timer. The one-active-interaction rule applies across both mouse and keyboard input.

Operating-system/Tkinter automatic key repeating must not produce additional `BTN_PUSH`/`BTN_PRESSED` pairs. A held key must produce protocol repeats only from the simulator's 200 ms timer. Unmapped keys are ignored.

A small UI connection-status indication (for example, `Waiting for client` or `Client connected`) and a separate MIDI connection-status indication are required. A debug panel and direct-button controls are not required.

Tkinter must remain responsive while TCP data is received. Socket reads and writes must not block the GUI event loop; network input should be handled separately and GUI updates scheduled on Tkinter's main thread. Outgoing bytes must be serialized so that frames cannot be interleaved.

### Single-client behavior

1. At startup, the simulator listens on the configured host and port and waits for a client.
2. Only one client is active at a time. Additional connection attempts are not serviced while that client is connected.
3. There is no hello handshake.
4. When the client disconnects, the simulator cancels active button timers, discards partial input, and resumes waiting for a client.
5. On each new connection, clear the canvas to white and reset all drawing and partial-text state before processing commands.

Button events are sent only while a client is connected. A button interaction started while disconnected is ignored. Disconnecting cancels any active repeat timer and does not generate a release event on the closed connection.

### MIDI listener and NOTE_ON controls

The listener on `portMidi` uses the same host as the UI listener. It accepts one client at a time and resumes accepting clients after a disconnect. This interface is a raw MIDI byte stream: it does not use the UI magic/length framing, acknowledgements, or a hello handshake.

At startup, the simulator reads every `note` below the `notes` node in `drumkits.xml` and places it in the dropdown. The dropdown displays the note name and code. A note's decimal or hexadecimal `code` attribute supplies its MIDI code. If that attribute is absent, as for `HH_o` and `HH_i` in the supplied configuration, the first nested `input` code is used. A missing/invalid code or a code outside 0 through 127 is a startup error rather than silently omitting the note.

The velocity textbox accepts a decimal integer from 0 through 127 and defaults to `100`. Pressing `Send NOTE_ON` with a connected MIDI client queues exactly these three bytes, in order:

```text
0x90  selected_note_code  selected_velocity
```

`0x90` is `NOTE_ON` on MIDI channel 1; the note and velocity are data bytes. No UI frame header or ACK is added. If no MIDI client is connected, or the selection/velocity is invalid, nothing is sent and the MIDI status area explains the problem. Messages queued for a disconnected client are discarded so they cannot leak to a later connection. Socket writes remain on the MIDI network thread; the Tkinter thread only validates input and queues messages.

## 4. TCP framing

All frames use the following header:

```text
offset  size       field
0       4          magic: 8A B4 CC E5
4       1          total frame length, including this 5-byte header
5       length - 5 command stream
```

Requirements:

- TCP is a byte stream. Reads may return partial frames or several frames at once; the simulator must buffer them correctly.
- Use the length byte to determine the frame boundary. Do not assume that a TCP read equals a frame and do not assume a fixed packet size.
- The host reserves a 64-byte frame buffer and its current transmitter emits frames of at most 59 bytes, but those are host implementation limits, not a reason to reject larger TCP frames. For this simulator, accept envelope lengths from 5 through 255 bytes.
- A length below 5 is invalid.
- Process every command in a frame's command stream.
- There is no checksum, escaping, sequence number, or hello exchange.

## 5. Client to simulator: drawing commands

All payload fields are unsigned bytes. The payload starts immediately after the command byte.

| ID | Command | Payload |
| ---: | --- | --- |
| `0x01` | `SC_BACKGROUND` | `R G B` |
| `0x02` | `SC_NOFILL` | none |
| `0x03` | `SC_FILLCOLOR` | `R G B` |
| `0x04` | `SC_NOSTROKE` | none |
| `0x05` | `SC_STROKECOLOR` | `R G B` |
| `0x06` | `SC_RECT` | `x y width height` |
| `0x07` | `SC_LINE` | `x1 y1 x2 y2` |
| `0x08` | `SC_TEXT_SIZE` | `font_size` |
| `0x09` | `SC_TEXT` | `x y total_bytes block_length data[block_length]` |
| `0x0A` | `SC_TEXT_CONTINUE` | `block_length data[block_length]` |

### Initial and persistent drawing state

At the start of each connection, use these defaults:

- Canvas/background: white `(255, 255, 255)`.
- Fill color: black `(0, 0, 0)`; fill enabled.
- Stroke color: black `(0, 0, 0)`; stroke enabled.
- Font: `SC_TEXT_SIZE` value `1`.

Drawing state persists across commands and across frames until it is changed. A new connection resets it.

### Command behavior

- `SC_BACKGROUND` sets the background color and fills/clears the entire logical canvas with that color. White is therefore the normal clear color; there is no separate erase command.
- `SC_FILLCOLOR` sets the fill color and enables filling. `SC_NOFILL` disables filling without changing the stored color.
- `SC_STROKECOLOR` sets the stroke color and enables stroking. `SC_NOSTROKE` disables stroking without changing the stored color.
- `SC_RECT` uses `x, y` as the top-left coordinate and `width, height` as the logical extent. The filled area, when enabled, covers `[x, x + width) × [y, y + height)`. The outline, when enabled, is drawn inside that extent. Zero-sized rectangles are no-ops. Drawing is clipped to the canvas.
- `SC_LINE` draws a one-logical-pixel line when stroking is enabled. Endpoints are inclusive. Fill state does not affect lines.
- `SC_TEXT_SIZE` selects the font for subsequent text. An unknown font ID is logged and the command is ignored, leaving the previous font selected.
- `SC_TEXT` and `SC_TEXT_CONTINUE` use the current stroke color and selected font. Text is a stroked primitive and is not drawn while stroking is disabled.

### Text assembly and rendering

Text lengths are byte counts, not NUL-terminated strings.

- On `SC_TEXT`, `total_bytes` is the remaining number of bytes in the complete string at the start of that string. `block_length` is the number of data bytes in this command.
- Save the text's `x`, `y`, expected total length, font, and stroke color when `SC_TEXT` starts. Continuation blocks supply only additional bytes; they do not change those saved rendering attributes.
- Append exactly `block_length` bytes and preserve the partial string across frames and TCP reads. Render the text at its original position when the expected number of bytes has been received.
- `SC_TEXT_CONTINUE` without an active text string is invalid and is logged/ignored.
- A new `SC_TEXT` while another string is incomplete discards the incomplete string, logs the condition, and starts the new string.
- A block longer than the remaining expected text length is invalid. A zero-length block is allowed while text remains incomplete.
- A `total_bytes` value of zero starts and completes an empty text string immediately, producing no visible output.
- Decode text as ASCII, one byte per character; do not decode it as UTF-8. Printable ASCII bytes `0x20` through `0x7E` are rendered directly. Other bytes, including NUL, are logged and rendered as `?` rather than terminating the string.
- Text does not wrap. Characters are clipped at the canvas boundary.

## 6. Simulator to client: events

Outgoing frames use the same magic and length-prefixed format as incoming frames.

### Acknowledgements

After each complete frame with a valid magic and length envelope, send exactly one ACK, in frame order, after processing that frame:

```text
8A B4 CC E5 06 0C
```

Send one ACK per frame, even when the frame contains several commands or a text continuation. ACKs have no sequence number. The client sends its next frame only after the preceding ACK; the simulator must ACK promptly, without an intentional delay, so the host's communication timeout is not triggered.

A frame with invalid magic or an invalid length is not a valid frame and is not ACKed; the stream resynchronization rules below apply. A valid-envelope frame is ACKed once even if one of its commands is malformed, provided the malformed command was logged and discarded safely.

### Normal buttons

`SC_BTN_STATUS` contains one button ID and one raw state byte. The ID is not a bitmask of simultaneous buttons.

| Button | ID |
| --- | ---: |
| `BTN_ENTER` | `0x80` |
| `BTN_ESC` | `0x20` |
| `BTN_LEFT` | `0x40` |
| `BTN_RIGHT` | `0x10` |
| `BTN_PLUS` | `0x08` |
| `BTN_MINUS` | `0x04` |

| Raw value | Name | Simulator use |
| ---: | --- | --- |
| `0x00` | `BTN_PUSH` | Initial mouse or keyboard press. |
| `0x01` | `BTN_REPEAT` | Repeat every 200 ms while the button is held. |
| `0x02` | `BTN_PRESSED` | Mouse or keyboard release/single-press path. |
| `0x03` | `BTN_NONE` | Not generated by the normal button controls. |

For a normal button interaction:

1. A mouse or mapped-key press sends `BTN_PUSH` immediately and starts a timer.
2. The first `BTN_REPEAT` is sent after 200 ms; subsequent repeats are sent every 200 ms while the button remains held.
3. A mouse or mapped-key release sends `BTN_PRESSED` once and stops the timer. The pressed button captures the mouse, so mouse release outside the button still completes the interaction as `BTN_PRESSED`.
4. Only one normal-button interaction is active at a time, across mouse and keyboard input. A second press is ignored until the active interaction is released.

For example, a raw `BTN_LEFT`/`BTN_PUSH` event is:

```text
8A B4 CC E5 08 0B 40 00
```

`SC_DIRECT_BUTTONS` (`0x0D`) and `SC_DBG_STR` (`0x0E`) are described in `UI_client.md` for protocol completeness, but generating them is outside this simulator version's scope.

### MIDI server to client

The separate `portMidi` connection uses raw MIDI bytes rather than the framed event protocol above. Each `Send NOTE_ON` action emits `90 note_code velocity` (three bytes) to the currently connected MIDI client, as specified in section 3.

## 7. Malformed input and resynchronization

The simulator must log protocol errors to the console with enough context to diagnose them (for example, the byte offset, frame length, command ID, and reason). It must not crash or freeze the GUI.

Use the following recovery rules:

- If bytes do not begin with the magic, discard/resynchronize to the next possible magic sequence. Retain up to the last three bytes that could be the beginning of a magic sequence so that a magic split across TCP reads is not lost.
- If the magic is present but the length is below 5, log the invalid length and resume searching for the next magic sequence.
- If a valid-envelope frame is incomplete, wait for more TCP data; do not process it prematurely.
- If a command is unknown or its payload length does not match the command definition, log the error and discard the remainder of that frame. Do not attempt to resynchronize inside the frame: a malformed variable-length payload makes the next command boundary unknown. Do not render a partially parsed command.
- After a malformed frame, discard any partial text associated with that frame. Other valid drawing state may remain, but no partial text may leak into a later string.
- Continue processing subsequent complete frames and keep the current client connected unless the transport itself fails.

## 8. Acceptance criteria

The implementation is considered complete when it can demonstrate all of the following:

- Configuration is loaded from JSON; the configured host and port are used and invalid configuration is reported.
- Partial TCP reads, coalesced frames, multiple commands per frame, and frames larger than the host's current 59-byte transmission limit are handled correctly.
- Every valid-envelope client frame receives exactly one correctly formatted ACK in order.
- Background, fill/stroke color and mode, rectangles, lines, and text render with the specified state and clipping behavior.
- Text split across multiple commands and frames is assembled correctly, including continuation blocks and reconnect reset behavior.
- The six normal buttons emit the correct IDs and raw states; holding a button produces repeats at 200 ms intervals and release produces one `BTN_PRESSED`.
- Enter, Escape, and the four arrow keys activate their specified buttons with the same press/repeat/release behavior as mouse input; automatic key-repeat events do not create extra protocol interactions.
- Only one client is active; disconnecting and reconnecting resets the canvas and all drawing/partial-text state.
- Malformed magic, lengths, commands, and payloads are logged and recovered from without crashing or blocking the GUI.
- The note dropdown contains every node below `notes` in `drumkits.xml`; direct and nested-input note codes are loaded correctly.
- The velocity textbox rejects non-integer and out-of-range values, and `Send NOTE_ON` emits exactly `90 note_code velocity` only to the currently connected MIDI client.
- MIDI messages do not leak across disconnect/reconnect, and the new controls appear below the six existing buttons.
- A Tkinter smoke test can open the window and display the canvas, normal-button panel, and MIDI controls.
