# Test cases — Browser wheel and pinch input

**Created:** 2026-12-05 · **Under test:** Browser input handoff for wheel and two-finger pinch · **Version/build:** local C++20 / Emscripten 7.0.0 / EmdawnWebGPU vertical slice  
**Test basis:** `STATUS.md` phase 1 names wheel and pinch as the next unfinished browser input; `researches/03_browser_input_recon.md` records that wheel `deltaY` is paired with `deltaMode`, and that no project pinch mapping exists. `plans/02_browser_input.md` defines this slice's observable behavior.

## 1. Goal vector

**Achieve:** pass browser wheel deltas and two-finger pinch ratios through the Web adapter into the platform-independent core. A passing run observes the values on the real generated page in headed Chromium. This verifies event capture only; it does not claim camera zoom behavior.

## 2. Requirements under test — the basis, made testable

| # | Requirement (EARS sentence) | Fit criterion (Scale · Meter · Target) |
|---|---|---|
| R1 | WHEN a wheel event reaches the canvas, the core shall retain its `deltaY` and `deltaMode` and increment the wheel count. | event count and values · headed Chromium canvas data attributes · 1 event, exact values |
| R2 | WHEN two active touch points move, the core shall retain the ratio of their current distance to the previous distance when that ratio is finite and positive. | pinch ratio · headed Chromium canvas data attribute · expansion 1.4 ± 0.02 and contraction 0.7 ± 0.02 |
| R3 | WHEN the page opens without wheel or pinch input, the core shall report zero event counts and a pinch factor of 1. | initial counters and factor · browser canvas data attributes · wheel 0, pinch 0, factor 1 |
| R4 | WHEN the browser changes the canvas viewport at DPR 1 or 2, the WebGPU surface shall match the CSS dimensions multiplied by DPR. | CSS and backing pixel dimensions · headed Chromium · 800×600 → 390×844 CSS px and 1600×1200 → 780×1688 backing px at DPR 2 |
| R5 | WHEN a pointer reaches the same CSS position in the same viewport at either DPR, the prototype shall render the same pointer response. | sampled frame RGBA · headed Chromium · equal values across DPRs for a mouse action and a single touch after resize |

## 3. Coverage matrix — dimensions and holes

| Dimension | Values covered | Explicitly NOT covered (risk named) |
|---|---|---|
| Wheel unit | pixel mode in browser; pixel and line modes in native core | page mode only reaches the same stored enum field; physical trackpad hardware unavailable |
| Pinch distance | two contacts spreading and closing | more than two simultaneous contacts; the app deliberately uses the first two |
| Gesture lifecycle | begin with two contacts; reset on fewer than two contacts and cancellation | OS-specific physical touch cancellation paths; browser-emulated sequence only |
| Surrounding path | initial WebGPU startup, mouse/touch pointer evidence, viewport resize, console errors | WebGPU-unavailable browser path was already covered by the MVP plan and is not changed here |
| Coordinate space | DPR 1 and 2, landscape then portrait, mouse then single touch | fractional DPR and physical touch devices |

## 4. Cases

| # | Case (steps → expected) | Technique | Status + evidence |
|---|---|---|---|
| C1 | Open the generated page → HUD reaches `ready`; read the first WebGPU frame and console → no page errors. | use-case smoke | pass · HUD ready, rendered pixel changed and console clean |
| C2 | Send one wheel event with `deltaY=120`, `deltaMode=0` → canvas reports count 1 and the exact delta/mode. | equivalence partition + state transition | pass · count 1, delta 120, mode 0 |
| C3 | Start two touches 100 CSS px apart and move to 140 px apart → canvas reports factor 1.4 ± 0.02. | boundary / direction pair | pass · factor 1.4 within 0.02 |
| C4 | Start two touches 100 CSS px apart and move to 70 px apart → canvas reports factor 0.7 ± 0.02. | boundary / direction pair | pass · factor 0.7 within 0.02 |
| C5 | Move/click with mouse, tap with one touch, and resize 800×600 → 390×844 → pointer evidence advances and the WebGPU surface follows the new viewport. | regression use-case | pass · backing size 390×844, tap advanced count |
| C6 | Begin a two-touch gesture, then end or cancel it before starting another → the next gesture uses its own initial distance. | state transition | pass · fresh baseline after end and cancel |
| C7 | Repeat the 800×600 mouse action and the single tap after the 390×844 resize at DPR 2 → both sampled pixels match the DPR 1 results. | equivalence partition + viewport transition | pass · same RGBA and exact CSS/backing sizes |
| C8 | Open the temporary tactical board, click a cell, resize to portrait, tap a different cell, then tap outside the board → the pressed cells highlight and the final tap clears the highlight. | use-case smoke + boundary + state transition | pass · same highlight at both DPRs, neighbor preserved, outside tap cleared |
| C9 | Move the prototype unit three times after load and resize → the marker changes cell each time, 3 AP reaches 0 AP, and the next adjacent cell retains its base color and rejects movement. A distant press, staggered two-contact gesture and resize during a held touch preserve AP and position. | use-case smoke + state transitions + budget boundary | pass · DPR 1 and 2 |

Machinery: `KR_BROWSER_HEADED=1 npm run test:browser` drives the generated page in Chromium using Playwright mouse/touch input and CDP multi-touch input, then reads HUD state, canvas data attributes, console output, and a screenshot. Catch2 separately checks the core's input values and rejects invalid pinch factors.

## 5. Control cases — MUST

| # | Control → expected: the behaviour is absent | Status + evidence |
|---|---|---|
| K1 | Load a fresh page and send no wheel or multi-touch input → wheel count 0, pinch count 0, pinch factor 1. | pass · counts 0, factor 1 |

## 6. Verdict

Feature status: [TESTED: 2026-12-06 · C1–C6, C8–C9 and K1 at DPR 1 and 2, cross-DPR C7 · testcases/reports/2026-12-06_tactical_movement.md]. [Run report](reports/2026-12-06_tactical_movement.md)
