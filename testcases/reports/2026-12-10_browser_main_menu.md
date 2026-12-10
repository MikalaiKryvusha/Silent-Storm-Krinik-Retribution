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
| 2026-12-10 19:03 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | Completed with the side-selection statements retained from `iSideMenu.cpp` and UI container 353. |
| 2026-12-10 19:04 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --entrance` | Campaign opened. The test selected Allies and Impossible, clicked Back and confirmed the defaults after re-entry. |
| 2026-12-10 19:09 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | The first hero build exposed a native UI namespace in the staged difficulty selection. The staging rule was corrected. |
| 2026-12-10 19:11 | `cmake --build build/web-terrain` with the corrected engine source and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` after copying the staged layout | Chromium selected Allies and Impossible, opened the hero screen and read personage 178 and nationality 14 from the original selection statements. |
| 2026-12-10 19:15 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | Built the appearance controls and the campaign start records. |
| 2026-12-10 19:17 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --entrance` | The appearance screen kept personage 178 and the Allied start records 4, 1, 122 and 3646. Back preserved the hero selection. |

## 4. Checks

Hygiene: `node --check` accepted the browser entry test and the menu adapter. The staged template has a 1024×768 coordinate space, two logo layers and two rows with four and three commands.

Functional run: Opened the built page at `/`. Read the engine startup marker, button order and decoded image widths. Inspected the 800×600 screenshot. Opened the explicit Entrance URL and observed the drawn scene.

| Case | Status | Observation |
|---|---|---|
| Normal menu entry | pass | `mainmenu` dispatched. The menu showed two 256-pixel-wide logo layers and seven source commands in order. |
| Explicit scene entry | pass | `?scene=entrance` drew 224 scenery instances and terrain. |
| Campaign side and difficulty | pass | The retained selection statements changed the side and difficulty. Re-entry cleared the side and selected Normal. |
| Hero entry | pass | Next required a side and opened six presets. The first Allied preset selected personage 178 and nationality 14. |
| Appearance entry | pass | Next brought the selected hero and original campaign start records to the appearance screen. Back preserved the hero. |
| Campaign launch and menu world | skipped | The 3D worlds and campaign launch are still open. |

## 5. Found

None in the 2D screen and direct scene checks.

## 6. Traces

- `build/browser-engine-main-menu.png`
- `build/native-main-menu-web-build.log`
- `build/native-campaign-web-build.log`
- `build/browser-engine-hero-selection.png`
- `build/native-hero-web-incremental.log`
- `build/native-face-menu-web-build.log`

## 7. Verdict

Pass for the 2D menu entry, campaign options, hero selection and the appearance entry. Campaign launch and the 3D backdrops remain open.
