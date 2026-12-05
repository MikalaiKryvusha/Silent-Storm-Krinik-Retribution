# Plan 23 — Sample an authored texture through the staged NGfx register copy

> **Created:** 2026-12-06 · **Parent:** `plans/14_EPIC_ngfx_webgpu.md` phase 3 · **Status:** Planned after staged solid modulation · **Outbound:** source/destination register copy and capability receipt

## Goal and acceptance

Parent anchor: “Довести реализацию до потребностей карточки сцены.” Extend the proven offscreen rendering boundary to one sampled resource before selecting the next scene-specific effects. Retain the generic `NGfx::CopyRegister` and `NGfx::CopyTexture` definitions from the pinned `Main/GfxUtils.cpp`.

- The browser shall execute the staged copy with separate source and destination registers. The observed four quadrants of a 64×64 authored pattern shall match the source RGBA, including nonopaque alpha. The target shall contain one draw and no unexpected GPU validation error.
- An omitted draw shall preserve the destination clear color. A missing source register or use of the destination as its own sampled source shall produce an explicit diagnostic.
- The previous solid modulation tests and WebGPU stand shall still pass. Record the related depth/stencil cases separately before claiming the entire renderer phase complete.

## Steps and observation

- [ ] Trace `Main/GfxUtils.cpp:333–350,404–414` and the `QRM_NOCOLOR` branch at lines 299–305. Record the original virtual register, depth, sampled texture, sampler and shader requirements, using the existing shader descriptions as evidence.
- [ ] Stage only the exact pinned definitions. Bind one trusted in-memory RGBA fixture as the source, use an authored WGSL texture passthrough for the full-register draw, and preserve the texture alpha.
- [ ] Observe the four quadrant samples at DPR 1 and 2. Repeat missing, omitted and aliasing controls. Re-run `node tools/test-ngfx-wasm.mjs` and the existing headed stand.
