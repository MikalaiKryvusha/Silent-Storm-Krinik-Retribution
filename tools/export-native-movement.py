"""Export an observed, settled Entrance path-network layer and Fritz's owned locks."""

import argparse
import hashlib
import json
import math
import struct
import tempfile
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32
from native_stance import WORLD, PERK_TREE, PERK, has_perk, stance_costs


PLAYER, TRACKER, UNIT = 0xB2022800, 0x12221220, 0x0251101C
NETWORK, LAYER, GROUP = 0x01041150, 0x00941130, 0x72952151
MISSION_UNIT, RPG_UNIT = 0x02511016, 0x24051150
NO_DB_RECORD = 0xffffffff


def array2d(record, stride):
    width, height = (uint32(field(record, i)) for i in (1, 2))
    data = field(record, 3)
    if not (0 < width <= 256 and 0 < height <= 256) or len(data) != width * height * stride:
        raise ValueError("invalid native navigation array")
    return width, height, data


def hash_entries(data):
    entries = iter(chunks(data))
    for key_tag, key in entries:
        value = next(entries, None)
        if key_tag != 1 or value is None or value[0] != 2:
            raise ValueError("invalid native navigation hash")
        yield uint32(key), value[1]


def coords(place):
    return (place & 255, (place >> 8) & 255, (place >> 17) & 255)


def check_owned_lock(network, unit_id, place, dynamic):
    index_tag, flag_tag, points_tag = (5, 3, 2) if dynamic else (4, 2, 3)
    matches = [v for k, v in hash_entries(field(network, index_tag)) if k == unit_id]
    if len(matches) != 1 or bytes(field(matches[0], flag_tag)) != b"\x01":
        raise ValueError("expected one active native lock entry for Fritz")
    points = field(matches[0], points_tag)
    if uint32(field(points, 1)) != 1 or coords(uint32(field(points, 2))) != coords(place):
        raise ValueError("actor has a multi-cell lock or a pending path")


def export_grid(save, complete):
    mission, body = read_mission(save, {WORLD, NETWORK, LAYER, GROUP, PLAYER, TRACKER, UNIT,
                                       MISSION_UNIT, RPG_UNIT, PERK_TREE, PERK})
    def follow(obj, tag, klass):
        return body(uint32(field(obj, tag)), klass)

    world = follow(mission, 10, WORLD)
    player = follow(mission, 11, PLAYER)
    trackers = list(chunks(field(player, 7)))
    if not trackers or trackers[0][0] != 1:
        raise ValueError("no first player-unit tracker")
    tracker = body(uint32(trackers[0][1]), TRACKER)
    unit_id = uint32(field(tracker, 3))
    server = body(unit_id, UNIT)
    base = field(server, 2)
    mission_unit = follow(base, 2, MISSION_UNIT)
    rpg = follow(mission_unit, 23, RPG_UNIT)
    if uint32(field(field(rpg, 5), 1)) != 54 or bytes(field(field(rpg, 3), 2)).decode("utf-16le") != "Fritz":
        raise ValueError("expected Fritz in the first player-unit tracker")
    unit_pose = field(base, 5)
    position = field(unit_pose, 2)
    place = uint32(field(position, 1))
    x, y, layer_id = coords(place)
    direction = (place >> 27) & 7
    animator = field(base, 19)
    # SPathPlace keeps the moving bit from the path state even when the actor
    # is idle. CUnitServer serializes the executor and commands separately.
    if (not place & (1 << 16) or place & (1 << 25) or place >> 30 not in (1, 2)
            or any(uint32(field(server, tag)) for tag in (7, 9, 13))
            or any(bytes(flag) != b"\x00" for flag in (
                field(unit_pose, 4), field(base, 4), field(base, 6), field(base, 14),
                field(animator, 9), field(animator, 15), field(animator, 24), field(animator, 26),
                field(animator, 38), field(animator, 46), field(rpg, 16)))
            or uint32(field(field(mission_unit, 30), 1)) != NO_DB_RECORD):
        raise ValueError("expected an integral, stationary unencumbered standing or crouching unit")
    if uint32(field(position, 2)) != uint32(field(world, 16)):
        raise ValueError("unit and world use different path networks")
    network = follow(world, 16, NETWORK)
    layers = list(chunks(field(network, 3)))
    if layer_id >= len(layers) or layers[layer_id][0] != 1:
        raise ValueError("actor layer missing")
    layer = body(uint32(layers[layer_id][1]), LAYER)
    if uint32(field(layer, 2)) != layer_id:
        raise ValueError("native layer index mismatch")
    group = follow(layer, 9, GROUP)
    width, height, tiles = array2d(field(layer, 4), 16)
    if x >= width or y >= height:
        raise ValueError("actor outside navigation array")
    rw, rh, readiness = array2d(field(group, 6), 1)
    if (rw, rh) != ((width + 7) // 8, (height + 7) // 8) or any(v != 2 for v in readiness):
        raise ValueError("navigation regions still require native geometry calculation")
    if uint32(field(group, 14)) or bytes(field(group, 15)) != b"\x00":
        raise ValueError("path recalculation pending")
    check_owned_lock(network, unit_id, place, False)
    check_owned_lock(network, unit_id, place, True)
    cell_start = 16 * (y * width + x)
    if bytes(tiles[cell_start + 8:cell_start + 10]) != b"\x01\x01":
        raise ValueError("native actor lock counts differ from the lock index")
    doors = bytearray(width * height)
    # Conservatively exclude each serialized flipper's open and closed cells.
    # Runtime GetFlippersAt() indexes active objects; this slice never operates a door.
    for tag, obj in chunks(field(network, 9)):
        if tag != 1:
            raise ValueError("invalid flipper vector")
        for part in (3, 4):
            for key, _ in hash_entries(field(obj, part)):
                col, row, lid = coords(key)
                if lid == layer_id:
                    if col >= width or row >= height:
                        raise ValueError("door cell outside layer")
                    doors[row * width + col] = 1
    stack = list(chunks(field(field(world, 1), 2)))
    can_act = not stack
    if stack:
        top = stack[-1][1]
        can_act = (uint32(field(top, 2)) == uint32(field(player, 5))
                   and unit_id in [uint32(v) for _, v in chunks(field(top, 3))])
    can_move = can_act and uint32(field(mission_unit, 8)) == 0
    origin = struct.unpack("<2f", field(group, 4))
    axis = struct.unpack("<2f", field(group, 5))
    if not all(math.isfinite(v) for v in (*origin, *axis)) or axis == (0, 0):
        raise ValueError("invalid layer transform")
    cost = stance_costs(complete / "game.db", 26)
    cheap_walk = has_perk(rpg, body, 35)
    header = struct.pack("<4s10i4f", b"KRNV", 1, width, height, layer_id, x, y, direction,
                         can_move, cheap_walk, cost["baseCostAP"], *origin, *axis)
    result = header + tiles.tobytes() + doors
    manifest = {
        "version": 1, "layer": layer_id, "width": width, "height": height,
        "origin": origin, "axisX": axis, "cell": [x, y], "direction": direction,
        "canMove": can_move, "hasCrouchCostsWalk": cheap_walk, "moveAPRecord": 26,
        "baseCostPresent": cost["baseCostPresent"], "baseCostAP": cost["baseCostAP"],
        "doorCells": sum(doors), "tileStride": 16, "saveSha256": hashlib.sha256(save).hexdigest(),
        "navigationSha256": hashlib.sha256(result).hexdigest(),
    }
    return manifest, result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("save", type=Path)
    cli.add_argument("output", type=Path, help="new directory for native navigation data")
    cli.add_argument("--complete", required=True, type=Path)
    args = cli.parse_args()
    try:
        manifest, data = export_grid(read_save(args.save), args.complete)
        if args.output.exists():
            raise ValueError("output already exists")
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
            folder = Path(tmp) / "movement"
            folder.mkdir()
            (folder / "navigation.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
            (folder / "navigation.bin").write_bytes(data)
            folder.rename(args.output)
    except (OSError, ValueError, struct.error) as error:
        cli.exit(1, f"Cannot export navigation: {error}\n")
    print(args.output / "navigation.json")
