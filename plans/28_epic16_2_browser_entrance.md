# Plan 28 — Entrance in Chromium

Parent phase 2 of [epic 16](16_EPIC_engine_slice.md). Its acceptance line is “Через исходный загрузчик получить читаемую сцену, проверяемые кадры, управление и один игровой сценарий Lua/AI через новый backend.”

Start from the [Win32 Entrance trace](../testcases/reports/2026-12-06_native_entrance_scene.md). Keep a local build that can be replayed from the pinned engine/data and a fresh mission save. Commit the source, identifiers and tests. Generated game assets stay local.

- [x] Open the saved height, tile and average-color grids through the native object graph. Verify equal grid hashes for raw and named saves.
- [x] Run the retained uncut terrain builder and world-coordinate conversion in Chromium. Verify height values from Entrance, a translated group, triangle order, inverse camera input and resized surfaces.
- [ ] Render diffuse materials using the native IDs, atlas layout and mixing rules. Verify the pixel placement on homogeneous and mixed groups. Verify the two cutouts separately.
- [ ] Draw Fritz at the measured world position using all four geometry parts, skeleton 8, bind 1793 and clips 687/685. Check that the selected pose changes and the camera and terrain hold still.
- [x] Draw the saved ordinary scenery with the shared camera and depth buffer. Compare the instance batches with the native draw list and observe the difference on the canvas when the scenery draw calls are withheld. [Run report](../testcases/reports/2026-12-10_browser_scenery.md)
- [ ] Trace and render the canopy path visible in the Win32 Entrance frame. Confirm the result at the same camera and account for differences in lighting.
- [ ] Drive the same stance change through ported simulation and Lua state. Compare the selected unit, clip, turn and action points with the matching native turn. Exercise an AI response and record it independently of the rendered frame.
- [x] Accept a configurable render FPS. Compare stance, animation progress and action points at targets of 30 and 600 FPS on the same timeline. Measure actual render submissions separately. [Run report](../testcases/reports/2026-12-10_browser_render_cadence.md)
- [x] Export the settled navigation layer from a saved scene. Read the stored grid dimensions, transform and occupied cells, and reject a malformed or active route. [Run report](../testcases/reports/2026-12-10_native_navigation.md)
- [x] Measure one native turn-based cardinal step with a saved hover. The actor moved from (53, 5) with 53 AP to (52, 5) with 52 AP. [Run report](../testcases/reports/2026-12-10_native_movement_control.md)
- [x] Verify the squad manifest reader in Win32 and browser WASM with partial and complete records and invalid input. [Run report](../testcases/reports/2026-12-10_squad_manifest.md)
- [ ] When scene movement and physics are integrated, run the same timed commands at 30 and 600 FPS. Compare route, position, collision results and action points at matching simulation times.
- [ ] Load the authored scenario through the ported mission entry. Verify script 60, named objects, variant 3845 and template 2292. Keep the saved-terrain reader available for comparison with the live loader.

The terrain inspection camera and diagnostic lighting have their own tests. Comparing the complete mission requires matching native camera state, materials, animation and simulation.

## Player entry

**Goal.** The player opens the game in the browser, reaches its main menu through the engine startup path, and creates a new game before entering the first playable mission. [Owner decision](../MASTER_PLAN.md#журнал-решений)

**Acceptance.** Observe a cold start from the normal browser entry, a usable main menu, and creation of a fresh campaign from that menu. Read the resulting campaign state before accepting mission startup.

- [x] Read the local `start.cfg` through the retained `NGlobal::LoadConfig` and FileIO in the existing browser build. Chromium observed dispatch of `mainmenu` before scene startup and stopped when the file was removed. [Run report](../testcases/reports/2026-12-10_browser_startup_config.md)
- [x] Run the original `NGlobal` command registry in the browser entry. Chromium confirmed that `exec` read the included config and dispatched `mainmenu` through the registered handler. [Run report](../testcases/reports/2026-12-10_browser_startup_config.md)
- [x] Show the menu's 2D interface when a cold browser start dispatches mainmenu. Chromium displayed the logo and seven commands from the pinned source and local game data. The Entrance diagnostic is reachable at `?scene=entrance`. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Route Campaign to the original side/difficulty choices. Chromium verified Allies, Impossible, Back and reset on re-entry. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Pass the selected side and difficulty to the hero screen when Next is activated. Chromium observed Allied side 2, difficulty 3, six presets and the selected records 178 and 14. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Carry the selected preset to the appearance screen and resolve the original campaign's first zone from local database records. Chromium preserved personage 178 and resolved the Allied map, scenario, zone and mission template to 4, 1, 122 and 3646. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Load and parse the selected side's intro script through the original Lua VM when the player confirms the hero. Chromium parsed scripts 94 and 95 and rejected an invalid control. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Render the selected intro world's terrain after hero confirmation. Chromium observed the rendered terrain in variants 6102 and 6213 through the ordinary menu path. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Draw ordinary static scenery recorded in both native intro variants. Browser WebGPU submitted 72 instances for 6102 and 29 for 6213. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Resolve the named units and groups required by the beginning of each intro Lua script through the original world data. Browser loading matched three named members of group 123 for 6102 and group 125 for 6213. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Bind the read-only intro Lua unit and group queries to the loaded world records. Chromium exercised `GetGroup`, `GroupGetSize` and `GetUnit` on both maps. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Resolve `PlayerGetUnits` from the saved turn-based world's player records. Chromium returned four units for scenario player 2 in the Axis intro. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Execute the existing intro prelude through the first `DelayGameStart` boundary. Chromium observed the original group lookups and queued `Floor(3)` and `SetLeaveZoneMode(0, -1)`. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Apply the queued floor request to the first intro frame using the original floor range and saved scenery masks. Chromium applied floor 1 for 6102 and floor 3 for 6213. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Preserve the engine's delayed-start freeze and queued sequence command from `Common.l`. The original Lua thread waits on sequence request 1, and its VM remains alive while the intro terrain renders. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Present the waiting sequence's original letterbox using UI container 344. Chromium measured the two original rectangles in both intro scenes. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Queue the first sequence command's matching interface event when the letterbox is visible. Chromium accepted event 1 once and rejected an unrelated event before it and a duplicate after it. The original Lua thread still waits for world dispatch. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [x] Carry the confirmed side, difficulty, hero and first-zone records to the terrain loader. Reject an incomplete start record at confirmation. Chromium verified both launch paths and the missing-zone control. [Run report](../testcases/reports/2026-12-10_browser_main_menu.md)
- [ ] Deliver the queued interface event in the next world step and resume the same Lua thread once the next world bindings are ready. The Allied script proceeds to `ScenarioAddGoal` and `DividedDeploy`. The Axis script needs `DividedDeploy` before the scripted camera work.
- [ ] Draw the units in the campaign intro through the existing actor renderer. Capture a normal campaign startup with resolved unit poses and verify actor draws against that capture. The two current `console map` snapshots have zero local player-unit trackers. The browser intro currently returns before the actor draw path.

**Sequence continuation.** `CMissionMovieUI::BorderShow` dispatches `CCmdInterfaceEvent` with the pending command ID. The browser queues that event after the letterbox is visible and retains the original sleeping Lua thread. Both native `console map` reference saves have `CGlobalGame::nGlobalMapID = 0` and a null `pCurrentZone` even though the tracker pointer is present. Initialize the campaign and its first zone from the selected side and difficulty before consuming the queued event. `ScenarioAddGoal` needs that live zone and `DividedDeploy` needs the selected party, hero and native waypoints.
- [ ] Connect the engine's main-menu handler and observe its first frame and player input on a cold browser start.

**Source review.** In Reconstruction `37357c5`, `Game/Main.cpp` initializes the platform services, reads `cfg/autoexec.cfg`, initializes the loading UI and queues `CICInterMission` with `start.cfg`. The local Complete data's `start.cfg` invokes `mainmenu`, registered in `Main/iInterMission.cpp`, which queues `CICMainMenu`. The campaign branch in `Main/iMainMenu.cpp` opens the side and difficulty selection. `Main/iSideMenu.cpp` forwards those choices to the hero selection, and `Main/iHeroMenu.cpp` dispatches character creation.

**Menu data.** `CMainMenuInterface::Initialize` uses world template 2425, camera 26 and UI container 347. Complete resolves the world to variant 4075 with script 10. Container 347 defines the two command rows, the credits/version area and the logo container 372. `CMainMenuUI` registers seven buttons using string records from table 45. Preserve those inputs at the browser adapter boundary.

**Campaign data.** `CSideMenuUI` uses container 353. `CICSideMenu` resolves the selected side and difficulty to database records and queues `CICHeroMenu`. The hero screen uses container 354 and six presets from the selected side record, with each preset tied to the corresponding nationality. `Play` enters `CICFaceGen` with the selected mercenary. Confirming that screen queues `CICBeginGame`.

**First mission data.** `CICBeginGame::Exec` consumes the selected global map and difficulty, creates the scenario tracker and opens its `StartZone`. In Complete, the Allied global map is record 4 with scenario 1 and start zone 122 (template 3646, variant 6102, script 94). The Axis global map is record 3 with scenario 2 and start zone 123 (template 3689, variant 6213, script 95). The existing Lua VM exposes `lua_parsebuffer` for loading the intro chunk before world bindings run.

**Observed baseline.** The old startup data root lacked `res/Effects`. A 10 December rerun reached `CMainMenuInterface::Step` and failed in the particle loader on that layout. With `res/Effects` mounted, the normal startup kept a live window and exited with code 0 on the harness `quit` command with both the Complete and GOG databases. Menu interaction and campaign creation remain unverified. [Run report](../testcases/reports/2026-12-10_native_main_menu_startup.md) · [Bug 01](../bugs/01_reconstruction_native_runtime.md)
