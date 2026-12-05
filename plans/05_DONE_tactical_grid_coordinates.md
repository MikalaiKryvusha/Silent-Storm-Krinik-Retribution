# Plan 05 — Tactical grid coordinates

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` phase 2, “сетка карты” · **Status:** Core model verified in native and WASM32 fixtures · **Outbound:** `STATUS.md`

## Goal and acceptance

Achieve stable addressing of a rectangular tactical map in the platform-independent C++ core. Coordinates refer to cells and stay independent of viewport, rendering resolution and DPR.

- The grid shall map cell `(4, 2)` on a 5-column by 3-row map to index 14 and map index 14 back to the same cell. The Catch2 fixture shall round-trip all 15 cells.
- The grid shall reject a point outside the rectangle and an index at or beyond the cell count. The Catch2 fixture shall check negative coordinates, each upper boundary, empty dimensions, and invalid indices.
- The grid shall return index 4,999,999,999 for the last cell of a 100,000 by 50,000 test shape in 32-bit native and WebAssembly builds. The shape holds dimensions only, so the test allocates no cell storage.

## Steps and observation

- [x] Add failing Catch2 cases for bounds and row-major addressing in `tests/tactical_grid_test.cpp`.
- [x] Add `GridCell` and `TacticalGrid` to `core/tactical_grid.h`. Put the grid operations in `core/tactical_grid.cpp` and add it to the shared core target.
- [x] Run the native suite, exercise the portable index fixture under WASM and rebuild the browser app. Keep the existing browser input assertions green at DPR 1 and 2. [Run report](../testcases/reports/2026-12-06_tactical_grid.md)

## Risks

Flattening coordinates using pointer-sized arithmetic would fail on Win32 and WASM32 fixtures above 2³². Use a fixed-width index for logical cell addresses. Browser presentation belongs to the next grid step.

## Decisions made without the owner

- `[AI]` Use a rectangular coordinate fixture with zero-based row and column and row-major indices. The type can address a shape without allocating any cell storage.
- `[AI]` Use a fixed 64-bit index for matching results in Win32 and WASM32. Nonpositive dimensions produce an empty shape.

## Status

The core model checks passed on Win32 and WASM32, including the large-index control. Browser presentation is tracked in `STATUS.md` as the next grid step.
