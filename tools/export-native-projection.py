"""Print tactical camera parameters from a Reconstruction raw or named-slot save."""

import argparse
import math
import struct
from pathlib import Path

from native_save import field, read_mission, read_save, uint32


def projection_parameters(data):
    tracker_type, camera_type = 0xB2022800, 0xF2221130
    mission, body = read_mission(data, {tracker_type, camera_type})
    tracker = body(uint32(field(mission, 11)), tracker_type)
    camera = field(body(uint32(field(tracker, 10)), camera_type), 1)

    def floats(tag, count):
        blob = field(camera, tag)
        if len(blob) != count * 4:
            raise ValueError(f"invalid camera field {tag}")
        return struct.unpack("<" + "f" * count, blob)

    rod, pitch, yaw, roll, fov, x, y, z = floats(6, 8)
    params = (x, y, z, rod, pitch, yaw, roll, fov, *floats(4, 1), *floats(5, 1),
              *floats(8, 4), *floats(9, 3))
    if not all(map(math.isfinite, params)):
        raise ValueError("nonfinite camera parameter")
    return params


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    args = parser.parse_args()
    try:
        params = projection_parameters(read_save(args.save))
    except (OSError, ValueError) as error:
        parser.exit(1, f"Cannot export camera: {error}\n")
    print(" ".join(format(v, ".9g") for v in params))
