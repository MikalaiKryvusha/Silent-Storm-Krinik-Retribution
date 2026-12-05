# Plan 15 — Inventory the NGfx boundary and first draw caller

> **Created:** 2026-12-06 · **Parent:** `plans/14_EPIC_ngfx_webgpu.md` phase 1 · **Status:** Reference verified 2026-12-06 02:39 +03:00 · **Outbound:** [NGfx contract inventory](../researches/11_ngfx_quad_contract.md)

## Goal and acceptance

Trace one real engine operation from its existing `NGfx` caller to a frame check. Parent anchor: “Инвентаризировать контракт NGfx и первый вызов.”

- The inventory shall name the first caller and its file/line, all renderer operations the caller executes, resource formats, buffer sizes and expected state transitions. Each row shall specify how the selected backend result will be observed.
- The first comparison fixture shall have fixed input geometry and materials, an expected draw sequence, and a reference pixel region. Record OS, adapter, browser and DPR for the pixel observation.
- The inventory shall identify initialization and shutdown boundaries, unsupported capability behavior, and which shader descriptions can be retrieved from permitted source data.

## Steps and observation

- [x] Inspect `Main/Gfx.h`, `Main/GfxBuffers.h`, the complete first caller and the pinned Android [renderer notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RENDERER.md). Confirm exact signatures from the selected source.
- [x] Write the first operation table from source and reference traces. Specify vertex and index counts, resource identity and readback positions. Group the remaining formats and effect pairs by the first scene that uses them.
- [x] Record the browser comparison baseline and startup procedure. Specify the successful Playwright check and the missing-index-buffer control. Make the actual NGfx caller trace the entry evidence for [phase 2](22_DONE_epic14_2_ngfx_modulate_probe.md).

Render observations use page-scoped screenshots. Keep the viewport, DPR and device parameters separate in the run receipt. [WebGPU spec](https://www.w3.org/TR/webgpu/)

## Reference cases

`node tools/test-ngfx-reference.mjs` runs a headed Chromium baseline for the [authored control](../researches/11_ngfx_quad_contract.md#authored-control).

| Case | Dimension | Expected |
|---|---|---|
| Indexed modulation | smoke, DPR 1 and 2 | Four used vertices, six indices, one draw, all 64 central pixels `[64,90,28,255]`, no validation errors |
| Draw omitted | control, DPR 1 and 2 | All 64 central pixels retain the clear value `[160,150,84,255]` |
| Index buffer omitted | missing resource | `GPUValidationError` for an indexed draw without an index buffer |
