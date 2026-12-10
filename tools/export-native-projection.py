"""Print tactical camera parameters from a Reconstruction raw or named-slot save."""

import argparse
import math
import struct
from pathlib import Path

from native_save import field, read_mission, read_save, uint32


def projection_parameters(data, with_controls=False):
    tracker_type, camera_type = 0xB2022800, 0xF2221130
    mission, body = read_mission(data, {tracker_type, camera_type})
    tracker = body(uint32(field(mission, 11)), tracker_type)
    tactical = body(uint32(field(tracker, 10)), camera_type)
    camera = field(tactical, 1)

    def floats(tag, count):
        blob = field(camera, tag)
        if len(blob) != count * 4:
            raise ValueError(f"invalid camera field {tag}")
        return struct.unpack("<" + "f" * count, blob)

    rod, pitch, yaw, roll, fov, x, y, z = floats(6, 8)
    params = (x, y, z, rod, pitch, yaw, roll, fov, *floats(4, 1), *floats(5, 1),
              *floats(8, 4), *floats(9, 3))
    if with_controls:
        # CBaseCamera tags 7/13 and CCamera tag 6 hold the live hard/zone/soft limits.
        hard = struct.unpack("<4f?3x9f", field(camera, 7))
        soft = struct.unpack("<4f?3x9f", field(tactical, 6))
        params += (*hard[:4], *soft[:4], *hard[7:], *floats(13, 4))
    if not all(map(math.isfinite, params)):
        raise ValueError("nonfinite camera parameter")
    return params


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("--with-controls", action="store_true")
    args = parser.parse_args()
    try:
        params = projection_parameters(read_save(args.save), args.with_controls)
    except (OSError, ValueError, struct.error) as error:
        parser.exit(1, f"Cannot export camera: {error}\n")
    print(" ".join(format(v, ".9g") for v in params))
