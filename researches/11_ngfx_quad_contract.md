# Research 11 — Indexed NGfx register modulation

> **Created:** 2026-12-06 · **Parent:** `plans/15_DONE_epic14_1_ngfx_contract.md` · **Status:** Indexed path traced in Reconstruction `37357c5` and authored reference verified 2026-12-06 02:39 +03:00 · **Outbound:** one-register WebGPU probe

## First caller

The first source call is `Main/GLightmapCalc.cpp:1024`. Its surrounding context resets stencil and enables all color channels at lines 1001–1006. The same helper also has calls at lines 1031, 1111 and 1264. Exercise the generic operation with an authored color and a single offscreen register. `Main/GfxUtils.cpp:426–437` obtains the register rectangle, binds the destination through a copied context, selects `COMBINE_MUL` and submits a solid quad. The `C2DQuadsRenderer` destructor (`Main/GfxUtils.h:42`) calls `Flush`.

| Source in `37357c5` | Input and state transition | Browser observation |
|---|---|---|
| `Main/Gfx.h:47–63`, `Main/GfxRender.cpp:796–817,842–867,1224–1234` | `Init3D(HWND)`, `SetMode`, `Done3D`. The caller selects virtual registers before `SetRegister`. The selected register is a mip-0 A8R8G8B8 render target paired with the shared register depth. | Browser adapter and device are acquired from the WebGPU instance. The first fixture uses one offscreen `bgra8unorm` target with a pre-existing clear color. Device or required-capability failure emits a diagnostic. |
| `Main/GfxUtils.cpp:57–72,237–256`, `Main/GfxBuffers.h:114–120,138–160`, `Main/GfxRender.cpp:164–174` | The programmable `QRM_SOLID` path reserves 512 elements of format 6 (`SGeomVecRect`), stride 36. It writes four vertices and unlocks before submission. Position begins at byte 0 and packed diffuse begins at byte 28 of each vertex. | Count 512 reserved, four used, 18,432 bytes reserved and 144 bytes authored. The browser decodes packed BGRA to normalized RGBA. |
| `Main/GfxUtils.cpp:15–47,324–329`, `Main/GfxRender.h:182`, `Main/GfxBuffers.cpp:1004–1028,1048–1068,1134–1172` | The quad submits a two-triangle list with indices `0,1,2,0,2,3` and start offset 0. The main dynamic path widens and rebases them to 32-bit indices. An alternate path supports 16-bit. | The fixture binds six 32-bit index elements (24 bytes) and issues one indexed draw. It records index count, vertex count and bound target. |
| `Main/GfxUtils.cpp:112–129,308–312`, `Main/GfxRender.cpp:366–370`, `Main/GfxShaders.cpp:23,177` | The direct transform and `DEPTH_NONE` come from quad setup. The programmable path selects `vsDrawTexU` (10) and `psDiffuse` (1). Their embedded descriptions give position transform and diffuse passthrough with no texture sampling. `COMBINE_MUL` uses source zero and destination times source color. | Use authored WGSL accepting position and decoded diffuse color. Set the WebGPU color blend to add with `zero` and `src`. The fixture covers the interior of the target and checks multiplication on unequal RGB values. |

The Android snapshot describes the same register flow, the shared depth surface and Direct3D shader descriptions. For the precise layout above, use Reconstruction at `37357c5`. The Android snapshot names earlier geometry layouts. [Pinned Android renderer notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RENDERER.md#buffers-and-textures-gfxbuffersh)

`Main/GView.cpp:1067–1087` enters virtual-register rendering. `Main/GfxRender.cpp:1164–1167` sizes the quad to the register. `Main/GfxUtils.cpp:206–209,237,249–253` snaps rectangle pixels and applies a half-pixel origin bias before the direct transform in `Main/Transform.cpp:311–328`. The authored comparator supplies clip-space positions, so its center readback covers the blend and packed format. Coordinate transformation and edge coverage belong to the staged backend checks.

## Authored control

Use a 64×64 target initialized to RGBA `[160,150,84,255]`, a quad color `[102,153,85,255]` and one indexed draw. The expected center, x and y 28–35, is `[64,90,28,255]` from channel-wise multiplication in unorm. Draw omission must leave the clear color. An indexed draw without an index buffer must surface validation failure under an error scope. At both DPR 1 and 2, the offscreen dimensions are 64×64 and the RGBA observation stays the same.

The first fixture uses linear color storage, source and destination alpha 255 and a full color write mask. It observes RGB modulation. Nontrivial alpha multiplication and the alpha-preserving `COLORWRITE_COLOR` case at `Main/GLightmapCalc.cpp:1260–1265` have separate requirements. Later candidates include the textured `QRM_SIMPLE` and `QRM_NOCOLOR` paths in `Main/GfxUtils.cpp:267–305`, followed by the register composites and depth/stencil cases in the epic. [WebGPU blend state](https://www.w3.org/TR/webgpu/#blend-state) · [Vertex formats](https://www.w3.org/TR/webgpu/#vertex-formats) · [Readback layout](https://developer.mozilla.org/en-US/docs/Web/API/GPUCommandEncoder/copyTextureToBuffer)

## Browser baseline and startup

`node tools/test-ngfx-reference.mjs` starts headed Chromium on the logged-in Windows desktop, requests the default WebGPU adapter and records adapter identity and raw device pixel ratio. It makes the fixed-size register independently of the 320×240 browser viewport. The fixture returns an explicit unavailable-adapter diagnostic if acquisition fails. The controlled resource failure omits the index binding and reads the validation error. Readback supplies both the direct pixel assertion and the page canvas screenshot. [Run report](../testcases/reports/2026-12-06_ngfx_reference.md)

## Staged caller boundary

The EmdawnWebGPU probe compiles the original definition of `ModulateRegister` and the original index helper from `Main/GfxUtils.cpp`. `Main/GfxUtils.h` supplies `N_MAX_RECTANGLES`. The adapter accepts the solid quad and register selected by the original caller, widens its `WORD` indices to 32 bits and projects integer rectangle edges into clip space. The input color uses `102/256`, `153/256`, `85/256` and `1` because the original packing algorithm scales by 256, rounds and clamps (`Main/GPixelFormat.h:168–175`). The observed output integer is `ff669955`. The staged code depends on a narrow authored adapter for the rest of the NGfx types and state. [Run report](../testcases/reports/2026-12-06_ngfx_wasm.md)
