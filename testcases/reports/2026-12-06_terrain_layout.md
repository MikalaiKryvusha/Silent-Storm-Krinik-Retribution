# Terrain group diffuse layout

## 1. Work

Bake an 8×8 group of terrain cells into a 256×256 RGBA layer using the pinned native terrain tile layout and the game's texture payloads.

## 2. Inputs

Reconstruction `37357c5` supplies the priority sort, seeded RNG, rectangle selection, coordinate orientation and texel-center mapping. Nival `ae92317` supplies the pinned TerrainTiles table and diffuse textures 1913 and 1971. The default world uses tile 79. The Entrance type map for mission 3845 contains 6,846 vertices with tile 76 and 51 with tile 74. Its serialized grid has SHA-256 `3422212c8d77c6cfb9a01f5930464997ee6e15eaad6fb8ad3715909a0f8439a1`.

| Tile | Diffuse ID | Mask ID | Priority | Diffuse variants | Mask variants |
|---|---:|---:|---:|---:|---:|
| 74 | 1913 | 1716 | 9 | 4 | 3 |
| 76 | 1971 | 1716 | 1 | 4 | 3 |
| 79 | 1971 | 1981 | 1 | 4 | 3 |

## 3. Run

`node tools/test-terrain-layout.mjs --map3845-tiles build/authored-terrain-3845/tiles.u8` builds fresh Win32 Release and Emscripten executables. Each Chromium case fetches the compiled WASM and uses a separate in-memory file system. Running without the optional grid exercises the default and authored test maps.

## 4. Checks

Each successful run compares all 262,144 output bytes against an independently computed SHA-256. For the reference calculation, each 64² diffuse variant was cut directly from the raw MMP pixels and rotated as a complete Pillow image. At a transition, the selected 32² region of mask mip 1 was similarly cropped and rotated, and the expected background and foreground were combined per RGB channel. Windows and Chromium agreed on all nine cases.

| Group | SHA-256 |
|---|---|
| Default at (0,0) | `89d0b1d29406b06d0940d9cd4ff06f2738c7b7b2a7ef0cbfe0bba70b4b26d448` |
| Authored two-material type map | `11389cf2c63715add8daca84220f599ab21e2b6d8c842b88c2b384c2e4b5a2a5` |
| Entrance (0,0) | `27111c6e56beabeeaee4de3edbd7a8dc284750f2d1a82da8d7d7bc6942adbcd3` |
| Entrance (2,9), 12 masked rectangles | `e757b44c189d438aa2047ea57538b40746530e487a57fa453a18706db7c79fb6` |
| Entrance (3,11), 16 masked rectangles | `02d713f043faebb6903e2c27ee448502ea8feb71d8b7785be1a9e8c17cef70b8` |
| Entrance (6,14) | `420d508d8f541c73090d1c8f206fb9fd1fb41dad22df24823406abe85389c817` |

Removing the mask from the mixed case, supplying an unknown tile ID or shortening the grid each produced an error with the previous output intact.

## 5. Findings

All eleven eligible records advance the random generator. Sorting the pinned database rows yields 74, 70, 69, 75, 76, 80, 79, 72, 73, 11, 71. Group (0,0) of the default world selects diffuse variants 2, 1, 3 and 1 across its first four two-cell blocks. A 64² mask region is sampled over a 32² cell, selecting the file's actual second mip. Its RGBA SHA-256 is `e9ce41c8f372046efefa5afa98822b4e3993de0cbdf9e8f6c09a2dc2752f1283`.

## 6. Traces

`build/port-terrainLayout-probe/run-DtJH2h/sources.json` records the retained source ranges including `Main/GTerrainTexture.cpp:377–576`. `build/port-terrain-probe/run-SkZbDg/sources.json` records the texture reader used in that run. Bundled data is read from the pinned local Git objects during verification.

## 7. Scope

The output is the diffuse tile layer before color masks, spots, grass, bump mapping or lighting. The 256² bake targets the high-detail path. The table metadata is fixed to this particular native database. A complete engine framebuffer has additional geometry and rendering passes.
