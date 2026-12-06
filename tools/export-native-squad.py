"""Export the remaining, stationary Entrance squad members and their resolved render assets."""
import argparse
import hashlib
import json
import runpy
import struct
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32
from native_stance import COMPLETE_DB_HASH, int_pairs

reader = runpy.run_path(str(Path(__file__).with_name("export-native-actor.py")))
PLAYER, TRACKER, UNIT = reader["PLAYER"], reader["TRACKER"], reader["UNIT"]
MISSION_UNIT, RPG_UNIT, HEAD = reader["MISSION_UNIT"], reader["RPG_UNIT"], 0xa2543120
NONE = 0xffffffff


def render_tables(complete):
    data = (complete/"game.db").read_bytes()
    if hashlib.sha256(data).hexdigest() != COMPLETE_DB_HASH:
        raise ValueError("unexpected Complete/game.db")
    root = memoryview(data)
    refs = int_pairs(field(field(root, 1), 1))
    wanted = {refs[t]: t for t in (1, 9, 69, 75)}
    tables = {}
    for tag, record in chunks(field(root, 2)):
        addr = uint32(field(record, 0))
        if tag != 1 or addr not in wanted:
            continue
        storage = field(record, 1)
        names = [bytes(v).decode("ascii") for _, v in chunks(field(storage, 6))]
        texts = [bytes(v).decode("ascii") for _, v in chunks(field(storage, 8))]
        result = {}
        for (_, numbers), (_, words) in zip(chunks(field(storage, 2)), chunks(field(storage, 4)), strict=True):
            row = dict(zip(names, struct.unpack('<'+'i'*len(names), field(numbers, 2))))
            row.update(zip(texts, [bytes(v).decode("utf-16le") for _, v in chunks(words)], strict=True))
            result[row["ID"]] = row
        tables[wanted[addr]] = result
    return tables


def sole_variant(table, template):
    matches = [r for r in table.values() if r["TemplateID"] == template]
    if len(matches) != 1 or matches[0].get("Flags", ""):
        raise ValueError(f"unresolved conditional model/material template {template}")
    return matches[0]


def export_squad(data, complete):
    mission, body = read_mission(data, {PLAYER, TRACKER, UNIT, MISSION_UNIT, RPG_UNIT, HEAD}, whole_mission=True)
    if uint32(field(mission,3)) != 3845:
        raise ValueError("expected Entrance variant 3845")
    player = body(uint32(field(field(mission,1),11)), PLAYER)
    refs = [uint32(v) for tag,v in chunks(field(player,7)) if tag==1]
    selected = {uint32(v) for tag,v in chunks(field(mission,15)) if tag==1}
    if len(refs)!=3 or len(set(refs))!=3 or not selected.issubset(refs):
        raise ValueError("unexpected Entrance squad references")
    db = render_tables(complete)
    actors, omitted = [], []
    for slot in (1,2):
        tracker = body(refs[slot],TRACKER)
        base = field(body(uint32(field(tracker,3)),UNIT),2)
        rpg = body(uint32(field(body(uint32(field(base,2)),MISSION_UNIT),23)),RPG_UNIT)
        name = bytes(field(field(rpg,3),2)).decode('utf-16le')
        try:
            actor = reader['export_actor'](data,complete,slot)
        except reader['MissingPoseCache'] as error:
            omitted.append({"slot": slot, "name": name, "reason": str(error)})
            continue
        if actor["gridPose"]!=2 or actor["animationPose"]!=2 or actor["clip"] not in (290,687):
            raise ValueError(f"unsupported stationary pose on {name}")
        def dbref(obj, tag): return reader['dbref'](obj,tag)
        head = body(uint32(field(rpg,21)),HEAD)
        if dbref(head,3)!=NONE or field(head,8)!=b'\0' or uint32(field(head,6))!=0:
            raise ValueError(f"unsupported hair or morphed face on {name}")
        complex_id = dbref(head,9)
        head_id = db[75][complex_id]["HeadID"]
        if db[69][head_id]["IsTransformable"]:
            raise ValueError(f"unsupported transformable head on {name}")
        face_material = sole_variant(db[9],dbref(head,2))
        parts = []
        for index, material in enumerate(actor["materials"]):
            if material!=NONE:
                geo = actor["geometry"] + (index<<16)
                parts.append({"path": f"/Geometries/{geo}", "diffuse": db[9][material]["TextureID"], "rigid": False})
        parts.append({"path": f"/{name}/face.geom", "diffuse": face_material["TextureID"], "rigid": True})
        rigid_inputs = []
        for tag in range(10,14):
            tpl = dbref(head,tag)
            if tpl==NONE:
                continue
            model = sole_variant(db[1],tpl)
            for index in range(4):
                material = model["Material"+str(index)]
                if material:
                    geo = model["GeometryID"]+(index<<16)
                    diffuse = sole_variant(db[9],material)["TextureID"]
                    path = f"/{name}/attachment-{geo}.geom"
                    parts.append({"path":path,"diffuse":diffuse,"rigid":True})
                    rigid_inputs.append(geo)
        actor.update(slot=slot,selected=refs[slot] in selected,uniform=dbref(rpg,7),
                     complexHead=complex_id,head=head_id,rigidInputs=rigid_inputs,parts=parts)
        actors.append(actor)
    return {"saveSha256":hashlib.sha256(data).hexdigest(),"actors":actors,"omitted":omitted}


if __name__ == "__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("save",type=Path)
    cli.add_argument("--complete",type=Path,required=True)
    args=cli.parse_args()
    try:
        result=export_squad(read_save(args.save),args.complete)
    except (OSError,ValueError,KeyError,struct.error) as error:
        cli.exit(1,f"Cannot export squad: {error}\n")
    print(json.dumps(result,allow_nan=False))
