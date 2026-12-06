# Shared WebGPU preflight for both WASM entry points

## 1. Work

Reproduce the second missing-WebGPU API failure and verify the shared adapter-request check from [plan 27](../../plans/27_DONE_webgpu_preflight_for_ngfx_probe.md).

## 2. Contour

Windows local stage, Emscripten 7.0.0, installed EmdawnWebGPU and headed Chromium. The main and standalone CMake targets each link `platform/web/webgpu_capability.cpp`. Controlled cases set the browser GPU API before loading the actual built module. The supported cases use the installed GPU.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 03:56 +03:00 | `node tools/test-ngfx-wasm.mjs` before the shared guard | Exit 1. The missing-API case threw `Cannot read properties of undefined (reading 'requestAdapter')`. |
| 2026-12-06 03:58 +03:00 | `node tools/test-ngfx-wasm.mjs` after the shared guard | Exit 0. Both controlled failures produced status 4 and explicit diagnostics. All 30 earlier NGfx cases passed. |
| 2026-12-06 03:59 +03:00 | `npm run build:web` and `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Main WebGPU status, live DPR and C1–C10/K1 passed. |
| 2026-12-06 03:59 +03:00 | `npm run lint`, `npm run check:core`, `node tools/test-port-fileio.mjs --wasm`, `node tools/test-port-lua.mjs` | Eleven formatted sources and six translation units checked. Core header guard and both Win32/Chromium parity probes passed. |

## 4. Checks

Hygiene: generated link rules showed `webgpu_capability.cpp` compiled for both WASM modules. The NGfx receipt lists the new authored source and header alongside the existing pinned extracts.

Functional run: the standalone component loaded the same compiled Emdawn entry point as in draw tests. With no WebGPU API it returned code 4 and `WebGPU API is unavailable`. In the null-adapter case its native callback returned code 4 and an adapter diagnostic identifying the null result. The ordinary NGfx matrix and actual main browser page still operated through their respective normal input and render routes.

## 5. Found

Two controlled startup failures now terminate through the expected diagnostic route. The web build continues to report its existing `$` identifier-extension warnings in the status macro.

## 6. Traces

- `build/port-ngfx-probe/run-kooQBt/sources.json` and the generated Ninja link rules in `build/web` and the NGfx build directory.
- `tools/test-ngfx-wasm.mjs` executes the standalone controls and draws.
- [The previous receipt](2026-12-06_browser_capability.md) records the main browser startup cases and fractional DPR.

## 7. Verdict

Pass for the shared check and its normal and controlled-failure paths.
