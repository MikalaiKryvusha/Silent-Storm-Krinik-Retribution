# Plan 29 — Local archive of every raster asset of the game data

> **Created:** 2026-12-06 · **Parent:** owner decision D3, [research 14](../researches/14_owner_ui_direction.md); [epic 03](03_EPIC_virtual_ui_pixels.md) · **Status:** archive built 2026-12-06 13:13 +03:00 ([run report](../testcases/reports/2026-12-06_raster_archive.md)) with `tools/extract-raster-assets.py` (all MMP textures and cursors of `upstream/Complete`, UI names from `UITextures`); open — the `*.res` packages and the owner's GOG Russian data · **Outbound:** input for [idea 02](../ideas/02_hd_raster_assets.md) and for the Entrance combat panel

## Goal vector and acceptance

**Type:** Achieve. The owner ordered: "тогда, ассеты тебе придётся куда-то отдельно вырежать / в директорию / и текстуры тоже / всё, что имеет растровую природу". The archive gives the HD/upscale work (idea 02) its inputs and gives the UI port a catalogue to map game names to texture IDs.

- `assets-local/` exists outside `build/`, is git-ignored, and survives a rebuild of the game.
- Every raster resource of the pinned dataset has a row in a machine-readable catalogue: source path, ID, game name (from `game.db` where one exists), kind (UI · world texture · character/head · font atlas · cursor · image inside a container), format, width × height, mip count, SHA-256 of the original bytes.
- The original bytes are kept unchanged next to a PNG preview for every format whose decoder is verified. A format that is not yet decoded is listed with the reason. It is never silently skipped.
- The count of catalogue rows equals the count of raster files found by the inventory command. That command and its output are recorded in the run report.

## Known inputs (observed 2026-12-06)

- `upstream/Complete/Textures/` holds 9 405 files named by numeric ID. Their MMP header starts with six `uint32` (`struct.unpack('<6I', b[:24])`). Texture 1971 is BGRA8 256×64 with seven mip levels ([terrain texture report](../testcases/reports/2026-12-06_terrain_texture.md)).
- `game.db` → `UITextures`: 628 rows, each with only the `R_1024x768` reference filled ([research 04](../researches/04_virtual_ui_pixels.md#4k-asset-audit-december-6)). Crouch 2097 and grenade 2099 are 48×48, inventory background 3959 is 512×1024.
- Other candidate sources: `LRTextures/`, `Fonts/`, `Heads/`, and the `*.res` packages (`Buildings`, `Chapters`, `Effects`, `Globals`, `Terrain`) read through the pinned FileIO.

## Steps

- [x] Inventory: list every file of `upstream/Complete` whose header or container entry is raster, grouped by kind. Record the command and the counts.
- [x] Catalogue (UI part): join texture IDs to their `game.db` names (`UITextures`, materials, fonts). Written as `assets-local/raster/catalog.csv` (every file) and `ui-textures.csv` (UI textures with their `UserName`).
- [x] Extract: copy the original bytes and write PNG previews for the verified formats (MMP BGRA8 first; others after their decoder is checked against a native read).
- [x] Check: compare row count to inventory count, and decode three known IDs (1971, 2097, 3959) against their recorded sizes and hashes. Write the run report in `testcases/reports/`.
- [x] Hand-over: point epic 03 and idea 02 at the catalogue.
- [ ] Names beyond the UI: materials, terrain tiles, fonts (texture IDs referenced by other `game.db` tables).
- [ ] The `*.res` packages and the GOG Russian `res/Textures.res`: do any textures differ from `upstream/Complete` (UI art with baked text)? Are the 16 UI textures missing from `upstream/Complete/Textures` there (1744, 2021, 2042–2051, 2115, 2454, 2456, 6667)?

## Risks

- The game data belongs to its publisher; the archive stays local (`/assets-local/` in `.gitignore`, added 2026-12-06 together with this plan).
- D: had 72 GB free on 2026-12-06; the archive takes 1.2 GB of originals plus 367 MB of PNG.
- Token economy (`HOUSE_RULES.md` R4): one thread; the extraction is a script, not a model task.
