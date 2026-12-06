# Research 13 — Native entry points for the scene checkpoint

> **Created:** 2026-12-06 · **Parent:** `plans/17_epic16_1_reference_scene.md` · **Status:** Startup control rechecked 2026-12-06 03:19 +03:00. Scene acceptance pending · **Outbound:** native input and state requirements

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

The inspected native data supports the historical intermission observation. A qualified scene input and its native camera, animation and action trace remain missing. The separately authored FileIO, Lua, NGfx and Krinik browser cases support their own components. The start/exit log and retained frame are the observation-only native baseline and stay under `build/`.
