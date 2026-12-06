# Terrain grids in the Entrance mission

## 1. Work

Extract the terrain data actually serialized by the native mission. The [exporter](../../tools/export-native-terrain.py) reads a raw restart or named slot and writes row-major height, tile and average-color grids plus the native hole polygons. Original data and outputs stay local.

## 2. Source

Reconstruction `37357c5`, Complete `ae92317`. The console log in `build/authored-map-3845-078a781e438148128f4cf060eabbef5c` records variant 3845. The exporter identifies the mission through the interface stack and follows its base field 10 to CWorld (`0x0251101b`), then world field 25 to CTerrainInfoHolder (`0xa0562160`). Holder field 1 contains STerrainInfo. See Main/iMission.h, wMain.h, wMain.cpp, TerrainInfo.cpp and FileIO/BasicChunk1.h (Do2DArrayData).

## 3. Replay

From the project root run `python -B tools/export-native-terrain.py <save> <new-directory-under-build>`. The retained inputs in the run above are `save/default/kr_authored/game.sav` (SHA-256 `482d6c331c91ba0bf85b6658834c54e828e63b169dc8a265aac3d6429aeb6d67`) and `restart.sav` in the same slot (SHA-256 `fe702a7cf0d6df0ea7bf1c1a452a330b860916b85c43e33e23e0e6e82d0aeae5`).

## 4. Observed grids

Both saves produced 56 by 120 cells, 57 by 121 vertex samples and identical outputs.

| Output | Format | SHA-256 |
|---|---|---|
| height.u16le | 6,897 unsigned 16-bit heights, little endian | `eb92adb9cd91af077f65d03f862e90fe8a9065917672ef99b1cb194772a589e9` |
| tiles.u8 | 6,897 tile IDs | `3422212c8d77c6cfb9a01f5930464997ee6e15eaad6fb8ad3715909a0f8439a1` |
| average.rgba8 | 57 by 121 RGBA pixels | `c36895047678308e7bfb7d264258ce63017bc02566886c63efc4dce82155da24` |

Heights range from 271 through 1057 with 430 distinct values. Samples at (0,0), (1,0) and (56,120) are 271, 288 and 735. Main/GTerrain.cpp scales grid X/Y by 0.625 and height by 1/64 (Main/Grid.h). The type map contains 6,846 instances of tile 76 and 51 of tile 74.

## 5. Color and holes

STerrainInfo field 11 is the average-color grid used by Main/GTerrainTexture.cpp in CTerrainTexture::CalcFake. Source DWORDs store B,G,R,A bytes on Win32. The export moves red and blue into RGBA order and preserves alpha. The observed grid has 12 distinct colors. Field 7 is a separate color mask and contains opaque white throughout this save.

STerrainInfo field 3 contains two holes, with 64 and 16 ordered CVec2 vertices respectively. Both have signed height -200 and visibility false. The manifest preserves these source values and float XY coordinates. It provides geometry data for a renderer; clipping and hole walls require their own rendering check.

## 6. Controls

`python -B tests/native_terrain.py -v` passed two tests covering nonsquare dimensions, signed holes, RGBA order, referential integrity, and inconsistent counts. `python -B port/scene-camera/test_camera.py -v` passed all four existing camera controls using the shared save parser.

## 7. Result

Raw and named formats give matching grids and hole records for the same authored mission. Verified bundles are in `build/authored-terrain-3845-color/` and `build/authored-terrain-3845-color-restart/`. The exporter does not infer a variant ID from the filename. Variant 3845 is established by the native run log.

## Browser height-field replay

Run `powershell -NoProfile -File tools/native-reference-scene.ps1 -Scene Entrance` on the local Win32 stand. Pass the resulting `save/default/kr_entrance/game.sav` to `npm run build:web:terrain -- <path>`. Serve `build/web-terrain` over HTTP. The build extracts the saved grids and stages the original no-hole geometry loops and position/UV projection. The initial renderer shows the uncut height field in average terrain colors under diagnostic lighting. The stored hole polygons, actors, buildings, and mission simulation have separate acceptance checks.

With the 56 by 120 Entrance field in headed Chromium at 800 by 600, the initial mesh covered 92,789 pixels. A right arrow changed its projection to 93,622. A left arrow restored the original pixel digest. Zoom covered 113,340 pixels. Horizontal scrolling preserved the frame; a touch drag and two-contact pinch changed it. Replay with `node tests/browser_mvp.mjs --terrain` and KR_BROWSER_HEADED=1. The image is retained under build/entrance-height-field.png.
