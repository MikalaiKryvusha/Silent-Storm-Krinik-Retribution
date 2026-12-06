"""Export the active mission's terrain grids from a pinned Reconstruction save."""

import argparse
import hashlib
import json
import math
import struct
import tempfile
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32


WORLD = 0x0251101B
TERRAIN_HOLDER = 0xA0562160


def extract_terrain(data):
    base, body = read_mission(data, {WORLD, TERRAIN_HOLDER})
    world = body(uint32(field(base, 10)), WORLD)
    terrain = field(body(uint32(field(world, 25)), TERRAIN_HOLDER), 1)
    cells = [uint32(field(terrain, tag)) for tag in (1, 2)]
    if not all(cells):
        raise ValueError("empty terrain")
    vertices = [n + 1 for n in cells]

    def grid(tag, stride, expected=None):
        array = field(terrain, tag)
        dims = [uint32(field(array, dim)) for dim in (1, 2)]
        if expected is not None and dims != expected:
            raise ValueError("terrain grid dimensions differ from cell dimensions plus one")
        raw = field(array, 3)
        if len(raw) != dims[0] * dims[1] * stride:
            raise ValueError("terrain grid byte count mismatch")
        return dims, raw

    _, heights = grid(5, 2, vertices)
    _, tiles = grid(4, 1, vertices)
    color_dims, bgra = grid(11, 4)
    rgba = bytearray(bgra)
    rgba[0::4] = bgra[2::4]
    rgba[2::4] = bgra[0::4]
    holes = []
    for tag, hole in chunks(field(terrain, 3)):
        if tag != 1:
            raise ValueError("unexpected terrain hole vector entry")
        visible = field(hole, 2)
        if visible not in (b"\x00", b"\x01"):
            raise ValueError("invalid terrain hole visibility")
        height = field(hole, 1)
        if len(height) != 4:
            raise ValueError("invalid terrain hole height")
        points = field(hole, 4)
        count = uint32(field(points, 1))
        xy = field(points, 2) if count else b""
        if len(xy) != count * 8:
            raise ValueError("terrain hole vertex count mismatch")
        polygon = list(struct.iter_unpack("<ff", xy))
        if not all(math.isfinite(coord) for point in polygon for coord in point):
            raise ValueError("nonfinite terrain hole coordinate")
        holes.append({"height": struct.unpack("<i", height)[0],
                      "visible": bool(visible[0]), "polygon": polygon})

    manifest = {
        "cells": cells, "vertices": vertices, "layout": "row-major-yx",
        "height": {"file": "height.u16le", "sha256": hashlib.sha256(heights).hexdigest()},
        "tiles": {"file": "tiles.u8", "sha256": hashlib.sha256(tiles).hexdigest()},
        "averageColor": {"file": "average.rgba8", "dimensions": color_dims,
                         "sha256": hashlib.sha256(rgba).hexdigest()},
        "holes": holes, "saveSha256": hashlib.sha256(data).hexdigest(),
    }
    return manifest, heights, tiles, rgba


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("output", type=Path, help="new directory for terrain.json and its grids")
    args = parser.parse_args()
    try:
        manifest, heights, tiles, rgba = extract_terrain(read_save(args.save))
        if args.output.exists():
            raise ValueError("output directory already exists")
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
            export = Path(tmp) / "terrain"
            export.mkdir()
            (export / "height.u16le").write_bytes(heights)
            (export / "tiles.u8").write_bytes(tiles)
            (export / "average.rgba8").write_bytes(rgba)
            (export / "terrain.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
            export.rename(args.output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Cannot export terrain: {error}\n")
    print(args.output / "terrain.json")


if __name__ == "__main__":
    main()
