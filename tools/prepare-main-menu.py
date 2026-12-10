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
HERO_CONTAINER = 354  # CHeroMenuInterface::Initialize
FACE_CONTAINER = 361  # CFaceGenMenuInterface::Initialize
SEQUENCE_CONTAINER = 344  # CMissionMovieUI::ShowDesktop
NUMBER = r"(?:0x[0-9a-f]+|\d+)"
MENU_BUTTON = re.compile(
    rf'pButtonsLine([12]?)->AddHoverButton\(\s*"([^"]+)",\s*{NUMBER},\s*'
    rf'GetDBString\(\s*{NUMBER}\s*\)\s*\+\s*GetDBString\(\s*({NUMBER})\s*\)',
    re.IGNORECASE,
)
SCRIPT_BUTTON = re.compile(r'AddScriptButton\(\s*pButtonsLine([12]),\s*"([^"]+)",\s*(\d+),')
FACE_BUTTON = re.compile(
    rf'(?P<widget>p(?:Play|Back|CustomHead)) = new CHoverButton\( sEvent\.pLoader->GetControl\( "(?P<control>[^"]+)" \) \);'
    rf'[\s\S]*?(?P=widget)->AddTextState\( CHoverButton::STATE_NORMAL,\s*GetDBString\(\s*{NUMBER}\s*\)\s*\+'
    rf'\s*GetDBString\(\s*({NUMBER})\s*\)',
)


def rect(row, origin=(0, 0)):
    left, top, right, bottom = (row[edge] for edge in ("Left", "Top", "Right", "Bottom"))
    if right <= left or bottom <= top:
        raise ValueError(f"invalid menu rectangle {row['ID']}")
    return [left + origin[0], top + origin[1], right - left, bottom - top]


def menu_rows(source, controls, labels, container, patterns, names=("line_1", "line_2"), sizes=(4, 3)):
    rows = [
        {"rect": rect(controls[container, name]), "items": []}
        for name in names
    ]
    source_text = source.read_text(encoding="latin-1")
    matches = sorted((match.start(), match.groups()) for pattern in patterns for match in pattern.finditer(source_text))
    for _, (line, command, caption) in matches:
        rows[int(line or "1") - 1]["items"].append({"command": command, "caption": labels[int(caption, 0)]})
    if tuple(len(row["items"]) for row in rows) != sizes:
        raise ValueError(f"unexpected menu command rows for container {container}")
    return rows


def hero_presets(database, raster, controls, labels, output):
    sides = {row["ID"]: row for row, _ in raster["table_rows"](database, 95)}
    people = {row["ID"]: (row, text) for row, text in raster["table_rows"](database, 0xE0000004)}
    maps = {row["ID"]: row for row, _ in raster["table_rows"](database, 16)}
    zones = {row["ID"]: row for row, _ in raster["table_rows"](database, 79)}
    variants = [row for row, _ in raster["table_rows"](database, 5)]
    scripts = {row["ID"]: text.get("CodeText", "") for row, text in raster["table_rows"](database, 0xE000000C)}
    cameras = {row["ID"]: row for row, _ in raster["table_rows"](database, 88, include_floats=True)}
    intro = output / "intro"
    intro.mkdir(parents=True, exist_ok=True)
    tasks = [f"{row['ID']} {row['Description']} {text['Tag']}" for row, text in raster["table_rows"](database, 0x6E)]
    goals = [" ".join(str(row[k]) for k in ("ID", "GoalName", *(f"Task{i}" for i in range(1, 7))))
             for row, _ in raster["table_rows"](database, 0x6F)]
    (intro / "tasks.txt").write_text("\n".join(tasks) + "\n", encoding="utf-8", newline="\n")
    (intro / "goals.txt").write_text("\n".join(goals) + "\n", encoding="ascii")
    views = {}
    records = []
    for side_id in (1, 2):
        side = sides[side_id]
        views[side_id] = []
        nationalities = [side[f"Nationality{number}"] for number in (1, 2, 3)]
        personages = []
        for number in (1, 2, 3):
            for gender in ("Male", "Female"):
                command = f"n{number}{gender.lower()}"
                personage = side[f"Nationality{number}{gender}"]
                personages.append(personage)
                views[side_id].append({
                    "command": command,
                    "caption": labels[people[personage][0]["DisplayName"]],
                    "personage": personage,
                    "nationality": nationalities[number - 1],
                    "rect": rect(controls[HERO_CONTAINER, command]),
                })
        world = maps[side["GlobalMap"]]
        start = zones[world["StartZoneID"]]
        if start["Scenario"] != world["Scenario"] or start["TemplateID1"] <= 0:
            raise ValueError(f"invalid campaign start zone for side {side_id}")
        choices = [variant for variant in variants if variant["TemplateID"] == start["TemplateID1"]]
        if len(choices) != 1 or not scripts[choices[0]["ScriptID"]]:
            raise ValueError(f"expected a single authored intro variant for side {side_id}")
        variant = choices[0]
        script_id = variant["ScriptID"]
        (intro / f"{script_id}.lua").write_bytes(scripts[script_id].encode("utf-8"))
        scene = intro / str(variant["ID"])
        scene.mkdir(exist_ok=True)
        used_cameras = sorted({int(key) for key in re.findall(r"\bGetCamera\s*\(\s*(\d+)\s*\)", scripts[script_id])})
        camera_rows = [" ".join(str(cameras[key][col]) for col in
                       ("ID", "AnchorX", "AnchorY", "AnchorZ", "Distance", "Pitch", "Yaw", "Roll", "FOV"))
                       for key in used_cameras]
        (scene / "cameras.txt").write_text("\n".join(camera_rows) + "\n", encoding="ascii")
        scenario_rows = [f"{side_id} {world['ID']} {world['Scenario']} {start['ID']} {start['TemplateID1']} {variant['ID']} {script_id}"]
        for zone in zones.values():
            if zone["Scenario"] == world["Scenario"]:
                scenario_rows.append(" ".join(str(zone[k]) for k in ("ID", "Scenario", "TemplateID1", "TemplateID2", "TemplateID3")))
        (scene / "scenario.txt").write_text("\n".join(scenario_rows) + "\n", encoding="ascii")
        hero_names = [f"{personage} {people[personage][1]['UserName']}" for personage in personages]
        (scene / "heroes.txt").write_text("\n".join(hero_names) + "\n", encoding="utf-8")
        (scene / "floors.txt").write_text(f"{variant['MinCutFloor']} {variant['MaxCutFloor']}\n", encoding="ascii")
        values = [side_id, *nationalities, *personages, world["ID"], world["Scenario"], start["ID"],
                  start["TemplateID1"], variant["ID"], script_id]
        records.append(" ".join(map(str, values)))
    return views, "\n".join(records) + "\n"


def stage_intro_common(complete, output):
    source = (complete / "Scripts" / "Common.l").read_text(encoding="latin-1")
    constants = (complete / "Scripts" / "Constants.l").read_text(encoding="latin-1")
    lines = []
    for text, pattern in (
        (constants, r"^true\s*=\s*1[^\n]*$"),
        (constants, r"^false\s*=\s*nil[^\n]*$"),
        (source, r"^N_WAIT_TIME_TO_SLEEP\s*=\s*\d+[^\n]*$"),
        *((source, rf"^function {name}\([^\n]*\n[\s\S]*?^end\b") for name in
          ("GetParty", "WaitForUI", "BeginSequence", "DelayGameStart")),
    ):
        found = re.findall(pattern, text, re.MULTILINE)
        if len(found) != 1:
            raise ValueError(f"expected one native Lua function or constant for {pattern}")
        lines.append(found[0])
    (output / "intro" / "start-common.lua").write_bytes(("\n".join(lines) + "\n").encode("latin-1"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("complete", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--side-source", type=Path, required=True)
    parser.add_argument("--hero-source", type=Path, required=True)
    parser.add_argument("--face-source", type=Path, required=True)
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
    hero_rows = menu_rows(args.hero_source, controls, labels, HERO_CONTAINER, (MENU_BUTTON,), ("line",), (3,))
    preset_views, preset_records = hero_presets(database, raster, controls, labels, args.output)
    stage_intro_common(args.complete, args.output)
    face_buttons = [
        {"command": command, "caption": re.sub(r"<[^>]+>", "", labels[int(caption, 0)]),
         "rect": rect(controls[FACE_CONTAINER, command])}
        for _, command, caption in FACE_BUTTON.findall(args.face_source.read_text(encoding="latin-1"))
    ]
    if {button["command"] for button in face_buttons} != {"play", "cancel", "customhead"}:
        raise ValueError("unexpected face confirmation controls in the source")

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

    sequence = [rect(controls[SEQUENCE_CONTAINER, name]) for name in ("top_background", "bottom_background")]
    config = {"screen": [container["Width"], container["Height"]], "logo": layers, "rows": rows, "sideRows": side_rows,
              "heroRows": hero_rows, "presets": preset_views,
              "faceButtons": face_buttons, "facePreview": rect(controls[FACE_CONTAINER, "unitshow"]),
              "sequenceBars": sequence}
    (args.output / "layout.json").write_text(json.dumps(config, ensure_ascii=False) + "\n", encoding="utf-8")
    (args.output / "hero-presets.txt").write_text(preset_records, encoding="ascii")
    print("Engine menu: containers 347, 353, 354 and 361, six presets and the start zone per side")


if __name__ == "__main__":
    main()
