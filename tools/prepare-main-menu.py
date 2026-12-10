"""Stage the supplied menu template, captions and textures for the browser.

[TESTED: 2026-12-10 · the staged menu opened by the browser entry · testcases/reports/2026-12-10_browser_main_menu.md]
"""
import argparse
import json
import re
import runpy
from pathlib import Path


ROOT_CONTAINER = 347  # CMainMenuInterface::Initialize
MENU_BUTTON = re.compile(
    r'pButtonsLine([12])->AddHoverButton\(\s*"([^"]+)",\s*0x[0-9a-f]+,\s*'
    r'GetDBString\(\s*0x[0-9a-f]+\s*\)\s*\+\s*GetDBString\(\s*(0x[0-9a-f]+)\s*\)',
    re.IGNORECASE,
)


def rect(row, origin=(0, 0)):
    left, top, right, bottom = (row[edge] for edge in ("Left", "Top", "Right", "Bottom"))
    if right <= left or bottom <= top:
        raise ValueError(f"invalid menu rectangle {row['ID']}")
    return [left + origin[0], top + origin[1], right - left, bottom - top]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("complete", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    raster = runpy.run_path(str(Path(__file__).with_name("extract-raster-assets.py")))
    database = str(args.complete / "game.db")
    controls = {
        (row["UIContainerID"], labels["IDText"]): row
        for row, labels in raster["table_rows"](database, 43)
        if labels["IDText"]
    }
    container = next(row for row, _ in raster["table_rows"](database, 44) if row["ID"] == ROOT_CONTAINER)
    labels = {row["ID"]: text["String"] for row, text in raster["table_rows"](database, 45)}
    files = {row["ID"]: row["R_1024x768"] for row, _ in raster["table_rows"](database, 49)}
    rows = [
        {"rect": rect(controls[ROOT_CONTAINER, f"line_{line}"]), "items": []}
        for line in (1, 2)
    ]
    for line, command, caption in MENU_BUTTON.findall(args.source.read_text(encoding="latin-1")):
        rows[int(line) - 1]["items"].append({"command": command, "caption": labels[int(caption, 16)]})
    if [len(row["items"]) for row in rows] != [4, 3]:
        raise ValueError("unexpected main-menu command rows in the source")

    args.output.mkdir(parents=True, exist_ok=True)
    logo = controls[ROOT_CONTAINER, "logo"]
    layers = []
    for name in ("background", "active"):
        layer = controls[logo["NestedUIContainerID"], name]
        file_id = files[layer["Texture0"]]
        source = args.complete / "Textures" / str(file_id)
        _, width, height, _, pixels = raster["decode_mmp"](source.read_bytes())
        filename = f"{file_id}.png"
        (args.output / filename).write_bytes(raster["png_bytes"](width, height, pixels))
        layers.append({"src": filename, "rect": rect(layer, rect(logo)[:2])})

    config = {"screen": [container["Width"], container["Height"]], "logo": layers, "rows": rows}
    (args.output / "layout.json").write_text(json.dumps(config, ensure_ascii=False) + "\n", encoding="utf-8")
    print("Main menu: container 347, two logo layers and seven source commands")


if __name__ == "__main__":
    main()
