# Bug 04 — Canvas pointer response shifts at DPR 2

- **Status:** ✅ DONE
- **Build:** `899821f` · local Emscripten Release · Windows headed Chromium with touch emulation
- **Severity:** S2
- **Fixing:** this session

## Goal vector and acceptance

Maintain the same rendered pointer response at the same relative position as display density changes. `npm run test:browser` in headed Chromium shall pass C7 and preserve the original input cases at both DPRs.

## Repro and observed result

1. Build with `npm run build:web`.
2. Set `$env:KR_BROWSER_HEADED='1'` and run `npm run test:browser` with C7 against the original `899821f` product code.
3. Click the center in an 800×600 CSS viewport. Resize to 390×844 CSS pixels and tap the center. Read both rendered samples at DPR 1 and 2.

Expected: both centers produce the same RGBA across DPRs. Actual: both samples were `69,71,20,255` at DPR 1 and `37,39,20,255` at DPR 2. C7 exited 1. Backing canvas dimensions were correct at both densities.

## Root cause and fix plan

`configureSurface` provides the core with backing pixel dimensions. The mouse and touch callbacks send CSS coordinates, which `clearColor` divides by those dimensions. The same CSS position therefore normalizes to half its intended value on each axis at DPR 2.

`INTENT:` the browser currently passes backing dimensions to the core and CSS coordinates to the pointer handler. C7 expects identical pointer response at the center across DPRs. The browser test contract R4–R5 requires CSS-relative input and DPR-scaled backing dimensions.

- [x] Keep DPR scaling in WebGPU surface configuration and send the core the unscaled CSS dimensions.
- [x] Verify C7 goes green on the same fixtures, along with C1–C6 and K1 at both DPRs and the native suite.

`TWINS:` `git grep -n -E 'registerPointer|setViewport|targetX|devicePixelRatio|emscripten_get_device_pixel_ratio'` found one production viewport producer mixing these units and no other consumers with a separate mismatch.

`TWINS-MECH:` The defect mixes two units in a ratio or bounds check. Reviewed the mouse callback, touch callback, touch distance ratio, viewport clamping, clear-color normalization and surface sizing. The two distances in the pinch ratio both use CSS pixels.

## Decisions made without the owner

- `[AI]` Keep the input viewport in CSS units and apply DPR when configuring the GPU surface. Basis: [browser coordinate recon](../researches/03_browser_input_recon.md#css-and-backing-pixel-coordinates).
- `[AI]` Emulate DPR at the browser-context boundary, check the exact viewport and backing dimensions and compare the rendered pixels across both contexts.

## ✅ STATUS: DONE (2026-12-06 00:10 +03:00)

Hygiene: CTest passed and C7 rejected the unchanged `899821f` product build.

Functional run: headed Chromium walked the generated WASM site at both DPRs. Both center samples were `69,71,20,255`. [Run report](../testcases/reports/2026-12-06_browser_dpr.md)
