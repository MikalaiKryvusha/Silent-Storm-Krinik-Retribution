"""Stage the diffuse textures referenced by the native campaign terrain's spot vector."""
import argparse
import hashlib
import runpy
import subprocess
from pathlib import Path

from native_save import chunks, field, read_mission, read_save, uint32

ROOT = Path(__file__).resolve().parents[1]
PIN = "ae9231708a0c5e375c67e3bd4615c59fe113cb11"


def stage(save, output):
    repo = ROOT / "upstream"
    complete = repo / "Complete"
    mission, body = read_mission(read_save(save), {0x0251101B, 0xA0562160})
    world = body(uint32(field(mission, 10)), 0x0251101B)
    terrain = field(body(uint32(field(world, 25)), 0xA0562160), 1)
    materials = set()
    for tag, spot in chunks(field(terrain, 8)):
        if tag != 1:
            raise ValueError("invalid native terrain spot")
        material = int.from_bytes(field(field(spot, 2), 1), "little", signed=True)
        if material > 0:
            materials.add(material)
    db = complete / "game.db"
    git = ["git", "--no-replace-objects", "-C", str(repo)]
    pointer = subprocess.check_output(git + ["show", PIN + ":Complete/game.db"])
    if b"oid sha256:" + hashlib.sha256(db.read_bytes()).hexdigest().encode() not in pointer.splitlines():
        raise ValueError("unexpected material database")
    rows = runpy.run_path(str(ROOT / "tools/extract-raster-assets.py"))["table_rows"]
    textures = {r["ID"]: max(0, r["TextureID"]) for r, _ in rows(db, 9) if r["ID"] in materials}
    if materials != textures.keys():
        raise ValueError("unknown saved spot material")
    available = set(subprocess.check_output(git + ["ls-tree", "--name-only", PIN + ":Complete/Textures"]).splitlines())
    output.mkdir(parents=True, exist_ok=True)
    for tex in sorted(set(textures.values()) - {0}):
        if str(tex).encode() in available:
            data = subprocess.check_output(git + ["show", f"{PIN}:Complete/Textures/{tex}"])
            (output / str(tex)).write_bytes(data)
        else:
            print(f"Native checker fallback for missing Complete texture {tex}")
    records = [f"{mat} {tex if tex == 0 or str(tex).encode() in available else -tex}" for mat, tex in sorted(textures.items())]
    (output / "materials.txt").write_text("\n".join(records) + "\n", encoding="ascii")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    stage(args.save, args.output)
