# Test run report — local archive of the game's raster assets (plan 29)

**Created:** 2026-12-06 13:14 +03:00 · **Run by:** Claude Code (Opus 5.5) · **Version/build:** `tools/extract-raster-assets.py` at the commit that adds it; data `upstream/Complete` (Nival `ae92317`)

## 1. Work

`tools/extract-raster-assets.py` against plan 29's acceptance: every raster file of `upstream/Complete` copied unchanged, a PNG of the top mip for every verified format, a catalogue whose row count equals the inventory, and the UI textures named from `game.db` → `UITextures`.

## 2. Contour

Windows 11, Python 3.14.4, standard library only (no Pillow on the machine). Input: `upstream/Complete/Textures` (9 405 MMP), `LRTextures` (5 912 MMP), `res/Cursors` (25 ICO/CUR), `game.db` (table 49). Output: `assets-local/raster/` — git-ignored, the publisher's data.

## 3. Runs

| # | Moment | Command | Exit / outcome |
|---|---|---|---|
| 1 | 2026-12-06 13:05 +03:00 | decoder check: `decode_mmp` on 1971, 2097, 2099, 3959 and the largest DXT1 (5856) | 1971 RGBA SHA-256 `67d21fe0…` equals the terrain-texture reference; 3959 and 5856 decode without block artefacts — but upside down, which this check missed (see run 7) |
| 2 | 2026-12-06 13:06 +03:00 | `python -I tools/extract-raster-assets.py` | 0 · files 15 342 · png 15 317 · 25 cursors not decoded (1- and 4-bit icons) |
| 3 | 2026-12-06 13:09 +03:00 | `python -I tools/extract-raster-assets.py --names` | 0 · 628 UITextures records → 627 files; 611 catalogue rows named |
| 4 | 2026-12-06 13:10 +03:00 | paletted icon decoder on all 25 cursors | 25 decoded; `Normal.cur` viewed at 4× — an arrow with outline and transparent background |
| 5 | 2026-12-06 13:10–13:13 +03:00 | `python -I tools/extract-raster-assets.py` then `--names` | 0 · files 15 342 · png 15 342 · not decoded 0; 611 rows named |
| 6 | 2026-12-06 13:17 +03:00 | `python -I tools/extract-raster-assets.py --names` (with the software cursors) | 0 · UICursors (table 0x71) 27 records → 27 PNG in `png/Cursors-software` (23 distinct textures); `attack_firearm 5581.png` viewed — a coloured pistol 42×40 |
| 7 | 2026-12-06 13:19 +03:00 | `python -I tools/extract-raster-assets.py` then `--names` after the row flip | see Found: every MMP PNG of runs 2–6 was upside down; portrait 5890 «Abala» now upright; 1971 flipped back still equals its reference hash |

## 4. Checks

Hygiene: none beyond the runs (no unit suite for the tool).
Functional run: the archive was produced from the real data and its result read — counts per folder, the reference hash of 1971, and PNGs of 1971, 3959, 5856, 2097 and `Normal.cur` looked at.

| Case | Status | Observation |
|---|---|---|
| Inventory = catalogue | pass | 9 405 + 5 912 + 25 = 15 342 files, 15 342 catalogue rows, 15 342 PNG |
| BGRA8 decoder against a reference | pass | 1971 top mip SHA-256 `67d21fe0ef3308f2…` equals `testcases/reports/2026-12-06_terrain_texture.md` |
| DXT1 decoder | pass | 3959 «Inventory Background» 512×1024 and 5856 1024×2048 render without block artefacts |
| UI names | pass | 2097 «Command Pose Crouch», 2099 «Command Attack Grenade», 3959 «Inventory Background» |
| Cursors | pass after fix | run 2: 0 of 25 (paletted); run 5: 25 of 25 |
| Orientation | fail, then pass | the owner saw the software cursors upside down; portrait 5890 «Abala» confirmed it; MMP rows are stored bottom-up — fixed by flipping rows (run 7) |

## 5. Found

- 16 UI textures referenced by `UITextures` have no file in `upstream/Complete/Textures`: 1744 Background, 2021 UnitFace background, 2042–2051 digits 0–9, 2115 UnitFace select, 2454 Ack background, 2456 MiniMap Disabled, 6667 TEST. Open in plan 29: look for them in the `*.res` packages and the owner's GOG data.
- The first decoder handled only 32-bit icons; fixed in the same session (run 5).
- MMP stores rows bottom-up: runs 2–6 wrote every texture PNG upside down. The reference hash (also in file order) and the textures looked at (no obvious up) did not catch it; the owner did. Fixed in run 7.

## 6. Traces

`assets-local/raster/catalog.csv`, `assets-local/raster/ui-textures.csv`, `assets-local/raster/png/`, `assets-local/raster/original/` (local, git-ignored; 367 MB PNG, 1.2 GB originals).

## 7. Verdict

pass — every raster file of `upstream/Complete` is archived and decoded. The `*.res` packages, names beyond the UI and the 16 missing UI textures are open in plan 29.
