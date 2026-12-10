# Research 13 — Native entry points for the scene checkpoint

> **Created:** 2026-12-06 · **Parent:** `plans/17_DONE_epic16_1_reference_scene.md` · **Status:** Entrance selected and replayed on Win32 · **Outbound:** native input and state requirements

## Selected authored mission — Entrance

The reference path is `console map 3845` on Reconstruction `37357c5` with upstream Complete `ae92317`. The no-argument harness still exercises the synthetic default-world baseline below. Run `powershell -NoProfile -File tools/native-reference-scene.ps1 -Scene Entrance -SaveTrace` for the authored mission, named slot thumbnail, terrain export and before/idle/after samples. The same local resource layout works for both scenes. [Run report](../testcases/reports/2026-12-06_native_entrance_scene.md)

| Part | Native resource or observed state |
|---|---|
| Entry | `Main/iMission.cpp:3050` sends variant 3845 to `CICBeginMission`; `CMission::Initialize` calls `CWorld::CreateRandom` with that variant. Complete table 5 maps variant 3845 to template 2292 (EntranceZone), script 60 (Entrance), default light 50, ambient/combat music 133/134 and exit border 4. |
| Terrain | Table 4 gives template dimensions 56×120. The saved terrain contains tile IDs 74 and 76, 57×121 vertex samples and two hole polygons. [Terrain fields and hashes](../testcases/reports/2026-12-06_authored_terrain_export.md) |
| Script and AI | The authored script initializes `PlatformPlace` and `ETStoreState` to string zero. The VM returned both values and resolved PLATFORM and SW with destroy stage 0. Native AI created an opposing player, checked encounters and emitted interrupt messages. Individual rolls vary. |
| Actor and materials | The first player-unit tracker's saved unit is Fritz, persona 54. Its model references geometry 1793 (GerSoldier), skeleton 8 (BaseSkeleton) and four materials 1273, 4688, 1277, 1279. Table 9 maps these records to textures 1882, 6761, 1884, 1885 respectively. `DBFormat/DataFormat.cpp:546` defines the geometry/material/skeleton fields. |
| Animation and action | At spawn and at idle, both `CUnitAnimator::pose` and the unit's grid pose read 2; the active clip was 687. After the crouch request both poses read 1 and the clip was 685. Follow the skeleton animator's sequence, pose memorizer, inner sequence and terrain animator to the `CAnimation` DB reference (field 4). The animation and world-space actor coordinates were read independently. |
| Camera and input | At spawn and idle, player-camera XY was (32.5, 3.125). With camera record 26 applied, XY was (15.756587, 6.080007). Fritz remained at world coordinates (32.500, 2.500, 4.656). Both traces used `CameraSet`, then `UnitSetPose` and `WaitForUnit` on the first group member. The raw local slot retains all eight camera values. |

SHA-256 of loose files under Complete: `Geometries/1793` = `28e7f86ec529f7b24afdfc5265e1fa507fef1d3d0f4a74a351ee89f54edb6608`; `Skeletons/8` = `af2367f919ddcd95c0fea5797bc9193cfdfe33f60eb08b6a23f908ee319b7fc0`; `Animations/687` = `b972378e05670f3fb910303f7dbdc2607bf1901ebcf441de66271686f19858c9`; `Animations/685` = `963e7bef1782baffc89ab4dab48eeedb9c5e5527989541f735691843b6c9260d`. The manifest names the dependencies; full game assets and save payloads reside in the local stand.

## Available native control

The saved startup witness uses Reconstruction `37357c5bdd414737d0b6f7825fb3d09d4e32a42b`, Win32. The original process ran from `build/reconstruction-font-probe` with `upstream/bin` appended to its child `PATH` and `Game.exe -windowed -nosound -harness -cfg <absolute build/reconstruction-idle.cfg>`. The log contains `BOOT harness (no auto-load)` and `[harness] cmd: quit`. The source branch selects `CICInterMission` (`Game/Main.cpp:310–314`). The diagnostic initializes 2D text, cursor and interface (`Main/iInterMission.cpp:58–70,149–155`). [Observed launch](../testcases/reports/2026-12-06_native_source_baseline.md)

| Local artifact | SHA-256 verified on 2026-12-06 03:19 +03:00 |
|---|---|
| `build/reconstruction-font-probe/game.db` | `4fba80928fb654c693d845376b79ff649f8b4b6edaeac8b82db7d38de6ef828c` |
| `build/reconstruction-idle.cfg` | `366c239d80a603aacf57160b1a0951c814f7d04d2f45fdb8ccb4028594a351f1` |
| `build/native-reconstruction-rendered.png` | `36c419e7107f402e68f10776eb6459b5ab525858c8af482a006fa4c9163bdebc` |
| `build/reconstruction-37357c5-rendered-harness.log` | `30ab0464f2675fd7886560812accd77f10f06cce174d7939039647174fe16a09` |

At this checkpoint the probe directory contained zero `.sav`, `.save` or `_loadslot.txt` files. The distinct installed Sentinels run was a startup observation for another build and dataset. The earlier normal Reconstruction menu failure is still recorded in [bug 01](../bugs/01_reconstruction_native_runtime.md).

### Local scene input inventory

On 2026-12-06 at 10:25–10:26 +03:00, both registered Steam libraries were present. Neither had `appmanifest_254960.acf` or `common/Silent Storm`, the working data directory described in the pinned Reconstruction README. The installed Sentinels data use `sentinels.db` and have profile saves under their own installation. Compatibility with Reconstruction was not tested.

The upstream checkout `ae9231708a0c5e375c67e3bd4615c59fe113cb11` contains one save file in the scanned `Complete`, `Versions/Current`, and `Data` trees: `Complete/temp/restart.sav`, 482,903 bytes, SHA-256 `876969f8e2ec2b0f2f204c6a9005fc818b6b6b79e559018a05e5a6b299e6fab1`. Its first eight bytes are `01 C9 2E 00 00 3F 3B 00`. Its database, `Complete/game.db`, matches the database already in the intermission stand by SHA-256.

`-loadslot` and the harness `load` both queue `CICLoad` (`Game/Main.cpp:96–119,249–277,311–313`). It opens the profile slot's `game.sav` and requires header magic `0x828CA022` or `0x818B9F21` (`Main/iMain.cpp:197–226`, `Main/iSaveManager.h:18–26`). The upstream file begins with `0x002EC901` and fails that header comparison. The raw restart route reads `temp/restart.sav` through `CICLoadFile` from the in-game restart action (`Main/iInGameMenu.cpp:226–230`, `Main/iMain.cpp:380–411`). The world re-entry route reads a different `temp/<zone>_<template>.sav` file (`Main/iMission.cpp:222–254,2613–2635`). Neither raw path was exercised in this inventory.

## Requirements for a scene control

| Part | Pinned entry | Evidence the scene must supply |
|---|---|---|
| Resource resolution | `Main/GResource.cpp:51–85,103–146,168–193` | Resource category and ID, loose-versus-package resolution and location within the authorized local fixture. Record 67 from the standalone FileIO probe establishes raw archive reads. |
| Native world entry | `Game/Main.cpp:96–119,310–314`, `Main/iMain.cpp:197–267`, `Main/iMission.cpp:222–254,282–292` | A compatible world template/variant or accepted save slot, exact loader path and observed successful load. `CWorld::CreateDefault` still selects a terrain record (`Main/wMain.cpp:1901–1928,841–862`). |
| Geometry and actor | `Main/wMain.cpp:1709–1758,1780–1798`, `Main/GAnimation.cpp:97–118` | Terrain, height layers, path network and one character with an associated compatible skeleton and clip. |
| Camera and tactical input | `Main/iMission.cpp:931–943`, `Main/iMission.cpp:1039` | Camera before/after, actor state before/after and input that caused each observed change. |
| Lua and simulation | `Main/A5Script.cpp:101–124`, `Script/Script.h:250–254`, `Main/wMain.cpp:1863–1887,2861–2869` | Scene script identity, queue and execution receipt, and one measured simulation state change. The standalone Lua probe supplies a separate numeric VM control. |

The inspected native data supports the historical intermission observation. At that earlier checkpoint, only the intermission screen had been observed. The default mission run below supersedes this baseline for scene input. The separately authored FileIO, Lua, NGfx and Krinik browser cases support their own components. The start/exit log and retained frame are the observation-only native baseline and stay under `build/`.

## Saved navigation layer

The settled Entrance captures have stored place `0x9c010535`, layer 0 and cell (53, 5). In `Main/aiPosition.h`, bit 26 is the path-place moving flag. The captured unit had null executor, current command and autorun command in `CUnitServer` fields 7, 9 and 13, with animation movement flags clear. `CUnitServer::IsMoving` reads the executor rather than this place bit.

`CUnitMission` field 30 is a database-reference record with the ID in its inner field 1. Observed ID `0xffffffff` denotes no Panzerklein. `CLayersGroup` readiness and job counts remain separate checks, as do the unit's independently indexed static and dynamic cell locks. [Run report](../testcases/reports/2026-12-10_native_navigation.md)

The export records RPGAP row 26 as absent for this pinned database. `GetBaseActionAP` in `Main/RPGUnitMission.cpp` uses zero for an absent row. Its ordinary standing or crouching step branch then floors the result at one AP, for both cardinal and diagonal steps in this save. `Main/wMainMoves.cpp` classifies the transition before pricing it. The single cardinal step below confirms the one-AP charge on this fixture.

The Win32 movement stand reached the player turn and saved cell (53, 5) with 53 AP. The native projection maps unlocked adjacent cell (52, 5) to client pixel (532, 363) at 1024×768. The calibration uses the real DPI-aware client rectangle. The probe checks the foreground PID before every synthetic mouse or keyboard action. Saved calibration runs: `build/native-reference-79585336b45e49c79a7bfb964d2a6d49` and `build/native-reference-eeb1e75272604deaa6f0372b7df2d774`.

The initial local projection run did not observe a move. Windows declined the foreground request. A follow-up run played the owner call, waited up to 55 seconds for the native window and exited after the focus timeout. The repeat driver is `build/native-movement-control.ps1`. Its target and cleanup are guarded by the launched game's PID.

On 2026-12-10 at 16:50 the probe reached the focused client and sent input. The before/after saves in `build/native-reference-2864e2f97bbe4b23b68ec588e9e0996d` both have cell (53, 5), 53 AP, and the first player tracker selected. The updated probe saves a separate hover observation and reads `CMission` field 21 before clicking. Its tile latch and `SPathPlace` distinguish the engine's resolved tile from the screen projection.

On 2026-12-10 at 18:12 +03:00 the focused repeat requested client pixel (532, 364). The saved ray intersection reprojects to (511.99, 384.02) with the same camera parameters. The engine resolved (51, 5), so the probe withheld the click. The local driver now reads `GetCursorPos` immediately after `SetCursorPos` and again before continuing. `SetCursorPos` can report success when Windows clamps the result to the `ClipCursor` rectangle. [Run report](../testcases/reports/2026-12-10_native_movement_control.md) · [Win32 SetCursorPos](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setcursorpos)

On 2026-12-10 at 18:15 +03:00 the same fixture started with (53, 5) and 53 AP. The camera for this run projected (52, 5) to (643, 411). Windows reported that position immediately and after settling. The game saved a hover at (52, 5) without a hit object, then saved the actor at (52, 5) with 52 AP after the click. [Run report](../testcases/reports/2026-12-10_native_movement_control.md)

## Default mission on the Complete dataset

Reconstruction `37357c5` and upstream `ae92317` use the default world for `console map -1`. On the old intermission fixture the main thread reached the hidden first frame inside CMission::Initialize (iMission.cpp:469). Samples repeatedly found CHeadMeshLoader::Recalc (LSHead.cpp:74) opening the missing Heads resource. The console had already emitted the OnEnterZone warning. The same warning is present in working runs.

The [probe](../tools/native-reference-scene.ps1) copies the writable config and database into a fresh run directory and maps the loose resource categories under its res directory. Heads on a partial fixture ended in LifeStudioHeadAPI. With tree.mma and FaceGen files present the partial fixture reached CATerrain::GetFrame. Adding skeleton, animation and the other scene categories together allowed the hidden frame to finish. This establishes a working set. Individual category requirements remain unmeasured.

**Replay on Windows.** Run `powershell -NoProfile -File tools/native-reference-scene.ps1` with the pinned RelWithDebInfo executable built locally. The script requires the mission-start snapshot in the new directory, command receipts and a clean exit. In run `build/native-reference-64dbc729c34042a0b10cbd2674d336ea` the snapshot was 455974 bytes before normal shutdown removed it.

**Observed action trace.** Local run `build/native-entry-default-3e25d9fd` contains frame.png, camera.png, crouch.png and both logs. At 1024 x 768 the initial HUD showed Fritz with 53 AP. After a 600 ms Right press the terrain boundary in the same-run pair stayed fixed. Changes in the playfield were confined to the actors; camera motion is unverified. After C for 150 ms the stance icon changed to crouching and Fritz had 52 AP and 64/64 health. The harness consumed quit and exited with code 0. Add `-CaptureInput` to capture these three stages with the game in the foreground. An NVIDIA overlay held focus on subsequent attempts. The probe checks the foreground process before sending each key. Numeric world-space camera coordinates, specific mesh/clip IDs and AI behavior remain unverified. These captures are from the Windows executable.

**Mission state through Lua.** The default check also sends an expression to the active mission through the harness console. It waits for the labeled turn receipt, then writes an array of observations to mission-state.json. Two fresh Windows runs (c15e207f and 78bda7be) returned a three-person party, FRITZ at grid-center position (0.625, 4.375, 0), and turn 1. PlayerGetUnits(0), GroupGetUnit(group,0), UnitGetName, GetPos and GetTurn were evaluated inside the game. With -CaptureInput, the same query runs after each captured step. The actor position measures a different quantity from the camera anchor.
