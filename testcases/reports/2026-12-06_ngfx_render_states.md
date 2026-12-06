# First depth, stencil and color-write cases in EmdawnWebGPU

## 1. Work

Observe the [selected NGfx state mappings](../../researches/12_ngfx_render_states.md) on the authored fixture from [plan 24](../../plans/24_DONE_epic14_3_ngfx_depth_stencil.md).

## 2. Contour

Windows 11, headed Chromium, Emscripten 7.0.0 and installed EmdawnWebGPU. The target is 64×64 `bgra8unorm`. The depth and stencil cases use a `Depth24PlusStencil8` attachment. Each run samples four 4×4 raw RGBA blocks. The selected state mapping is authored from the pinned Reconstruction lookup, with the original indexed quad helper retained for geometry. The standalone register operations run in the same suite.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 03:09 +03:00 | `node tools/test-ngfx-wasm.mjs` with new states and old adapter | Exit 1. The first state fixture reported status 1 instead of 0 after the previous cases passed. |
| 2026-12-06 03:11 +03:00 | `node tools/test-ngfx-wasm.mjs` | Exit 0. All six state cases and nine existing cases passed at both DPRs. |
| 2026-12-06 03:15 +03:00 | `node tools/test-ngfx-wasm.mjs` with distinct stencil readbacks and the later depth-test patch | Exit 0. All 30 cases passed. The independent rerun matched and three targeted mutants each failed only the intended case at both DPRs. |
| 2026-12-06 03:16 +03:00 | `npm run test:native`, `npm run build:web`, `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Native core and build passed. Browser C1–C10 and K1 passed at DPR 1 and 2. |

## 4. Checks

Hygiene: compared the source state table against the Emdawn descriptor values used by the fixture. The explicit `DEPTH_NONE` control uses comparison `Always` and disables writes. A later enabled comparison samples a separate patch and detects an accidental write. The stencil case seeds only the high bit on the left, compares it with a masked reference across the top and tests the two exact stencil values independently across the bottom.

Functional run: waited for Emdawn validation and mapped readback. The six cases showed the state effects independently and still used the indexed quad geometry and the diagnostics path from the previous work.

| Case | Status | Samples at both DPRs |
|---|---|---|
| Depth normal | pass | Left `[28,104,219,255]`, right `[91,31,173,255]`. The later patch retains `[28,104,219,255]`. |
| Depth disabled | pass | Left `[205,97,30,255]`, right `[91,31,173,255]`. The later patch returns `[12,200,91,255]`. |
| Stencil test and keep | pass | TL `[194,25,55,255]`, TR `[160,150,84,255]`, BL `[120,73,203,255]`, BR `[73,190,103,255]`. |
| Stencil disabled | pass | TL and TR `[194,25,55,255]`. BL and BR keep their exact-match colors. |
| RGB write mask | pass | Both `[71,29,203,255]` |
| RGBA write mask | pass | Both `[71,29,203,96]` |

## 5. Found

The initial fixture could hide the first stencil pass and had no later comparison to observe disabled depth writes. The strengthened version independently failed for a changed stencil read mask, `Replace` on stencil failure, and writes while depth was disabled. The scope is the first mapped state family, the indexed quad, two offscreen register operations and known attachments. The later scene loader and additional renderer states have their own acceptance checks.

## 6. Traces

- `build/port-ngfx-probe/run-LZDkP2/sources.json` and the generated `wasm/kr_ngfx_probe.mjs` and `.wasm`.
- `tools/test-ngfx-wasm.mjs` regenerates the observed cases.

## 7. Verdict

Pass for the selected state fixtures and the register regressions.
