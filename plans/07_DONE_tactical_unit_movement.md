# Plan 07 — Move a unit using action points

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` phase 2, “бойцы и очки действий” · **Status:** Browser slice verified · **Outbound:** `STATUS.md`

## Goal and acceptance

Achieve the first unit action on the prototype board. The core owns coordinates and action points. The browser displays the unit and its available one-cell moves, then sends a destination to the same core rule for clicks and taps.

- The prototype shall start one unit at cell `(3,2)` with 3 action points. C9 shall observe the marker and visible `AP 3` text at DPR 1 and 2.
- WHEN the player presses an orthogonally adjacent cell inside the map while AP is positive, the unit shall move to that cell and spend one AP. C9 shall observe three successive marker positions and `AP 2`, `AP 1`, `AP 0` using both mouse and touch.
- WHEN the unit has zero AP or the destination is distant, diagonal, occupied by the unit itself or outside the map, the core shall preserve its position and AP. Catch2 shall exercise all cases. C9 shall verify a distant press and an adjacent press at zero AP.
- WHEN two touch contacts arrive in succession, the browser shall cancel any pending tap. C9 shall observe that a first contact on a reachable cell followed by a second contact preserves unit position and AP.
- WHEN canvas CSS dimensions differ between touch start and release, the browser shall discard the pending tap. C9 shall observe AP 3 after the interrupted contact.

## Steps and observation

- [x] Add failing Catch2 movement cases and browser C9 to the existing Playwright harness.
- [x] Implement `TacticalUnit`, `canStep` and `tryStep` in `core/`. Draw the unit and reachable cells using the same rule and show remaining AP in the HUD. Resolve a tap on single-touch release.
- [x] Verify on the real browser at both DPRs, read screenshots and logs, rerun native checks, and record the result.

The actor, AP budget and cost are prototype fixture values. The test basis for the input coordinate mapping is [plan 06](06_DONE_browser_tactical_grid.md). Movement will later compose with pathfinding and turns.

## Decisions made without the owner

- `[AI]` Give the fixture three AP and place it at `(3,2)`. Four-way steps cost one AP each.
- `[AI]` Show reachable cells using the core predicate. Display AP in the existing HUD and use a gold square for the temporary unit marker.
- `[AI]` Commit a tap on release. Cancel it when another contact joins, the first contact drags more than eight CSS pixels, or the release layout differs from the start.

## Status

C9 and the existing browser cases passed at DPR 1 and 2. [Run report](../testcases/reports/2026-12-06_tactical_movement.md)
