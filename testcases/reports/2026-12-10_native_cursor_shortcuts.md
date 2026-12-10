# Test run report — Original cursor and side controls

**Created:** 2026-12-10 16:38 +03:00 · **Run by:** Codex · **Build:** `721a75b` with the cursor and shortcut changes

## 1. Work

Use the native mouse pointer and show the original character and inventory buttons. Recheck the combat panel in a 4K viewport. [Plan 36](../../plans/36_epic03_3_native_cursor_and_shortcuts.md)

## 2. Contour

Windows 11 and headed Chromium. Local Complete resources and the current captured-scene build. The pointer uses `UICursors` row 2. Side button bounds come from mission root 123.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10, baseline | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 1, the canvas used the browser default instead of the native cursor. |
| 2026-12-10 16:36 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 0 with the staged data and both shortcut controls. |
| 2026-12-10 16:38 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 0, including the 3840×2160 viewport capture. |
| 2026-12-10 16:38 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --squad` and `node tests/browser_mvp.mjs --cadence` | 0 each, actor rendering and cadence retained. |

## 4. Checks

Hygiene: Read the cursor ID, texture number and hotspot from the source database.

Functional run: Opened the mission in Chromium, measured the two original side controls and read the canvas's active cursor source. Used the stance menu and captured the 4K viewport.

| Case | Status | Observation |
|---|---|---|
| Cursor | pass | Source file 5590 with hotspot (0, 0) appears in the computed style. |
| Character and inventory buttons | pass | Original disabled textures, at x=16 and x=961, y=534, each 47×47 at 1024×768. |
| 4K viewport | pass | Original HUD proportions and visible bounds retained, canvas at 3840 wide. |
| Current stance command | pass | AP still changed from 53 to 52 on crouch. |
| Opening character or inventory windows | skipped | The buttons are present in their disabled state. |

## 5. Found

None after connecting the cursor and shortcut art.

## 6. Traces

`build/entrance-native-combat-panel.png`, `build/entrance-native-combat-panel-4k.png` and `build/web-terrain/native-ui/layout.json`.

## 7. Verdict

Pass on the rendered interface and legacy input cases.
