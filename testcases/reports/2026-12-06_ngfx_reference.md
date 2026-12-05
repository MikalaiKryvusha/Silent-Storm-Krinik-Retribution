# Authored WebGPU reference for an indexed register draw

## 1. Work

Measure the [NGfx technical reference](../../researches/11_ngfx_quad_contract.md) for [plan 15](../../plans/15_DONE_epic14_1_ngfx_contract.md).

## 2. Contour

Headed Chromium 149.0.7827.55 on Windows 11. The browser reported NVIDIA Blackwell. `nvidia-smi` identified a GeForce RTX 5070 Ti with driver 621.40. The page views used CSS dimensions 320×240 and observed DPR approximately 1.00000003 and 2.00000006. The color target rendered by WebGPU was 64×64 `bgra8unorm` in both views.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 02:38 +03:00 | `node tools/test-ngfx-reference.mjs` before the fixture existed | Exit 1, missing fixture module. |
| 2026-12-06 02:38 +03:00 | `node tools/test-ngfx-reference.mjs` | Exit 0, same color and controls at DPR 1 and 2. |
| 2026-12-06 02:39 +03:00 | `node tools/test-ngfx-reference.mjs` with raw DPR reporting | Exit 0. Both requested DPRs were within 0.000001 of the observed values. |

## 4. Checks

Hygiene: source trace distinguishes allocation of 512 vertices, four written vertices, six packed GPU indices and the single indexed draw. Color was derived independently from the authored clear and vertex values.

Functional run: Chromium rendered into an offscreen register, copied it to a mapped buffer, and sampled every center pixel at x and y 28–35. The test read GPU validation results and verified no page errors. A page-scoped screenshot displayed the readback.

| Case | Status | DPR 1 and 2 |
|---|---|---|
| Draw | pass | Four used vertices, 144 uploaded vertex bytes, six GPU indices, 24 index bytes, one draw. All 64 samples were `[64,90,28,255]`. |
| Draw omitted | pass | Zero draws and all 64 samples `[160,150,84,255]`. |
| Index buffer omitted | pass | `GPUValidationError` identified the missing index buffer. |

## 5. Found

None in the authored reference cases. This receipt covers the browser comparator. Execution of the staged NGfx caller belongs to the backend probe.

## 6. Traces

- `build/ngfx-reference/draw-dpr-1.png`
- `build/ngfx-reference/draw-dpr-2.png`
- `tools/test-ngfx-reference.mjs` regenerates both screenshots and prints the readings.

## 7. Verdict

Pass for the browser reference. Its results are the control for the first staged NGfx call.
