# Plan 09 — Movement routes and blocked cells

> **Created:** 2026-12-06 · **Parent:** browser prototype before the port roadmap reset · **Status:** Verified harness increment · **Outbound:** `STATUS.md`

## Goal and acceptance

Achieve movement to a reachable destination over a sequence of orthogonal cells. The core finds a shortest route within AP and applies it in one state update. WebGPU shows reachable cells, a prototype obstacle and the previous route's intermediate cells.

- WHEN the direct line `(0,1)` to `(2,1)` is blocked at `(1,1)`, a native range with AP 4 shall yield four steps on a 3×3 grid. With AP 3 the route shall be unavailable and the unit unchanged.
- WHEN a proposed route contains a blocked, out-of-bounds, nonadjacent or over-budget step, the core shall preserve the original unit state. Catch2 shall exercise a rejected late step and a successful full route.
- In browser C10 from `(3,2)` with 3 AP and obstacle `(3,3)`, pressing that obstacle or `(3,4)` shall preserve position and AP. Pressing `(4,3)` shall commit a two-step route through `(4,2)` with `AP 1` visible. The test samples the unit, intermediate trace and HUD at both DPRs.
- Existing C7 input geometry and C9 single-step, actor and touch controls shall pass. C8 selects a cell outside the three-step range so it still isolates selection.

## Steps and observation

- [x] Derive native cases and C10 from the bounded graph and run them against the previous browser build.
- [x] Add a sparse platform-neutral `MovementRange` and a transactional route operation. Show reachability, blocked ground and the last route in the current scene.
- [x] Rebuild and read the complete headed browser run at DPR 1 and 2. Rerun native tests. [Run report](../testcases/reports/2026-12-06_tactical_paths.md)

Source of the traversal choice is [research 06](../researches/06_tactical_pathfinding.md). The obstacle is original fixture geometry. Route execution applies the final position and AP together.

## Decisions made without the owner

- `[AI]` Use a selected test obstacle and one-point orthogonal steps in the verification stand. Retain the completed stand as regression infrastructure after the port roadmap reset.
