"""Synthetic controls for native terrain extraction; run with python -B tests/native_terrain.py."""

import runpy
import struct
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
exporter = runpy.run_path(str(ROOT / "tools/export-native-terrain.py"))
extract = exporter["extract_terrain"]


def u32(value):
    return struct.pack("<I", value)


def chunk(tag, data):
    size = len(data) << 1
    header = bytes([size]) if size < 256 else u32(size | 1)
    return bytes([tag]) + header + data


def array(nx, ny, raw):
    return chunk(1, u32(nx)) + chunk(2, u32(ny)) + chunk(3, raw)


def fixture(world_class=0x0251101B, tile_rows=2, tiles=bytes(range(6)), point_count=3):
    # A two-cell, nonsquare terrain with one triangle-shaped hole.
    points = struct.pack("<6f", 0.125, 0.25, 1.5, 0.5, 1, 0.75)
    polygon = chunk(1, u32(point_count)) + chunk(2, points)
    hole = chunk(1, struct.pack("<i", -7)) + chunk(2, b"\x00") + chunk(4, polygon)
    terrain = (chunk(1, u32(2)) + chunk(2, u32(1)) + chunk(3, chunk(1, hole)) +
               chunk(4, array(3, tile_rows, tiles)) +
               chunk(5, array(3, 2, struct.pack("<6H", 1, 255, 256, 512, 800, 65535))) +
               chunk(11, array(1, 1, bytes([15, 25, 35, 45]))))
    objects = [(10, 0xB251121B, chunk(1, chunk(10, u32(11)))),
               (11, world_class, chunk(25, u32(12))),
               (13, 0xA0562160, b""),  # Decoy with same class.
               (12, 0xA0562160, chunk(1, terrain))]
    entries = b"".join(struct.pack("<IIB", kind, addr, 1) for addr, kind, _ in objects)
    bodies = b"".join(chunk(1, chunk(0, u32(addr)) + chunk(1, obj)) for addr, _, obj in objects)
    return chunk(0, entries) + chunk(1, chunk(2, chunk(1, u32(10)))) + chunk(2, bodies)


class TerrainTest(unittest.TestCase):
    def test_follow_world_and_preserve_rows_signed_holes_and_alpha(self):
        manifest, heights, tiles, rgba = extract(fixture())
        self.assertEqual(manifest["cells"], [2, 1])
        self.assertEqual(manifest["vertices"], [3, 2])
        self.assertEqual(bytes(heights), b"\x01\0\xff\0\0\x01\0\x02\x20\x03\xff\xff")
        self.assertEqual(bytes(tiles), bytes(range(6)))
        self.assertEqual(manifest["holes"], [{"height": -7, "visible": False,
                         "polygon": [(0.125, 0.25), (1.5, 0.5), (1.0, 0.75)]}])
        self.assertEqual(rgba, bytes([35, 25, 15, 45]))
        self.assertEqual(manifest["averageColor"]["dimensions"], [1, 1])

    def test_reject_inconsistent_grids_and_wrong_world(self):
        for kwargs in ({"world_class": 77}, {"tile_rows": 3}, {"tiles": b"x"}, {"point_count": 4}):
            with self.subTest(kwargs=kwargs), self.assertRaises(ValueError):
                extract(fixture(**kwargs))


if __name__ == "__main__":
    unittest.main()
