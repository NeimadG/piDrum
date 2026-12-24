# UI serial protocol

## Scope and transport

The protocol below is implemented by the Pi-side code in `src/UNO`. The display/controller firmware is not present in this repository, so these are the wire expectations of that code, not a description of firmware behavior that cannot be verified here.

- Default UI device: `/dev/ttyACM0`. The `-portIhm` option overrides it with a bare tty name such as `ttyACM0`; `ConfigManager` prepends `/dev/`.
- Serial settings in `src/UNO/serial.cpp`: 460800 baud, `CS8`, `CLOCAL`, `CREAD`, and `IGNPAR`; no hardware flow control is configured.
- The Pi retries opening the IHM port every 100 ms. It waits for the initial UI configuration before opening audio playback.
- This is the UI/display link, not the MIDI UART link. `MID_*` messages, `QMessage`, and POSIX message queues are internal IPC, not UI wire messages.

## Frame format

Every frame has the same header:

| Offset | Size | Meaning |
| -----: | ---: | ------- |
|      0 |    4 | Magic bytes: `8A B4 CC E5` |
|      4 |    1 | Total frame length, including the 5-byte header |
|      5 | length - 5 | Command stream |

- A frame can contain multiple commands; parsers must continue until the declared frame end.
- There is no checksum, escaping, or sequence number in the frame format. The length delimits the payload.
- `UnoBaseState.h` defines a 64-byte frame buffer and `MAX_PAYLOAD_SIZE = 59`. The current transmitter includes the header in its size checks, so its emitted frames are capped at 59 bytes; do not assume that a full 64-byte packet is emitted.
- The receiver reads exactly the declared number of bytes. It does not resynchronize after bad magic and does not validate that the length is at least 5 or at most the buffer size. A robust implementation should reject invalid lengths and command-specific payload lengths.

## Command IDs and payloads

Payloads below start immediately after the command byte. All numeric fields are unsigned bytes unless stated otherwise.

### Pi to UI: drawing commands

| ID | Command | Payload after command |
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

Drawing is stateful: color and fill/stroke commands affect subsequent primitives. Text uses the current stroke color and text size. Clearing is performed by drawing with white (`255, 255, 255`), not by a separate erase command.

`SC_TEXT` lengths are byte counts, not NUL-terminated strings. Long text is split into `SC_TEXT`/`SC_TEXT_CONTINUE` blocks, potentially across frames. `total_bytes` is the remaining string length at the start of the text draw; continuation blocks carry only their own block length and data.

There are no wire-level page, widget, or item IDs. The host renders its item models with these primitives; `SelectArea` is a host-side selection model and has no dedicated wire command.

### UI to Pi: events and flow control

| ID | Command | Payload after command |
| ---: | --- | --- |
| `0x0B` | `SC_BTN_STATUS` | `button_id raw_state` |
| `0x0C` | `SC_ACK` | none; canonical ACK frame contains only this command |
| `0x0D` | `SC_DIRECT_BUTTONS` | `count packed_status[]`; layout below |
| `0x0E` | `SC_DBG_STR` | debug string bytes; the host prints them as a C string |

`SC_PARAM_HELLO` (`0x00`) and `SC_UNDEFINED` (`0x0F`) are declared in the enum, but `SC_PARAM_HELLO` has no sender or receiver use in `src/UNO`; there is no implemented hello handshake in these files.

In an ordinary incoming frame, only `SC_BTN_STATUS` is handled by `manageFrame`. An unknown command stops processing that frame.

## ACK-based transmission

The Pi queues drawing commands into frames and sets each frame's length byte when closing it. `launchComm()` then performs the following exchange:

1. Send the first frame and start a 3000 ms serial timeout.
2. The UI acknowledges each received frame with `SC_ACK`, in frame order. The canonical ACK bytes are:
   ```text
   8A B4 CC E5 06 0C
   ```
   The host checks the command byte at offset 5; it does not use a sequence number.
3. On each ACK, the Pi sends the next queued frame and restarts the 3000 ms timeout. After the final ACK it clears the transmit queue and calls the current page's `onEndCom()`.
4. A timeout resets the communication state and returns the state machine to `ISM_STARTUP`.

While a transmit batch is active, ordinary button frames are queued and processed after the final ACK. `SC_DBG_STR` and `SC_DIRECT_BUTTONS` are handled immediately instead.

## Normal buttons

`SC_BTN_STATUS` carries one button ID and one raw state byte. The button ID is a single byte, not a bitmask of simultaneous buttons.

| Button | ID |
| --- | ---: |
| `BTN_ENTER` | `0x80` |
| `BTN_ESC` | `0x20` |
| `BTN_LEFT` | `0x40` |
| `BTN_RIGHT` | `0x10` |
| `BTN_PLUS` | `0x08` |
| `BTN_MINUS` | `0x04` |

Raw states defined by the protocol enum are:

| Value | Name | Host handling |
| ---: | --- | --- |
| `0x00` | `BTN_PUSH` | Start of a button interaction |
| `0x01` | `BTN_REPEAT` | Repeat event; the host derives repeat strength |
| `0x02` | `BTN_PRESSED` | Release/single-press path; may become a logical long press |
| `0x03` | `BTN_NONE` | No-button/release path |

The host maintains a repeat counter with `LONG_PUSH_THRESHOLD = 10`. It derives these additional logical states for page handlers:

| Value | Logical state |
| ---: | --- |
| `0x04` | `BTN_LOW_REPEAT` |
| `0x05` | `BTN_MID_REPEAT` |
| `0x06` | `BTN_LONG_REPEAT` |
| `0x07` | `BTN_LONG_PRESSED` |

These derived values are host-side states, not values the UI should substitute for raw push/repeat events. On the release path, a counter of at least 10 produces `BTN_LONG_PRESSED`; a nonzero shorter counter produces `BTN_PRESSED`. Page handlers commonly use `BTN_PRESSED` for a single activation, `BTN_PUSH`/repeat states for value changes, and long-press states for page-specific actions.

Every `SC_BTN_STATUS` also marks the configuration as pending for saving. Left/right selection and plus/minus editing are interpreted by the active page, rather than by a page-independent wire protocol.

Example: a raw `BTN_LEFT`/`BTN_PUSH` event is:

```text
8A B4 CC E5 08 0B 40 00
```

## Direct buttons

`SC_DIRECT_BUTTONS` uses a different, packed representation:

| Frame offset | Meaning |
| ---: | --- |
| 5 | `SC_DIRECT_BUTTONS` (`0x0D`) |
| 6 | Number of buttons, `count` |
| 7 and following | Two bits per button, four buttons per byte |

Button `i` uses bits `2 * (3 - (i % 4))` and `2 * (3 - (i % 4)) + 1` of byte `7 + (i / 4)`. Thus button 0 occupies the high two bits of the first packed byte, button 1 the next two, and so on.

Each two-bit value is an `EButtonActivity`:

| Value | Meaning |
| ---: | --- |
| `0` | `E_NONE` |
| `1` | `E_PRESSED` |
| `2` | `E_RELEASE` |

Only direct button index 0 (`DIRECT_BTN_HIHAT_LOCK`) currently has an action: the host debounces it for 100 ms and toggles the hi-hat lock on press/release. Other indices are ignored. For example, one pressed button 0 is encoded as:

```text
8A B4 CC E5 08 0D 01 40
```

## Debug frames

`SC_DBG_STR` (`0x0E`) is handled immediately, even during a transmit batch. The host prints the bytes after the command with `%s`, so the UI should NUL-terminate the debug string within the frame.

## Page and state routing

`IhmStateMachine` owns the UI pages. Serial input is delegated to the deepest active page's `handleFrame()`; ordinary button events become a `ParamValue` passed to that page's `handleData()`. Internal queue messages go to the page's separate `handleMessage()` method and are not serial frames.

The page states include startup, audio, kit, new-item, program, file browser, hi-hat program/level, rename, volume-law, group/define-group, effect, attack, effect-attack, click, record, EQ, and pedal pages. Their numeric state IDs are internal and are not transmitted. Startup performs its drawing animation through the same ACK protocol and then transitions to the audio page.

## Source references

- `src/UNO/UnoBaseState.h` and `.cpp`: frame constants, command IDs, packing, ACK handling, and button decoding.
- `src/UNO/serial.cpp`: UART setup and exact-length reads.
- `src/UNO/IhmStateMachine.cpp`: serial dispatch, timers, and page routing.
- `src/ConfigManager.cpp`: IHM port opening and serial event integration.
