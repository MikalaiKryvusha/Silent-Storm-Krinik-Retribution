"""Build the offline HTML port map from both pinned Git trees and Complete/game.db."""

import argparse
import base64
import collections
import gzip
import hashlib
import json
import re
import runpy
import subprocess
import sys
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / "reports" / "port-map"
SOURCE = set(".c .cpp .cc .cxx .h .hh .hpp .inl .inc .asm .s .idl .def .rc .rc2 .lua .l .vsh .psh .hlsl .fx .mel".split())
GAME = set("Game Main ADOImport DBFormat FileIO FModSound Input MiscDll Misc Script Image third_party".split())
SCOPES = ["Механики", "Код Reconstruction", "Код Nival", "Сценарии и карты", "Файлы игры", "Инструменты и архив"]
MODULES = {
    "Game": "запуск приложения и создание подсистем игры", "Main": "игровой движок Silent Storm",
    "Script": "виртуальная машина Lua, разбор и исполнение скриптов",
    "DBFormat": "игровые записи и связи между ними", "FileIO": "потоки, пакеты и сериализация",
    "Misc": "базовые типы, математика и управление объектами", "MiscDll": "консоль, команды и журналы игры",
    "Input": "события устройств и привязки команд", "Image": "декодирование изображений",
    "FModSound": "воспроизведение звука", "ADOImport": "чтение базы данных",
    "MapEdit": "редактор игровых карт", "OpenDynamix": "инструменты физики", "third_party": "внешние библиотеки",
    "Scintilla": "редактирование текста", "TexConv": "преобразование текстур", "PkgBuilder": "сборка игровых пакетов",
    "ShaderCompiler": "компиляция шейдеров", "FontGen": "создание шрифтов", "LSConverter": "обработка данных озвучки",
}
ASSET_TYPES = {"Textures": "текстура", "LRTextures": "текстура низкого разрешения", "Geometries": "геометрия модели",
               "Animations": "анимация", "Binds": "привязка модели к костям", "Skeletons": "скелет модели",
               "Heads": "модель головы", "Sounds": "звук", "VOICEOVER": "реплика озвучки", "Fonts": "шрифт",
               "AIGeometries": "геометрия для игровой логики", "Locators": "локаторы объектов"}

MAIN_TOPICS = [
    (r"camera|projection", "камера, направление взгляда и преобразование координат"),
    (r"^script|^a5script", "команды и события сценариев Lua"),
    (r"^rpg", "правила персонажей, предметов и взаимодействий в RPG"),
    (r"^ai", "тактический ИИ, восприятие и выбор действий"),
    (r"^sc(?:enario|flow|chapter)", "состояние сценария и переходы между его узлами"),
    (r"terrain|grass", "рельеф, материалы земли и растительность"),
    (r"^building|^bsp", "геометрия мира, здания и их пространственная структура"),
    (r"^(?:gfx|g[a-z])|^render|^2dscene", "построение и отрисовка сцены"),
    (r"^i(?:mission|global|hero|side|mainmenu|face|chapter)|^ui", "игровые экраны и их взаимодействие с игроком"),
    (r"^wunit|^wdumbunit|^unit", "состояние бойца в мире и его команды"),
    (r"^w[a-z]", "объекты игрового мира и ход симуляции"),
    (r"^map|^grid|^path", "пространственные данные карты и размещение объектов"),
    (r"sound|music", "звук и музыкальное сопровождение"),
]


def describe_source(path, module):
    p = PurePosixPath(path)
    if p.stem.lower() == "stdafx":
        return "Общие заголовки и параметры компиляции модуля " + module + "."
    topic = MODULES.get(module, "модуль " + module)
    if module == "Main":
        topic = next((title for pattern, title in MAIN_TOPICS if re.search(pattern, p.stem, re.I)), topic)
    role = "Объявления типов и функций" if p.suffix.lower() in {".h", ".hpp", ".hh"} else "Исходная реализация"
    if p.suffix.lower() in {".lua", ".l"}:
        return "Игровой сценарий или библиотека Lua из каталога " + str(p.parent) + "."
    if p.suffix.lower() in {".rc", ".rc2", ".def", ".idl"}:
        role = "Описание ресурсов или платформенного интерфейса"
    return f"{role} {p.stem}. Область работы — {topic}."


def git(repo, *args, data=None):
    return subprocess.check_output(["git", "--no-replace-objects", "-C", str(repo), *args], input=data)


def tree(repo, revision):
    entries = {}
    for record in git(repo, "ls-tree", "-rz", revision).split(b"\0"):
        if record:
            meta, name = record.split(b"\t", 1)
            entries[name.decode()] = meta.split()[2].decode()
    return entries


def code_info(repo, files):
    # One Git process for the complete tree. Retain identifiers and a content hash.
    ids = list(dict.fromkeys(oid for name, oid in files.items() if PurePosixPath(name).suffix.lower() in SOURCE))
    data = git(repo, "cat-file", "--batch", data=("\n".join(ids) + "\n").encode())
    at, info = 0, {}
    for oid in ids:
        end = data.index(b"\n", at)
        head = data[at:end].split()
        if head[:2] != [oid.encode(), b"blob"]:
            raise ValueError(f"unreadable source object {oid}")
        at = end + 1
        blob = data[at:at + int(head[2])]
        at += len(blob) + 1
        if blob.startswith(b"version https://git-lfs.github.com/spec/"):
            info[oid] = (blob.splitlines()[1].decode(), "")
            continue
        blob = blob.replace(b"\r\n", b"\n")
        src = blob.decode("latin1")
        names = re.findall(r"^\s*(?:class|struct|namespace|enum\s+class)\s+(\w+)|^\s*(?:[\w:<>,*&]+\s+)+([A-Za-z_]\w*::[~\w]+)\s*\(|^function\s+(\w+)", src, re.M)
        symbols = list(dict.fromkeys(next(x for x in t if x) for t in names))
        info[oid] = (hashlib.sha256(blob).hexdigest(), ", ".join(symbols[:8]))
    return info


def original_module(path):
    parts = PurePosixPath(path).parts
    for index, part in enumerate(parts):
        if part.casefold() == "a5dll" and index + 1 < len(parts):
            return parts[index + 1], "/".join(parts[index + 1:])
    return (parts[-2] if len(parts) > 1 else parts[0]), None


def make_map():
    e = json.loads((DEST / "evidence.json").read_text(encoding="utf-8"))
    repo, archive = ROOT / "Silent-Storm-Reconstruction", ROOT / "upstream"
    rrev, nrev = e["sources"]["reconstruction"], e["sources"]["nival"]
    recon, nival = tree(repo, rrev), tree(archive, nrev)
    rinfo, ninfo = code_info(repo, recon), code_info(archive, nival)
    rows, proofs, facts, seen = [], [], {}, set()
    def row(key, scope, group, title, about="", symbols="", links=None):
        if key in seen:
            raise ValueError(f"duplicate inventory key {key}")
        seen.add(key)
        rows.append([key, scope, group, title, about, symbols, links or []])

    for item in e["mechanics"]:
        if not (ROOT / item["report"]).is_file():
            raise ValueError(item["report"])
        i = len(proofs)
        proofs.append([item["title"], item["result"], item["report"]])
        for field, state in [("partial", 1), ("complete", 2)]:
            for key in item.get(field, []):
                entry = facts.setdefault(key, [state, []])
                entry[0] = max(entry[0], state)
                entry[1].append(i)
        key = "mechanic:" + item["id"]
        related = item.get("partial", []) + item.get("complete", []) + e["mechanicSources"].get(item["title"], [])
        row(key, 0, "Работа в игре", item["title"], item["result"], links=list(dict.fromkeys(related)))
        facts[key] = [{"red": 0, "yellow": 1, "green": 2}[item["status"]], [i]]
    for title, description in e["unstarted"].items():
        row("mechanic:" + title, 0, "Работа в игре", title, description, links=e["mechanicSources"][title])

    equivalents = {p.casefold(): p for p in recon}
    for path, oid in recon.items():
        parts = PurePosixPath(path).parts
        is_code = PurePosixPath(path).suffix.lower() in SOURCE
        scope = 1 if parts[0] in GAME and is_code else 5
        row("r:" + path, scope, parts[0] if len(parts) > 1 else "Reconstruction", path,
            describe_source(path, parts[0]) if is_code else f"Файл проекта Reconstruction из каталога {PurePosixPath(path).parent}.",
            rinfo.get(oid, ("", ""))[1])
    for path, oid in nival.items():
        parts = PurePosixPath(path).parts
        key, links = "n:" + path, []
        if PurePosixPath(path).suffix.lower() in SOURCE:
            group, matching = original_module(path)
            other = equivalents.get((matching or "").casefold())
            if other:
                ref = "r:" + other
                links.append(ref)
                if ref in facts and ninfo[oid][0] == rinfo.get(recon[other], (None,))[0]:
                    facts.setdefault(key, facts[ref])
            row(key, 2, group, path, describe_source(path, group),
                ninfo[oid][1], links)
        elif parts[0] == "Complete":
            group = parts[1] if len(parts) > 2 else "Корень поставки"
            row(key, 4, group, path, ASSET_TYPES.get(group, "Файл игровой поставки") + " · " + parts[-1])
        else:
            row(key, 5, "/".join(parts[:2]) if len(parts) > 2 else "Nival", path, "Файл исходного архива Nival.")

    database = archive / "Complete/game.db"
    pointer = git(archive, "show", nrev + ":Complete/game.db")
    if b"oid sha256:" + hashlib.sha256(database.read_bytes()).hexdigest().encode() not in pointer.splitlines():
        raise ValueError("Complete/game.db differs from the pinned database")
    read_table = runpy.run_path(str(ROOT / "tools/extract-raster-assets.py"))["table_rows"]
    tables = [("Scripts", 0xE000000C, "Lua-скрипты"), ("Templates", 4, "Шаблоны"), ("TemplVariants", 5, "Варианты шаблонов"),
              ("GlobalMaps", 16, "Глобальные карты"), ("ScenarioZones", 79, "Зоны сценариев")]
    template_names = {}
    for table, table_id, label in tables:
        for values, strings in read_table(database, table_id):
            number = values["ID"]
            links = []
            def related(name, field):
                target = values.get(field, 0)
                if target > 0:
                    links.append(f"db:{name}/{target}")
            symbols = ""
            name = strings.get("UserName") or label
            if table == "Scripts":
                code = strings.get("CodeText", "")
                symbols = ", ".join(dict.fromkeys(re.findall(r"^\s*function\s+(\w+)", code, re.M)))[:450]
                about = f"Скрипт Lua 4 из таблицы Scripts. Строк исходного текста: {len(code.splitlines())}."
            elif table == "TemplVariants":
                related("Templates", "TemplateID")
                related("Scripts", "ScriptID")
                name = template_names.get(values["TemplateID"], label)
                about = f"Вариант шаблона {name} ({values['TemplateID']}). Диапазон этажей {values['MinCutFloor']}…{values['MaxCutFloor']}."
            elif table == "GlobalMaps":
                related("ScenarioZones", "StartZoneID")
                related("ScenarioZones", "BaseZoneID")
                related("Scripts", "ScriptID")
                about = f"Карта кампании. Сценарий {values['Scenario']}, начальная зона {values['StartZoneID']}, база {values['BaseZoneID']}."
            elif table == "ScenarioZones":
                related("Templates", "TemplateID1")
                related("Templates", "TemplateID2")
                related("Templates", "TemplateID3")
                about = f"Зона сценария {values['Scenario']}. В ней определены шаблоны, улики и условия доступа."
            else:
                template_names[number] = name
                about = f"Шаблон игровой сцены {name}. Размер по базе {values['Width']} × {values['Height']}. Варианты определяют наполнение сцены."
            row(f"db:{table}/{number}", 3, label, f"{table} {number} · {name}", about, symbols, links)

    missing = set(facts) - seen
    missing.update(key for values in e["mechanicSources"].values() for key in values if key not in seen)
    if missing:
        raise ValueError("Evidence references missing inventory items: " + ", ".join(sorted(missing)))
    # Some original records point outside the published tables; display the ID in the text, never a broken drill-down.
    for item in rows:
        item[6] = [ref for ref in item[6] if ref in seen]
    return {"rows": rows, "facts": facts, "proofs": proofs, "scopes": SCOPES, "revisions": e["sources"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    data = make_map()
    content = json.dumps(data, ensure_ascii=False, separators=(",", ":")).encode()
    compressed = bytearray(gzip.compress(content, compresslevel=9, mtime=0))
    compressed[9] = 255  # Keep the optional gzip OS marker identical on all build hosts.
    packed = base64.b64encode(compressed).decode()
    page = (DEST / "template.html").read_text(encoding="utf-8").replace("__PORT_MAP_PAYLOAD__", packed)
    output = DEST / "index.html"
    if args.check:
        if not output.is_file() or output.read_text(encoding="utf-8") != page:
            parser.exit(1, "Port map is stale. Run python -B tools/build-port-map.py\n")
    else:
        output.write_text(page, encoding="utf-8", newline="\n")
    counts = collections.Counter(entry[1] for entry in data["rows"])
    print(" | ".join(f"{name}: {counts[i]}" for i, name in enumerate(SCOPES)))


if __name__ == "__main__":
    if not sys.stdout.isatty():
        sys.stdout.reconfigure(encoding="utf-8")
    main()
