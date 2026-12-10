"""Export the first player actor from a pinned, stationary Entrance mission slot."""

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32
from native_stance import WORLD, WORLD_PLAYER, PERK_TREE, PERK, saved_stance, stance_costs


PLAYER, TRACKER, UNIT = 0xB2022800, 0x12221220, 0x0251101C
MODEL, MISSION_UNIT, RPG_UNIT, SKILL = 0x02511000, 0x02511016, 0x24051150, 0x24051151
SKELETON, SEQUENCE, MEMORY = 0x01321150, 0x01321154, 0x11941151
TERRAIN, ANIMATION, STAND, LINEAR = 0x11651140, 0x01321155, 0x12041189, 0x01321151
CLIP_DIGESTS = {
    290: "664d9b3831dd93c287accb1b317392920e33e23be8cae0454eb92007acd9f5fe",
    687: "b972378e05670f3fb910303f7dbdc2607bf1901ebcf441de66271686f19858c9",
    685: "963e7bef1782baffc89ab4dab48eeedb9c5e5527989541f735691843b6c9260d",
}


def floats(data, count):
    if len(data) != count * 4:
        raise ValueError("unexpected float record size")
    values = struct.unpack(f"<{count}f", data)
    if not all(map(math.isfinite, values)):
        raise ValueError("nonfinite transform")
    return values


def dbref(obj, tag):
    return uint32(field(field(obj, tag), 1))


def actor_graph(data, slot=0):
    classes = {PLAYER, TRACKER, UNIT, MODEL, MISSION_UNIT, RPG_UNIT, SKILL,
               SKELETON, SEQUENCE, MEMORY, TERRAIN, ANIMATION, STAND, LINEAR, WORLD, WORLD_PLAYER,
               PERK_TREE, PERK}
    mission, body = read_mission(data, classes)

    def follow(obj, tag, kind):
        return body(uint32(field(obj, tag)), kind)

    player = follow(mission, 11, PLAYER)
    units = list(chunks(field(player, 7)))
    if not 0 <= slot < len(units) or units[slot][0] != 1:
        raise ValueError("player-unit tracker absent")
    tracker = body(uint32(units[slot][1]), TRACKER)
    base = field(follow(tracker, 3, UNIT), 2)
    position = uint32(field(field(field(base, 5), 2), 1))
    model = follow(base, 13, MODEL)
    rpg = follow(follow(base, 2, MISSION_UNIT), 23, RPG_UNIT)
    skills = [uint32(v) for tag, v in chunks(field(field(rpg, 2), 3)) if tag == 1]
    if len(skills) <= 10:
        raise ValueError("no action point cell")
    ap = body(skills[10], SKILL)
    hp = body(skills[9], SKILL)  # ST_VP immediately precedes ST_AP in ESkillType.
    cap, = struct.unpack("<i", field(ap, 5))
    current, = struct.unpack("<i", field(ap, 6))
    max_health, = struct.unpack("<i", field(hp, 5))
    health, = struct.unpack("<i", field(hp, 6))
    frozen = bytes(field(ap, 8))
    health_frozen = bytes(field(hp, 8))
    if frozen not in (b"\x00", b"\x01") or health_frozen not in (b"\x00", b"\x01"):
        raise ValueError("invalid dynamic skill freeze flag")
    result = {
        "name": bytes(field(field(rpg, 3), 2)).decode("utf-16le"), "persona": dbref(rpg, 5),
        "geometry": dbref(model, 2), "materials": [dbref(model, k) for k in range(3, 7)],
        "skeleton": dbref(model, 10), "gridPose": position >> 30,
        "gridCell": [position & 255, (position >> 8) & 255], "gridDirection": (position >> 27) & 7,
        "actionPoints": cap if frozen == b"\x01" else min(current, cap),
        "health": max_health if health_frozen == b"\x01" else min(health, max_health),
        "maxHealth": max_health,
        "stance": saved_stance(mission, rpg, body, current, cap, frozen == b"\x01", position >> 30),
    }
    identities = [("Fritz",54,1793,8), ("Rocco",53,1857,8), ("Klaus",14,1792,8)]
    if slot >= len(identities) or (result["name"], result["persona"], result["geometry"], result["skeleton"]) != identities[slot]:
        raise ValueError("unsupported player tracker identity or model")
    return result, field(base, 19), body, follow

class MissingPoseCache(ValueError):
    """The native slot has no terrain-adjusted pose from which to locate this actor."""


def inspect_actor(data, slot=0):
    result, animator, body, follow = actor_graph(data, slot)

    def active_input(sequence):
        segments = list(chunks(field(sequence, 2)))
        if len(segments) != 1 or segments[0][0] != 1:
            raise ValueError("unsupported blending or empty animation sequence")
        return uint32(field(segments[0][1], 2))

    sequence = follow(follow(animator, 33, SKELETON), 2, SEQUENCE)
    memorizer = body(active_input(sequence), MEMORY)
    inner = follow(memorizer, 3, SEQUENCE)
    terrain = body(active_input(inner), TERRAIN)
    clip = follow(terrain, 2, ANIMATION)
    stand = follow(clip, 3, STAND)
    func = follow(clip, 6, LINEAR)
    source_id = dbref(clip, 4)
    if source_id not in CLIP_DIGESTS or any(bytes(field(clip, k)) != b"\x00" for k in (8, 10, 17)):
        raise ValueError("unsupported clip, looping or root motion")
    if floats(field(clip, 16), 3) != (0, 0, 0):
        raise ValueError("unsupported animation root shift")

    # CAPoseMemorizer computes memory at tMemory. CAnimation clamps that time,
    # then CAFunctionLinear evaluates the normalized progress.
    clock = uint32(field(memorizer, 1))
    t0, t1 = uint32(field(func, 1)), uint32(field(func, 2))
    v0, = floats(field(func, 4), 1)
    v1, = floats(field(func, 3), 1)
    if t1 < t0 or not (0 <= v0 <= 1 and 0 <= v1 <= 1):
        raise ValueError("unsupported playback curve")
    fraction = min(1, max(0, (clock - t0) / (t1 - t0))) if t1 > t0 else 0
    progress = v0 + fraction * (v1 - v0)
    cached = field(memorizer, 4)
    count = uint32(field(cached, 1))
    if count == 0:
        raise MissingPoseCache("empty native terrain-adjusted pose cache")
    records = field(cached, 2)
    if count != 63 or len(records) != count * 44:
        raise ValueError("unexpected cached skeleton pose")
    bones = list(struct.iter_unpack("<i10f", records))
    if bones[0][0] != -1 or any(parent < -1 or parent >= i or not all(map(math.isfinite, values))
                                  for i, (parent, *values) in enumerate(bones)):
        raise ValueError("invalid cached bone pose")
    angle, = floats(field(stand, 3), 1)
    result.update(clip=source_id, progress=progress, animationPose=uint32(field(animator, 30)),
                  yawRadians=angle, intervalMs=t1 - t0)
    return result, bones, floats(field(stand, 2), 3)


def export_actor(data, complete, slot=0):
    result, bones, stand = inspect_actor(data, slot)
    path = complete / "Animations" / str(result["clip"])
    animation = path.read_bytes()
    if hashlib.sha256(animation).hexdigest() != CLIP_DIGESTS[result["clip"]]:
        raise ValueError("clip bytes differ from pinned Complete data")
    main = field(animation, 1)
    hdr = field(main, 1)
    length, = floats(field(hdr, 2), 1)
    raw = field(field(main, 2), 2)
    # In the validated clips there is exactly one root channel, belonging to Hip.
    key = length * result["progress"]
    first = math.floor(key)
    second = min(math.ceil(length), first + 1)
    blend = (key - first) / min(1, length - first) if first < length else 0
    a = struct.unpack_from("<3f", raw, first * 28)
    b = struct.unpack_from("<3f", raw, second * 28)
    hip = [(1 - blend) * x + blend * y for x, y in zip(a, b)]
    yaw = result["yawRadians"]
    x, y, _ = stand
    expected_x = x + math.cos(yaw) * hip[0] - math.sin(yaw) * hip[1]
    expected_y = y + math.sin(yaw) * hip[0] + math.cos(yaw) * hip[1]
    if abs(expected_x - bones[0][1]) > 0.0001 or abs(expected_y - bones[0][2]) > 0.0001:
        raise ValueError("saved hip XY differs from sampled clip under the actor transform")
    # CATerrain::GetFrame adjusts the hip vertically. The saved pose owns
    # that correction; GetPos(unit) reports a different, grid-center height.
    result["position"] = [x, y, bones[0][3] - hip[2]]
    result["stance"].update(stance_costs(complete / "game.db"))
    result["saveSha256"] = hashlib.sha256(data).hexdigest()
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("--complete", required=True, type=Path)
    parser.add_argument("--stance-only", action="store_true", help="read the RPG state independently of the active clip")
    args = parser.parse_args()
    try:
        data = read_save(args.save)
        if args.stance_only:
            result = actor_graph(data)[0]
            result["saveSha256"] = hashlib.sha256(data).hexdigest()
            result["stance"].update(stance_costs(args.complete / "game.db"))
        else:
            result = export_actor(data, args.complete)
    except MissingPoseCache as error:
        parser.exit(3, f"Cannot export actor: {error}\n")
    except (OSError, ValueError, struct.error) as error:
        parser.exit(1, f"Cannot export actor: {error}\n")
    print(json.dumps(result, allow_nan=False))


if __name__ == "__main__":
    main()
