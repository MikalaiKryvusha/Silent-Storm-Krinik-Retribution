"""Build a local .res containing Entrance scenery or saved unit meshes for Win32."""
import argparse
import hashlib
import runpy
import struct
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PIN = "ae9231708a0c5e375c67e3bd4615c59fe113cb11"
# Complete Geometries: four vegetation meshes and seven stones, material slot zero.
RECORDS = (333, 335, 1232, 1431, 1924, 1925, 1926, 1927, 1928, 1929, 1930)
WORLD, UNIT, MODEL = 0x0251101B, 0x0251101C, 0x02511000


def pinned_git(*args):
    return subprocess.check_output(["git", "--no-replace-objects", "-C", str(ROOT / "upstream"), *args])


def saved_unit_parts(path):
    from native_save import chunks, field, read_mission, read_save, uint32

    # Validate positive references against the data used to open the meshes.
    database = ROOT / "upstream/Complete/game.db"
    db_oid = b"oid sha256:" + hashlib.sha256(database.read_bytes()).hexdigest().encode("ascii")
    if db_oid not in pinned_git("show", f"{PIN}:Complete/game.db").splitlines():
        raise ValueError("unit mesh database differs from pinned Complete/game.db")
    table_rows = runpy.run_path(str(Path(__file__).with_name("extract-raster-assets.py")))["table_rows"]
    materials = {row["ID"] for row, _ in table_rows(database, 9)}
    geometries = {row["ID"] for row, _ in table_rows(database, 10)}

    def db_record(obj, tag, known_ids):
        record, = struct.unpack("<i", field(field(obj, tag), 1))
        if record != -1 and record not in known_ids:
            raise ValueError(f"invalid model database record {record} in field {tag}")
        return record

    # Follow the same unit model and material slots as the native skin renderer.
    mission, body = read_mission(read_save(path), {WORLD, UNIT, MODEL})
    world = body(uint32(field(mission, 10)), WORLD)
    parts = set()
    for tag, ref in chunks(field(world, 19)):
        if tag != 1:
            raise ValueError("unexpected saved unit list entry")
        unit = field(body(uint32(ref), UNIT), 2)
        model_ref = uint32(field(unit, 13))
        if not model_ref:
            continue
        model = body(model_ref, MODEL)
        geometry = db_record(model, 2, geometries)
        slots = [db_record(model, 3 + slot, materials) for slot in range(4)]
        if geometry == -1:
            continue
        for slot, material in enumerate(slots):
            if material != -1:
                parts.add(geometry + 65536 * slot)
    if not parts:
        raise ValueError("the saved mission has no unit mesh parts")
    return sorted(parts)


def chunk(tag, data):
    length = len(data) << 1
    header = bytes([length]) if length < 256 else struct.pack("<I", length | 1)
    return bytes([tag]) + header + data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--units-from-save", type=Path,
                        help="package the unit mesh parts from a saved mission instead of Entrance scenery")
    args = parser.parse_args()
    target = args.archive
    try:
        records = saved_unit_parts(args.units_from_save) if args.units_from_save else RECORDS
    except (OSError, ValueError, struct.error, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Cannot read unit meshes: {error}\n")
    payload = bytearray()
    entries = bytearray()
    for key in records:
        data = pinned_git("show", f"{PIN}:Complete/Geometries/{key}")
        entries += chunk(1, struct.pack("<I", key)) + chunk(2, struct.pack("<2I", 8 + len(payload), len(data)))
        payload += data
    header = chunk(1, chunk(1, entries)) + chunk(0, b"") + chunk(2, b"")
    archive = struct.pack("<2I", 0x95938921, 8 + len(payload)) + payload + header
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open("xb") as file:
        file.write(archive)
    print(f"{len(records)} records, {len(archive)} bytes, SHA-256 {hashlib.sha256(archive).hexdigest()}")


if __name__ == "__main__":
    main()
