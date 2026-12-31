# UI simulator TCP protocol guide

This is the standalone specification for a UI simulator that communicates with piDrum over TCP. It does not require knowledge of the host implementation.

## TCP transport and configuration

- The UI simulator is a TCP server. A client connects to the simulator's configured host and port.
- The listening port must be configurable through a JSON configuration file; it is not fixed by the protocol.
- Use `ui_simulator.json` with this format:
  ```json
  {
    "port": 5000,
    "portMidi": 5001,
    "drumkits": "../config/drumkits.xml"
  }
  ```
- `port` is the UI TCP port on which the simulator listens. The value `5000` is an example, not a fixed default; the simulator must use the value from the JSON file.
- `portMidi` is the mandatory port for the simulator's separate MIDI server. Its raw MIDI protocol is specified below.
- `drumkits` is optional and defaults to the repository's `config/drumkits.xml`; a relative override is resolved beside the JSON file.
- The UI connection on `port` carries the same byte stream and frame protocol described below. The MIDI connection on `portMidi` carries raw three-byte `NOTE_ON` messages instead.
- TCP client to simulator: drawing commands. On the UI connection, simulator to client: acknowledgements and normal-button events.
- Do not wait for a hello handshake; no hello exchange is implemented.

## Frames

```text
offset  size       field
0       4          magic: 8A B4 CC E5
4       1          total frame length, including this 5-byte header
5       length - 5 command stream
```

- Read exactly the declared frame length and process every command in the stream; a frame may contain multiple commands.
- There is no checksum, escaping, or sequence number.
- The protocol reserves a 64-byte frame buffer, but the current client transmitter emits frames of at most 59 bytes. Always use the length byte rather than assuming a fixed packet size.
- TCP is a byte stream: frames may be split or coalesced. Buffer partial reads, use the length byte for framing, and validate the magic, frame length, and command-specific payload lengths.

## TCP client to simulator: drawing commands

All fields are unsigned bytes. Payloads follow the command byte.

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

Drawing state persists across commands and frames:

- Color commands affect subsequent primitives. Text uses the current stroke color and font size.
- `SC_NOFILL` and `SC_NOSTROKE` change the current drawing mode.
- Text lengths are byte counts, not NUL-terminated strings. `total_bytes` is the remaining string length at the start of the text draw; `block_length` is the number of data bytes in that command. Preserve text state across `SC_TEXT` and `SC_TEXT_CONTINUE` blocks, including blocks split across frames.
- The simulator only needs to render the primitive command stream.

## Simulator to client: events

| ID | Command | Payload |
| ---: | --- | --- |
| `0x0B` | `SC_BTN_STATUS` | `button_id raw_state` |
| `0x0C` | `SC_ACK` | none |
| `0x0D` | `SC_DIRECT_BUTTONS` | `count packed_status[]` |
| `0x0E` | `SC_DBG_STR` | NUL-terminated debug string |

### Acknowledgements

Acknowledge every client frame, in order, with:

```text
8A B4 CC E5 06 0C
```

- Send one ACK per frame, even when the frame contains several commands or a text continuation.
- ACKs have no sequence number. The client sends the next frame only after the preceding ACK.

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

Use these raw states when generating events:

| Value | Name | Use |
| ---: | --- | --- |
| `0x00` | `BTN_PUSH` | Initial press |
| `0x01` | `BTN_REPEAT` | Repeat event every 200ms as long as the button is kept pressed |
| `0x02` | `BTN_PRESSED` | Release/single-press path |
| `0x03` | `BTN_NONE` | No-button/release path, not used |

Example raw `BTN_LEFT`/`BTN_PUSH` frame:

```text
8A B4 CC E5 08 0B 40 00
```

## MIDI server: simulator to client

The simulator listens for one MIDI client on `portMidi`. The UI's note dropdown is populated from every `note` below `notes` in `drumkits.xml`. It uses the note's `code` attribute, or the first nested `input` code when no direct `code` exists. The velocity textbox accepts decimal values from 0 through 127.

When the user presses `Send NOTE_ON` while a MIDI client is connected, the simulator sends exactly three raw bytes:

```text
offset  size  value
0       1     0x90 (NOTE_ON, MIDI channel 1)
1       1     selected note code
2       1     selected velocity
```

These are raw MIDI bytes, not UI frames: there is no magic, length byte, ACK, checksum, or hello exchange. If the MIDI client disconnects, pending messages are discarded and the simulator resumes listening. A send attempted without a connected client is ignored.

## Simulator checklist

- Parse magic and length-prefixed frames across partial TCP reads.
- Handle multiple commands per frame and preserve drawing/text state.
- ACK every client frame within the timeout.
- Generate normal buttons with raw states; direct-button and debug-string generation are outside this version's scope.
- Do not wait for a hello handshake.
- Populate the note dropdown from `drumkits.xml`, validate velocity from 0 through 127, and send raw `90 note velocity` bytes on `portMidi` only while a MIDI client is connected.


