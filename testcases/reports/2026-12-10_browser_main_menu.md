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
| 2026-12-10 19:20 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | Built with intro scripts 94 and 95 from Complete. |
| 2026-12-10 19:22–19:23 | Win32 `console map 6102` and `console map 6213` through `Game.exe -windowed -nosound -harness -cfg idle.cfg` | Both native starts produced a world snapshot before exit. Exported grids were 33×73 and 57×49 vertices. |
| 2026-12-10 19:25 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --entrance` | The original Lua VM parsed both selected intro chunks and rejected the invalid in-memory control. |
| 2026-12-10 19:29 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` with `KR_INTRO_ALLIES_SAVE` and `KR_INTRO_AXIS_SAVE` set to the saved intro worlds below | Both local terrain references and their cameras were included. |
| 2026-12-10 19:31 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` | Menu input reached terrain in both intro variants. The separate Entrance run passed its existing checks. |
| 2026-12-10 19:33 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` with the same `KR_INTRO_ALLIES_SAVE` and `KR_INTRO_AXIS_SAVE` | The build staged per-world static geometry and original diffuse textures. |
| 2026-12-10 19:35 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` | The browser submitted 72 and 29 static instances in the intros and 224 in Entrance. |
| 2026-12-10 19:40 | `cmake --build build/web-terrain` with the project Emscripten environment, then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` | Browser startup read the expected group and three original named members from each intro world. |
| 2026-12-10 19:44 | `cmake --build build/web-terrain` with the project Emscripten environment, then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` | Both intro worlds resolved the names through `GetUnit` and obtained group size 3 in the original Lua VM. |
| 2026-12-10 19:47 | `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` | Axis `PlayerGetUnits(2)` returned the four units recorded by the native world. |
| 2026-12-10 19:51 | `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` | Lua ran the original opening statements until `DelayGameStart` for both intros. Each queued its floor and leave-zone commands. |
| 2026-12-10 19:54–19:55 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav`, then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` | Saved floor masks were packaged. Chromium applied the original ranges and retained the expected scenery counts. |
| 2026-12-10 19:59–20:01 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` then `node tests/browser_mvp.mjs --intro` with `KR_BROWSER_HEADED=1` | The helpers from Common.l entered the original Lua sleep state while sequence command 1 was pending. |
| 2026-12-10 20:04 | `cmake --build build/web-terrain` with the project Emscripten environment, then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` | Both full source chunks waited in the retained Lua VM while their terrain rendered. |
| 2026-12-10 20:06–20:08 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav`, then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` | Chromium rendered the two rectangles from container 344 for both intro frames. Entrance remains accessible on its existing scene route. |
| 2026-12-10 20:13 | `cmake --build build/web-terrain` with the Emscripten environment, then `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` | The visible letterbox queued matching event 1. Both intros rejected a prior unrelated event and a subsequent duplicate. |
| 2026-12-10 21:07 | Rebuilt `web-entrance` with both `KR_INTRO_*_SAVE` inputs, then ran `node tests/browser_mvp.mjs --intro` and `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1` | Before the fix a campaign record with zone 0 produced `parsed`. With the fix it reports `error` and leaves the appearance screen usable. Chromium also verified the confirmed records at the start of both terrain loads. |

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
| Intro script after confirmation | pass | Next parsed Allied script 94 and Axis script 95. Retrying Allied with invalid Lua produced a parser error. |
| Campaign launch data | pass | The terrain loader received side, difficulty, hero, nationality, global map, scenario, zone, mission, variant and script. The Allied run selected Impossible (difficulty record 3). The Axis run kept Normal (record 1). The missing-zone control stayed in the appearance screen with an error. |
| Intro terrain | pass | The normal menu reached variant 6102 with 382,885 non-background pixels, and variant 6213 with 87,886. The render used the local native height and camera references. |
| Intro static scenery | pass | Chromium observed 72 submitted instances for 6102 and 29 for 6213. Trees are visible in the Allied frame. |
| Intro world index | pass | Normal browser loading resolved `en1`–`en3` in group 123 and `rf1`–`rf3` in group 125. |
| Intro Lua lookups | pass | Read-only `GetGroup`, `GroupGetSize` and `GetUnit` calls resolved handles from the original world records. The complete intro scripts remain pending. |
| Axis scenario player | pass | `GroupGetSize(PlayerGetUnits(2))` returned 4 through the same browser path. |
| Authored intro prelude | pass | Both source chunks ran up to the delayed-start boundary and queued `Floor(3)` and `SetLeaveZoneMode(0, -1)`. |
| Queued floor request | pass | WebGPU used floor 1 of 0–1 for 6102 and floor 3 of −1–3 for 6213. Submitted scenery counts stayed at 72 and 29. |
| Delayed cinematic start | pass | Both full intro chunks are retained in a live Lua VM. The script thread sleeps at the first pending sequence command, with the original skip-fade-out flag set. |
| Sequence letterbox | pass | The two rectangles from container 344 measured approximately 25 px and 134.375 px high in an 800×600 viewport. |
| UI event after letterbox | pass | Each intro queued event 1 once and rejected an unrelated or repeated event. The Lua thread stays asleep pending world dispatch. |
| Campaign simulation and main-menu world | skipped | The campaign world and scripts have not yet started executing. |

## 5. Found

- The emitted Emscripten menu callback bound sixteen positional arguments. Moving the Lua result to its own event removed a reference to an unbound seventeenth argument.
- The script status originally covered the Next hit area. Its bounding area is now between the navigation controls and it lets pointer input pass.
- The two `console map` reference worlds have global map ID 0 and a null current zone. Their existing scenario tracker reference does not supply the campaign zone needed by `ScenarioAddGoal`.

## 6. Traces

- `build/browser-engine-main-menu.png`
- `build/native-main-menu-web-build.log`
- `build/native-campaign-web-build.log`
- `build/browser-engine-hero-selection.png`
- `build/native-hero-web-incremental.log`
- `build/native-face-menu-web-build.log`
- `build/campaign-intro-web-build.log` and `build/campaign-intro-web-incremental.log`
- `build/campaign-intro-terrain-web-build.log` and `build/browser-intro-6102.png`, `build/browser-intro-6213.png`.
- `build/campaign-intro-scenery-web-build.log`.
- `build/campaign-intro-world-index.log`.
- `build/campaign-intro-lua-bindings.log`.
- `build/campaign-intro-player-units.log`.
- `build/campaign-intro-prelude.log`.
- `build/campaign-intro-floors-web-build.log`.
- `build/campaign-intro-sequence-web-build.log` and `build/campaign-live-sequence.log`.
- `build/campaign-intro-letterbox.log`.
- `build/campaign-sequence-ack.log`.
- Saved intro-world references in `build/native-intro-6102-f08951755fe9408bb28d8942142a6636/intro-world.sav` and `build/native-intro-6213-39817a19479d42408c92a69c9e767987/intro-world.sav`.

## 7. Verdict

Pass for the menu flow through hero confirmation, Lua parsing and rendering the selected intro terrain. Campaign simulation remains open.
