"""Compare sampled clip palettes to bone poses stored by Win32 CAPoseMemorizer."""

import argparse
import json
import math
import runpy
import struct
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from native_save import chunks, field, read_save

actor_reader = runpy.run_path(str(ROOT / "tools/export-native-actor.py"))


def product(a, b):
    return [sum(a[row * 4 + k] * b[k * 4 + col] for k in range(4))
            for row in range(4) for col in range(4)]


def transform(p, q):
    x, y, z, w = q
    return [1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w), p[0],
            2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w), p[1],
            2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y), p[2],
            0, 0, 0, 1]


def compare(save, palette, head_attachment, complete, expected):
    data = read_save(save)
    actor = actor_reader["export_actor"](data, complete)
    _, bones, _ = actor_reader["inspect_actor"](data)
    if actor["clip"] != expected:
        raise ValueError(f"{save}: expected clip {expected}")
    skeleton = field(field((complete / "Skeletons/8").read_bytes(), 1), 1)
    records = [bone for _, bone in chunks(skeleton)]
    binds = field(field(field((complete / "Binds/1793").read_bytes(), 1), 4), 2)
    angle = actor["yawRadians"] * 0.5
    world = transform(actor["position"], (0, 0, math.sin(angle), math.cos(angle)))
    if len(palette) != 46 or len(binds) != 46 * 64:
        raise ValueError("unexpected palette dimensions")
    globals_ = []
    on_leg = []
    errors = [[], []]
    for i, sampled in enumerate(palette):
        bone = bones[i]
        parent = bone[0]
        local = transform(bone[1:4], bone[4:8])
        global_ = product(globals_[parent], local) if parent >= 0 else local
        globals_.append(global_)
        scale = [0.0] * 16
        scale[0], scale[5], scale[10] = struct.unpack("<3f", field(records[i], 5))
        scale[15] = 1
        inverse = struct.unpack_from("<16f", binds, i * 64)
        measured = product(global_, product(scale, inverse))
        predicted = product(world, sampled)
        # CATerrain solves the three leg joints after clip sampling. Every
        # descendant of those thighs inherits the solve in the full native pose.
        name = bytes(field(records[i], 1))
        terrain_solved = name in (b"L_Thigh", b"R_Thigh") or (parent >= 0 and on_leg[parent])
        on_leg.append(terrain_solved)
        errors[int(terrain_solved)].append(max(abs(a - b) for a, b in zip(measured, predicted)))
    print(f"clip {expected}: {len(errors[0])} unaffected bones, max world matrix error {max(errors[0]):.8g}; "
          f"{len(errors[1])} terrain-adjusted leg bones, max difference {max(errors[1]):.8g}")
    head_error = max(abs(a - b) for a, b in zip(globals_[12], product(world, head_attachment)))
    print(f"head attachment: max world matrix error {head_error:.8g}")
    if head_error > 0.00005:
        raise ValueError("head placement differs from the native bone 12")
    if max(errors[0]) > 0.00005:
        raise ValueError("clip sampling differs from the native saved pose")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("palettes", type=Path)
    cli.add_argument("before", type=Path)
    cli.add_argument("after", type=Path)
    cli.add_argument("--complete", required=True, type=Path)
    args = cli.parse_args()
    stand, crouch = json.loads(args.palettes.read_text())
    stand_head, crouch_head = json.loads(args.palettes.with_name("head-attachments.json").read_text())
    compare(args.before, stand, stand_head, args.complete, 687)
    compare(args.after, crouch, crouch_head, args.complete, 685)
