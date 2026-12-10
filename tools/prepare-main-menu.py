"""Stage the supplied menu template, captions and textures for the browser.

[TESTED: 2026-12-10 · the staged menu opened by the browser entry · testcases/reports/2026-12-10_browser_main_menu.md]
"""
import argparse
import json
import re
import runpy
from pathlib import Path


ROOT_CONTAINER = 347  # CMainMenuInterface::Initialize
SIDE_CONTAINER = 353  # CSideMenuInterface::Initialize
NUMBER = r"(?:0x[0-9a-f]+|\d+)"
MENU_BUTTON = re.compile(
    rf'pButtonsLine([12])->AddHoverButton\(\s*"([^"]+)",\s*{NUMBER},\s*'
    rf'GetDBString\(\s*{NUMBER}\s*\)\s*\+\s*GetDBString\(\s*({NUMBER})\s*\)',
    re.IGNORECASE,
)
SCRIPT_BUTTON = re.compile(r'AddScriptButton\(\s*pButtonsLine([12]),\s*"([^"]+)",\s*(\d+),')


def rect(row, origin=(0, 0)):
    left, top, right, bottom = (row[edge] for edge in ("Left", "Top", "Right", "Bottom"))
    if right <= left or bottom <= top:
        raise ValueError(f"invalid menu rectangle {row['ID']}")
    return [left + origin[0], top + origin[1], right - left, bottom - top]


def menu_rows(source, controls, labels, container, patterns):
    rows = [
        {"rect": rect(controls[container, f"line_{line}"]), "items": []}
        for line in (1, 2)
    ]
    source_text = source.read_text(encoding="latin-1")
    matches = sorted((match.start(), match.groups()) for pattern in patterns for match in pattern.finditer(source_text))
    for _, (line, command, caption) in matches:
        rows[int(line) - 1]["items"].append({"command": command, "caption": labels[int(caption, 0)]})
    if [len(row["items"]) for row in rows] != [4, 3]:
        raise ValueError(f"unexpected menu command rows for container {container}")
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("complete", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--side-source", type=Path, required=True)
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
    rows = menu_rows(args.source, controls, labels, ROOT_CONTAINER, (MENU_BUTTON,))
    side_rows = menu_rows(args.side_source, controls, labels, SIDE_CONTAINER, (MENU_BUTTON, SCRIPT_BUTTON))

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

    config = {"screen": [container["Width"], container["Height"]], "logo": layers, "rows": rows, "sideRows": side_rows}
    (args.output / "layout.json").write_text(json.dumps(config, ensure_ascii=False) + "\n", encoding="utf-8")
    print("Engine menu: containers 347 and 353, two logo layers, seven commands per screen")


if __name__ == "__main__":
    main()
