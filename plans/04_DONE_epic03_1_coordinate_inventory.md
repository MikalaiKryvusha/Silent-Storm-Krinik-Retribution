# Plan 04 — Coordinate inventory and layout comparison

> **Created:** 2026-12-06 · **Parent:** `plans/03_EPIC_virtual_ui_pixels.md` phase 1 · **Status:** Comparison verified 2026-12-06 03:29 +03:00 · **Outbound:** [coordinate inventory](../researches/04_virtual_ui_pixels.md) and [comparison receipt](../testcases/reports/2026-12-06_virtual_layout_comparison.md)

## Goal and acceptance

Identify where layout, input and raster dimensions are converted before choosing the app-wide UI policy. Source: epic phase 1, “Инвентаризация координат и макет”.

- The inventory shall name the units, conversion owner, and reverse input path for every resize, draw, and hit-test boundary inspected. Evidence is recorded in the research document with file and line references.
- The comparison shall show the same test UI at 16:9, 21:9 and a portrait viewport with a common reference layout and a responsive layout. Evidence is a side-by-side image set with element bounds and measured aspect ratios.
- The retained baseline shall pass C1–C7 and K1 as applicable through the existing headed Chromium command. The new comparison records any clipped, overlapping or differently sized controls as observations before the epic's policy is chosen.

## Steps

- [x] Trace resize and input from `web/index.html` and `platform/web/main.cpp` to `core/kr_core.cpp`. Trace the active legacy virtual-to-screen transform and matching input transform. Add the source paths and units to [the research](../researches/04_virtual_ui_pixels.md).
- [x] Build a comparison using the same sample controls and text in both layouts. Record each displayed geometry for desktop, ultrawide and portrait, including a fixed-window DPR change.
- [x] Rebuild and run the existing input suite. Record the comparison and its measurements in the test report. Review clipping, proportions and touch target alignment before choosing the layout policy for phase 2.

## Risks

Changing only DPR does not exercise the future in-game resolution setting. The comparison must vary raster budget and CSS viewport independently. A legacy transform annotated in a recovered source file is evidence about that file. Any claim about native behavior needs an observed native run.

## Comparison cases

Use the same three authored controls and status in both layouts. The fixed reference uses a uniformly scaled 960×540 coordinate frame. The responsive sample anchors the same controls to the available CSS viewport. This is a measurement fixture for phase 1.

| Case | Expected observation |
|---|---|
| 960×540, 1260×540 and 390×844 | Measure stage and control bounds, record clipping and overlap, and capture a pair of views for each size. The fixed layout shrinks the 48-pixel target in portrait. The responsive target stays at least 48 CSS pixels. |
| Fixed 960×540 viewport, DPR 1, 1.25 and 2 | Measured controls stay in the same CSS bounds. Backing surface dimensions scale with DPR. |
| Same layout and DPR, raster scale 1 → 0.75 | Backing surface dimensions change while stage and control bounds stay within 1 CSS pixel. |
| Pointer and touch on the same visible button | Both routes activate the expected control at its center and immediately inside the tested edge. Empty-area input leaves the activation count unchanged. Record the observed behavior for a raw touch immediately outside the edge. |

## Decisions made without the owner

- `[AI]` Used 960×540 as the test-only reference frame and 390×844 as the portrait sample. The fixture compares two policies and records the browser's actual near-edge touch behavior.
