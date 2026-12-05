# Plan 22 — Execute the staged NGfx register call in WebGPU

> **Created:** 2026-12-06 · **Parent:** `plans/14_EPIC_ngfx_webgpu.md` phase 2 · **Status:** Verified 2026-12-06 02:54 +03:00 · **Outbound:** [staged caller and reference parity report](../testcases/reports/2026-12-06_ngfx_wasm.md)

## Goal and acceptance

Achieve the first observable NGfx-to-WebGPU draw on the [authored control](../researches/11_ngfx_quad_contract.md#authored-control). Keep the original generic `ModulateRegister` caller as traceable staging input. Bind the selected register, solid quad and blend operation through the WebGPU adapter.

- The build shall execute `NGfx::ModulateRegister` staged from the pinned `Main/GfxUtils.cpp`. The staging receipt shall name the original file, selected definitions, source hash and adapter files.
- At DPR 1 and 2 the browser shall observe the selected register, four written vertices, six indices, one indexed draw, 64 matching central RGBA samples and zero unexpected validation errors.
- The comparator shall preserve the clear color with the draw omitted and report explicit failures for a missing register or index resource.

## Steps and observation

- [x] “Перенести lifecycle, буферы, текстуры и состояния, нужные первому проходу”: stage the generic caller and quad index helper by checked definition boundaries. Implement the observed `SetRegister`, solid quad, buffer and multiply-blend contract in the probe. Record the authored geometry and lifecycle adaptation in the receipt.
- [x] “Выход — соответствующий кадр из исходного вызова и готовый контроль валидации”: create the EmdawnWebGPU device using the observed asynchronous callback sequence in `platform/web/main.cpp`. Compare the RGBA readback and calls with `node tools/test-ngfx-reference.mjs` at DPR 1 and 2.
- [x] Run the missing-resource and draw-omission controls, then regenerate the browser stand and run C1–C10 and K1. Record each result in the new test report.

The risk is confusing the authored WebGPU reference with execution of the upstream caller. Report the two entry points and separate their receipts. Keep the fixture independent of installed game data.

## Browser cases

Run `node tools/test-ngfx-wasm.mjs`. The normal bind selects authored register 1 at both device pixel ratios.

| Case | Expected |
|---|---|
| `draw` | Four vertices, six indices, one draw, 64 samples `[64,90,28,255]`, selected register 1 |
| `omit-draw` | The staged caller still selects register 1 and constructs the quad. Zero submitted draws, 64 samples `[160,150,84,255]` |
| `omit-index` | Validation error for drawing without a bound index buffer |
| `missing-register` | Register lookup error for absent register 2 |
| `unexpected-validation` | Exit 4 when WebGPU reports an uncaptured validation error outside the draw error scope |
