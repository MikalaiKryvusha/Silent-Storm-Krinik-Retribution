# Plan 06 — Tactical grid on the WebGPU canvas

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` phase 2, “сетка карты” · **Status:** Browser slice verified · **Outbound:** `STATUS.md`

## Goal and acceptance

Achieve the first browser interaction with the phase 2 grid. Display an original temporary board and select the cell the player presses.

- WHEN the browser opens at 800×600 CSS px, the prototype shall display an 8-column by 6-row board of square cells. C8 samples adjacent cell colors and C1 checks browser and GPU errors.
- WHEN the player clicks the center of the fixture cell at `(212, 187)` CSS px, that cell shall visibly change and its neighbor shall retain its color. C8 samples both at DPR 1 and 2.
- WHEN the player taps `(286, 477)` CSS px after the 390×844 resize, the pressed cell shall visibly change. A tap outside the board shall clear that highlight. C8 repeats the sequence at both DPRs.

## Steps and observation

- [x] Extend the headed browser test to see adjacent cell colors, highlight on press and restore on an outside tap. Observe C8 fail against the clear-frame page.
- [x] In `platform/web/`, draw the centered temporary board and share its CSS-space geometry between rendering and hit testing. Use `kr::TacticalGrid::contains` to validate the cell.
- [x] Rebuild and run the complete browser suite at DPR 1 and 2. Run native CTest and retain the screenshot and pixel observations in the report.

The dimensions and square tiles are fixture values for this prototype. The UI epic owns application-wide scaling and layout policy. The installed EmdawnWebGPU headers supply the C++ pipeline types. [WebGPU vertex buffers](https://webgpufundamentals.org/webgpu/lessons/webgpu-vertex-buffers.html)

## Decisions made without the owner

- `[AI]` Center an 8×6 prototype board inside 75% of the available CSS size. These fixture dimensions produce off-center and edge cases for tests.
- `[AI]` Highlight only the pressed cell. A primary mouse press and a single touch start select it. Pressing outside clears it. These are temporary prototype controls.

## Status

Headed Chromium passed C8 at both DPRs. [Run report](../testcases/reports/2026-12-06_browser_grid.md)
