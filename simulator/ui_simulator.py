#!/usr/bin/env python3
"""Standalone Tkinter UI simulator for the piDrum TCP protocol.

The network thread owns all socket operations.  It sends drawing commands to
Tkinter through a queue, so socket reads and writes never run in Tkinter's
main thread.  The logical drawing surface is always 160 by 128 pixels; the
configured scale only changes the Tkinter canvas dimensions.
"""

from __future__ import annotations

import argparse
import json
import logging
import queue
import select
import socket
import sys
import threading
import xml.etree.ElementTree as ET
import tkinter as tk
from tkinter import ttk
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Optional


MAGIC = b"\x8A\xB4\xCC\xE5"
ACK_FRAME = MAGIC + bytes((6, 0x0C))
CANVAS_WIDTH = 160
CANVAS_HEIGHT = 128
DEFAULT_CONFIG_PATH = Path(__file__).resolve().with_name("ui_simulator.json")
DEFAULT_DRUMKITS_PATH = Path(__file__).resolve().parent.parent / "config" / "drumkits.xml"

SC_BACKGROUND = 0x01
SC_NOFILL = 0x02
SC_FILLCOLOR = 0x03
SC_NOSTROKE = 0x04
SC_STROKECOLOR = 0x05
SC_RECT = 0x06
SC_LINE = 0x07
SC_TEXT_SIZE = 0x08
SC_TEXT = 0x09
SC_TEXT_CONTINUE = 0x0A
SC_BTN_STATUS = 0x0B

BUTTON_IDS = {
    "ENTER": 0x80,
    "ESC": 0x20,
    "LEFT": 0x40,
    "RIGHT": 0x10,
    "PLUS": 0x08,
    "MINUS": 0x04,
}
KEY_BUTTON_IDS = {
    "Return": BUTTON_IDS["ENTER"],
    "Escape": BUTTON_IDS["ESC"],
    "Left": BUTTON_IDS["LEFT"],
    "Right": BUTTON_IDS["RIGHT"],
    "Up": BUTTON_IDS["PLUS"],
    "Down": BUTTON_IDS["MINUS"],
}
BTN_PUSH = 0x00
BTN_REPEAT = 0x01
BTN_PRESSED = 0x02

WHITE = (255, 255, 255)
BLACK = (0, 0, 0)


class ConfigurationError(ValueError):
    """Raised when the JSON configuration is not usable."""


@dataclass(frozen=True)
class FontMetrics:
    height: int
    advance: int


@dataclass(frozen=True)
class SimulatorConfig:
    host: str
    port: int
    portMidi: int
    scale: int
    fonts: dict[int, FontMetrics]
    drumkits: Path = DEFAULT_DRUMKITS_PATH


DEFAULT_FONTS = {
    1: FontMetrics(height=8, advance=6),
    2: FontMetrics(height=16, advance=12),
    4: FontMetrics(height=32, advance=24),
}


def _positive_int(value: object, name: str) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value <= 0:
        raise ConfigurationError(f"{name} must be a positive integer")
    return value


def load_config(path: Path | str) -> SimulatorConfig:
    """Load and validate a simulator JSON configuration.

    In particular, there is deliberately no fallback port: a missing or bad
    ``port`` or ``portMidi`` is a startup error rather than a reason to listen
    elsewhere.
    """

    config_path = Path(path)
    try:
        with config_path.open("r", encoding="utf-8") as stream:
            raw = json.load(stream)
    except json.JSONDecodeError as exc:
        raise ConfigurationError(f"invalid JSON in {config_path}: {exc}") from exc
    except UnicodeError as exc:
        raise ConfigurationError(f"cannot decode configuration {config_path} as UTF-8: {exc}") from exc
    except OSError as exc:
        raise ConfigurationError(f"cannot read configuration {config_path}: {exc}") from exc

    if not isinstance(raw, dict):
        raise ConfigurationError("configuration root must be a JSON object")

    host = raw.get("host", "127.0.0.1")
    if not isinstance(host, str) or not host:
        raise ConfigurationError("host must be a non-empty string")
    if "port" not in raw:
        raise ConfigurationError("missing required field 'port'")
    port = raw["port"]
    if isinstance(port, bool) or not isinstance(port, int) or not 1 <= port <= 65535:
        raise ConfigurationError("port must be an integer from 1 through 65535")
    if "portMidi" not in raw:
        raise ConfigurationError("missing required field 'portMidi'")
    port_midi = raw["portMidi"]
    if isinstance(port_midi, bool) or not isinstance(port_midi, int) or not 1 <= port_midi <= 65535:
        raise ConfigurationError("portMidi must be an integer from 1 through 65535")
    if port_midi == port:
        raise ConfigurationError("portMidi must be different from port")

    display = raw.get("display", {})
    if not isinstance(display, dict):
        raise ConfigurationError("display must be a JSON object")
    scale = _positive_int(display.get("scale", 1), "display.scale")

    fonts = dict(DEFAULT_FONTS)
    font_table = raw.get("fonts", {})
    if not isinstance(font_table, dict):
        raise ConfigurationError("fonts must be a JSON object")
    for key, metrics in font_table.items():
        try:
            font_id = int(key, 10)
        except (TypeError, ValueError) as exc:
            raise ConfigurationError(f"invalid font ID {key!r}; expected decimal") from exc
        if not 0 <= font_id <= 255:
            raise ConfigurationError(f"font ID {font_id} is outside the unsigned-byte range")
        if not isinstance(metrics, dict):
            raise ConfigurationError(f"fonts.{key} must be a JSON object")
        if "height" not in metrics or "advance" not in metrics:
            raise ConfigurationError(f"fonts.{key} requires height and advance")
        height = _positive_int(metrics["height"], f"fonts.{key}.height")
        advance = _positive_int(metrics["advance"], f"fonts.{key}.advance")
        fonts[font_id] = FontMetrics(height=height, advance=advance)

    drumkits_value = raw.get("drumkits")
    if drumkits_value is None:
        drumkits = DEFAULT_DRUMKITS_PATH
    elif not isinstance(drumkits_value, str) or not drumkits_value:
        raise ConfigurationError("drumkits must be a non-empty path string")
    else:
        drumkits = Path(drumkits_value).expanduser()
        if not drumkits.is_absolute():
            # Relative overrides are resolved beside the selected JSON file.
            drumkits = config_path.parent / drumkits

    return SimulatorConfig(
        host=host,
        port=port,
        portMidi=port_midi,
        scale=scale,
        fonts=fonts,
        drumkits=drumkits,
    )


@dataclass(frozen=True)
class MidiNote:
    code: int
    identifier: str
    name: str

    @property
    def label(self) -> str:
        title = self.name or self.identifier or f"note_{self.code:02X}"
        return f"{title} (0x{self.code:02X})"


def _parse_note_code(value: str, description: str) -> int:
    value = value.strip()
    base = 16 if value.lower().startswith("0x") else 10
    try:
        code = int(value, base)
    except ValueError as exc:
        raise ConfigurationError(f"{description} has invalid MIDI code {value!r}") from exc
    if not 0 <= code <= 127:
        raise ConfigurationError(f"{description} MIDI code must be from 0 through 127")
    return code


def load_notes(path: Path | str) -> list[MidiNote]:
    """Load every note from drumkits.xml, using its first input as a fallback."""

    notes_path = Path(path)
    try:
        root = ET.parse(notes_path).getroot()
    except (OSError, ET.ParseError) as exc:
        raise ConfigurationError(f"cannot read drumkits XML {notes_path}: {exc}") from exc

    notes_node = root.find("notes")
    if notes_node is None:
        raise ConfigurationError(f"drumkits XML {notes_path} has no 'notes' node")

    notes = []
    for index, note_node in enumerate(notes_node.findall("note")):
        identifier = note_node.get("id", "")
        description = f"note {index} ({identifier or 'unnamed'})"
        code_value = note_node.get("code")
        if code_value is None:
            # HH_o and HH_i in the supplied configuration use input codes instead
            # of a direct code attribute.  A note has one dropdown value, so use
            # its first input code in that representation.
            input_node = note_node.find("input")
            if input_node is not None:
                code_value = input_node.get("code")
        if code_value is None:
            raise ConfigurationError(f"{description} has neither a code nor an input code")
        notes.append(
            MidiNote(
                code=_parse_note_code(code_value, description),
                identifier=identifier,
                name=note_node.get("name", ""),
            )
        )
    return notes


# Classic 5 x 7 ASCII glyphs, stored as five columns per character.  Bit zero
# is the top row.  Keeping the glyphs as bitmaps avoids Tk's anti-aliased text
# renderer and gives every character the same configured advance.
_FONT_5X7_DATA = (
    # 0x20 space
    0x00, 0x00, 0x00, 0x00, 0x00,
    # 0x21 !
    0x00, 0x00, 0x5F, 0x00, 0x00,
    # 0x22 "
    0x00, 0x07, 0x00, 0x07, 0x00,
    # 0x23 #
    0x14, 0x7F, 0x14, 0x7F, 0x14,
    # 0x24 $
    0x24, 0x2A, 0x7F, 0x2A, 0x12,
    # 0x25 %
    0x23, 0x13, 0x08, 0x64, 0x62,
    # 0x26 &
    0x36, 0x49, 0x55, 0x22, 0x50,
    # 0x27 '
    0x00, 0x05, 0x03, 0x00, 0x00,
    # 0x28 (
    0x00, 0x1C, 0x22, 0x41, 0x00,
    # 0x29 )
    0x00, 0x41, 0x22, 0x1C, 0x00,
    # 0x2A *
    0x14, 0x08, 0x3E, 0x08, 0x14,
    # 0x2B +
    0x08, 0x08, 0x3E, 0x08, 0x08,
    # 0x2C ,
    0x00, 0x50, 0x30, 0x00, 0x00,
    # 0x2D -
    0x08, 0x08, 0x08, 0x08, 0x08,
    # 0x2E .
    0x00, 0x60, 0x60, 0x00, 0x00,
    # 0x2F /
    0x20, 0x10, 0x08, 0x04, 0x02,
    # 0x30 0
    0x3E, 0x51, 0x49, 0x45, 0x3E,
    # 0x31 1
    0x00, 0x42, 0x7F, 0x40, 0x00,
    # 0x32 2
    0x42, 0x61, 0x51, 0x49, 0x46,
    # 0x33 3
    0x21, 0x41, 0x45, 0x4B, 0x31,
    # 0x34 4
    0x18, 0x14, 0x12, 0x7F, 0x10,
    # 0x35 5
    0x27, 0x45, 0x45, 0x45, 0x39,
    # 0x36 6
    0x3C, 0x4A, 0x49, 0x49, 0x30,
    # 0x37 7
    0x01, 0x71, 0x09, 0x05, 0x03,
    # 0x38 8
    0x36, 0x49, 0x49, 0x49, 0x36,
    # 0x39 9
    0x06, 0x49, 0x49, 0x29, 0x1E,
    # 0x3A :
    0x00, 0x36, 0x36, 0x00, 0x00,
    # 0x3B ;
    0x00, 0x56, 0x36, 0x00, 0x00,
    # 0x3C <
    0x00, 0x08, 0x14, 0x22, 0x41,
    # 0x3D =
    0x14, 0x14, 0x14, 0x14, 0x14,
    # 0x3E >
    0x41, 0x22, 0x14, 0x08, 0x00,
    # 0x3F ?
    0x02, 0x01, 0x51, 0x09, 0x06,
    # 0x40 @
    0x32, 0x49, 0x79, 0x41, 0x3E,
    # 0x41 A
    0x7E, 0x11, 0x11, 0x11, 0x7E,
    # 0x42 B
    0x7F, 0x49, 0x49, 0x49, 0x36,
    # 0x43 C
    0x3E, 0x41, 0x41, 0x41, 0x22,
    # 0x44 D
    0x7F, 0x41, 0x41, 0x22, 0x1C,
    # 0x45 E
    0x7F, 0x49, 0x49, 0x49, 0x41,
    # 0x46 F
    0x7F, 0x09, 0x09, 0x09, 0x01,
    # 0x47 G
    0x3E, 0x41, 0x49, 0x49, 0x7A,
    # 0x48 H
    0x7F, 0x08, 0x08, 0x08, 0x7F,
    # 0x49 I
    0x00, 0x41, 0x7F, 0x41, 0x00,
    # 0x4A J
    0x20, 0x40, 0x41, 0x3F, 0x01,
    # 0x4B K
    0x7F, 0x08, 0x14, 0x22, 0x41,
    # 0x4C L
    0x7F, 0x40, 0x40, 0x40, 0x40,
    # 0x4D M
    0x7F, 0x02, 0x0C, 0x02, 0x7F,
    # 0x4E N
    0x7F, 0x04, 0x08, 0x10, 0x7F,
    # 0x4F O
    0x3E, 0x41, 0x41, 0x41, 0x3E,
    # 0x50 P
    0x7F, 0x09, 0x09, 0x09, 0x06,
    # 0x51 Q
    0x3E, 0x41, 0x51, 0x21, 0x5E,
    # 0x52 R
    0x7F, 0x09, 0x19, 0x29, 0x46,
    # 0x53 S
    0x46, 0x49, 0x49, 0x49, 0x31,
    # 0x54 T
    0x01, 0x01, 0x7F, 0x01, 0x01,
    # 0x55 U
    0x3F, 0x40, 0x40, 0x40, 0x3F,
    # 0x56 V
    0x1F, 0x20, 0x40, 0x20, 0x1F,
    # 0x57 W
    0x3F, 0x40, 0x38, 0x40, 0x3F,
    # 0x58 X
    0x63, 0x14, 0x08, 0x14, 0x63,
    # 0x59 Y
    0x07, 0x08, 0x70, 0x08, 0x07,
    # 0x5A Z
    0x61, 0x51, 0x49, 0x45, 0x43,
    # 0x5B [
    0x00, 0x7F, 0x41, 0x41, 0x00,
    # 0x5C backslash
    0x02, 0x04, 0x08, 0x10, 0x20,
    # 0x5D ]
    0x00, 0x41, 0x41, 0x7F, 0x00,
    # 0x5E ^
    0x04, 0x02, 0x01, 0x02, 0x04,
    # 0x5F _
    0x40, 0x40, 0x40, 0x40, 0x40,
    # 0x60 `
    0x00, 0x01, 0x02, 0x04, 0x00,
    # 0x61 a
    0x20, 0x54, 0x54, 0x54, 0x78,
    # 0x62 b
    0x7F, 0x48, 0x44, 0x44, 0x38,
    # 0x63 c
    0x38, 0x44, 0x44, 0x44, 0x20,
    # 0x64 d
    0x38, 0x44, 0x44, 0x48, 0x7F,
    # 0x65 e
    0x38, 0x54, 0x54, 0x54, 0x18,
    # 0x66 f
    0x08, 0x7E, 0x09, 0x01, 0x02,
    # 0x67 g
    0x0C, 0x52, 0x52, 0x52, 0x3E,
    # 0x68 h
    0x7F, 0x08, 0x04, 0x04, 0x78,
    # 0x69 i
    0x00, 0x44, 0x7D, 0x40, 0x00,
    # 0x6A j
    0x20, 0x40, 0x44, 0x3D, 0x00,
    # 0x6B k
    0x7F, 0x10, 0x28, 0x44, 0x00,
    # 0x6C l
    0x00, 0x41, 0x7F, 0x40, 0x00,
    # 0x6D m
    0x7C, 0x04, 0x18, 0x04, 0x78,
    # 0x6E n
    0x7C, 0x08, 0x04, 0x04, 0x78,
    # 0x6F o
    0x38, 0x44, 0x44, 0x44, 0x38,
    # 0x70 p
    0x7C, 0x14, 0x14, 0x14, 0x08,
    # 0x71 q
    0x08, 0x14, 0x14, 0x18, 0x7C,
    # 0x72 r
    0x7C, 0x08, 0x04, 0x04, 0x08,
    # 0x73 s
    0x48, 0x54, 0x54, 0x54, 0x20,
    # 0x74 t
    0x04, 0x3F, 0x44, 0x40, 0x20,
    # 0x75 u
    0x3C, 0x40, 0x40, 0x20, 0x7C,
    # 0x76 v
    0x1C, 0x20, 0x40, 0x20, 0x1C,
    # 0x77 w
    0x3C, 0x40, 0x30, 0x40, 0x3C,
    # 0x78 x
    0x44, 0x28, 0x10, 0x28, 0x44,
    # 0x79 y
    0x0C, 0x50, 0x50, 0x50, 0x3C,
    # 0x7A z
    0x44, 0x64, 0x54, 0x4C, 0x44,
    # 0x7B {
    0x00, 0x08, 0x36, 0x41, 0x00,
    # 0x7C |
    0x00, 0x00, 0x7F, 0x00, 0x00,
    # 0x7D }
    0x00, 0x41, 0x36, 0x08, 0x00,
    # 0x7E ~
    0x08, 0x04, 0x08, 0x10, 0x08,
)

if len(_FONT_5X7_DATA) != 95 * 5:
    raise RuntimeError("internal ASCII font table has an invalid size")

FONT_5X7 = {
    chr(0x20 + index): tuple(_FONT_5X7_DATA[index * 5:index * 5 + 5])
    for index in range(95)
}


@dataclass(frozen=True)
class DrawCommand:
    """A drawing operation sent from the network thread to the GUI thread."""

    operation: str
    values: tuple = ()


@dataclass
class PartialText:
    x: int
    y: int
    total_bytes: int
    data: bytearray
    font_id: int
    stroke_color: tuple[int, int, int]
    stroke_enabled: bool


class FrameParser:
    """Incrementally split a TCP byte stream into length-prefixed frames.

    ``feed_events`` also reports envelope errors in stream order.  The network
    loop uses those events so an error between two frames cancels partial text
    before the later frame is processed.  ``feed`` retains the simpler
    frame-only interface for headless users and tests.
    """

    def __init__(self, logger: logging.Logger):
        self.logger = logger
        self._buffer = bytearray()
        self._offset = 0  # absolute stream offset of buffer byte zero

    def reset(self) -> None:
        self._buffer.clear()
        self._offset = 0

    def _discard(self, count: int) -> None:
        del self._buffer[:count]
        self._offset += count

    def _resynchronize(self, events: list[tuple[str, Optional[bytes]]]) -> None:
        data = bytes(self._buffer)
        next_magic = data.find(MAGIC)
        if next_magic >= 0:
            self.logger.error(
                "Invalid magic at stream offset %d; resynchronizing at the next magic",
                self._offset,
            )
            events.append(("error", None))
            self._discard(next_magic)
            return

        # A suffix of one to three bytes may be the beginning of a magic value
        # split across two recv calls.  Everything before it is garbage.
        keep = 0
        for size in range(min(3, len(data)), 0, -1):
            if MAGIC.startswith(data[-size:]):
                keep = size
                break
        discard = len(data) - keep
        if discard:
            self.logger.error(
                "Invalid magic at stream offset %d; discarded %d byte(s)",
                self._offset,
                discard,
            )
            events.append(("error", None))
            self._discard(discard)

    def feed_events(self, data: bytes) -> list[tuple[str, Optional[bytes]]]:
        """Return ordered frame and envelope-error events for *data*."""

        if data:
            self._buffer.extend(data)
        events: list[tuple[str, Optional[bytes]]] = []

        while self._buffer:
            # Do not mistake a partial magic value for garbage.
            if len(self._buffer) < len(MAGIC) and MAGIC.startswith(self._buffer):
                break

            if not self._buffer.startswith(MAGIC):
                self._resynchronize(events)
                continue

            if len(self._buffer) < 5:
                break
            frame_length = self._buffer[4]
            if frame_length < 5:
                self.logger.error(
                    "Invalid frame length %d at stream offset %d; searching for next magic",
                    frame_length,
                    self._offset + 4,
                )
                events.append(("error", None))
                # Drop only the first magic byte.  The resynchronizer will
                # retain a possible overlapping/split magic sequence.
                self._discard(1)
                continue

            if len(self._buffer) < frame_length:
                break
            events.append(("frame", bytes(self._buffer[:frame_length])))
            self._discard(frame_length)

        return events

    def feed(self, data: bytes) -> list[bytes]:
        """Return all complete frames in *data*, retaining partial input."""

        return [
            value
            for kind, value in self.feed_events(data)
            if kind == "frame" and value is not None
        ]


class CommandError(Exception):
    def __init__(self, command_id: int, offset: int, reason: str):
        super().__init__(reason)
        self.command_id = command_id
        self.offset = offset
        self.reason = reason


class ProtocolProcessor:
    """Validate drawing commands and maintain persistent drawing/text state."""

    _FIXED_PAYLOADS = {
        SC_BACKGROUND: 3,
        SC_NOFILL: 0,
        SC_FILLCOLOR: 3,
        SC_NOSTROKE: 0,
        SC_STROKECOLOR: 3,
        SC_RECT: 4,
        SC_LINE: 4,
        SC_TEXT_SIZE: 1,
    }

    def __init__(
        self,
        fonts: dict[int, FontMetrics],
        emit: Callable[[DrawCommand], None],
        logger: logging.Logger,
    ):
        self.fonts = fonts
        self.emit = emit
        self.logger = logger
        self.reset()

    def reset(self) -> None:
        self.background = WHITE
        self.fill_color = BLACK
        self.fill_enabled = True
        self.stroke_color = BLACK
        self.stroke_enabled = True
        self.font_id = 1
        self.partial_text: Optional[PartialText] = None

    def _log_non_ascii(self, data: bytes, command_id: int) -> None:
        for index, value in enumerate(data):
            if not 0x20 <= value <= 0x7E:
                self.logger.warning(
                    "Non-ASCII text byte 0x%02X at data index %d in command 0x%02X; rendering '?'",
                    value,
                    index,
                    command_id,
                )

    @staticmethod
    def _ascii_text(data: bytes) -> str:
        # This is intentionally byte-oriented, not UTF-8 decoding.
        return "".join(chr(value) if 0x20 <= value <= 0x7E else "?" for value in data)

    def _emit_text(
        self,
        x: int,
        y: int,
        data: bytes,
        font_id: int,
        stroke_color: tuple[int, int, int],
        stroke_enabled: bool,
    ) -> None:
        # Save the attributes from SC_TEXT.  Also honor a mode change while a
        # multi-block string is being assembled: disabled stroking suppresses
        # the text primitive.
        enabled = stroke_enabled and self.stroke_enabled
        self.emit(
            DrawCommand(
                "text",
                (x, y, self._ascii_text(data), font_id, stroke_color, enabled),
            )
        )

    def _start_text(
        self,
        command_id: int,
        command_offset: int,
        x: int,
        y: int,
        total_bytes: int,
        data: bytes,
    ) -> None:
        if self.partial_text is not None:
            self.logger.warning(
                "New SC_TEXT at payload offset %d discards incomplete text (%d/%d bytes)",
                command_offset,
                len(self.partial_text.data),
                self.partial_text.total_bytes,
            )
            self.partial_text = None

        if len(data) > total_bytes:
            raise CommandError(
                command_id,
                command_offset,
                f"text block length {len(data)} exceeds remaining total_bytes {total_bytes}",
            )

        self._log_non_ascii(data, command_id)
        if total_bytes == 0:
            self._emit_text(x, y, b"", self.font_id, self.stroke_color, self.stroke_enabled)
            return

        if len(data) == total_bytes:
            self._emit_text(x, y, data, self.font_id, self.stroke_color, self.stroke_enabled)
            return

        self.partial_text = PartialText(
            x=x,
            y=y,
            total_bytes=total_bytes,
            data=bytearray(data),
            font_id=self.font_id,
            stroke_color=self.stroke_color,
            stroke_enabled=self.stroke_enabled,
        )

    def _continue_text(self, command_id: int, command_offset: int, data: bytes) -> None:
        partial = self.partial_text
        if partial is None:
            self.logger.warning(
                "SC_TEXT_CONTINUE at payload offset %d has no active text; ignoring it",
                command_offset,
            )
            return

        remaining = partial.total_bytes - len(partial.data)
        if len(data) > remaining:
            raise CommandError(
                command_id,
                command_offset,
                f"continuation length {len(data)} exceeds remaining text length {remaining}",
            )

        self._log_non_ascii(data, command_id)
        partial.data.extend(data)
        if len(partial.data) == partial.total_bytes:
            self.partial_text = None
            self._emit_text(
                partial.x,
                partial.y,
                bytes(partial.data),
                partial.font_id,
                partial.stroke_color,
                partial.stroke_enabled,
            )

    def _apply_fixed(self, command_id: int, values: bytes) -> None:
        if command_id == SC_BACKGROUND:
            self.background = tuple(values)
            self.emit(DrawCommand("background", self.background))
        elif command_id == SC_NOFILL:
            self.fill_enabled = False
        elif command_id == SC_FILLCOLOR:
            self.fill_color = tuple(values)
            self.fill_enabled = True
        elif command_id == SC_NOSTROKE:
            self.stroke_enabled = False
        elif command_id == SC_STROKECOLOR:
            self.stroke_color = tuple(values)
            self.stroke_enabled = True
        elif command_id == SC_RECT:
            x, y, width, height = values
            if width == 0 or height == 0:
                return
            self.emit(
                DrawCommand(
                    "rect",
                    (
                        x,
                        y,
                        width,
                        height,
                        self.fill_enabled,
                        self.fill_color,
                        self.stroke_enabled,
                        self.stroke_color,
                    ),
                )
            )
        elif command_id == SC_LINE:
            x1, y1, x2, y2 = values
            self.emit(
                DrawCommand(
                    "line",
                    (x1, y1, x2, y2, self.stroke_enabled, self.stroke_color),
                )
            )
        elif command_id == SC_TEXT_SIZE:
            font_id = values[0]
            if font_id not in self.fonts:
                self.logger.warning("Unknown SC_TEXT_SIZE font ID %d; keeping font %d", font_id, self.font_id)
                return
            self.font_id = font_id

    def process_frame(self, frame: bytes) -> None:
        """Process one complete valid-envelope frame.

        A structural command error discards the rest of this frame and any
        partial text, while the caller still sends the required envelope ACK.
        Semantic conditions explicitly described as ignorable (for example an
        unknown font) are logged and do not discard later commands.
        """

        if len(frame) < 5 or frame[:4] != MAGIC or frame[4] != len(frame):
            self.logger.error("Ignoring invalid frame envelope (length %d)", len(frame))
            return

        payload = frame[5:]
        position = 0
        while position < len(payload):
            command_offset = position
            command_id = payload[position]
            position += 1
            try:
                if command_id in self._FIXED_PAYLOADS:
                    payload_length = self._FIXED_PAYLOADS[command_id]
                    if len(payload) - position < payload_length:
                        raise CommandError(
                            command_id,
                            command_offset,
                            f"expected {payload_length} payload byte(s), found {len(payload) - position}",
                        )
                    values = payload[position:position + payload_length]
                    position += payload_length
                    self._apply_fixed(command_id, values)
                elif command_id == SC_TEXT:
                    if len(payload) - position < 4:
                        raise CommandError(
                            command_id,
                            command_offset,
                            "SC_TEXT requires x, y, total_bytes, and block_length",
                        )
                    x, y, total_bytes, block_length = payload[position:position + 4]
                    position += 4
                    if block_length > len(payload) - position:
                        raise CommandError(
                            command_id,
                            command_offset,
                            f"block_length {block_length} exceeds {len(payload) - position} available byte(s)",
                        )
                    data = payload[position:position + block_length]
                    position += block_length
                    self._start_text(command_id, command_offset, x, y, total_bytes, data)
                elif command_id == SC_TEXT_CONTINUE:
                    if len(payload) - position < 1:
                        raise CommandError(command_id, command_offset, "missing block_length")
                    block_length = payload[position]
                    position += 1
                    if block_length > len(payload) - position:
                        raise CommandError(
                            command_id,
                            command_offset,
                            f"block_length {block_length} exceeds {len(payload) - position} available byte(s)",
                        )
                    data = payload[position:position + block_length]
                    position += block_length
                    self._continue_text(command_id, command_offset, data)
                else:
                    raise CommandError(command_id, command_offset, "unknown command")
            except CommandError as exc:
                self.partial_text = None
                self.logger.error(
                    "Malformed frame length=%d command=0x%02X payload_offset=%d: %s; discarding remainder",
                    len(frame),
                    exc.command_id,
                    exc.offset,
                    exc.reason,
                )
                return


def make_button_frame(button_id: int, raw_state: int) -> bytes:
    payload = bytes((SC_BTN_STATUS, button_id, raw_state))
    return MAGIC + bytes((5 + len(payload),)) + payload


class ClientSession:
    def __init__(self, connection: socket.socket, address: tuple, generation: int):
        self.connection = connection
        self.generation = generation
        # Accepted sockets do not consistently inherit the listener's timeout
        # across Python/platform combinations.  A finite read timeout lets the
        # same thread promptly drain button frames even when the client is idle.
        self.connection.settimeout(0.05)
        self.address = address
        self.outgoing: queue.Queue[bytes] = queue.Queue()
        self.active = threading.Event()
        self.active.set()

    def close(self) -> None:
        self.active.clear()
        try:
            self.connection.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        try:
            self.connection.close()
        except OSError:
            pass


def _make_listener(host: str, port: int) -> socket.socket:
    listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        listener.bind((host, port))
        listener.listen(1)
        listener.settimeout(0.2)
    except Exception:
        listener.close()
        raise
    return listener


class NetworkServer:
    """Single-client TCP server with serialized outgoing frames."""

    def __init__(self, config: SimulatorConfig, events: queue.Queue, logger: logging.Logger):
        self.config = config
        self.events = events
        self.logger = logger
        self.parser = FrameParser(logger)
        self.processor = ProtocolProcessor(config.fonts, self._emit_draw, logger)
        self._stop = threading.Event()
        self._session: Optional[ClientSession] = None
        self._generation = 0
        self._session_lock = threading.Lock()
        self._thread = threading.Thread(target=self._run, name="ui-simulator-network", daemon=True)

        self._listener = _make_listener(config.host, config.port)

    def _emit_draw(self, command: DrawCommand) -> None:
        self.events.put(("draw", command))

    def start(self) -> None:
        self._thread.start()

    def connection_token(self) -> Optional[int]:
        """Return a token identifying the currently connected session."""

        with self._session_lock:
            session = self._session
            if session is None or not session.active.is_set():
                return None
            return session.generation

    def is_connected(self, token: Optional[int] = None) -> bool:
        with self._session_lock:
            session = self._session
            return (
                session is not None
                and session.active.is_set()
                and (token is None or session.generation == token)
            )

    def send_button(self, button_id: int, raw_state: int, token: Optional[int] = None) -> bool:
        """Queue a button frame without doing socket I/O on the GUI thread.

        Validation and insertion share the session lock with deactivation, so
        a disconnect cannot drain the queue between those two operations.
        """

        with self._session_lock:
            session = self._session
            if session is None or not session.active.is_set():
                return False
            if token is not None and session.generation != token:
                return False
            session.outgoing.put(make_button_frame(button_id, raw_state))
            return True

    def _deactivate_session(self, session: ClientSession) -> None:
        """Deactivate and drain a session while holding ``_session_lock``."""

        session.active.clear()
        while True:
            try:
                session.outgoing.get_nowait()
            except queue.Empty:
                return

    def _send_frame(self, session: ClientSession, frame: bytes) -> None:
        if not session.active.is_set() or self._stop.is_set():
            return
        # This method is called only by the network thread.  Both ACKs and
        # queued button frames therefore share one serialized write path.
        session.connection.sendall(frame)

    def _send_queued(self, session: ClientSession) -> None:
        while session.active.is_set():
            try:
                frame = session.outgoing.get_nowait()
            except queue.Empty:
                return
            self._send_frame(session, frame)

    def _disconnect(self, session: ClientSession) -> None:
        with self._session_lock:
            if self._session is session:
                self._session = None
            self._deactivate_session(session)
        session.close()

        self.parser.reset()
        self.processor.reset()
        if not self._stop.is_set():
            self.events.put(("status", "Waiting for client"))
            self.events.put(("reset", None))
        self.logger.info("Client disconnected: %s", session.address)

    def _service_client(self, session: ClientSession) -> None:
        try:
            while not self._stop.is_set() and session.active.is_set():
                self._send_queued(session)
                try:
                    data = session.connection.recv(4096)
                except socket.timeout:
                    continue
                if not data:
                    break

                try:
                    parser_events = self.parser.feed_events(data)
                except Exception:
                    # Keep a malformed byte stream from terminating the client
                    # session.  The normal parser handles protocol errors itself;
                    # this guard covers unexpected parser failures as well.
                    self.logger.exception("Unexpected error parsing client input; resetting parser")
                    self.parser.reset()
                    self.processor.partial_text = None
                    continue
                for kind, value in parser_events:
                    if kind == "error":
                        # Envelope errors are ordered with frames.  Clear the
                        # partial string before any later frame can continue it.
                        self.processor.partial_text = None
                        continue
                    if not session.active.is_set() or self._stop.is_set():
                        break
                    frame = value
                    if frame is None:
                        continue
                    try:
                        self.processor.process_frame(frame)
                    except Exception:
                        # Malformed input must not take down the network or GUI
                        # threads.  Expected protocol errors are handled above;
                        # this is a final safeguard for unexpected bad input.
                        self.logger.exception("Unexpected error processing a client frame")
                        self.processor.partial_text = None
                    self._send_frame(session, ACK_FRAME)
                self._send_queued(session)
        except OSError as exc:
            if not self._stop.is_set() and session.active.is_set():
                self.logger.warning("Client transport failed: %s", exc)
        except Exception:
            self.logger.exception("Unexpected network client error")
        finally:
            self._disconnect(session)

    def _run(self) -> None:
        while not self._stop.is_set():
            with self._session_lock:
                session = self._session
            if session is not None:
                self._service_client(session)
                continue

            try:
                connection, address = self._listener.accept()
            except socket.timeout:
                continue
            except OSError as exc:
                if not self._stop.is_set():
                    self.logger.error("Listening socket failed: %s", exc)
                break

            if self._stop.is_set():
                connection.close()
                break
            self._generation += 1
            session = ClientSession(connection, address, self._generation)
            with self._session_lock:
                self._session = session
            self.parser.reset()
            self.processor.reset()
            self.events.put(("reset", None))
            self.events.put(("status", "Client connected"))
            self.logger.info("Client connected: %s", address)
            self._service_client(session)

    def close(self) -> None:
        self._stop.set()
        try:
            self._listener.close()
        except OSError:
            pass
        with self._session_lock:
            session = self._session
            self._session = None
            if session is not None:
                self._deactivate_session(session)
        if session is not None:
            session.close()
        if self._thread.is_alive() and threading.current_thread() is not self._thread:
            self._thread.join(timeout=1.0)


class MidiServer:
    """Single-client TCP server for raw three-byte MIDI messages."""

    def __init__(self, host: str, port: int, logger: logging.Logger):
        self.host = host
        self.port = port
        self.logger = logger
        self._stop = threading.Event()
        self._client: Optional[socket.socket] = None
        self._client_lock = threading.Lock()
        self._outgoing: queue.Queue[bytes] = queue.Queue()
        self._generation = 0
        self._thread = threading.Thread(
            target=self._run,
            name="ui-simulator-midi",
            daemon=True,
        )
        self._listener = _make_listener(host, port)

    def start(self) -> None:
        self._thread.start()

    def connection_token(self) -> Optional[int]:
        """Return a token identifying the currently connected MIDI client."""

        with self._client_lock:
            if self._client is None:
                return None
            return self._generation

    def is_connected(self, token: Optional[int] = None) -> bool:
        with self._client_lock:
            return self._client is not None and (token is None or token == self._generation)

    def send_note_on(self, note: int, velocity: int, token: Optional[int] = None) -> bool:
        """Queue NOTE_ON without performing socket I/O on the GUI thread."""

        if not 0 <= note <= 127 or not 0 <= velocity <= 127:
            raise ValueError("MIDI note and velocity must be from 0 through 127")
        message = bytes((0x90, note, velocity))
        with self._client_lock:
            if self._client is None or (token is not None and token != self._generation):
                return False
            self._outgoing.put(message)
            return True

    def _drain_outgoing(self) -> None:
        """Discard queued messages while holding ``_client_lock``."""

        while True:
            try:
                self._outgoing.get_nowait()
            except queue.Empty:
                return

    def _send_queued(self, connection: socket.socket) -> None:
        while not self._stop.is_set():
            try:
                message = self._outgoing.get_nowait()
            except queue.Empty:
                return
            # A finite timeout prevents a non-reading client from blocking the
            # network thread forever.  sendall writes the complete message and
            # handles partial socket writes.
            connection.sendall(message)

    @staticmethod
    def _close_connection(connection: socket.socket) -> None:
        try:
            connection.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        try:
            connection.close()
        except OSError:
            pass

    @staticmethod
    def _peer_closed(connection: socket.socket) -> bool:
        """Check for EOF without consuming any queued client bytes.

        Linux TCP_INFO reports TCP_CLOSE_WAIT even when unread data remains,
        which lets a client that sends bytes and then disconnects be detected
        without receiving those bytes.  The non-blocking peek is a portable
        fallback for platforms without that information.
        """

        if sys.platform.startswith("linux") and hasattr(socket, "TCP_INFO"):
            try:
                info = connection.getsockopt(socket.IPPROTO_TCP, socket.TCP_INFO, 128)
                if info:
                    # Linux tcp_info starts with tcpi_state.  These states
                    # indicate that the peer has closed or the connection is
                    # no longer established.
                    return info[0] in (7, 8, 9, 11)
            except OSError:
                pass

        try:
            data = connection.recv(
                1,
                socket.MSG_PEEK | getattr(socket, "MSG_DONTWAIT", 0),
            )
        except (BlockingIOError, socket.timeout):
            return False
        except OSError:
            return True
        return not data

    def _monitor_client(self, connection: socket.socket) -> None:
        poller = select.poll()
        flags = select.POLLIN | select.POLLPRI | select.POLLHUP | select.POLLERR
        flags |= getattr(select, "POLLNVAL", 0)
        try:
            poller.register(connection, flags)
        except (OSError, ValueError):
            return

        error_flags = select.POLLHUP | select.POLLERR | getattr(select, "POLLNVAL", 0)
        while not self._stop.is_set():
            self._send_queued(connection)
            try:
                events = poller.poll(50)
            except (OSError, ValueError):
                return
            if self._peer_closed(connection):
                return
            for _fd, mask in events:
                if mask & error_flags:
                    return
            if any(mask & (select.POLLIN | select.POLLPRI) for _fd, mask in events):
                # Data remains queued.  Avoid spinning while it is unread.
                self._stop.wait(0.05)

    def _run(self) -> None:
        while not self._stop.is_set():
            try:
                connection, address = self._listener.accept()
            except socket.timeout:
                continue
            except OSError as exc:
                if not self._stop.is_set():
                    self.logger.error("MIDI listening socket failed: %s", exc)
                break

            if self._stop.is_set():
                connection.close()
                break
            try:
                connection.settimeout(0.1)
            except OSError:
                connection.close()
                continue

            with self._client_lock:
                self._generation += 1
                self._client = connection
                self._drain_outgoing()
            self.logger.info("MIDI client connected: %s", address)
            try:
                self._monitor_client(connection)
            except Exception:
                if not self._stop.is_set():
                    self.logger.exception("Unexpected MIDI client error")
            finally:
                with self._client_lock:
                    if self._client is connection:
                        self._client = None
                        self._drain_outgoing()
                self._close_connection(connection)
            if not self._stop.is_set():
                self.logger.info("MIDI listener ready for another client")

    def close(self) -> None:
        self._stop.set()
        try:
            self._listener.close()
        except OSError:
            pass
        with self._client_lock:
            client = self._client
            self._client = None
            self._drain_outgoing()
        if client is not None:
            self._close_connection(client)
        if self._thread.is_alive() and threading.current_thread() is not self._thread:
            self._thread.join(timeout=1.0)


class TkDrawing:
    """Render logical drawing commands as non-antialiased Tk primitives."""

    def __init__(self, canvas: tk.Canvas, scale: int, fonts: dict[int, FontMetrics]):
        self.canvas = canvas
        self.scale = scale
        self.fonts = fonts
        self.reset()

    @staticmethod
    def _color(rgb: tuple[int, int, int]) -> str:
        return "#%02x%02x%02x" % rgb

    def reset(self) -> None:
        self.canvas.delete("all")
        self.canvas.configure(background=self._color(WHITE))
        self._pixel_rect(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, WHITE)

    def _pixel_rect(
        self,
        x: int,
        y: int,
        width: int,
        height: int,
        color: tuple[int, int, int],
        clip: Optional[tuple[int, int, int, int]] = None,
    ) -> None:
        if width <= 0 or height <= 0:
            return
        left = max(0, x)
        top = max(0, y)
        right = min(CANVAS_WIDTH, x + width)
        bottom = min(CANVAS_HEIGHT, y + height)
        if clip is not None:
            left = max(left, clip[0])
            top = max(top, clip[1])
            right = min(right, clip[2])
            bottom = min(bottom, clip[3])
        if right <= left or bottom <= top:
            return
          
        self.canvas.create_rectangle(
            left * self.scale,
            top * self.scale,
            right * self.scale,
            bottom * self.scale,
            fill=self._color(color),
            outline="",
        )

    def _rectangle(self, values: tuple) -> None:
        x, y, width, height, fill_enabled, fill_color, stroke_enabled, stroke_color = values
        if width <= 0 or height <= 0:
            return
        if fill_enabled:
            self._pixel_rect(x, y, width, height, fill_color)
        if stroke_enabled:
            # Four one-logical-pixel edges, all inside the declared extent.
            self._pixel_rect(x, y, width, 1, stroke_color)
            self._pixel_rect(x, y + height - 1, width, 1, stroke_color)
            self._pixel_rect(x, y, 1, height, stroke_color)
            self._pixel_rect(x + width - 1, y, 1, height, stroke_color)

    def _line(self, values: tuple) -> None:
        x1, y1, x2, y2, stroke_enabled, stroke_color = values
        if not stroke_enabled:
            return
        # Bresenham in logical coordinates makes endpoints inclusive and
        # clipping independent of the display scale.
        x, y = x1, y1
        dx = abs(x2 - x1)
        sx = 1 if x1 < x2 else -1
        dy = -abs(y2 - y1)
        sy = 1 if y1 < y2 else -1
        error = dx + dy
        while True:
            self._pixel_rect(x, y, 1, 1, stroke_color)
            if x == x2 and y == y2:
                break
            doubled = 2 * error
            if doubled >= dy:
                error += dy
                x += sx
            if doubled <= dx:
                error += dx
                y += sy

    def _text(self, values: tuple) -> None:
        x, y, text, font_id, stroke_color, stroke_enabled = values
        if not stroke_enabled or not text:
            return
        metrics = self.fonts.get(font_id)
        if metrics is None:
            return
        # The standard metrics are 6x8 cells containing a 5x7 glyph.  Separate
        # integer scales also give sensible clipped rendering for custom IDs.
        x_scale = max(1, metrics.advance // 6)
        y_scale = max(1, metrics.height // 8)
        for index, character in enumerate(text):
            cell_x = x + index * metrics.advance
            cell_clip = (cell_x, y, cell_x + metrics.advance, y + metrics.height)
            glyph = FONT_5X7.get(character, FONT_5X7["?"])
            for column, bits in enumerate(glyph):
                for row in range(7):
                    if bits & (1 << row):
                        self._pixel_rect(
                            cell_x + column * x_scale,
                            y + row * y_scale,
                            x_scale,
                            y_scale,
                            stroke_color,
                            clip=cell_clip,
                        )

    def apply(self, command: DrawCommand) -> None:
        if command.operation == "background":
            self.canvas.delete("all")
            self.canvas.configure(background=self._color(command.values))
            self._pixel_rect(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, command.values)
        elif command.operation == "rect":
            self._rectangle(command.values)
        elif command.operation == "line":
            self._line(command.values)
        elif command.operation == "text":
            self._text(command.values)


class TkSimulator:
    def __init__(
        self,
        root: tk.Tk,
        server: NetworkServer,
        midi_server: MidiServer,
        events: queue.Queue,
        config: SimulatorConfig,
        notes: list[MidiNote],
    ):
        self.root = root
        self.server = server
        self.midi_server = midi_server
        self.events = events
        self.config = config
        self.note_codes = [note.code for note in notes]
        self._midi_connected = False
        self._closed = False
        self._active_button: Optional[int] = None
        self._active_token: Optional[int] = None
        self._active_widget: Optional[tk.Widget] = None
        self._active_key: Optional[str] = None
        self._pending_key_release: Optional[tuple[str, int]] = None
        self._repeat_timer: Optional[str] = None
        self._key_release_timer: Optional[str] = None
        self._poll_timer: Optional[str] = None

        root.title("piDrum UI Simulator")
        self.canvas = tk.Canvas(
            root,
            width=CANVAS_WIDTH * config.scale,
            height=CANVAS_HEIGHT * config.scale,
            background="white",
            highlightthickness=0,
        )
        self.canvas.pack(side=tk.TOP)
        self.status_label = tk.Label(root, text="Waiting for client", anchor="w")
        self.status_label.pack(side=tk.TOP, fill=tk.X)
        self.drawing = TkDrawing(self.canvas, config.scale, config.fonts)

        controls_panel = tk.Frame(root)
        controls_panel.pack(side=tk.BOTTOM, fill=tk.X, pady=4)
        button_panel = tk.Frame(controls_panel)
        button_panel.pack(side=tk.TOP, fill=tk.X)
        for label, button_id in BUTTON_IDS.items():
            button = tk.Button(button_panel, text=label, width=7, command=lambda: None)
            button.pack(side=tk.LEFT, padx=2)
            button.bind(
                "<ButtonPress-1>",
                lambda event, identifier=button_id: self._button_press(identifier, event),
            )
            button.bind("<ButtonRelease-1>", self._button_release)
            button.bind("<KeyPress>", self._key_press, add="+")
            button.bind("<KeyRelease>", self._key_release, add="+")

        # MIDI controls are deliberately below the six existing UI buttons.
        midi_panel = tk.LabelFrame(controls_panel, text="MIDI NOTE_ON")
        midi_panel.pack(side=tk.TOP, fill=tk.X, pady=(4, 0))
        midi_panel.columnconfigure(1, weight=1)
        ttk.Label(midi_panel, text="Note").grid(row=0, column=0, padx=4, pady=2, sticky="w")
        self.note_selector = ttk.Combobox(
            midi_panel,
            values=[note.label for note in notes],
            state="readonly" if notes else "disabled",
            width=32,
        )
        self.note_selector.grid(row=0, column=1, padx=4, pady=2, sticky="ew")
        if notes:
            self.note_selector.current(0)
        ttk.Label(midi_panel, text="Velocity (0-127)").grid(
            row=1, column=0, padx=4, pady=2, sticky="w"
        )
        self.velocity_entry = ttk.Entry(midi_panel, width=8)
        self.velocity_entry.insert(0, "100")
        self.velocity_entry.grid(row=1, column=1, padx=4, pady=2, sticky="w")
        self.send_midi_button = ttk.Button(
            midi_panel,
            text="Send NOTE_ON",
            command=self._send_note_on,
            state="normal" if notes else "disabled",
        )
        self.send_midi_button.grid(row=2, column=0, columnspan=2, padx=4, pady=2, sticky="ew")
        self.midi_status_label = ttk.Label(midi_panel, text="Waiting for MIDI client")
        self.midi_status_label.grid(row=3, column=0, columnspan=2, padx=4, pady=2, sticky="w")

        # The pressed widget has a grab.  The root binding also covers releases
        # elsewhere in the window if a window manager declined the grab.
        root.bind("<ButtonRelease-1>", self._button_release, add="+")
        root.bind("<KeyPress>", self._key_press, add="+")
        root.bind("<KeyRelease>", self._key_release, add="+")
        root.protocol("WM_DELETE_WINDOW", self.close)
        self._poll_timer = root.after(50, self._poll_events)

    def _send_note_on(self) -> None:
        selected = self.note_selector.current()
        if selected < 0 or selected >= len(self.note_codes):
            self.midi_status_label.configure(text="Select a note")
            return
        try:
            velocity = int(self.velocity_entry.get().strip(), 10)
        except ValueError:
            self.midi_status_label.configure(text="Velocity must be an integer from 0 through 127")
            return
        if not 0 <= velocity <= 127:
            self.midi_status_label.configure(text="Velocity must be an integer from 0 through 127")
            return

        note = self.note_codes[selected]
        token = self.midi_server.connection_token()
        if token is None or not self.midi_server.send_note_on(note, velocity, token):
            self.midi_status_label.configure(text="MIDI client not connected")
            return
        self.midi_status_label.configure(text=f"NOTE_ON queued: note=0x{note:02X}, velocity={velocity}")

    def _button_press(self, button_id: int, event: tk.Event) -> str:
        self._flush_pending_key_release()
        return self._start_button(button_id, event.widget, None)

    def _start_button(
        self,
        button_id: int,
        widget: Optional[tk.Widget],
        key: Optional[str],
    ) -> str:
        token = self.server.connection_token()
        if self._active_button is not None:
            # A disconnect/reconnect can happen before the queued status event
            # is polled.  Drop the stale interaction before applying the
            # one-active-interaction rule to the new connection.
            if not self.server.is_connected(self._active_token):
                self._finish_active(send_release=False)
            else:
                return "break"
        if token is None:
            return "break"
        if not self.server.send_button(button_id, BTN_PUSH, token):
            return "break"
        # Queue insertion and disconnect are separate operations from the GUI's
        # perspective.  Recheck before and after installing the interaction so
        # a press racing a disconnect does not leave a timer behind.
        if not self.server.is_connected(token):
            return "break"
        self._active_button = button_id
        self._active_token = token
        self._active_widget = widget
        self._active_key = key
        if widget is not None:
            try:
                widget.grab_set()
            except tk.TclError:
                pass
        self._repeat_timer = self.root.after(200, self._repeat_button)
        if not self.server.is_connected(token):
            self._finish_active(send_release=False)
        return "break"

    def _key_press(self, event: tk.Event) -> Optional[str]:
        button_id = KEY_BUTTON_IDS.get(event.keysym)
        if button_id is None:
            return None

        # X11 auto-repeat is delivered as a KeyRelease/KeyPress pair with the
        # same timestamp.  Keep the original interaction alive when that pair
        # arrives instead of emitting an artificial release and new push.
        if (
            self._active_key == event.keysym
            and self._pending_key_release == (event.keysym, event.time)
        ):
            self._discard_pending_key_release()
            return "break"

        self._flush_pending_key_release()
        return self._start_button(button_id, None, event.keysym)

    def _key_release(self, event: tk.Event) -> Optional[str]:
        if event.keysym not in KEY_BUTTON_IDS:
            return None
        if self._active_key != event.keysym or self._pending_key_release is not None:
            return "break"

        # Wait until idle to see whether Tk delivers the paired press generated
        # by auto-repeat.  A genuine release completes at the next idle pass.
        self._pending_key_release = (event.keysym, event.time)
        self._key_release_timer = self.root.after_idle(
            self._complete_key_release,
            event.keysym,
            event.time,
        )
        return "break"

    def _discard_pending_key_release(self) -> None:
        if self._key_release_timer is not None:
            self.root.after_cancel(self._key_release_timer)
            self._key_release_timer = None
        self._pending_key_release = None

    def _flush_pending_key_release(self) -> None:
        pending = self._pending_key_release
        if pending is not None:
            self._complete_key_release(*pending)

    def _complete_key_release(self, keysym: str, event_time: int) -> None:
        if self._pending_key_release != (keysym, event_time):
            return
        self._key_release_timer = None
        self._pending_key_release = None
        if self._active_key == keysym:
            self._finish_active(send_release=True)

    def _repeat_button(self) -> None:
        self._repeat_timer = None
        if self._active_button is None:
            return
        token = self._active_token
        if not self.server.is_connected(token) or not self.server.send_button(
            self._active_button, BTN_REPEAT, token
        ):
            self._finish_active(send_release=False)
            return
        self._repeat_timer = self.root.after(200, self._repeat_button)

    def _button_release(self, _event: tk.Event) -> str:
        if self._active_button is not None and self._active_key is None:
            self._finish_active(send_release=True)
        return "break"

    def _finish_active(self, send_release: bool) -> None:
        button_id = self._active_button
        token = self._active_token
        widget = self._active_widget
        if self._repeat_timer is not None:
            self.root.after_cancel(self._repeat_timer)
            self._repeat_timer = None
        self._discard_pending_key_release()
        self._active_button = None
        self._active_token = None
        self._active_widget = None
        self._active_key = None
        if widget is not None:
            try:
                widget.grab_release()
            except tk.TclError:
                pass
        if send_release and button_id is not None and token is not None:
            # The token prevents an old interaction's release from reaching a
            # different client after a rapid disconnect/reconnect.
            self.server.send_button(button_id, BTN_PRESSED, token)

    def _cancel_active(self) -> None:
        if self._active_button is not None:
            self._finish_active(send_release=False)

    def _poll_events(self) -> None:
        if self._closed:
            return
        # Bound the work per callback so a busy client cannot starve Tk.
        for _ in range(200):
            try:
                event = self.events.get_nowait()
            except queue.Empty:
                break
            kind, value = event
            if kind == "reset":
                self.drawing.reset()
            elif kind == "draw":
                self.drawing.apply(value)
            elif kind == "status":
                self.status_label.configure(text=value)
                if value == "Waiting for client" and self._active_button is not None:
                    # A queued status from an older connection must not cancel
                    # an interaction belonging to a newer connection.
                    if not self.server.is_connected(self._active_token):
                        self._cancel_active()
        midi_connected = self.midi_server.is_connected()
        if midi_connected != self._midi_connected:
            self._midi_connected = midi_connected
            self.midi_status_label.configure(
                text="MIDI client connected" if midi_connected else "Waiting for MIDI client"
            )
        if not self._closed:
            self._poll_timer = self.root.after(50, self._poll_events)

    def close(self) -> None:
        if self._closed:
            return
        self._closed = True
        if self._poll_timer is not None:
            try:
                self.root.after_cancel(self._poll_timer)
            except tk.TclError:
                pass
        self._cancel_active()
        self.server.close()
        self.midi_server.close()
        self.root.destroy()


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="piDrum Tkinter UI simulator")
    parser.add_argument("--config", default=str(DEFAULT_CONFIG_PATH), help="JSON configuration path")
    args = parser.parse_args(argv)
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
    logger = logging.getLogger("ui_simulator")

    try:
        config = load_config(args.config)
        notes = load_notes(config.drumkits)
    except ConfigurationError as exc:
        print(f"ui_simulator: {exc}", file=sys.stderr)
        return 2

    events: queue.Queue = queue.Queue()
    try:
        server = NetworkServer(config, events, logger)
    except OSError as exc:
        print(
            f"ui_simulator: cannot listen on {config.host}:{config.port}: {exc}",
            file=sys.stderr,
        )
        return 1

    try:
        midi_server = MidiServer(config.host, config.portMidi, logger)
    except OSError as exc:
        server.close()
        print(
            f"ui_simulator: cannot listen on {config.host}:{config.portMidi}: {exc}",
            file=sys.stderr,
        )
        return 1

    try:
        root = tk.Tk()
    except tk.TclError as exc:
        server.close()
        midi_server.close()
        print(f"ui_simulator: cannot open Tkinter window: {exc}", file=sys.stderr)
        return 1

    try:
        application = TkSimulator(root, server, midi_server, events, config, notes)
        server.start()
        midi_server.start()
        root.mainloop()
    finally:
        server.close()
        midi_server.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
