"""Local archive of the game's raster assets for upscaling and UI work (plan 29, owner decision D3).

Reads Nival MMP textures (Image/mmpFormat.h: signature "MMP\\0", NGfx::EPixelFormat, average colour,
width, height, mip count; then every mip level, the largest first) and Windows icon/cursor files, and
writes under <out> (default assets-local/raster, git-ignored - the publisher's data never enters git):

  original/<folder>/<file>   the source bytes, unchanged
  png/<folder>/<id>.png      the top mip level as RGBA PNG (what an upscaler takes)
  catalog.csv                id, folder, kind, format, width, height, mips, bytes, sha256, png

Pixel formats (Main/GPixelFormat.h): 1 DXT1, 3 DXT3, 6 A8R8G8B8 (stored B,G,R,A), 8 R5G6B5.
Pure standard library: zlib for PNG, hand-written DXT1/DXT3/565 decoders - no installs.

  ui-textures.csv            the UI textures alone, named from the UITextures table (--names)
  png/Cursors-software/      the textured in-game cursors (UICursors -> UITextures), named (--names)
  cursors.csv                their hotspots and the paired Windows .cur hardware cursors (--names)

Usage: python -I tools/extract-raster-assets.py [--source upstream/Complete] [--out assets-local/raster] [--limit N]
       python -I tools/extract-raster-assets.py --names     (after an extraction: add the UI names)

[TESTED: 2026-12-06 · see testcases/reports/2026-12-06_raster_archive.md]
"""

import csv
import hashlib
import os
import shutil
import struct
import sys
import zlib

MMP_SIGNATURE = 0x00504D4D
FORMATS = {1: "DXT1", 3: "DXT3", 6: "A8R8G8B8", 8: "R5G6B5"}
FOLDERS = ("Textures", "LRTextures")          # MMP folders; res/Cursors holds .ico/.cur
ICON_FOLDER = os.path.join("res", "Cursors")


def png_bytes(width, height, rgba):
    """Encode RGBA8 rows as a PNG (filter 0 on every row)."""
    stride = width * 4
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        raw += rgba[y * stride:(y + 1) * stride]

    def chunk(tag, data):
        body = tag + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")


def rgb565(v):
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    return (r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)


def decode_dxt(data, width, height, dxt3):
    """S3TC block decoder: DXT1 (8-byte blocks, 1-bit alpha) and DXT3 (16-byte blocks, explicit 4-bit alpha)."""
    out = bytearray(width * height * 4)
    bw, bh = max(1, (width + 3) // 4), max(1, (height + 3) // 4)
    block = 16 if dxt3 else 8
    pos = 0
    for by in range(bh):
        for bx in range(bw):
            if dxt3:
                alpha = int.from_bytes(data[pos:pos + 8], "little")
                pos += 8
            c0, c1, bits = struct.unpack_from("<HHI", data, pos)
            pos += 8
            r0, g0, b0 = rgb565(c0)
            r1, g1, b1 = rgb565(c1)
            if c0 > c1 or dxt3:
                pal = ((r0, g0, b0, 255), (r1, g1, b1, 255),
                       ((2 * r0 + r1) // 3, (2 * g0 + g1) // 3, (2 * b0 + b1) // 3, 255),
                       ((r0 + 2 * r1) // 3, (g0 + 2 * g1) // 3, (b0 + 2 * b1) // 3, 255))
            else:
                pal = ((r0, g0, b0, 255), (r1, g1, b1, 255),
                       ((r0 + r1) // 2, (g0 + g1) // 2, (b0 + b1) // 2, 255), (0, 0, 0, 0))
            for py in range(4):
                y = by * 4 + py
                if y >= height:
                    break
                row = y * width
                for px in range(4):
                    x = bx * 4 + px
                    if x >= width:
                        continue
                    i = py * 4 + px
                    r, g, b, a = pal[(bits >> (2 * i)) & 3]
                    if dxt3:
                        a = ((alpha >> (4 * i)) & 15) * 17
                    o = (row + x) * 4
                    out[o:o + 4] = bytes((r, g, b, a))
    return out, pos


def decode_mmp(blob):
    """Return (format, width, height, mips, rgba of the top mip) or raise ValueError."""
    if len(blob) < 24:
        raise ValueError("short header")
    sig, fmt, _avg, width, height, mips = struct.unpack_from("<IIIiii", blob)
    if sig != MMP_SIGNATURE or width <= 0 or height <= 0:
        raise ValueError("not an MMP texture")
    body = memoryview(blob)[24:]
    if fmt == 6:
        n = width * height * 4
        if len(body) < n:
            raise ValueError("truncated top mip")
        rgba = bytearray(body[:n])
        rgba[0::4], rgba[2::4] = body[2:n:4], body[0:n:4]      # B,G,R,A -> R,G,B,A
    elif fmt == 8:
        n = width * height * 2
        if len(body) < n:
            raise ValueError("truncated top mip")
        rgba = bytearray(width * height * 4)
        for i, (v,) in enumerate(struct.iter_unpack("<H", body[:n])):
            rgba[i * 4:i * 4 + 4] = bytes((*rgb565(v), 255))
    elif fmt in (1, 3):
        need = max(1, (width + 3) // 4) * max(1, (height + 3) // 4) * (16 if fmt == 3 else 8)
        if len(body) < need:
            raise ValueError("truncated top mip")
        rgba, _ = decode_dxt(bytes(body[:need]), width, height, fmt == 3)
    else:
        raise ValueError(f"unsupported pixel format {fmt}")
    return fmt, width, height, mips, flip_rows(rgba, width, height)


def flip_rows(rgba, width, height):
    """MMP stores rows bottom-up like BMP: portrait 5890 "Abala" reads upside down in file order
    (checked 2026-12-06 by eye). The engine uploads file order and its UVs compensate; a person
    and an upscaler need the picture upright."""
    stride = width * 4
    return b"".join(bytes(rgba[y * stride:(y + 1) * stride]) for y in range(height - 1, -1, -1))


def decode_icon(blob):
    """Largest 32-bit BMP image of an ICO/CUR file as RGBA, or raise ValueError (PNG entries are copied as is)."""
    _res, kind, count = struct.unpack_from("<HHH", blob)
    if kind not in (1, 2) or count == 0:
        raise ValueError("not an icon")
    entries = [struct.unpack_from("<BBBBHHII", blob, 6 + 16 * i) for i in range(count)]
    w, h, _c, _r, _p, _b, size, offset = max(entries, key=lambda e: (e[0] or 256) * (e[1] or 256))
    data = blob[offset:offset + size]
    if data[:8] == b"\x89PNG\r\n\x1a\n":
        return "PNG", data
    hdr_size, bw, bh2, _planes, bpp = struct.unpack_from("<IiiHH", data)
    height = bh2 // 2
    if bpp == 32:
        stride = bw * 4
        pixels = data[hdr_size:hdr_size + stride * height]
        rgba = bytearray(bw * height * 4)
        for y in range(height):                           # bottom-up BGRA rows
            src = pixels[(height - 1 - y) * stride:(height - y) * stride]
            row = bytearray(src)
            row[0::4], row[2::4] = src[2::4], src[0::4]
            rgba[y * stride:(y + 1) * stride] = row
        return "ICO32", (bw, height, rgba)
    if bpp not in (1, 4, 8):
        raise ValueError(f"{bpp}-bit icon")
    # Paletted icon: BGRX palette, bottom-up XOR rows padded to 4 bytes, then a 1-bit AND mask (1 = transparent).
    colours = struct.unpack_from("<I", data, 32)[0] or (1 << bpp)
    palette = [data[hdr_size + 4 * i:hdr_size + 4 * i + 3][::-1] for i in range(colours)]
    xor_stride = ((bw * bpp + 31) // 32) * 4
    and_stride = ((bw + 31) // 32) * 4
    xor = hdr_size + 4 * colours
    mask = xor + xor_stride * height
    rgba = bytearray(bw * height * 4)
    for y in range(height):
        src_y = height - 1 - y
        for x in range(bw):
            bit = x * bpp
            byte = data[xor + src_y * xor_stride + bit // 8]
            index = (byte >> (8 - bpp - bit % 8)) & ((1 << bpp) - 1)
            transparent = (data[mask + src_y * and_stride + x // 8] >> (7 - x % 8)) & 1
            o = (y * bw + x) * 4
            rgba[o:o + 4] = bytes((*palette[index], 0 if transparent else 255))
    return f"ICO{bpp}", (bw, height, rgba)


def ui_texture_names(game_db):
    """UITextures (table 49 of the v1.2 columnar game.db): file id of R_1024x768 -> UserName.

    Row layout observed 2026-12-06: per record one int chunk (count, then ID, R_800x600, R_1024x768,
    R_1280x960, R_1600x1200) and one UTF-16 chunk (UserName). Only R_1024x768 is filled in the
    published data (researches/04).
    """
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from native_save import chunks, field, uint32
    data = memoryview(open(game_db, "rb").read())
    entries = list(chunks(field(field(data, 1), 1)))
    tables = {uint32(k): uint32(v) for (_, k), (_, v) in zip(entries[::2], entries[1::2])}
    objects = {uint32(field(o, 0)): field(o, 1) for _, o in chunks(field(data, 2))}
    table = objects[tables[49]]
    columns = [bytes(p).decode("latin-1") for _, p in chunks(field(table, 6))]
    if columns[:3] != ["ID", "R_800x600", "R_1024x768"]:
        raise ValueError(f"unexpected UITextures columns {columns}")
    names = {}
    for (_, ints), (_, text) in zip(chunks(field(table, 2)), chunks(field(table, 4))):
        values = struct.unpack_from("<5i", field(ints, 2))
        name = bytes(field(text, 1)).decode("utf-16-le") if list(chunks(text)) else ""
        if values[2] > 0:
            names.setdefault(str(values[2]), []).append(name)
    return names


def table_rows(game_db, table_id, *, include_floats=False):
    """Rows of one columnar game.db table as (numbers by column name, strings by column name)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from native_save import chunks, field, uint32
    data = memoryview(open(game_db, "rb").read())
    entries = list(chunks(field(field(data, 1), 1)))
    tables = {uint32(k): uint32(v) for (_, k), (_, v) in zip(entries[::2], entries[1::2])}
    objects = {uint32(field(o, 0)): field(o, 1) for _, o in chunks(field(data, 2))}
    table = objects[tables[table_id]]

    def names(tag):
        try:
            return [bytes(p).decode("latin-1") for _, p in chunks(field(table, tag))]
        except ValueError:
            return []
    int_cols, str_cols = names(6), names(8)
    int_rows = list(chunks(field(table, 2)))
    float_cols = names(7) if include_floats else []
    float_rows = list(chunks(field(table, 3))) if float_cols else []
    if float_cols and len(float_rows) != len(int_rows):
        raise ValueError(f"mismatched float rows in table {table_id}")
    try:
        str_rows = [payload for _, payload in chunks(field(table, 4))]
    except ValueError:
        str_rows = [None] * len(int_rows)
    rows = []
    for index, ((_, ints), text) in enumerate(zip(int_rows, str_rows)):
        count = uint32(field(ints, 1))
        values = struct.unpack_from(f"<{count}i", field(ints, 2))
        strings = [bytes(p).decode("utf-16-le") for _, p in chunks(text)] if text is not None else []
        numeric = dict(zip(int_cols, values))
        if float_cols:
            floats = struct.unpack(f"<{len(float_cols)}f", field(float_rows[index][1], 2))
            numeric.update(zip(float_cols, floats))
        rows.append((numeric, dict(zip(str_cols, strings))))
    return rows


def software_cursors(source, out):
    """The game's textured ("software") cursors: UICursors (table 0x71) -> UITextures -> file id.

    Writes png/Cursors-software/<name> <file id>.png (copies of the decoded textures) and
    cursors.csv with the hotspot and the paired Windows .cur file used for the hardware cursor.
    """
    game_db = os.path.join(source, "game.db")
    ui = {i["ID"]: (i["R_1024x768"], s.get("UserName", "")) for i, s in table_rows(game_db, 49)}
    folder = os.path.join(out, "png", "Cursors-software")
    os.makedirs(folder, exist_ok=True)
    rows = []
    for ints, strings in table_rows(game_db, 0x71):
        file_id, ui_name = ui.get(ints.get("UITexture"), (0, ""))
        name = strings.get("UserName", "") or f"cursor{ints['ID']}"
        png = os.path.join(out, "png", "Textures", f"{file_id}.png")
        copied = ""
        if file_id > 0 and os.path.exists(png):
            copied = f"{name} {file_id}.png"
            shutil.copyfile(png, os.path.join(folder, copied))
        rows.append({"id": ints["ID"], "name": name, "ui_texture_name": ui_name, "texture_file": file_id,
                     "center_x": ints.get("CenterX"), "center_y": ints.get("CenterY"),
                     "hardware_cur": strings.get("FileName", ""), "png": copied})
    with open(os.path.join(out, "cursors.csv"), "w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)
    print(f"software cursors: {len(rows)} records, {sum(1 for r in rows if r['png'])} PNG in png/Cursors-software")


def add_names(source, out):
    """Add ui_name to catalog.csv, write ui-textures.csv (the UI textures alone) and the software cursors."""
    software_cursors(source, out)
    names = ui_texture_names(os.path.join(source, "game.db"))
    path = os.path.join(out, "catalog.csv")
    rows = list(csv.DictReader(open(path, encoding="utf-8")))
    for row in rows:
        row["ui_name"] = " | ".join(names.get(row["id"], [])) if row["folder"] == "Textures" else ""
    fields = list(rows[0].keys())
    with open(path, "w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    ui = [r for r in rows if r["ui_name"]]
    with open(os.path.join(out, "ui-textures.csv"), "w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=fields)
        writer.writeheader()
        writer.writerows(sorted(ui, key=lambda r: r["ui_name"].lower()))
    print(f"UITextures names: {sum(len(v) for v in names.values())} records -> {len(names)} files; "
          f"{len(ui)} catalogue rows named")


def main(argv):
    source, out, limit = "upstream/Complete", "assets-local/raster", None
    args = list(argv)
    while args:
        flag = args.pop(0)
        if flag == "--source":
            source = args.pop(0)
        elif flag == "--out":
            out = args.pop(0)
        elif flag == "--limit":
            limit = int(args.pop(0))
        elif flag == "--names":
            add_names(source, out)
            return
        else:
            raise SystemExit(__doc__)
    rows, failures = [], []
    jobs = [(folder, name) for folder in FOLDERS + (ICON_FOLDER,)
            if os.path.isdir(os.path.join(source, folder))
            for name in sorted(os.listdir(os.path.join(source, folder)))]
    if limit:
        jobs = jobs[:limit]
    for done, (folder, name) in enumerate(jobs, 1):
        src = os.path.join(source, folder, name)
        if not os.path.isfile(src):
            continue
        blob = open(src, "rb").read()
        tag = folder.replace(os.sep, "/")
        os.makedirs(os.path.join(out, "original", folder), exist_ok=True)
        shutil.copyfile(src, os.path.join(out, "original", folder, name))
        png_rel = os.path.join("png", folder, os.path.splitext(name)[0] + ".png")
        row = {"id": name, "folder": tag, "kind": "texture" if folder in FOLDERS else "cursor", "format": "",
               "width": "", "height": "", "mips": "", "bytes": len(blob),
               "sha256": hashlib.sha256(blob).hexdigest(), "png": ""}
        try:
            if folder in FOLDERS:
                fmt, width, height, mips, rgba = decode_mmp(blob)
                row.update(format=FORMATS.get(fmt, fmt), width=width, height=height, mips=mips)
                png = png_bytes(width, height, rgba)
            else:
                kind, payload = decode_icon(blob)
                row["format"] = kind
                if kind == "PNG":
                    png = payload
                else:
                    width, height, rgba = payload
                    row.update(width=width, height=height)
                    png = png_bytes(width, height, rgba)
            os.makedirs(os.path.dirname(os.path.join(out, png_rel)), exist_ok=True)
            with open(os.path.join(out, png_rel), "wb") as fh:
                fh.write(png)
            row["png"] = png_rel.replace(os.sep, "/")
        except (ValueError, struct.error) as error:
            failures.append(f"{tag}/{name}: {error}")
        rows.append(row)
        if done % 1000 == 0:
            print(f"{done}/{len(jobs)}", flush=True)
    with open(os.path.join(out, "catalog.csv"), "w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=list(rows[0].keys()) if rows else ["id"])
        writer.writeheader()
        writer.writerows(rows)
    print(f"files {len(rows)} · png {sum(1 for r in rows if r['png'])} · not decoded {len(failures)}")
    for line in failures[:20]:
        print("  not decoded:", line)


if __name__ == "__main__":
    main(sys.argv[1:])
