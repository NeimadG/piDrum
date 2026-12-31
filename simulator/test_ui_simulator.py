"""Headless tests for the UI simulator protocol and drawing commands."""

from __future__ import annotations

import json
import logging
import queue
import socket
import tempfile
import time
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock

from simulator import ui_simulator as ui


def make_frame(payload: bytes) -> bytes:
    return ui.MAGIC + bytes((5 + len(payload),)) + payload


def unused_port() -> int:
    probe = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    probe.bind(("127.0.0.1", 0))
    port = probe.getsockname()[1]
    probe.close()
    return port


def wait_until(predicate, timeout: float = 2.0) -> bool:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if predicate():
            return True
        time.sleep(0.01)
    return predicate()


def receive_exact(connection: socket.socket, length: int) -> bytes:
    result = bytearray()
    while len(result) < length:
        chunk = connection.recv(length - len(result))
        if not chunk:
            raise AssertionError("connection closed before a complete frame arrived")
        result.extend(chunk)
    return bytes(result)


class ParserAndProcessorTests(unittest.TestCase):
    def setUp(self) -> None:
        self.logger = logging.getLogger(f"test-ui-{id(self)}")
        self.logger.addHandler(logging.NullHandler())
        self.commands = []
        self.processor = ui.ProtocolProcessor(ui.DEFAULT_FONTS, self.commands.append, self.logger)
        self.parser = ui.FrameParser(self.logger)

    def process(self, payload: bytes) -> None:
        self.processor.process_frame(make_frame(payload))

    def test_partial_and_coalesced_frames_include_large_frames(self) -> None:
        first = make_frame(bytes((ui.SC_BACKGROUND, 10, 20, 30)))
        text = b"A" * 100
        second = make_frame(bytes((ui.SC_TEXT, 2, 3, len(text), len(text))) + text)
        self.assertGreater(len(second), 59)
        stream = first + second

        frames = []
        for value in stream:
            frames.extend(self.parser.feed(bytes((value,))))
        self.assertEqual(frames, [first, second])
        for frame in frames:
            self.processor.process_frame(frame)

        self.assertEqual(self.commands[0].operation, "background")
        self.assertEqual(self.commands[-1].values[2], "A" * 100)

    def test_resynchronizes_garbage_and_invalid_length(self) -> None:
        valid = make_frame(bytes((ui.SC_NOFILL,)))
        stream = b"garbage" + ui.MAGIC + b"\x04xx" + valid
        frames = []
        for index in range(len(stream)):
            frames.extend(self.parser.feed(stream[index:index + 1]))
        self.assertEqual(frames, [valid])

    def test_envelope_error_cancels_partial_text_in_stream_order(self) -> None:
        start = make_frame(bytes((ui.SC_TEXT, 0, 0, 4, 1)) + b"a")
        invalid_length = ui.MAGIC + b"\x04"
        continuation = make_frame(bytes((ui.SC_TEXT_CONTINUE, 3)) + b"bcd")

        # Process the ordered events just as NetworkServer does.  In particular,
        # the continuation must not complete the string started before the bad
        # envelope, even when all bytes arrive in one TCP read.
        for kind, value in self.parser.feed_events(start + invalid_length + continuation):
            if kind == "error":
                self.processor.partial_text = None
            else:
                self.processor.process_frame(value)

        self.assertIsNone(self.processor.partial_text)
        self.assertFalse(any(command.operation == "text" for command in self.commands))

    def test_drawing_state_and_zero_sized_rectangle(self) -> None:
        self.process(bytes((ui.SC_NOFILL, ui.SC_RECT, 1, 2, 3, 4)))
        rect = self.commands[-1]
        self.assertFalse(rect.values[4])
        self.assertTrue(rect.values[6])

        self.process(bytes((ui.SC_FILLCOLOR, 4, 5, 6, ui.SC_NOSTROKE)))
        self.process(bytes((ui.SC_RECT, 0, 0, 0, 10)))
        self.assertEqual(len(self.commands), 1)  # the zero-sized rectangle is a no-op

        self.process(bytes((ui.SC_STROKECOLOR, 7, 8, 9)))
        self.process(bytes((ui.SC_LINE, 0, 0, 159, 127)))
        self.assertEqual(self.commands[-1].values[-1], (7, 8, 9))
        self.assertTrue(self.commands[-1].values[-2])

    def test_text_continuation_preserves_original_attributes(self) -> None:
        self.process(bytes((ui.SC_TEXT_SIZE, 2, ui.SC_STROKECOLOR, 10, 20, 30)))
        self.process(bytes((ui.SC_TEXT, 7, 8, 5, 2)) + b"ab")
        self.assertEqual(self.processor.partial_text.font_id, 2)

        # These commands must not change the saved text attributes.
        self.process(bytes((ui.SC_TEXT_SIZE, 1, ui.SC_STROKECOLOR, 1, 2, 3)))
        self.process(bytes((ui.SC_TEXT_CONTINUE, 3)) + b"cde")
        text = self.commands[-1]
        self.assertEqual(text.operation, "text")
        self.assertEqual(text.values[:4], (7, 8, "abcde", 2))
        self.assertEqual(text.values[4], (10, 20, 30))
        self.assertIsNone(self.processor.partial_text)

    def test_non_ascii_is_replaced_and_empty_text_is_allowed(self) -> None:
        self.process(bytes((ui.SC_TEXT, 0, 0, 0, 0)))
        self.assertEqual(self.commands[-1].values[2], "")
        self.process(bytes((ui.SC_TEXT, 0, 0, 2, 2)) + b"A\x00")
        self.assertEqual(self.commands[-1].values[2], "A?")

    def test_new_text_discards_old_and_malformed_frame_clears_partial(self) -> None:
        self.process(bytes((ui.SC_TEXT, 0, 0, 4, 1)) + b"a")
        self.process(bytes((ui.SC_TEXT, 1, 1, 2, 1)) + b"b")
        self.assertEqual(len(self.processor.partial_text.data), 1)
        self.process(bytes((0xFF, ui.SC_BACKGROUND, 1, 2, 3)))
        self.assertIsNone(self.processor.partial_text)
        self.process(bytes((ui.SC_TEXT_CONTINUE, 1)) + b"c")
        self.assertFalse(any(command.operation == "text" and command.values[2] == "abc" for command in self.commands))

    def test_unknown_font_is_ignored(self) -> None:
        self.process(bytes((ui.SC_TEXT_SIZE, 99)))
        self.assertEqual(self.processor.font_id, 1)

    def test_button_frame_format(self) -> None:
        self.assertEqual(
            ui.make_button_frame(ui.BUTTON_IDS["LEFT"], ui.BTN_PUSH),
            bytes.fromhex("8A B4 CC E5 08 0B 40 00"),
        )
        self.assertEqual(ui.ACK_FRAME, bytes.fromhex("8A B4 CC E5 06 0C"))


class ConfigurationTests(unittest.TestCase):
    def write_config(self, directory: str, value: object) -> Path:
        path = Path(directory) / "config.json"
        path.write_text(json.dumps(value), encoding="utf-8")
        return path

    def test_defaults_and_overrides(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = self.write_config(directory, {"port": 1234, "portMidi": 1235})
            config = ui.load_config(path)
            self.assertEqual(config.host, "127.0.0.1")
            self.assertEqual(config.port, 1234)
            self.assertEqual(config.portMidi, 1235)
            self.assertEqual(config.scale, 1)
            self.assertEqual(config.fonts, ui.DEFAULT_FONTS)
            self.assertEqual(config.drumkits, ui.DEFAULT_DRUMKITS_PATH)

            path = self.write_config(
                directory,
                {"port": 1235, "portMidi": 1236, "display": {"scale": 2}, "fonts": {"1": {"height": 9, "advance": 7}, "8": {"height": 10, "advance": 8}}},
            )
            config = ui.load_config(path)
            self.assertEqual(config.portMidi, 1236)
            self.assertEqual(config.scale, 2)
            self.assertEqual(config.fonts[1], ui.FontMetrics(9, 7))
            self.assertEqual(config.fonts[8], ui.FontMetrics(10, 8))
            self.assertEqual(config.fonts[2], ui.DEFAULT_FONTS[2])

    def test_bad_configuration_is_rejected(self) -> None:
        bad_values = [
            {},
            {"port": 5000},
            {"portMidi": 5001},
            {"port": 0, "portMidi": 5001},
            {"port": True, "portMidi": 5001},
            {"port": 5000, "portMidi": 0},
            {"port": 5000, "portMidi": True},
            {"port": 5000, "portMidi": 65536},
            {"port": 5000, "portMidi": 5000},
            {"port": 5000, "portMidi": 5001, "display": {"scale": 0}},
            {"port": 5000, "portMidi": 5001, "fonts": {"1": {"height": 0, "advance": 6}}},
            {"port": 5000, "portMidi": 5001, "fonts": {"256": {"height": 8, "advance": 6}}},
            {"port": 5000, "portMidi": 5001, "drumkits": ""},
            {"port": 5000, "portMidi": 5001, "drumkits": 42},
        ]
        with tempfile.TemporaryDirectory() as directory:
            for value in bad_values:
                with self.subTest(value=value):
                    with self.assertRaises(ui.ConfigurationError):
                        ui.load_config(self.write_config(directory, value))
            path = Path(directory) / "broken.json"
            path.write_text("{", encoding="utf-8")
            with self.assertRaises(ui.ConfigurationError):
                ui.load_config(path)


class NoteLoadingTests(unittest.TestCase):
    def test_loads_direct_and_input_note_codes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "drumkits.xml"
            path.write_text(
                """<config><notes>
                <note code="0x26" id="snare" name="Caisse Claire" />
                <note id="HH_o" name="Charleston i">
                  <input code="0x1A" /><input code="0x16" />
                </note>
                </notes></config>""",
                encoding="utf-8",
            )
            notes = ui.load_notes(path)

        self.assertEqual([note.code for note in notes], [0x26, 0x1A])
        self.assertEqual(notes[0].label, "Caisse Claire (0x26)")
        self.assertEqual(notes[1].label, "Charleston i (0x1A)")

    def test_supplied_drumkits_contains_every_note(self) -> None:
        notes = ui.load_notes(ui.DEFAULT_DRUMKITS_PATH)
        root = ET.parse(ui.DEFAULT_DRUMKITS_PATH).getroot()
        expected_count = len(root.find("notes").findall("note"))
        self.assertEqual(len(notes), expected_count)
        self.assertIn(0x1A, [note.code for note in notes])
        self.assertIn(0x2E, [note.code for note in notes])

    def test_invalid_note_definitions_are_rejected(self) -> None:
        invalid_documents = [
            "<config />",
            "<config><notes><note id=\"missing\" /></notes></config>",
            "<config><notes><note code=\"0x80\" /></notes></config>",
            "<config><notes><note code=\"xyz\" /></notes></config>",
            "<config><notes>",
        ]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "drumkits.xml"
            for document in invalid_documents:
                with self.subTest(document=document):
                    path.write_text(document, encoding="utf-8")
                    with self.assertRaises(ui.ConfigurationError):
                        ui.load_notes(path)


class FakeCanvas:
    def __init__(self) -> None:
        self.items = []
        self.background = None

    def delete(self, _what: str) -> None:
        self.items.clear()

    def configure(self, **kwargs) -> None:
        if "background" in kwargs:
            self.background = kwargs["background"]

    def create_rectangle(self, *coords, **kwargs) -> None:
        self.items.append((coords, kwargs))


class DrawingTests(unittest.TestCase):
    def test_clipping_and_bitmap_rendering_use_logical_coordinates(self) -> None:
        canvas = FakeCanvas()
        drawing = ui.TkDrawing(canvas, 2, ui.DEFAULT_FONTS)
        canvas.items.clear()
        drawing.apply(ui.DrawCommand("rect", (158, 126, 10, 10, True, (1, 2, 3), True, (4, 5, 6))))
        self.assertTrue(canvas.items)
        for coords, _kwargs in canvas.items:
            self.assertGreaterEqual(coords[0], 0)
            self.assertGreaterEqual(coords[1], 0)
            self.assertLessEqual(coords[2], 320)
            self.assertLessEqual(coords[3], 256)

        canvas.items.clear()
        drawing.apply(ui.DrawCommand("line", (0, 0, 159, 127, True, (0, 0, 0))))
        self.assertTrue(canvas.items)
        canvas.items.clear()
        drawing.apply(ui.DrawCommand("text", (0, 0, "A?", 1, (0, 0, 0), True)))
        self.assertTrue(canvas.items)
        self.assertTrue(all(item[1]["outline"] == "" for item in canvas.items))


class KeyboardTests(unittest.TestCase):
    def setUp(self) -> None:
        self.simulator = ui.TkSimulator.__new__(ui.TkSimulator)
        self.simulator.root = Mock()
        self.simulator.root.after.return_value = "repeat-timer"
        self.simulator.root.after_idle.return_value = "release-timer"
        self.simulator.server = Mock()
        self.simulator.server.connection_token.return_value = 7
        self.simulator.server.is_connected.return_value = True
        self.simulator.server.send_button.return_value = True
        self.simulator._closed = False
        self.simulator._active_button = None
        self.simulator._active_token = None
        self.simulator._active_widget = None
        self.simulator._active_key = None
        self.simulator._pending_key_release = None
        self.simulator._repeat_timer = None
        self.simulator._key_release_timer = None
        self.simulator._poll_timer = None

    @staticmethod
    def key_event(keysym: str, event_time: int) -> SimpleNamespace:
        return SimpleNamespace(keysym=keysym, time=event_time)

    def sent_buttons(self) -> list[tuple[int, int]]:
        return [
            (call.args[0], call.args[1])
            for call in self.simulator.server.send_button.call_args_list
        ]

    def run_pending_key_release(self) -> None:
        callback, *args = self.simulator.root.after_idle.call_args.args
        callback(*args)

    def test_keyboard_mapping(self) -> None:
        self.assertEqual(
            ui.KEY_BUTTON_IDS,
            {
                "Return": ui.BUTTON_IDS["ENTER"],
                "Escape": ui.BUTTON_IDS["ESC"],
                "Left": ui.BUTTON_IDS["LEFT"],
                "Right": ui.BUTTON_IDS["RIGHT"],
                "Up": ui.BUTTON_IDS["PLUS"],
                "Down": ui.BUTTON_IDS["MINUS"],
            },
        )

    def test_key_press_and_release_match_button_protocol(self) -> None:
        press = self.key_event("Return", 10)
        self.assertEqual(self.simulator._key_press(press), "break")
        self.assertEqual(self.sent_buttons(), [(ui.BUTTON_IDS["ENTER"], ui.BTN_PUSH)])
        self.simulator.root.after.assert_called_once_with(200, self.simulator._repeat_button)

        self.simulator._key_release(self.key_event("Return", 11))
        self.assertEqual(len(self.sent_buttons()), 1)
        self.run_pending_key_release()
        self.assertEqual(
            self.sent_buttons(),
            [
                (ui.BUTTON_IDS["ENTER"], ui.BTN_PUSH),
                (ui.BUTTON_IDS["ENTER"], ui.BTN_PRESSED),
            ],
        )
        self.assertIsNone(self.simulator._active_button)
        self.simulator.root.after_cancel.assert_called_with("repeat-timer")

    def test_auto_repeat_pair_keeps_one_interaction_alive(self) -> None:
        self.simulator._key_press(self.key_event("Left", 100))
        self.simulator._key_release(self.key_event("Left", 200))
        release_callback, *release_args = self.simulator.root.after_idle.call_args.args

        # X11 auto-repeat supplies this press immediately after the release,
        # with the same timestamp.  It must not emit another push or release.
        self.simulator._key_press(self.key_event("Left", 200))
        release_callback(*release_args)  # A canceled callback is also harmless.
        self.assertEqual(self.sent_buttons(), [(ui.BUTTON_IDS["LEFT"], ui.BTN_PUSH)])
        self.assertEqual(self.simulator._active_key, "Left")

        self.simulator._repeat_button()
        self.assertEqual(
            self.sent_buttons(),
            [
                (ui.BUTTON_IDS["LEFT"], ui.BTN_PUSH),
                (ui.BUTTON_IDS["LEFT"], ui.BTN_REPEAT),
            ],
        )
        self.simulator._key_release(self.key_event("Left", 201))
        self.run_pending_key_release()
        self.assertEqual(self.sent_buttons()[-1], (ui.BUTTON_IDS["LEFT"], ui.BTN_PRESSED))

    def test_second_key_and_mouse_release_do_not_interrupt_key(self) -> None:
        self.simulator._key_press(self.key_event("Up", 10))
        self.simulator._key_press(self.key_event("Right", 11))
        self.simulator._button_release(SimpleNamespace())
        self.assertEqual(self.sent_buttons(), [(ui.BUTTON_IDS["PLUS"], ui.BTN_PUSH)])
        self.assertEqual(self.simulator._active_key, "Up")

        self.simulator._key_release(self.key_event("Up", 12))
        self.run_pending_key_release()
        self.assertEqual(
            self.sent_buttons(),
            [
                (ui.BUTTON_IDS["PLUS"], ui.BTN_PUSH),
                (ui.BUTTON_IDS["PLUS"], ui.BTN_PRESSED),
            ],
        )

    def test_unmapped_key_is_ignored(self) -> None:
        event = self.key_event("a", 10)
        self.assertIsNone(self.simulator._key_press(event))
        self.assertIsNone(self.simulator._key_release(event))
        self.simulator.server.send_button.assert_not_called()

    def test_mouse_interaction_still_works(self) -> None:
        widget = Mock()
        self.simulator._button_press(ui.BUTTON_IDS["ESC"], SimpleNamespace(widget=widget))
        self.simulator._button_release(SimpleNamespace())
        self.assertEqual(
            self.sent_buttons(),
            [
                (ui.BUTTON_IDS["ESC"], ui.BTN_PUSH),
                (ui.BUTTON_IDS["ESC"], ui.BTN_PRESSED),
            ],
        )
        widget.grab_set.assert_called_once_with()
        widget.grab_release.assert_called_once_with()


class MidiControlTests(unittest.TestCase):
    def setUp(self) -> None:
        self.simulator = ui.TkSimulator.__new__(ui.TkSimulator)
        self.simulator.note_codes = [0x26, 0x28]
        self.simulator.note_selector = Mock()
        self.simulator.note_selector.current.return_value = 1
        self.simulator.velocity_entry = Mock()
        self.simulator.velocity_entry.get.return_value = "64"
        self.simulator.midi_server = Mock()
        self.simulator.midi_server.connection_token.return_value = 7
        self.simulator.midi_server.send_note_on.return_value = True
        self.simulator.midi_status_label = Mock()

    def test_send_uses_selected_note_and_velocity(self) -> None:
        self.simulator._send_note_on()
        self.simulator.midi_server.send_note_on.assert_called_once_with(0x28, 64, 7)

    def test_invalid_velocity_does_not_send(self) -> None:
        for value in ("", "abc", "-1", "128", "1.5"):
            with self.subTest(value=value):
                self.simulator.velocity_entry.get.return_value = value
                self.simulator.midi_server.send_note_on.reset_mock()
                self.simulator._send_note_on()
                self.simulator.midi_server.send_note_on.assert_not_called()

    def test_disconnected_client_does_not_send(self) -> None:
        self.simulator.midi_server.connection_token.return_value = None
        self.simulator._send_note_on()
        self.simulator.midi_server.send_note_on.assert_not_called()


class NetworkTests(unittest.TestCase):
    def test_socket_ack_and_serialized_button_frames(self) -> None:
        port = unused_port()
        port_midi = unused_port()
        while port_midi == port:
            port_midi = unused_port()
        config = ui.SimulatorConfig(
            host="127.0.0.1",
            port=port,
            portMidi=port_midi,
            scale=1,
            fonts=dict(ui.DEFAULT_FONTS),
        )
        events = queue.Queue()
        logger = logging.getLogger(f"network-test-{id(self)}")
        logger.addHandler(logging.NullHandler())
        server = ui.NetworkServer(config, events, logger)
        client = None
        try:
            server.start()
            client = socket.create_connection(("127.0.0.1", port), timeout=2)
            client.settimeout(2)
            # Connection notifications must have the same (kind, value) shape
            # as drawing notifications consumed by TkSimulator.
            self.assertEqual(events.get(timeout=1), ("reset", None))
            self.assertEqual(events.get(timeout=1), ("status", "Client connected"))
            frame = make_frame(bytes((ui.SC_BACKGROUND, 1, 2, 3)))
            client.sendall(frame[:2])
            client.sendall(frame[2:])
            self.assertEqual(receive_exact(client, len(ui.ACK_FRAME)), ui.ACK_FRAME)

            # Two coalesced envelopes produce two ACKs in order.
            client.sendall(frame + frame)
            self.assertEqual(receive_exact(client, 2 * len(ui.ACK_FRAME)), ui.ACK_FRAME * 2)

            self.assertTrue(server.send_button(ui.BUTTON_IDS["LEFT"], ui.BTN_PUSH))
            self.assertEqual(
                receive_exact(client, 8),
                bytes.fromhex("8A B4 CC E5 08 0B 40 00"),
            )
        finally:
            if client is not None:
                client.close()
            server.close()


class MidiServerTests(unittest.TestCase):
    def test_note_on_bytes_and_reconnect_lifecycle(self) -> None:
        port = unused_port()
        logger = logging.getLogger(f"midi-server-test-{id(self)}")
        logger.addHandler(logging.NullHandler())
        server = ui.MidiServer("127.0.0.1", port, logger)
        clients = []
        try:
            self.assertIsNone(server.connection_token())
            self.assertFalse(server.send_note_on(0x26, 100))
            server.start()
            first = socket.create_connection(("127.0.0.1", port), timeout=2)
            clients.append(first)
            first.settimeout(2)
            self.assertTrue(wait_until(server.is_connected))
            first_token = server.connection_token()
            self.assertIsNotNone(first_token)

            # No unsolicited bytes, ACK, or framing are added to the MIDI stream.
            first.settimeout(0.15)
            with self.assertRaises(socket.timeout):
                first.recv(1)
            first.settimeout(2)
            self.assertTrue(server.send_note_on(0x26, 100, first_token))
            self.assertEqual(receive_exact(first, 3), bytes((0x90, 0x26, 100)))
            self.assertTrue(server.send_note_on(0x28, 64, first_token))
            self.assertEqual(receive_exact(first, 3), bytes((0x90, 0x28, 64)))

            # Client bytes are not consumed as a protocol; the connection stays
            # active until the client itself disconnects.
            first.sendall(b"not a protocol message")
            time.sleep(0.1)
            self.assertTrue(server.is_connected(first_token))
            first.close()
            self.assertTrue(wait_until(lambda: not server.is_connected()))
            self.assertFalse(server.send_note_on(0x26, 100, first_token))

            second = socket.create_connection(("127.0.0.1", port), timeout=2)
            clients.append(second)
            second.settimeout(2)
            self.assertTrue(wait_until(server.is_connected))
            second_token = server.connection_token()
            self.assertNotEqual(second_token, first_token)
            self.assertFalse(server.send_note_on(0x26, 100, first_token))
            self.assertTrue(server.send_note_on(0x3C, 127, second_token))
            self.assertEqual(receive_exact(second, 3), bytes((0x90, 0x3C, 127)))
            second.close()
            self.assertTrue(wait_until(lambda: not server.is_connected()))
        finally:
            for client in clients:
                client.close()
            server.close()

    def test_note_and_velocity_validation(self) -> None:
        server = ui.MidiServer("127.0.0.1", unused_port(), logging.getLogger("midi-validation"))
        try:
            for note, velocity in ((-1, 100), (128, 100), (60, -1), (60, 128)):
                with self.subTest(note=note, velocity=velocity):
                    with self.assertRaises(ValueError):
                        server.send_note_on(note, velocity)
        finally:
            server.close()


if __name__ == "__main__":
    unittest.main()
