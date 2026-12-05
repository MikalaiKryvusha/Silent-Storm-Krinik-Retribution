# Plan 02 — browser wheel and pinch input

> **Created:** 2026-12-05 · **Parent:** `STATUS.md` phase 1 · **Status:** Verified 2026-12-05 · **Outbound:** `testcases/reports/2026-12-05_browser_input.md`

## Goal vector

**Type:** Achieve. The browser slice currently carries pointer coordinates only. Preserve wheel input and two-finger pinch changes in the platform-independent core so later game systems can use real browser input without platform code leaking into `core/`.

## Acceptance criteria

- Situation. WebGPU is ready at an 800×600 browser viewport and no wheel input has occurred.  
  Action. The browser sends one wheel event with `deltaY = 120` and pixel `deltaMode = 0`.  
  Result. The canvas reports one wheel event with the same delta and mode.  
  Check. `KR_BROWSER_HEADED=1 npm run test:browser` reports C2 `pass` and reads `data-wheel-count=1`, `data-wheel-delta-y=120`, `data-wheel-delta-mode=0`.
- Situation. WebGPU is ready and two touch points are 100 CSS pixels apart.  
  Action. The browser moves them 40 CSS pixels farther apart.  
  Result. The canvas reports a pinch factor of 1.4 within 0.02.  
  Check. `KR_BROWSER_HEADED=1 npm run test:browser` reports C3 `pass` and reads `data-pinch-factor` in `[1.38, 1.42]`.
- Situation. WebGPU is ready and two touch points are 100 CSS pixels apart.  
  Action. The browser moves them 30 CSS pixels closer together.  
  Result. The canvas reports a pinch factor of 0.7 within 0.02.  
  Check. `KR_BROWSER_HEADED=1 npm run test:browser` reports C4 `pass` and reads `data-pinch-factor` in `[0.68, 0.72]`.
- Situation. The page has just loaded with no user input.  
  Action. The browser reads the input state.  
  Result. Wheel and pinch counts are zero, WebGPU is ready, and the canvas still accepts pointer input and viewport resize.  
  Check. `KR_BROWSER_HEADED=1 npm run test:browser` reports C1 and K1 `pass` and logs the ready state, pointer count, and 800×600 → 390×844 resize.

## Steps

- [x] Recon Emscripten's installed wheel/touch declarations and official browser delta units; inspect the original and port input paths. Evidence: `researches/03_browser_input_recon.md`.
- [x] Add wheel and pinch fields/operations to the platform-independent core with Catch2 coverage; retain `deltaMode` and reject invalid pinch ratios.
- [x] Register Emscripten wheel and touch gesture callbacks; publish the resulting values on canvas data attributes for observation.
- [x] Extend the headed Playwright run and case set for wheel, pinch expansion/contraction, baseline, pointer, resize, WebGPU, and console output.
- [x] Run the native and browser paths; write the dated run report and screenshot, update tested markers and project state, then judge the resulting diff.

## Verification

- `testcases/TC_browser_input.md` records cases, coverage holes, and the no-input control.
- `npm run check:core` proves the core/platform include boundary; `npm run test:native` observes core cases; `npm run build:web` builds the Emscripten artifacts.
- `KR_BROWSER_HEADED=1 npm run test:browser` walks the generated page and reads WebGPU state, event evidence, viewport behavior, browser console, and screenshot. Run evidence belongs in `testcases/reports/2026-12-05_browser_input.md`.

## Risks

- Wheel delta units vary by browser/device. Preserve the reported `deltaMode`; do not infer camera sensitivity from this slice.
- The browser can cancel a touch stream. Reset the pinch baseline on end/cancel and require a positive previous distance before computing a ratio.
- This machine has no physical touch device in the harness. Report browser-emulated touch as such; physical-device behavior remains unverified.

## Decisions made without the owner

- `[AI]` Keep wheel deltas and pinch ratios as separate raw inputs; the current clear-frame prototype has no camera or map behavior to accept a meaningful zoom command. Basis: `researches/03_browser_input_recon.md`.

## ✅ STATUS: DONE (2026-12-06 02:44 +03:00)

The browser input work was previously verified on 2026-12-05. The backlog review cross-checked the wheel and pinch cases against the headed Chromium report. [Original run](../testcases/reports/2026-12-05_browser_input.md)
