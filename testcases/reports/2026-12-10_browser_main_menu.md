# Test run report — Browser main menu from the normal engine startup

**Created:** 2026-12-10 18:59 +03:00 · **Run by:** Codex · **Build:** Entrance WASM with the pinned Reconstruction startup registry

## 1. Work

Use the existing main-menu source and supplied data to display the first 2D menu screen from the normal browser entry. [Plan 28 player entry](../../plans/28_epic16_2_browser_entrance.md#player-entry)

## 2. Contour

Windows 11 and headed Chromium. The menu uses the commands from pinned `Main/iMainMenu.cpp`, container 347, strings from `game.db`, and the two local logo textures from nested container 372. The game-scene diagnostic keeps its existing assets and runs at `?scene=entrance`.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 18:57 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | Completed with the menu asset bundle. |
| 2026-12-10 18:58 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --entrance` | The default URL displayed the menu. The explicit scene URL rendered the Entrance scene. |

## 4. Checks

Hygiene: `node --check` accepted the browser entry test and the menu adapter. The staged template has a 1024×768 coordinate space, two logo layers and two rows with four and three commands.

Functional run: Opened the built page at `/`. Read the engine startup marker, button order and decoded image widths. Inspected the 800×600 screenshot. Opened the explicit Entrance URL and observed the drawn scene.

| Case | Status | Observation |
|---|---|---|
| Normal menu entry | pass | `mainmenu` dispatched. The menu showed two 256-pixel-wide logo layers and seven source commands in order. |
| Explicit scene entry | pass | `?scene=entrance` drew 224 scenery instances and terrain. |
| Menu world and actions | skipped | The 2D menu is loaded. Its 3D world and command handlers are still open. |

## 5. Found

None in the 2D screen and direct scene checks.

## 6. Traces

- `build/browser-engine-main-menu.png`
- `build/native-main-menu-web-build.log`

## 7. Verdict

Pass for the 2D menu entry. Interaction and the original 3D backdrop remain open.
