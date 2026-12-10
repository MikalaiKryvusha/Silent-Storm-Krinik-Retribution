# Test run report — Saved navigation export

**Created:** 2026-12-10 15:16 +03:00 · **Run by:** Codex · **Build:** `b4ab8d1` with the navigation fixes

## 1. Work

Verify that an idle saved unit permits the navigation export and that active and malformed inputs are rejected. [Plan 28](../../plans/28_epic16_2_browser_entrance.md)

## 2. Contour

Windows 11 and Python 3.14.4. The captured control saves are `49d0aee…` and `3a3cd463…`, on pinned Complete resources.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 15:12 | `python -B tools/export-native-movement.py build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav build/nav-current-49d0aee --complete upstream/Complete` | 1, incorrectly classified the stationary unit. |
| 2026-12-10 15:15 | `python -B tools/export-native-movement.py build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav build/nav-current-49d0aee --complete upstream/Complete` | 0, emitted navigation data and manifest. |
| 2026-12-10 15:16 | `python -B tools/test-native-navigation.py build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav --complete upstream/Complete` | 0, valid save and both rejection cases passed. |
| 2026-12-10 15:16 | `python -B tools/test-native-navigation.py build/native-reference-3a3cd4636eae464aae0897186d2dca53/save/default/kr_entrance/game.sav --complete upstream/Complete` | 0, the older capture reproduced all three results. |

## 4. Checks

Hygiene: The test changes the saved executor field to a nonzero reference for its moving-unit control and tests a truncated slot separately.

Functional run: Exported the valid grid from a fresh saved scene and read its binary record and manifest.

| Case | Status | Observation |
|---|---|---|
| Settled save | pass | Layer 0, cell (53, 5), 59 by 123 grid, origin (-0.625, -0.625), axis (0.625, 0), and one static and one dynamic lock at the unit. |
| Active executor | pass | Rejected as a nonstationary input. |
| Truncated slot | pass | Rejected while reading the save framing. |
| Route and movement | skipped | The grid export is the input to pathfinding. Browser movement on this scene awaits integration. |

## 5. Found

- [Bug 10](../../bugs/10_DONE_settled_navigation_rejected.md) — a path-place flag was interpreted as a queued move.

## 6. Traces

- `build/nav-current-49d0aee/navigation.json`
- `build/nav-current-49d0aee/navigation.bin`, 123429 bytes, SHA-256 `35e9d0f678cf4828d3f082debed7255cea1e2992253bccb767ceaead8cdf55ea`

## 7. Verdict

Pass on the two captured inputs and both rejection controls.
