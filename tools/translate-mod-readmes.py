"""Russian machine-translated copies of the README files of a mods folder (owner's request, 2026-12-06).

Finds files named like readme (readme*, read me, read_me) under <root>, extracts their text (txt in
UTF-8/UTF-16/CP1251/CP1252, html, docx, Word 97 .doc by its UTF-16 text runs), skips the ones that are
already Russian (more than half of the letters Cyrillic), sends the rest to Google Translate (the free
translate_a/single endpoint, source auto-detected, target ru) and writes "<stem>.ru.txt" next to each
original in UTF-8 with a BOM. Originals are never changed. A copy that already exists is kept unless
--force is given.

Usage: python -I tools/translate-mod-readmes.py "<mods root>" [--force] [--dry-run]

[TESTED: 2026-12-06 · run on the owner's D:\\Games\\Silent Storm Gold\\Silent Storm Mods; see STATUS]
"""

import html.parser
import io
import json
import os
import re
import sys
import time
import urllib.parse
import urllib.request
import zipfile

ENDPOINT = "https://translate.googleapis.com/translate_a/single?client=gtx&sl=auto&tl=ru&dt=t"
CHUNK = 3500            # characters per request, cut on line boundaries
PAUSE = 0.4             # seconds between requests to the free endpoint
README = re.compile(r"read[ _]?me", re.IGNORECASE)
TEXT_EXT = {".txt", ".nfo", ".html", ".htm", ".docx", ".doc", ".vhd"}


class _Text(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.parts = []

    def handle_data(self, data):
        self.parts.append(data)

    def handle_starttag(self, tag, attrs):
        if tag in ("br", "p", "div", "li", "tr", "h1", "h2", "h3"):
            self.parts.append("\n")


def decode_bytes(raw):
    if raw.startswith(b"\xef\xbb\xbf"):
        return raw[3:].decode("utf-8", "replace")
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        return raw.decode("utf-16", "replace")
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        pass
    # 8-bit text: CP1251 when bytes 0xC0-0xFF dominate the non-ASCII part, else CP1252.
    high = sum(1 for b in raw if b >= 0x80)
    cyr = sum(1 for b in raw if b >= 0xC0)
    return raw.decode("cp1251" if high and cyr / high > 0.7 else "cp1252", "replace")


def extract(path):
    ext = os.path.splitext(path)[1].lower()
    raw = open(path, "rb").read()
    if ext in (".html", ".htm"):
        parser = _Text()
        parser.feed(decode_bytes(raw))
        return re.sub(r"\n{3,}", "\n\n", "".join(parser.parts)).strip()
    if ext == ".docx":
        with zipfile.ZipFile(io.BytesIO(raw)) as z:
            xml = z.read("word/document.xml").decode("utf-8")
        paragraphs = re.findall(r"<w:p[ >].*?</w:p>", xml, re.S)
        return "\n".join("".join(re.findall(r"<w:t[^>]*>([^<]*)</w:t>", p)) for p in paragraphs).strip()
    if ext == ".doc":
        runs = re.findall(rb"(?:[\x09\x0a\x0d\x20-\x7e]\x00|[\x00-\xff]\x04){8,}", raw)
        return "\n".join(r.decode("utf-16-le", "replace") for r in runs).replace("\r", "\n").strip()
    return decode_bytes(raw).replace("\r\n", "\n").replace("\r", "\n").strip()


def cyrillic_share(text):
    letters = [c for c in text if c.isalpha()]
    return sum(1 for c in letters if "\u0400" <= c <= "\u04ff") / max(1, len(letters))


def translate(text):
    out, chunk = [], ""
    pieces = []
    for line in text.split("\n"):
        while len(line) > CHUNK:                     # a single giant line
            pieces.append(line[:CHUNK])
            line = line[CHUNK:]
        if len(chunk) + len(line) + 1 > CHUNK:
            pieces.append(chunk)
            chunk = ""
        chunk += line + "\n"
    if chunk.strip():
        pieces.append(chunk)
    for piece in pieces:
        data = urllib.parse.urlencode({"q": piece}).encode()
        request = urllib.request.Request(ENDPOINT, data=data, headers={
            "User-Agent": "Mozilla/5.0", "Content-Type": "application/x-www-form-urlencoded;charset=UTF-8"})
        result = json.loads(urllib.request.urlopen(request, timeout=30).read().decode("utf-8"))
        out.append("".join(part[0] for part in result[0] if part and part[0]))
        time.sleep(PAUSE)
    return "".join(out).strip()


def main(argv):
    if not argv:
        raise SystemExit(__doc__)
    root, force, dry = argv[0], "--force" in argv, "--dry-run" in argv
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")
    counts = {"translated": 0, "russian": 0, "kept": 0, "empty": 0, "failed": 0}
    for folder, _dirs, files in sorted(os.walk(root)):
        for name in sorted(files):
            stem, ext = os.path.splitext(name)
            if not README.search(name) or ext.lower() not in TEXT_EXT or stem.endswith(".ru"):
                continue
            path = os.path.join(folder, name)
            rel = os.path.relpath(path, root)
            target = os.path.join(folder, stem + ".ru.txt")
            try:
                text = extract(path)
            except (OSError, zipfile.BadZipFile, KeyError) as error:
                counts["failed"] += 1
                print(f"failed   {rel}: {error}")
                continue
            if len(text) < 20:
                counts["empty"] += 1
                print(f"empty    {rel}")
                continue
            if cyrillic_share(text) > 0.5:
                counts["russian"] += 1
                print(f"russian  {rel}")
                continue
            if os.path.exists(target) and not force:
                counts["kept"] += 1
                print(f"kept     {rel}")
                continue
            if dry:
                print(f"would    {rel} ({len(text)} chars)")
                continue
            try:
                russian = translate(text)
            except Exception as error:               # network or endpoint refusal: report and go on
                counts["failed"] += 1
                print(f"failed   {rel}: {error}")
                continue
            header = (f"Машинный перевод Google Translate ({time.strftime('%Y-%m-%d')}). "
                      f"Оригинал: {name}\n{'=' * 72}\n\n")
            with open(target, "w", encoding="utf-8-sig", newline="\r\n") as fh:
                fh.write(header + russian + "\n")
            counts["translated"] += 1
            print(f"translated {rel} -> {os.path.basename(target)}")
    print(" · ".join(f"{k} {v}" for k, v in counts.items()))


if __name__ == "__main__":
    main(sys.argv[1:])
