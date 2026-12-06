# Plan 24 — Observe the first NGfx depth and stencil state mappings

> **Created:** 2026-12-06 · **Parent:** `plans/14_EPIC_ngfx_webgpu.md` phase 3 · **Status:** Verified 2026-12-06 03:16 +03:00 · **Outbound:** [state mapping table](../researches/12_ngfx_render_states.md) and [browser receipt](../testcases/reports/2026-12-06_ngfx_render_states.md)

## Goal and acceptance

Parent anchor: “Проверить используемые render targets, глубину, stencil, смешивание и первые эффекты WGSL.” Close the first depth/stencil checks with authored primitives and explicit expected readback. The source state table is the reference for mapping the technical modes.

- Record the pinned depth comparison/write, stencil reference/mask and color write states from `Main/GfxRender.cpp`. Name the scope of the first mapping and list states that still need a scene-specific check.
- At DPR 1 and 2, the authored WebGPU depth fixture shall retain the near color after the later far draw. A depth-disabled control shall return the far color at the same sample.
- In a separate pass the stencil mask shall select one side of the target and preserve the other. The RGB write-mask check shall leave the destination alpha intact while the RGB changes. Both observations shall come from direct readback and have a deliberate omitted-state control.
- The previous staged solid and texture operations shall continue to pass. Browser console and Emdawn error checks shall reject any unexpected validation failure.

## Steps and observation

- [x] Inspect the native `DEPTH_NORMAL`, `STENCIL_TEST` and `COLORWRITE_COLOR` state branches and the EmdawnWebGPU types for the equivalent descriptors. Record comparison functions, masks and supported target format before editing.
- [x] Extend the probe with authored depth and stencil fixtures, keeping their readbacks independent of the existing register-copy cases. Record which state values were applied and which pixels changed.
- [x] Run the fresh probes and the existing headed stand at both DPRs. Compare the receipts and update the scope of the next scene-facing plan.

## Browser cases

`node tools/test-ngfx-wasm.mjs` measures four raw 4×4 sample blocks. The tests use the [pinned state table](../researches/12_ngfx_render_states.md) as their basis.

| Case | Expected at DPR 1 and 2 |
|---|---|
| `depth-normal` | Four draws. Left `[28,104,219,255]` survives a later farther draw. Right `[91,31,173,255]` accepts the equal-depth draw. A separate depth-tested patch still reads the near color. |
| `depth-disabled` | Four draws. Later far color `[205,97,30,255]` fills the left sample. Right accepts the equal-depth color. A separate patch passes after re-enabling depth and reads `[12,200,91,255]`, proving earlier draws left depth at its clear value. |
| `stencil-test` | Four draws, including the mask writer. TL `[194,25,55,255]` and TR `[160,150,84,255]` witness the masked compare. BL `[120,73,203,255]` and BR `[73,190,103,255]` witness that both the passed and failed samples kept their exact stencil values. |
| `stencil-disabled` | Four draws. TL and TR both `[194,25,55,255]`. BL and BR keep the same exact-value checks and colors as in the tested case. |
| `rgb-mask` | One draw. All four blocks read `[71,29,203,255]`. |
| `rgba-mask` | One draw. All four blocks read `[71,29,203,96]`. |
