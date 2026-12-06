# Default mission terrain texture in Win32 and Chromium

## 1. Work

Read the default mission's diffuse texture with Reconstruction's software texture loader and compare every RGBA pixel in the base mip. [Scene manifest](../../researches/13_native_scene_entry.md)

## 2. Inputs

The local Win32 mission-start snapshot at `build/native-reference-2745a584f4854158a19e5b1168122e01/temp/restart.sav` has SHA-256 `150a02cd6978ff5a5fe92748802fdb3ba46e2d0e14fc6628bedf02fb6182fb29`. Decoding its packed object data using the format in `FileIO/Cruncher.cpp` identified a single `CTerrainInfoHolder` (class 0xA0562160). Its `STerrainInfo` had width and height 128 and a 129-by-129 type map whose 16,641 entries all held tile ID 79.

The columnar TerrainTiles table (14) in the pinned `Complete/game.db` has 11 rows. Source order is 11, 69–76, 79, 80. The reconstruction's 13-bucket retail integer hash iterator visits 79 first, matching the saved type map. Row 79 names texture 1971, bump 1972 and mask 1981. The software renderer obtains its diffuse ID through `Main/GTerrainTexture.cpp` and `Main/2DSceneSW.cpp`.

The probe reads the `Complete/Textures/1971` blob from Nival revision `ae9231708a0c5e375c67e3bd4615c59fe113cb11`. Its 87,400 bytes have SHA-256 `b5a9d8217732b64cb059724bb9e700e1960c8ac9cf9d3897bd52e200e2b70466`. The 24-byte MMP header declares A8R8G8B8, dimensions 256 by 64 and seven mips. The 65,536 bytes of the base mip in native BGRA order have SHA-256 `e6de4f2a360b65a68e63a1ce3a57e0a3f90054aaf364b9c2bd56e6f53163ac6c`.

## 3. Run

`node tools/test-terrain-texture.mjs` prepares the loader twice from Reconstruction revision `37357c5bdd414737d0b6f7825fb3d09d4e32a42b`, builds a Win32 Release executable and an Emscripten module, then runs the same nine cases in Win32 and headless Chromium. The browser serves the compiled WASM and passes each fixture into the Emscripten filesystem. [Runner](../../tools/test-terrain-texture.mjs)

## 4. Checks

| Input | Observed on both platforms |
|---|---|
| Texture 1971 | 256 by 64, seven mips, base level RGBA SHA-256 `67d21fe0ef3308f2d71a38ebaf0adc93ac17b3c8f58aaae2292e596df9272c5c` |
| Authored two-pixel image | RGBA bytes match independent red/blue and alpha values |
| Wrong signature, unsupported format, oversized width, extra mip after height reaches zero | Rejected before allocating mip storage |
| Partial header, truncated final mip, unclaimed trailing byte | Rejected; existing output image preserved |

## 5. Implementation

The adapter checks byte lengths and dimensions before passing a `CFixedMemStream` to the retained `NGScene::LoadTextureData<NGfx::SPixel8888>`. The staging manifest records the original row decoder, `CArray2D`, pixel layout and MMP header. All declared mip levels are read. The adapter exposes the base level in row-major RGBA order.

## 6. Traces

`build/port-terrain-probe/run-LQvmyx/sources.json` records the tested staging and adapter hashes. The runner recreates source receipts, local image inputs and build products under a fresh ignored directory.

## 7. Scope

This verifies the texture data used by the default world's material. GPU sampling, random texture-variant selection, grass overlays, lighting and a complete browser mission require separate observations.

### WebGPU surface comparison

`npm run build:web:material` creates a local build in `build/web-material` with the selected Nival texture. Serve that directory using an HTTP server to open the material view. The build reuses the project canvas, Emscripten entry point and WebGPU device setup. Its optional MMP asset is only written to the ignored build tree.

In headed Chromium, `node tests/browser_mvp.mjs --material` compared all 16,384 texels from the rendered canvas at 1:1 with the native base-level digest above. The full-page screenshot also matched across the image with a one-pixel horizontal margin. A tight desktop screenshot previously repeated an edge column even when the canvas pixels agreed; the test measures both surfaces independently. The missing API and missing adapter checks passed. Ordinary `build/web` continues to run the interactive grid and its DPR/input checks. This is the diffuse atlas before scene layout and lighting.
