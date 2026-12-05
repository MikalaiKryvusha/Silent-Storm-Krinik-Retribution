# Plan 08 — Angled original tactical scene

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` phase 2 and screenshot feedback on 2026-12-06 · **Status:** Browser slice verified · **Outbound:** `STATUS.md`

## Goal and acceptance

Achieve an original tactical view with a tilted floor, surroundings and a unit silhouette. Use highlights for reachable cells and selection. Keep the existing movement rules and CSS-based input across multiple DPRs.

- The prototype shall render the same neutral floor color in adjacent unselected cells. The floor shall differ from the background and have a visible angled boundary. C8 samples the floor and a blank corner of its rectangular bounds.
- WHEN the player selects a cell at an independently calculated screen point, the renderer shall highlight that cell. C8 observes the selected color in wide and portrait viewports and verifies a neighboring cell retains its color.
- WHEN the player moves the unit through C9, the rendered marker shall follow the same logical cells and AP shall read 3 → 2 → 1 → 0. C9 shall retain the zero-AP, distant click, staggered touch and held-resize checks. Pressing the visible silhouette itself shall keep position and AP.
- At fixed layout and core position, local CSS coordinates shall match the delivered position at either DPR. C7 shall check the WASM viewport and the mouse and touch positions while existing backing-size assertions remain active.

## Steps and observation

- [x] Derive literal CSS fixtures for the 8×6 diamond at 800×600 and 390×844. Extend the existing Playwright checks and run against the older flat board.
- [x] Share one 2:1 CSS-space transform and its inverse in `platform/web/grid_renderer.cpp`. Draw ground and boundary geometry, then tint selected cells and draw the unit. Keep the background steady.
- [x] Rebuild and run native and Playwright checks. Observe the actual browser page image from Playwright.

The palette, scenery and projection geometry are temporary original fixtures. The coordinate contract remains [R2](../HOUSE_RULES.md#r2-задавай-геометрию-интерфейса-в-виртуальных-пикселях). The prototype stays on the current WebGPU pipeline.

## Decisions made without the owner

- `[AI]` Use a 2:1 projection with a uniform platform, three wall sections and an upright unit silhouette. These are geometry fixtures for our game.
- `[AI]` Use a stable background and replace the old reactive-clear-color proxy with exact core CSS telemetry. Keep WebGPU rendering and screen-space picking verified independently.

## Status

C7, C8 and C9 passed in headed Chromium at both tested densities. [Run report](../testcases/reports/2026-12-06_angled_tactical_scene.md)
