"""Read the active player's tactical camera from a Reconstruction mission save.

The format is pinned to Reconstruction 37357c5 (FileIO/BasicChunk1.cpp,
Cruncher.cpp, Main/iSaveManager.h, iMission.h, PlayerTracker.h and Camera.cpp).
This diagnostic reads native saves without loading game code or assets.
"""

import argparse
import json
import math
import struct
from pathlib import Path

from native_save import field, read_mission, read_save, uint32


PLAYER_TRACKER = 0xB2022800
TACTICAL_CAMERA = 0xF2221130


def read_camera(data):
    mission_base, body = read_mission(data, {PLAYER_TRACKER, TACTICAL_CAMERA})
    active_player = uint32(field(mission_base, 11))
    player_camera = uint32(field(body(active_player, PLAYER_TRACKER), 10))
    base_camera = field(body(player_camera, TACTICAL_CAMERA), 1)
    record = field(base_camera, 6)
    if len(record) != 32:
        raise ValueError("unexpected camera placement size")
    placement = struct.unpack("<8f", record)
    if not all(math.isfinite(value) for value in placement):
        raise ValueError("camera placement contains a nonfinite value")
    rod, pitch, yaw, roll, fov, x, y, z = placement
    return {"activePlayerCamera": {"anchor": [x, y, z], "rod": rod,
                                   "pitch": pitch, "yaw": yaw, "roll": roll, "fov": fov}}


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("save", type=Path, help="raw restart.sav or named slot game.sav")
    args = parser.parse_args()
    try:
        result = read_camera(read_save(args.save))
    except (OSError, ValueError) as error:
        parser.exit(1, f"Cannot read camera: {error}\n")
    print(json.dumps(result, allow_nan=False))


if __name__ == "__main__":
    main()
