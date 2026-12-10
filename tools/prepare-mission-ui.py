"""Stage the lower mission panel from the local licensed Complete dataset."""
import argparse
import json
import runpy
from pathlib import Path


ROOT_CONTAINER = 123
PORTRAIT_CAMERA = 5025  # CUnitFace::SetUnitFace
DEFAULT_CURSOR = 2  # N_DEFAULT_CURSOR in UIInterface.cpp
# The original button slots and state textures come from iUnitIconBar.cpp.
DISABLED_MAIN = [419, 421, 427, 570, 572, None, 509, 508]
POSE_ICONS = {"stand": 394, "crouch": 392, "runDisabled": 440, "crawlDisabled": 438, "back": 382}


def rect(row, origin=(0, 0)):
    left, top, right, bottom = (row[edge] for edge in ("Left", "Top", "Right", "Bottom"))
    if right <= left or bottom <= top:
        raise ValueError(f"invalid UI rectangle {row['ID']}")
    return [left + origin[0], top + origin[1], right - left, bottom - top]


def image(row, origin=(0, 0), texture_slot=0):
    return {"rect": rect(row, origin), "texture": row[f"Texture{texture_slot}"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("complete", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--roster", type=json.loads, default=[])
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
        face = find(info["NestedUIContainerID"], "face")
        cameras = {row["ID"]: row for row, _ in raster["table_rows"](db, 88, include_floats=True)}
        camera = cameras[PORTRAIT_CAMERA]
        tabbar = find(children, "unitstabbar")
        tabs = []
        seen_slots = set()
        for member in sorted(args.roster, key=lambda actor: actor["slot"]):
            slot = member["slot"]
            if slot in seen_slots or not 0 <= slot < 7 or member["maxHealth"] <= 0:
                raise ValueError(f"invalid squad tab {slot}")
            seen_slots.add(slot)
            tab = find(tabbar["NestedUIContainerID"], f"hero_{slot + 1}")
            template = tab["NestedUIContainerID"]
            origin = rect(tab, rect(tabbar)[:2])[:2]
            tabs.append({
                **member,
                "frame": image(find(template, "ut_selected" if slot == 0 else "ut_unselected"), origin),
                "label": rect(find(template, "name"), origin),
                "bar": image(find(template, "bar_background"), origin),
                "life": image(find(template, "life"), origin),
            })
        turn = image(find(children, "endofturn"), texture_slot=1)
        icons = find(children, "uniticonbar")
        slots = [rect(find(icons["NestedUIContainerID"], f"icon_{index}"), rect(icons)[:2])
                 for index in range(1, 9)]
        file_ids = {row["ID"]: row["R_1024x768"] for row, _ in raster["table_rows"](db, 49)}
        header = find(ROOT_CONTAINER, "topbar")
        header_children = header["NestedUIContainerID"]
        player_strip = find(header_children, "playerturn")
        header_frame = image(find(player_strip["NestedUIContainerID"], ""), rect(player_strip)[:2])
        header_names = ("gamemenu", "endmission", "objectives", "clues")
        header_buttons = [image(find(header_children, name), texture_slot=1) for name in header_names]
        # CMissionUI assigns these disabled-state textures after the template loads.
        shortcuts = []
        for name, texture in (("character", 428), ("inventory", 647)):
            control = find(ROOT_CONTAINER, name)
            origin = (-panel["Left"], -panel["Top"])
            shortcuts.append({"rect": rect(control, origin), "texture": texture})
        cursors = {row["ID"]: row for row, _ in raster["table_rows"](db, 0x71)}
        normal = cursors[DEFAULT_CURSOR]
        cursor = {"texture": normal["UITexture"], "hotspot": [normal["CenterX"], normal["CenterY"]]}
        image_dir = args.output / "textures"
        image_dir.mkdir(parents=True, exist_ok=True)
        texture_ids = {frame["Texture0"], turn["texture"], header_frame["texture"], cursor["texture"],
                       *(button["texture"] for button in header_buttons), *POSE_ICONS.values(),
                       *(shortcut["texture"] for shortcut in shortcuts),
                       *(icon for icon in DISABLED_MAIN if icon is not None)}
        texture_ids.update(tab[key]["texture"] for tab in tabs for key in ("frame", "bar", "life"))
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
            "frame": image(frame),
            "ap": rect(ap, rect(info)[:2]),
            "portrait": {
                "rect": rect(face, rect(info)[:2]),
                "anchor": [camera["AnchorX"], camera["AnchorY"], camera["AnchorZ"]],
                "yaw": camera["Yaw"], "pitch": camera["Pitch"], "distance": camera["Distance"],
            },
            "tabs": tabs,
            "turn": turn,
            "header": {"rect": rect(header), "frame": header_frame, "buttons": header_buttons},
            "shortcuts": shortcuts,
            "cursor": cursor,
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
