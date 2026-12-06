# Plan 24 — Observe the first NGfx depth and stencil state mappings

> **Created:** 2026-12-06 · **Parent:** `plans/14_EPIC_ngfx_webgpu.md` phase 3 · **Status:** Planned after sampled-register verification · **Outbound:** state mapping table and browser receipt

## Goal and acceptance

Parent anchor: “Проверить используемые render targets, глубину, stencil, смешивание и первые эффекты WGSL.” Close the first depth/stencil checks with authored primitives and explicit expected readback. The source state table is the reference for mapping the technical modes.

- Record the pinned depth comparison/write, stencil reference/mask and color write states from `Main/GfxRender.cpp`. Name the scope of the first mapping and list states that still need a scene-specific check.
- At DPR 1 and 2, the authored WebGPU depth fixture shall retain the near color after the later far draw. A depth-disabled control shall return the far color at the same sample.
- In a separate pass the stencil mask shall select one side of the target and preserve the other. The RGB write-mask check shall leave the destination alpha intact while the RGB changes. Both observations shall come from direct readback and have a deliberate omitted-state control.
- The previous staged solid and texture operations shall continue to pass. Browser console and Emdawn error checks shall reject any unexpected validation failure.

## Steps and observation

- [ ] Inspect the native `DEPTH_NORMAL`, `STENCIL_TEST` and `COLORWRITE_COLOR` state branches and the EmdawnWebGPU types for the equivalent descriptors. Record comparison functions, masks and supported target format before editing.
- [ ] Extend the probe with authored depth and stencil fixtures, keeping their readbacks independent of the existing register-copy cases. Record which state values were applied and which pixels changed.
- [ ] Run the fresh probes and the existing headed stand at both DPRs. Compare the receipts and update the scope of the next scene-facing plan.
