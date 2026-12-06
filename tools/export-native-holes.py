"""Export the active mission's visible terrain-top polygons as a comparison oracle."""
import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32

WORLD, TERRAIN, REGION, PART = 0x0251101B, 0x13051811, 0xA2092180, 0x13051813


def entries(data):
    for tag, payload in chunks(data):
        if tag != 1:
            raise ValueError("unexpected list entry")
        yield payload


def export_groups(data):
    mission, body = read_mission(data, {WORLD, TERRAIN, REGION, PART})
    world = body(uint32(field(mission, 10)), WORLD)
    terrain = body(uint32(field(world, 10)), TERRAIN)
    group_map = {}
    for ref in entries(field(terrain, 6)):
        region = body(uint32(ref), REGION)
        for update in entries(field(region, 4)):
            group = field(update, 2)
            bounds = bytes(field(field(group, 2), 3))
            x, y, x2, y2 = struct.unpack('<4i', bounds)
            if x < 0 or y < 0 or x % 8 or y % 8 or (x2-x, y2-y) != (8, 8):
                raise ValueError("unexpected terrain group bounds")
            polygons = []
            for entry in entries(field(group, 3)):
                part = body(uint32(field(entry, 3)), PART)
                if field(field(part, 2), 3) != bounds:
                    raise ValueError("part points to another group")
                hole = field(part, 3)
                if field(hole, 4) != b"\x01" or uint32(field(hole, 3)) != 0:
                    raise ValueError("expected visible zero-offset terrain top")
                for poly in entries(field(hole, 5)):
                    points = list(struct.iter_unpack('<ff', field(poly, 2)))
                    if len(points) != uint32(field(poly, 1)) or len(points) < 3:
                        raise ValueError("invalid point count")
                    if not all(math.isfinite(a) for pt in points for a in pt):
                        raise ValueError("nonfinite terrain polygon")
                    polygons.append(points)
            key = (x//8, y//8)
            if key in group_map:
                raise ValueError("duplicate top group")
            group_map[key] = polygons
    return {"saveSha256": hashlib.sha256(data).hexdigest(),
            "groups": [{"x": x, "y": y, "polygons": polygons}
                       for (x,y), polygons in sorted(group_map.items())]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        result = export_groups(read_save(args.save))
        with args.output.open('x', encoding='utf-8') as stream:
            json.dump(result, stream)
            stream.write('\n')
    except (OSError, ValueError, struct.error) as error:
        parser.exit(1, f"Could not export native groups: {error}\n")
