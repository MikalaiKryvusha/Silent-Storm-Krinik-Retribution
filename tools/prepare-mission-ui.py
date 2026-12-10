"""Stage the lower mission panel from the local licensed Complete dataset."""
import argparse
import json
import runpy
from pathlib import Path


ROOT_CONTAINER = 123
# The original button slots and state textures come from iUnitIconBar.cpp.
DISABLED_MAIN = [419, 421, 427, 570, 572, None, 509, 508]
POSE_ICONS = {"stand": 394, "crouch": 392, "runDisabled": 440, "crawlDisabled": 438, "back": 382}


def rect(row, origin=(0, 0)):
    left, top, right, bottom = (row[edge] for edge in ("Left", "Top", "Right", "Bottom"))
    if right <= left or bottom <= top:
        raise ValueError(f"invalid UI rectangle {row['ID']}")
    return [left + origin[0], top + origin[1], right - left, bottom - top]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("complete", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    raster = runpy.run_path(str(Path(__file__).with_name("extract-raster-assets.py")))
    db = str(args.complete / "game.db")
    try:
        groups = {}
        for row, labels in raster["table_rows"](db, 43):
            groups.setdefault(row["UIContainerID"], []).append((row, labels["IDText"]))
        containers = {row["ID"]: row for row, _ in raster["table_rows"](db, 44)}

        def find(container, name):
            matches = [row for row, label in groups[container] if label == name]
            if len(matches) != 1:
                raise ValueError(f"expected a unique UI control {container}/{name}")
            return matches[0]

        root = containers[ROOT_CONTAINER]
        panel = find(ROOT_CONTAINER, "unitpanel")
        children = panel["NestedUIContainerID"]
        frame = find(children, "background_single")
        info = find(children, "infopanel_singleunit")
        ap = find(info["NestedUIContainerID"], "ap")
        tabbar = find(children, "unitstabbar")
        tab = find(tabbar["NestedUIContainerID"], "hero_1")
        icons = find(children, "uniticonbar")
        slots = [rect(find(icons["NestedUIContainerID"], f"icon_{index}"), rect(icons)[:2])
                 for index in range(1, 9)]
        file_ids = {row["ID"]: row["R_1024x768"] for row, _ in raster["table_rows"](db, 49)}
        image_dir = args.output / "textures"
        image_dir.mkdir(parents=True, exist_ok=True)
        texture_ids = {frame["Texture0"], *POSE_ICONS.values(), *(icon for icon in DISABLED_MAIN if icon is not None)}
        textures = {}
        for texture_id in sorted(texture_ids):
            file_id = file_ids[texture_id]
            if file_id <= 0:
                raise ValueError(f"UI texture {texture_id} has no 1024x768 file")
            source = args.complete / "Textures" / str(file_id)
            _, width, height, _, pixels = raster["decode_mmp"](source.read_bytes())
            output = f"{file_id}.png"
            (image_dir / output).write_bytes(raster["png_bytes"](width, height, pixels))
            textures[texture_id] = {"file": file_id, "width": width, "src": "textures/" + output}

        layout = {
            "screen": [root["Width"], root["Height"]],
            "panel": rect(panel),
            "frame": {"rect": rect(frame), "texture": frame["Texture0"]},
            "ap": rect(ap, rect(info)[:2]),
            "tab": rect(tab, rect(tabbar)[:2]),
            "slots": slots,
            "disabledMain": DISABLED_MAIN,
            "pose": POSE_ICONS,
            "textures": textures,
        }
        (args.output / "layout.json").write_text(json.dumps(layout, indent=2) + "\n", encoding="utf-8")
    except (OSError, KeyError, ValueError) as error:
        parser.exit(1, f"Could not stage mission UI: {error}\n")
    print(f"{len(textures)} original UI textures, {len(slots)} command slots")


if __name__ == "__main__":
    main()
