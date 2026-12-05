# Browser tactical grid at DPR 1 and 2

**Created:** 2026-12-06 · **Run by:** Codex · **Build:** local phase 2 browser grid after `82bd870`

## 1. Work

Verify [C8](../TC_browser_input.md) for the temporary WebGPU board and preserve the existing mouse, wheel, pinch, resize and touch checks.

## 2. Contour

Windows local stage. MSVC Win32 Debug for Catch2 and Emscripten Release for WASM. Headed Chromium drove fresh Playwright contexts with DPR and touch emulation.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 00:27:26 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 1 on the old clear-frame build. Both adjacent C8 samples were `5,8,20,255`. |
| 2026-12-06 00:28:58 +03:00 | `npm run build:web` | Exit 0. Existing positional-argument warnings from `EM_ASM`. |
| 2026-12-06 00:28:58 +03:00 | `npm run test:native` | Exit 0. Native CTest passed. |
| 2026-12-06 00:29:06 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0. C1–C8 and K1 passed wherever applicable. |
| 2026-12-06 00:30:32 +03:00 | `npm run build:web` | Exit 0. Verification rebuild. |
| 2026-12-06 00:30:41 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0. Browser rerun reproduced the same grid and input observations. |

## 4. Checks

Hygiene: web build and native CTest passed. The baseline C8 run failed at the missing board observation before the rendering change.

Functional run: opened the actual WASM prototype, checked the board in headed Chromium, clicked an interior cell, resized to 390×844, tapped an interior cell and tapped outside. Read sample colors, observed the selected cell in the screenshot and checked the browser console.

| Cases | Status | Observation |
|---|---|---|
| C1–C6, K1 | pass | Existing pointer, wheel, pinch, cancel and viewport checks passed in both contexts. No browser or WebGPU errors. |
| C7 | pass | Center mouse and touch pixels matched across DPR 1 and 2. |
| C8 | pass | Adjacent cells were distinct. The clicked cell changed from `51,76,84,255` to `82,191,148,255` at both DPRs while its neighbor retained its color. The portrait tap produced the same highlight. The outside tap restored the original cell color. |

## 5. Found

None. The retained portrait screenshot shows eight columns, six rows and one selected cell.

## 6. Traces

- `build/browser-input-dpr-1.png` and `build/browser-input-dpr-2.png` show the selected cell. Regenerate with `npm run test:browser` in headed Chromium.
- `tests/browser_mvp.mjs` stores C8's CSS-space click/tap coordinates and compares rendered pixels.

## 7. Verdict

pass — the temporary board is visible and selectable at both tested densities, with touch emulation.
