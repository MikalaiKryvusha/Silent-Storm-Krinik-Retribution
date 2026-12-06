# Staged NGfx register copy through EmdawnWebGPU

## 1. Work

Exercise the selected texture operation from [plan 23](../../plans/23_DONE_epic14_3_ngfx_register_copy.md) and retain the solid-modulation checks from the [previous run](2026-12-06_ngfx_wasm.md).

## 2. Contour

Reconstruction `37357c5bdd414737d0b6f7825fb3d09d4e32a42b`, Emscripten 7.0.0, installed EmdawnWebGPU and headed Chromium on Windows 11. Source and destination each cover 64×64 at both device pixel ratios. Raw GPU bytes are used for each quadrant, including one with alpha 0 and nonzero RGB.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 02:58 +03:00 | `node tools/test-ngfx-wasm.mjs` with new copy cases before the adapter was extended | The two solid cases passed, but the new copy case reported exit 1 instead of 0. |
| 2026-12-06 03:02 +03:00 | `node tools/test-ngfx-wasm.mjs` with the staged copy | Exit 0. All 18 cases passed. |
| 2026-12-06 03:02 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | C1–C10 and K1 passed at DPR 1 and 2. |
| 2026-12-06 03:02 +03:00 | `npm run doctor` | 17/17 tool checks passed. |
| 2026-12-06 03:03 +03:00 | Independent `node tools/test-ngfx-wasm.mjs` run plus isolated comparison builds | 18/18. Reversing the source X coordinate and premultiplying RGBA each failed only the intended copy cases. The previous modulation receipts matched byte for byte. |

## 4. Checks

Hygiene: compared the two generated preparations. The stage includes byte-identical `CopyTexture` at `Main/GfxUtils.cpp:333–350` and `CopyRegister` at `Main/GfxUtils.cpp:404–414`. Their names and hashes are in the staging receipt. The source texture uses `CopyDst | TextureBinding`. The destination uses `RenderAttachment | CopySrc`.

Functional run: the original `CopyRegister` selected register 2 and looked up register 1, passed an opaque-white quad through the original `CopyTexture`, and bound the sampled register through EmdawnWebGPU. Browser readback sampled four 4×4 regions. The driver checked orientation, all RGBA channels, the original index order and zero unexpected errors.

| Case | Status | Same result at both DPRs |
|---|---|---|
| Copy | pass | Source 1, destination 2, one draw. TL `[17,53,131,64]`, TR `[201,37,5,128]`, BL `[33,160,20,0]`, BR `[44,12,175,255]`. |
| Copy with draw omitted | pass | Zero draws, 64 samples `[160,150,84,255]`. |
| Missing source | pass | Exit 5, `source register 3 unavailable`. |
| Aliased source | pass | Exit 6, `source and destination both register 2`. |
| Solid modulation regression | pass | The five solid cases per DPR retained their previous readback and diagnostics. |

## 5. Found

None in the authored texture cases. Isolated mutants also verified that suppressing the source binding, dropping the alias control or changing the destination ID fails the affected cases. The scope was one full-size copy at matched extents. Scaled resampling, additional source formats and depth/stencil states have separate gates.

## 6. Traces

- `build/port-ngfx-probe/run-2xRj2x/sources.json` and the generated `wasm/kr_ngfx_probe.mjs` and `.wasm` files.
- `tools/test-ngfx-wasm.mjs` rebuilds and checks both staged operations.

## 7. Verdict

Pass for the first sampled register operation and its controls.
