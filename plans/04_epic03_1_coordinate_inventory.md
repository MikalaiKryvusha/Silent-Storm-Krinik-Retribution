# Plan 04 — Coordinate inventory and layout comparison

> **Created:** 2026-12-06 · **Parent:** `plans/03_EPIC_virtual_ui_pixels.md` phase 1 · **Status:** Planned · **Outbound:** `researches/04_virtual_ui_pixels.md`

## Goal and acceptance

Identify where layout, input and raster dimensions are converted before choosing the app-wide UI policy. Source: epic phase 1, “Инвентаризация координат и макет”.

- The inventory shall name the units, conversion owner, and reverse input path for every resize, draw, and hit-test boundary inspected. Evidence is recorded in the research document with file and line references.
- The comparison shall show the same test UI at 16:9, 21:9 and a portrait viewport with a common reference layout and a responsive layout. Evidence is a side-by-side image set with element bounds and measured aspect ratios.
- The retained baseline shall pass C1–C7 and K1 as applicable through the existing headed Chromium command. The new comparison records any clipped, overlapping or differently sized controls as observations before the epic's policy is chosen.

## Steps

- [ ] Trace resize and input from `web/index.html` and `platform/web/main.cpp` to `core/kr_core.cpp`. Trace the active legacy virtual-to-screen transform and matching input transform. Add the source paths and units to [the research](../researches/04_virtual_ui_pixels.md).
- [ ] Build a throwaway comparison using the same sample controls and text in both layouts. Record each displayed geometry for desktop, ultrawide and portrait, including a fixed-window DPR change.
- [ ] Rebuild and run the existing input suite. Record the comparison and its measurements in the test report. Review clipping, proportions and touch target alignment before choosing the layout policy for phase 2.

## Risks

Changing only DPR does not exercise the future in-game resolution setting. The comparison must vary raster budget and CSS viewport independently. A legacy transform annotated in a recovered source file is evidence about that file. Any claim about native behavior needs an observed native run.
