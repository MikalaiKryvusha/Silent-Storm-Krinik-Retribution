# Test run report — Browser render cadence and gameplay state

**Created:** 2026-12-10 15:11 +03:00 · **Run by:** Codex · **Build:** `542604d` with the frame-rate control

## 1. Work

Check that the FPS control changes WebGPU draw frequency and preserves animation time, stance, action points and tactical input. [Plan 28](../../plans/28_epic16_2_browser_entrance.md)

## 2. Contour

Local Windows 11 and headed Chromium. The Entrance build uses the accepted capture `49d0aee…`. The prototype board uses authored tactical test data. The cadence test drives callbacks with a virtual monotonic timestamp, and a separate measurement uses the real browser clock and display callbacks.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 15:06 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --cadence` | 1 on the baseline, the running page had no render FPS control. |
| 2026-12-10 15:08 | `npm run build:web` and CMake incremental build of `build/web-terrain` | 0 each, linked and copied the FPS control. |
| 2026-12-10 15:09 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --cadence` | 0, matched frame hashes at equal time and preserved stance and AP. |
| 2026-12-10 15:09 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` | 0, scenery, camera, stance, AP and touch cases passed. |
| 2026-12-10 15:10 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | 0, including the resize-and-move case before the next render. |
| 2026-12-10 15:10 | `node tools/lint-adapters.mjs` | 0, 27 files formatted and 14 translation units analyzed. |

## 4. Checks

Hygiene: C++ static analysis and formatting passed. The baseline failed on the missing FPS control.

Functional run: Opened the WebGPU scene, applied 30 and 600 FPS targets and read the results of the same stance command and pixel samples. On the prototype board, resized the CSS viewport and moved a unit while rendering was limited to 0.1 FPS.

| Case | Status | Observation |
|---|---|---|
| 30 and 600 with the same virtual display clock | pass | 3 and 60 submissions over 100 ms. Canvas hashes matched at elapsed times 0, 100, 500 and 1300 ms across settings. |
| Game state | pass | Standing to crouching spent one AP immediately. Changing the limit preserved crouch and 52 AP. |
| Actual browser clock | pass | Targets 30, 600 and Auto measured 29.8, 144.0 and 144.0 submissions per second. These are queue submissions on this display, measured separately from the virtual 600 trial. |
| Resize and input before re-render | pass | CSS coordinates used 390×844 while the backing canvas was still 800×600. Movement spent one AP, and the next render showed the unit at the destination. |
| Scene physics | skipped | The browser scene has no live physics port yet. The future comparison is specified in plan 28. |

## 5. Found

None in the verified scenarios.

## 6. Traces

- `build/render-cadence-incremental.log`
- `build/render-cadence-browser-regression.log`
- `build/entrance-native-perspective.png`

## 7. Verdict

Pass for the FPS control, animation and available tactical logic.
