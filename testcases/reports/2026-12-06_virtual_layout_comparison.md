# Fixed reference and anchored UI comparison

## 1. Work

Measure the two authored coordinate policies in [plan 04](../../plans/04_DONE_epic03_1_coordinate_inventory.md). The [coordinate inventory](../../researches/04_virtual_ui_pixels.md#resize-draw-and-reverse-input-inventory) records the current browser and pinned native source routes.

## 2. Contour

Headless Chromium on Windows 11 for the comparison, with the same three buttons, status and canvas grid in both panes. Each iframe is a measured viewport. The fixed pane uses 960×540 logical units, uniformly fitted and centered. The responsive pane anchors the same controls to the full CSS viewport. DPR changes and backing scale changes are independent probes. The existing game prototype regression uses headed Chromium.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 03:24 +03:00 | `node tools/test-virtual-layout.mjs` before the authored fixture | Exit 1, missing fixture. |
| 2026-12-06 03:25 +03:00 | `node tools/test-virtual-layout.mjs` on the static DPR matrix | Exit 0, five cases with geometry, backing scale and input evidence. |
| 2026-12-06 03:27 +03:00 | `node tools/test-virtual-layout.mjs` with in-place DPR changes and the resize-only path | Exit 1. The updated DPR was 1.25, and the canvas still reported `960×540`. |
| 2026-12-06 03:29 +03:00 | `node tools/test-virtual-layout.mjs` with frame density sampling and geometric edge observations | Exit 0. Both panes changed backing sizes in place to `1200×675` and `1920×1080` with unchanged CSS bounds. |
| 2026-12-06 03:33 +03:00 | Independent `node tools/test-virtual-layout.mjs` rerun | All five cases repeated. The live density changes, touched controls and paired captures matched. |
| 2026-12-06 03:25 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | C1–C10 and K1 passed at DPR 1 and 2. |
| 2026-12-06 03:31 +03:00 | `npm run build:web` | Exit 0, same browser artifacts. |

## 4. Checks

Hygiene: source-path inventory separates native client pixels, virtual root and raster conversion from browser CSS bounds and WebGPU pixel buffers. The runner asserts rectangle bounds, clipping, overlap and backing dimensions from the rendered document.

Functional run: captured a pair of views at each viewport ratio, read the control geometry, and activated each button through Playwright mouse and touch input. Measured response immediately inside and outside the confirm edge and in the empty center region. In-place DPR changes used the Chrome DevTools Protocol while the viewport size stayed fixed. [Emulation.setDeviceMetricsOverride](https://chromedevtools.github.io/devtools-protocol/tot/Emulation/#method-setDeviceMetricsOverride)

| Viewport | Fixed stage | Anchored stage | Confirm height fixed / anchored | Raster at 75% fixed / anchored |
|---|---|---|---|---|
| 960×540 | 960×540 | 960×540 | 48 / 48 CSS px | 720×405 / 720×405 |
| 1260×540 | 960×540 | 1260×540 | 48 / 48 CSS px | 720×405 / 945×405 |
| 390×844 | 390×219.375 | 390×844 | 19.5 / 48 CSS px | 293×165 / 293×633 |

| Observation | Status | Result |
|---|---|---|
| Geometry | pass | In both modes and all tested viewports, controls remained within the stage and did not overlap. |
| Raster scale | pass | At scale 0.75 the raster changed and all control bounds stayed within 1 CSS px. |
| Fixed-window DPR | pass | Both modes retained the same CSS bounds at DPR 1, 1.25 and 2, including both live density changes. |
| Center and inside edge | pass | All control centers registered mouse and touch. Both routes registered immediately inside the tested edge. |
| Empty-area miss | pass | Neither route activated a button in the center of the grid. |
| Immediately outside the confirm edge | observed | Mouse missed. Chromium dispatched the touch to confirm in all ten tested mode/view combinations. This records the browser behavior for phase 2. |

## 5. Found

The resize-only fixture missed a live DPR change. Sampling density on animation frames corrected the backing extent. The fitted portrait target shrank to 19.5 CSS px. The browser's near-edge touch adjustment differs from its mouse hit test. The automatic clipping check measures bounding boxes. An isolated offstage-position change failed it. The original captures show paint visibility, while a test mutation using `clip-path` cut visible edges with geometric bounds intact. These observations inform the product layout decision.

## 6. Traces

- `build/layout-comparison/16x9.png`, `21x9.png` and `portrait.png`.
- `build/layout-comparison/observations.json` records viewport dimensions, bounds, backing sizes, live DPR measurements and near-edge outcomes.
- `tools/test-virtual-layout.mjs` recreates the comparison without changes to the runtime browser HUD.

## 7. Verdict

Pass for the phase 1 measurement and comparison. Product UI hit-test policy and selection of the layout belong to phase 2.
