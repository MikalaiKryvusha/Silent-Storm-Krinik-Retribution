"""Controls for the read-only camera observer. Fixtures contain no game data."""

import runpy
import struct
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import native_save

reader = runpy.run_path(str(ROOT / "tools/read-native-camera.py"))
read_camera = reader["read_camera"]


def u32(value):
    return struct.pack("<I", value)


def record(data):
    length = len(data) * 2
    header = bytes([length]) if length < 256 else u32(length | 1)
    return header + data


def chunk(tag, data):
    return bytes([tag]) + record(data)


def placement(x):
    return chunk(1, chunk(6, struct.pack("<8f", 25, -1, -2, 0, 35, x, 2, 3)))


def fixture(x=7, camera_ref=40, root_ref=10):
    # The cinematic camera is deliberately first; two unrelated cameras remain
    # perfectly valid even when the active player's pointer is broken.
    objects = [
        (0xF2221130, 30, placement(99)),
        (0xB251121B, 10, chunk(1, chunk(11, u32(20)) + chunk(18, u32(30)))),
        (0xB2022800, 20, chunk(10, u32(camera_ref))),
        (0xF2221130, 40, placement(x)),
    ]
    refs = b"".join(struct.pack("<IIB", kind, addr, 1) for kind, addr, _ in objects)
    bodies = b"".join(chunk(1, chunk(0, u32(addr)) + chunk(1, body))
                      for _, addr, body in objects)
    return (chunk(4, u32(1)) + chunk(1, chunk(2, chunk(1, u32(root_ref))))
            + chunk(0, refs) + chunk(2, bodies))


class CameraReaderTest(unittest.TestCase):
    def test_reads_only_the_referenced_player_camera(self):
        for x in (7, -23.5):
            self.assertEqual(read_camera(fixture(x))["activePlayerCamera"]["anchor"], [x, 2, 3])

    def test_reads_slot_after_short_and_long_mod_names(self):
        for magic in (0x828CA022, 0x818B9F21):
            header = u32(magic) + u32(2) + bytes(320 * 200 * 4)
            slot = header + record(b"mod") + record(b"x" * 150) + fixture()
            self.assertEqual(read_camera(slot), read_camera(fixture()))

    def test_literal_packed_payloads_and_short_input(self):
        compressed = b""
        for tag, payload in native_save.chunks(fixture()):
            if tag in (0, 1, 2):
                # StorePack emits one zero control bit per literal.
                groups = [b"\x00" + bytes(payload[i:i + 8]) for i in range(0, len(payload), 8)]
                payload = u32(len(payload)) + b"".join(groups)
            compressed += chunk(tag, payload)
        self.assertEqual(read_camera(compressed + chunk(3, b"A3\0")), read_camera(fixture()))
        for payload in (u32(2) + b"\x00A", u32(100_000_001), b"\x00"):
            with self.assertRaises(ValueError):
                native_save.unpack(payload)

    def test_rejects_bad_graph_and_framing(self):
        shadowed = b"".join(chunk(tag, bytes(payload) + (struct.pack("<IIB", 123, 40, 0) if tag == 0 else b""))
                            for tag, payload in native_save.chunks(fixture()))
        inputs = [
            shadowed,
            fixture(camera_ref=20), fixture(camera_ref=999), fixture(root_ref=30),
            fixture(x=float("nan")), fixture()[:-1], fixture() + chunk(0, b""),
            fixture() + chunk(3, b"bad"), fixture() + chunk(3, b"A3\0"),
        ]
        for index, data in enumerate(inputs):
            with self.subTest(case=index), self.assertRaises(ValueError):
                read_camera(data)


if __name__ == "__main__":
    unittest.main()
