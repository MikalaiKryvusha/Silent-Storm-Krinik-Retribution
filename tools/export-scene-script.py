"""Resolve the Entrance map script from the pinned DB and its objects from a local mission save."""
import argparse
import hashlib
import json
import struct
import subprocess
import tempfile
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32

ROOT = Path(__file__).resolve().parents[1]
PIN = "ae9231708a0c5e375c67e3bd4615c59fe113cb11"
WORLD, CAMPAIGN, RPG_OBJECT = 0x0251101B, 0x02511015, 0x02781180
OBJECT_CLASSES = {"PLATFORM": 0x11291180, "SW": 0x12512140}
VARIANTS, SCRIPTS = 5, 0xE000000C


def mapping(data, key, value):
    """BasicChunk1 serializes keys and values as alternating tags 1 and 2."""
    entries = iter(chunks(data))
    result = {}
    for tag, raw in entries:
        pair = next(entries, None)
        if tag != 1 or pair is None or pair[0] != 2:
            raise ValueError("invalid native map entry")
        name = key(raw)
        if name in result:
            raise ValueError("duplicate native map key")
        result[name] = value(pair[1])
    return result


def strings(chunk, encoding):
    result = []
    for tag, data in chunks(chunk):
        if tag != 1:
            raise ValueError("unexpected string field")
        result.append(bytes(data).decode(encoding))
    return result


def db_row(storage, record_id):
    int_fields = strings(field(storage, 6), 'ascii')
    text_fields = strings(field(storage, 8), 'ascii')
    if "ID" not in int_fields:
        raise ValueError("no ID in database table")
    found = None
    for (itag, irow), (stag, srow) in zip(chunks(field(storage, 2)), chunks(field(storage, 4)), strict=True):
        if (itag, stag) != (1, 1) or uint32(field(irow, 1)) != len(int_fields):
            raise ValueError("invalid database row")
        integers = struct.unpack('<' + 'i' * len(int_fields), field(irow, 2))
        record = dict(zip(int_fields, integers, strict=True))
        if record["ID"] != record_id:
            continue
        if found is not None:
            raise ValueError("duplicate database ID")
        record.update(zip(text_fields, strings(srow, "utf-16le"), strict=True))
        found = record
    if found is None:
        raise ValueError(f"database record {record_id} missing")
    return found


def script_for_variant(db, variant_id):
    data = memoryview(db)
    if uint32(field(data, 4)) != 1:
        raise ValueError("expected native columnar DB version 1")
    refs = mapping(field(field(data, 1), 1), uint32, uint32)
    wanted = {refs[t]: t for t in (VARIANTS, SCRIPTS)}
    tables = {}
    for tag, row in chunks(field(data, 2)):
        if tag != 1:
            raise ValueError("unexpected storage object tag")
        address = uint32(field(row, 0))
        if address in wanted:
            tables[wanted[address]] = field(row, 1)
    variant = db_row(tables[VARIANTS], variant_id)
    script = db_row(tables[SCRIPTS], variant["ScriptID"])
    return variant, script


def export(save, output):
    data = read_save(save)
    mission, body = read_mission(data, {WORLD, CAMPAIGN, RPG_OBJECT, *OBJECT_CLASSES.values()}, whole_mission=True)
    variant_id = uint32(field(mission, 3))
    if variant_id != 3845:
        raise ValueError(f"expected Entrance variant 3845, found {variant_id}")
    pointer = subprocess.check_output(['git', '--no-replace-objects', '-C', str(ROOT/'upstream'), 'show',
                                       PIN+':Complete/game.db']).decode('ascii').splitlines()
    db = (ROOT/'upstream/Complete/game.db').read_bytes()
    if pointer != ['version https://git-lfs.github.com/spec/v1', 'oid sha256:'+hashlib.sha256(db).hexdigest(),
                   'size '+str(len(db))]:
        raise ValueError("local game.db does not match the pinned Git LFS object")
    variant, script = script_for_variant(db, variant_id)
    if script["ID"] != 60:
        raise ValueError("Entrance script reference changed")
    code = script["CodeText"].encode("ascii")  # All characters in the pinned script are ASCII.
    world = body(uint32(field(field(mission, 1), 10)), WORLD)
    names = mapping(field(world, 43), bytes, uint32)
    objects = []
    for name, kind in OBJECT_CLASSES.items():
        base = field(body(names[name.encode('ascii')], kind), 1)
        if name == "SW":
            base = field(base, 1)  # CWindowDoor -> CAnimObjectServerBase -> CObjectServerBase
        rpg = body(uint32(field(base, 2)), RPG_OBJECT)
        objects.append({"name": name, "classId": kind, "stage": uint32(field(rpg, 4)), "maxStage": uint32(field(rpg, 3)),
                        "hp": uint32(field(rpg, 2)), "maxHp": uint32(field(rpg, 5))})
    campaign = body(uint32(field(world, 34)), CAMPAIGN)
    text = lambda value: bytes(value).decode("ascii")
    saved_vars = mapping(field(campaign, 14), text, text)
    manifest = {"variantId": variant_id, "templateId": variant["TemplateID"], "scriptId": script["ID"],
                "file": "entrance.lua", "sha256": hashlib.sha256(code).hexdigest(),
                "saveSha256": hashlib.sha256(data).hexdigest(), "objects": objects, "savedVariables": saved_vars}
    if output.exists():
        raise ValueError("output already exists")
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        directory = Path(tmp)/"scene"
        directory.mkdir()
        (directory/"entrance.lua").write_bytes(code)
        (directory/"script.json").write_text(json.dumps(manifest, indent=2)+"\n", encoding="utf-8")
        directory.rename(output)
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        manifest = export(args.save, args.output)
    except (OSError, KeyError, ValueError, struct.error, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Could not export Entrance script: {error}\n")
    print(f"variant {manifest['variantId']}, script {manifest['scriptId']}, sha256 {manifest['sha256']}")
