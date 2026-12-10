"""Export textured, ordinary static scenery from a specified native scene."""
import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32


WORLD, GAME_VIEW, RENDER_GAME = 0x0251101B, 0x01741140, 0x01941130
NODE, SIMPLE, FILE_GEOMETRY = 0x01741141, 0x02662161, 0x02741123
OBJECT, RPG_OBJECT, DB_OBJECT = 0x11291180, 0x02781180, 0x11291122
CONTAINER, MODEL, GENERIC_MATERIAL, FILE_TEXTURE = 0x01991140, 0x02511000, 0x02191161, 0x00821150


def refs(data):
    result = []
    for tag, ref in chunks(data):
        if tag != 1:
            raise ValueError("unexpected list tag")
        result.append(uint32(ref))
    return result


def pointer(data, tag):
    return uint32(field(data, tag))


def export(data, expected_variant=3845, all_floors=False):
    kinds = {WORLD, GAME_VIEW, RENDER_GAME, NODE, SIMPLE, FILE_GEOMETRY, OBJECT,
             RPG_OBJECT, DB_OBJECT, CONTAINER, MODEL, GENERIC_MATERIAL, FILE_TEXTURE}
    mission, body = read_mission(data, kinds, whole_mission=True)
    variant = pointer(mission, 3)
    if variant != expected_variant:
        raise ValueError(f"expected variant {expected_variant}, found {variant}")
    base = field(mission, 1)
    world = body(pointer(base, 10), WORLD)
    live = set(refs(field(world, 20)))
    view = body(pointer(base, 3), GAME_VIEW)
    floor = struct.unpack("<i", field(view, 10))[0]
    if not -3 <= floor <= 4:
        raise ValueError("unexpected cut floor")
    floor_mask = (1 << (floor + 4)) - 1
    render = body(pointer(base, 5), RENDER_GAME)
    if pointer(render, 3) != pointer(base, 10) or pointer(render, 4) != pointer(base, 3):
        raise ValueError("stale render/world references")
    scene_set = field(render, 6)  # CRenderGame::r, the scenery set. rUnits is a different field.
    objects = refs(field(scene_set, 6))  # CSetRender::PostVisit source object per slot
    registrations = chunks(field(field(scene_set, 1), 2))  # COrdinarySyncDst::view

    def typed(address, kind):
        # Lists hold CObjectBase references with many different valid subclasses.
        try:
            return body(address, kind)
        except ValueError:
            return None

    materials = {}
    draws = []
    for source, (tag, registered) in zip(objects, registrations, strict=True):
        if tag != 1:
            raise ValueError("invalid render registration list")
        if source not in live:
            continue
        server = typed(source, OBJECT)
        if server is None:
            continue
        server_base = field(server, 1)
        if pointer(server_base, 8) != pointer(base, 10):
            raise ValueError("static object belongs to a different world")
        rpg = body(pointer(server_base, 2), RPG_OBJECT)
        stage = pointer(rpg, 4)
        # Visit indexes the DB's five stage slots even on indestructible objects
        # with nDestroyStages == 0 (e.g. Entrance stones at stage zero).
        if stage >= 5:
            continue
        db = body(pointer(server_base, 3), DB_OBJECT)
        container_ref = pointer(db, 2 + stage)
        if not container_ref:
            continue
        model_ref = pointer(body(container_ref, CONTAINER), 2)
        if not model_ref:
            continue
        model = body(model_ref, MODEL)
        geometry = pointer(field(model, 2), 1)
        for node_ref in refs(registered):
            node = typed(node_ref, NODE)
            if node is None:
                continue
            for part_ref in refs(field(node, 1)):
                part = typed(part_ref, SIMPLE)
                if part is None:
                    continue
                owner = field(part, 1)
                ipart = field(owner, 1)
                loader = typed(pointer(ipart, 3), FILE_GEOMETRY)
                group = field(owner, 2)
                material = typed(pointer(group, 2), GENERIC_MATERIAL)
                if loader is None or material is None:
                    continue  # Excludes e.g. CAIGeometryConverter / COccluderMaterial.
                full_group = field(group, 3)
                _, flags = struct.unpack("<2H", field(full_group, 2))
                floor_flags = flags & 0xff
                if not (floor_flags & (0xff if all_floors else floor_mask)) or not (flags & 0x4000):
                    continue  # We export non-particle scenery only.
                geom_id, slot = struct.unpack("<ii", field(loader, 1))
                if geom_id != geometry or not 0 <= slot < 4 or pointer(full_group, 3) != source:
                    continue  # The object may also register children with different resolved models.
                mat_id = struct.unpack("<i", field(field(model, 3 + slot), 1))[0]
                tex_ref = pointer(material, 5)
                if mat_id <= 0 or not tex_ref:
                    continue
                texture_id, texture_flags = struct.unpack("<2i", field(body(tex_ref, FILE_TEXTURE), 1))
                if texture_id <= 0:
                    raise ValueError("invalid native diffuse texture ID")
                alpha = bytes(field(field(material, 2), 3))
                if alpha not in (b"\x00", b"\x01"):
                    raise ValueError("invalid material alpha flag")
                props = {"texture": texture_id, "alphaTest": bool(alpha[0]), "wrap": bool(texture_flags & 1)}
                if materials.setdefault(mat_id, props) != props:
                    raise ValueError("one DB material resolved inconsistently")
                transform = struct.unpack("<32f", field(part, 2))[:16]
                if not all(map(math.isfinite, transform)) or transform[12:] != (0, 0, 0, 1):
                    raise ValueError("invalid static transform")
                draw = {"geometry": geom_id, "slot": slot, "material": mat_id, "worldRows": list(transform)}
                if all_floors:
                    draw["floorFlags"] = floor_flags
                draws.append(draw)
    draws.sort(key=lambda d: (d["geometry"], d["slot"], d["material"], d["worldRows"]))
    return {"variant": variant, "cutFloor": floor, "allFloors": all_floors, "saveSha256": hashlib.sha256(data).hexdigest(),
            "materials": materials, "draws": draws}

def encode_instances(result):
    instances = bytearray(struct.pack("<4sI", b"KRP2" if result["allFloors"] else b"KRP1", len(result["draws"])))
    for draw in result["draws"]:
        mat = result["materials"][draw["material"]]
        flags = int(mat["alphaTest"]) | (int(mat["wrap"]) << 1)
        if result["allFloors"]:
            flags |= draw["floorFlags"] << 8
        key = draw["geometry"] + (draw["slot"] << 16)
        instances.extend(struct.pack("<4I16f", key, draw["material"], mat["texture"], flags, *draw["worldRows"]))
    return instances


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("output", type=Path, help="new local draw-list JSON")
    parser.add_argument("--variant", type=int, default=3845, help="expected variant ID")
    parser.add_argument("--all-floors", action="store_true", help="keep the native floor mask for each instance")
    parser.add_argument("--instances", type=Path, help="also export a compact KRP1 list for the GPU viewer")
    args = parser.parse_args()
    try:
        result = export(read_save(args.save), args.variant, args.all_floors)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("x", encoding="utf-8") as dst:
            json.dump(result, dst, indent=2, allow_nan=False)
            dst.write("\n")
        if args.instances:
            args.instances.parent.mkdir(parents=True, exist_ok=True)
            with args.instances.open("xb") as dst:
                dst.write(encode_instances(result))
    except (OSError, ValueError) as err:
        parser.exit(1, f"Cannot export static props: {err}\n")
    print(f"{len(result['draws'])} native static draw instances, {len(result['materials'])} materials")
