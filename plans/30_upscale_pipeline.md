# Plan 30 — Upscale pipeline: texture roles, routed upscaling, blind comparisons for the owner

> **Created:** 2026-12-06 · **Parent:** owner decision D10 ([research 14](../researches/14_owner_ui_direction.md)), [idea 02](../ideas/02_hd_raster_assets.md), [plan 29](29_raster_asset_archive.md) · **Status:** tools installed 2026-12-06; pipeline not built · **Outbound:** comparison sheets to the owner for approval (taste class)

## Goal vector and acceptance

**Type:** Achieve. The owner's order: «будем делать апскейл, будешь приносить мне на отсмотр и согласование, какие текстуры какой моделью лучше получаются», and for height maps «тоже нужен будет инструмент».

- Every texture of `assets-local/raster/catalog.csv` has a role read from `game.db`: colour (material `pTexture`, terrain colour, UI `CUITexture`, sky cube faces, particles, flares) or data (material `pBump`, `pGloss`, `pMirror`, terrain relief and mask, light masks). Unreferenced textures are listed as such.
- Colour textures go through the upscale models; data textures are never put through a photo model. They are kept, interpolated (Lanczos), or regenerated from the upscaled colour, and the owner chooses by comparison.
- For each texture group the owner sees one sheet: the same textures, every candidate model, blind labels A/B/C…, the key stored beside the sheet and opened only after the verdict. The verdict is recorded and drives the batch run.

## Installed tools (2026-12-06, `HOUSE_RULES.md` §6)

| Path | What runs there | Observed |
|---|---|---|
| `C:\Program Files\Upscayl\resources\bin\upscayl-bin.exe` (Vulkan, ncnn) | the 7 Upscayl models (ultrasharp-4x, ultramix-balanced-4x, digital-art-4x, remacri-4x, high-fidelity-4x, upscayl-standard-4x, upscayl-lite-4x) and classic-ESRGAN NCNN models | portrait 195×233 → 780×932 with ultrasharp-4x in 4 s |
| `D:\work\ai_sandbox\_tools\upscale-models\ncnn\` | the KARTUN models release (NCNN fp16) | UltraMix-Balanced and NMKD-Siax run in upscayl-bin; Nomos8kSC, ClearReality V1, UltraSharpV2 and V2-Lite crash there (need the KARTUN ncnn fork) |
| `D:\work\ai_sandbox\_tools\upscale-models\*.pth / *.safetensors` | PyTorch: 4x-UltraSharpV2 (CC BY-NC-SA), Real-ESRGAN x4plus and anime 6B (BSD-3), 4xNomos8kSC and 4xLSDIRplus (CC BY 4.0) | SHA-256 equal to OpenModelDB |
| `D:\work\ai_sandbox\_tools\chaiNNer\chaiNNer.exe` | chaiNNer 0.26.1 portable, GUI; PyTorch backend installs from its dependency manager | unpacked; not launched yet |

Licences: models marked CC BY-NC-SA are for personal play and tests; a published HD pack needs commercial-use licences (BSD-3, CC BY 4.0, WTFPL). Manual-download models (Google Drive, mega, pCloud): 1x DXTDecompressor Source V3, 1x DXTless SourceEngine, 1x DEDXT, 4x UltraSharp v1 .pth, 4x AnimeSharp, ClearReality V1, NMKD Siax CX, PixelPerfectV4.

## Steps

- [ ] Roles: read material (`pTexture`/`pBump`/`pGloss`/`pMirror`), terrain tile, cube map, particle, light-mask, flare and UI tables from `game.db` (`tools/extract-raster-assets.py` `table_rows`), add a `role` column to the catalogue.
- [ ] Sample sets per group (UI icons, portraits, character skins, weapons, terrain colour, buildings, sky), 6–10 textures each, chosen from the catalogue by role and size.
- [ ] Runner: upscayl-bin for NCNN models; a PyTorch runner (`spandrel` + torch with CUDA for the RTX 5070 Ti) for UltraSharpV2, Nomos8kSC, LSDIRplus; alpha upscaled as a separate grey pass; tiling textures padded with wrap.
- [ ] Data maps: Lanczos ×4 vs kept original vs regenerated from the upscaled colour — one comparison sheet.
- [ ] Comparison sheet: a self-contained HTML page per group with blind labels and zoom, the key in a separate file; opened for the owner; verdicts recorded in idea 02.
- [ ] Batch: the approved model per group over the whole catalogue into `assets-local/raster/hd/`, with a manifest (texture, model, licence).
