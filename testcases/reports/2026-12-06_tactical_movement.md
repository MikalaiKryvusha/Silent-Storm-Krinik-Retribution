# Unit movement and action points at DPR 1 and 2

**Created:** 2026-12-06 · **Run by:** Codex · **Build:** local phase 2 movement after `77311bc`

## 1. Work

Verify [C9](../TC_browser_input.md) and [plan 07](../../plans/07_DONE_tactical_unit_movement.md) on the generated browser page. Retain the prior DPR and input regression coverage.

## 2. Contour

Windows local stage. MSVC Win32 Debug ran Catch2. Emscripten Release built the app and core. Headed Chromium drove fresh Playwright contexts at DPR 1 and 2 with emulated touch.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 00:37:41 +03:00 | `npm run test:native` | Exit 1 before implementation. Missing `tactical_movement.h`. |
| 2026-12-06 00:37:41 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 1 on the previous board. C9 expected `AP 3`, HUD showed the cell-selection message. |
| 2026-12-06 00:38:52 +03:00 | `npm run build:web` and `npm run test:native` | Both exit 0. Existing Emscripten `EM_ASM` warnings in the web build. |
| 2026-12-06 00:39:01 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0 for movement, base input and staggered touch at both DPRs. |
| 2026-12-06 00:39:34 +03:00 | `./build/native/tests/Debug/kr_core_test.exe` | 128 assertions in 12 cases passed. |
| 2026-12-06 00:39:58 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0 with a tightened zero-AP reachability assertion. |
| 2026-12-06 00:40:23 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 1 on the unfixed movement build. A held touch released after resize spent AP. |
| 2026-12-06 00:41:00 +03:00 | `npm run build:web` | Exit 0 with the resize fix. |
| 2026-12-06 00:41:13 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0 for all cases at both DPRs. |
| 2026-12-06 00:46:06 +03:00 | `npm run build:web` and `npm run test:native` | Both exit 0 in the verification rerun. |
| 2026-12-06 00:46:51 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0. Both DPRs reproduced the core movement and input results. |

## 4. Checks

Hygiene: Catch2 covered all four orthogonal directions, exact one-point cost, zero AP, rejected diagonal, jump, same cell and out-of-bounds inputs. Browser negative controls rejected the old board and the held-touch resize defect.

Functional run: opened the WASM prototype, clicked and tapped reachable and unreachable cells, and read the HUD, WebGPU marker and reachability colors. Started a two-contact gesture one finger at a time and separately resized during a held contact. Read the console after both DPR runs.

| Case | Status | Observation |
|---|---|---|
| C9 movement | pass | Clicked to `(4,2)`, then tapped `(4,3)` and `(5,3)`. Marker and AP advanced together from 3 to 0. |
| C9 boundary | pass | A straight jump preserved AP and position. At zero AP an adjacent cell matched the same-parity base color and a tap preserved the marker. |
| C9 gesture | pass | A staggered two-contact gesture and a held touch across a resize preserved the unit position and AP. |
| C1–C8, K1 | pass | Existing input and board observations passed in both contexts, including the cross-DPR comparison. |

## 5. Found

- [Bug 05](../../bugs/05_DONE_tap_resize_moves_unit.md) — a held touch could resolve to a different cell after resize. The fixed build preserves the starting AP and passes the subsequent movement sequence.

## 6. Traces

- `build/browser-movement-dpr-1.png` and `build/browser-movement-dpr-2.png` show the unit and AP 0 after the movement sequence.
- `tests/browser_mvp.mjs` stores C9 and logs the case results. `tests/tactical_movement_test.cpp` holds the core cases.

## 7. Verdict

pass — the tested prototype movement is consistent across the two DPI contexts, with emulated touch.
