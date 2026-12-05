# Tactical grid coordinate model

**Created:** 2026-12-06 · **Run by:** Codex · **Build:** local phase 2 increment after `2b51dda`

## 1. Work

Verify map-cell addressing and coordinate bounds from [plan 05](../../plans/05_DONE_tactical_grid_coordinates.md). Verify unchanged browser input on the rebuilt web prototype.

## 2. Contour

Windows local stage. MSVC Win32 Debug ran Catch2. Emscripten Release built the shared core and web prototype. A standalone Emscripten probe linked the WASM core library and ran under Node. Headed Chromium drove the generated page with touch emulation.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 00:19:29 +03:00 | `npm run test:native` | Exit 1 before implementation. MSVC reported missing `tactical_grid.h` for the new cases. |
| 2026-12-06 00:19:58 +03:00 | `npm run test:native` | Exit 0. CTest executed the Catch2 binary. |
| 2026-12-06 00:19:58 +03:00 | `npm run build:web` then `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0. Both browser contexts reached `ready` and passed the input assertions. |
| 2026-12-06 00:20:27 +03:00 | `em++.exe -std=c++20 -Icore build/tactical-grid-smoke.cpp build/web/core/libkr_core.a -sENVIRONMENT=node -o build/tactical-grid-smoke.js` with `emscriptenEnv()`, then `node build/tactical-grid-smoke.js` | Exit 0. The WASM32 probe verified corner index 14, index 4,999,999,999 and rejection at the cell-count boundary. |
| 2026-12-06 00:20:54 +03:00 | `./build/native/tests/Debug/kr_core_test.exe` | 83 assertions in nine cases passed. |
| 2026-12-06 00:20:54 +03:00 | `node build/tactical-grid-mutant.js` | Exit 1. The narrow-arithmetic mutant failed the expected large-index assertion. |
| 2026-12-06 00:25:07 +03:00 | `npm run test:native` | Exit 0. The configured KAIF hook counted the native run and cleared the remaining grid debt. |

## 4. Checks

Hygiene: native Catch2 verifies row-major layout and reversibility for 15 cells, rejects out-of-range coordinates and indices, checks empty shapes and exercises a logical address above 2³². The standalone WASM verification exercises the same large address against the shared core library. The mutant changes the row cast from `uint64_t` to `uint32_t`.

Functional run: browser input regression only. Read the canvas dimensions, pointer samples, wheel and pinch values and console in headed Chromium. Both DPRs passed C1–C6 and K1, and cross-DPR C7 passed.

## 5. Found

None in the delivered core model. Expected red runs confirmed the missing API and the narrow-arithmetic mutation.

## 6. Traces

- `tests/tactical_grid_test.cpp` holds the repeatable coordinate fixtures.
- `build/browser-input-dpr-1.png` and `build/browser-input-dpr-2.png` show the browser regression stand.
- The temporary WASM probe used the 5×3 and 100,000×50,000 fixtures and `static_assert(sizeof(void*) == 4)`.

## 7. Verdict

partial — the grid coordinate model passed native and WASM32 checks. The browser has yet to render or select grid cells.
