# Bug 06 — Clicking a projected unit can spend a movement point

- **Status:** ✅ DONE
- **Build:** local angled-scene change, headed Chromium on Windows
- **Severity:** S2
- **Fixing:** this session

## Goal and acceptance

Preserve the unit position and AP when the player presses its visible silhouette. In C9 at 800×600, a press at `(396,257)` shall keep the unit at `(3,2)` with 3 AP at either DPR.

## Repro and observed result

Open the angled scene at the start of the unit's turn and press the middle of its visible jacket. Before aligning the hit regions, the press spent one action point. The C9 HUD assertion observed `AP 2` in the same click sequence.

## Root cause and fix plan

The body sits above the point where the unit touches the ground. The inverse floor projection recognizes the covered ground cell `(2,2)`. Give the drawn unit hit regions priority by using the same body-piece geometry in picking and rendering.

`INTENT:` the floor-only picker maps a click on the visible unit to the ground behind it. C9 expects the unit position and AP to stay fixed. Plan 08 keeps screen interaction aligned with the visible actor and tiles.

`TWINS:` searched `hitTest|selectCell|unitFoot|addQuad` in `platform/web/`. Mouse and touch share `selectCell`, and the unit is the only selectable elevated object. The perimeter wall segments lie outside the tactical floor.

`TWINS-MECH:` Two visible surfaces can overlap a screen point while their map positions differ. Audited the shared mouse and touch picker, elevated unit silhouette, floor and visual-only perimeter. The unit hit now precedes the floor hit.

## Decisions made without the owner

- `[AI]` Presses on an actor select its current cell. Draw and hit-test the same body pieces.

## ✅ STATUS: DONE (2026-12-06 01:16 +03:00)

Hygiene: C9 went red on the floor-only picker. Native CTest passed.

Functional run: Chromium observed that pressing the jacket preserved AP 3 and the original position at DPR 1 and 2. Subsequent clicks and taps still moved the actor. [Run report](../testcases/reports/2026-12-06_angled_tactical_scene.md)
