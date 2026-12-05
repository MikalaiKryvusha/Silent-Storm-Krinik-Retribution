# Bug 05 — A held touch can move the unit after the board resizes

- **Status:** ✅ DONE
- **Build:** local phase 2 movement, headed Chromium on Windows
- **Severity:** S2
- **Fixing:** this session

## Goal and acceptance

Maintain the unit position and action budget when the viewport changes between touch start and release. Browser C9 shall retain AP 3 before and after the interrupted touch at DPR 1 and 2. A new complete tap shall still move the unit.

## Repro and observed result

1. Start a touch at CSS `(213,404)` on the desktop board at 800×600.
2. With the contact held, resize the viewport to 390×844.
3. Release the contact without a touch move.

Expected: no move and AP 3. Actual: AP dropped to 2 on release. The harness failed at the post-resize `expectAp(3)` in C9.

## Root cause and fix plan

The saved CSS point initially referred to cell `(1,4)`. It referred to the adjacent cell `(4,2)` when reprojected after resize. Save the CSS dimensions at touch start and discard the tap when the release dimensions differ.

`INTENT:` a held CSS point is currently hit-tested with the layout at release. The interrupted gesture should leave state unchanged. Plan 07's movement contract gives one AP charge to a press of an adjacent map cell.

`TWINS:` searched `selectCell|pendingTap|canvasCssSize|emscripten_set_touch|hitTest` in the browser platform and harness. The held touch was the only action carrying CSS points between events. Mouse selection is immediate and pinch reports relative distances only.

`TWINS-MECH:` The input point can outlive the geometry that gives it a target. Reviewed held touch, immediate mouse press, wheel and consecutive pinch contacts for delayed map selection. Only a held tap can commit a move after layout changes.

## Decisions made without the owner

- `[AI]` Discard a pending tap if canvas CSS dimensions at release differ from the start. The next complete tap uses the current layout.

## ✅ STATUS: DONE (2026-12-06 00:41 +03:00)

Hygiene: C9 reproduced the failure on the local movement build before saving gesture dimensions. Native CTest passed.

Functional run: Chromium retained AP 3 after resize during a held contact at both DPRs, and subsequent complete taps moved the marker. [Run report](../testcases/reports/2026-12-06_tactical_movement.md)
