# Browser input run · 2026-12-05

The Windows build used MSVC Win32 Debug for Catch2 and Emscripten Release for WASM. Playwright opened the local build in headed Chromium with WebGPU, DPR 1 and touch emulation.

| Case | Result | Observation |
|---|---|---|
| C1 | pass | HUD reached `ready`. A sampled WebGPU pixel changed from RGBA (5, 8, 20, 255) to (69, 71, 20, 255) after pointer input. No page, console or WebGPU errors. |
| C2 | pass | One DOM wheel event delivered count 1, deltaY 120 and pixel mode 0. A Playwright wheel action then delivered −359.9999892711643 in pixel mode on this Windows machine. The value in the core matched the DOM event. |
| C3 | pass | Two CDP touch contacts moved from 100 to 140 CSS pixels apart. Pinch count reached 1 and the factor matched 1.4 within 0.02. |
| C4 | pass | A new gesture went from 100 to 70 pixels. Count reached 2 and the factor matched 0.7 within 0.02. |
| C5 | pass | Canvas backing dimensions changed from 800×600 to 390×844. A single tap advanced the pointer count from 13 to 14 and preserved the pinch count. |
| C6 | pass | Ending and cancelling gestures each allowed a fresh baseline. After cancellation the next two moves (60 → 120 → 90 px) produced factors 2 and 0.75. |
| K1 | pass | On a fresh load all three event counts were zero and the pinch factor was 1. |

`npm run check:core`, `npm run test:native`, `npm run build:web` and the headed `npm run test:browser` exited 0. Catch2 passed 28 assertions across five cases, including fractional negative wheel input in line mode and invalid pinch factors. The build emitted Clang warnings for Emscripten’s positional arguments inside `EM_ASM`.

The screenshot records the final viewport. The numeric gesture results come from the canvas attributes populated by WASM. Physical touch hardware and camera zoom are outside this run. [Screenshot](2026-12-05_browser_input.png)
