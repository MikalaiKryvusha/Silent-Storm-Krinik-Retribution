# Bug 12 — Win32 campaign intro stops at the delayed-start callback

**Status:** Open · **Severity:** S2 · **Build:** Reconstruction `37357c5`, Win32 RelWithDebInfo with Complete data · **Observed:** 2026-12-10 21:11–21:12 +03:00

**Accepted when:** After confirming a hero through the Win32 campaign menu, the launch trace enters the delayed-start sequence and reaches its first interface event. The log shows no missing delayed-start binding. A separate frame or runtime state capture must confirm the intro result.

## Symptom

The campaign menu reached the Axis mission, but Lua stopped at `DelayGameStart()` with `attempt to call a nil value`. The process was observed simulating units after the error. This trace gives no evidence about the rendered unit models.

## Repro

1. Launch `Game.exe -windowed -nosound -harness` on the local Complete data with the full mission resource layout used by `tools/native-reference-scene.ps1`. Keep the normal `start.cfg`.
2. Open Campaign, select Axis, choose a hero and confirm the appearance screen.
3. Read `_console.log` at the first mission startup. The recorded run contains `Interrupt, units: AXISSNIPERFEMALE` after the Lua error.

## Forensics

Local run `build/native-campaign-control-6263627bce514fc2829e388a468716f2` contains `menu.png`, `side.png` and `_console.log`. The log contains these lines.

```text
[Script warning!] Value was NIL when getting global with name DelayGameStartEx
Script error: attempt to call a nil value
```

An earlier run with a sparse resource layout reached `CSideMenuInterface::Step` and threw from `CFileStream::Open`. The stack includes `CFileSkinPointsLoad::Recalc`, which reads `AIGeometries`. The full resource layout then presented the side menu and loaded the Axis mission.

## Cause

`Complete/Scripts/Common.l` calls the unprefixed `DelayGameStartEx` and `StartGameEx`. In Reconstruction, `Main/ScriptFunctions.cpp` registers `c_DelayGameStartEx` and `c_StartGameEx` through the stringifying `REG_FUNCTION` macro. `Main/scriptSequence.cpp` implements the freeze and release under those prefixed names. The first mismatch was observed at runtime. The release mismatch is supported by source and still needs a functional run.

## Fix plan

A private stand with the two calls prefixed reached the cinematic and saved variant 6213, map 3, template 3689, zone 123, difficulty record 1 and personage 108. It stopped later at the missing `StartGameWithSequence` helper. `Versions/Current/scripts/Common.l` supplies that helper and calls the prefixed engine methods.

A separate local run copied that `Common.l` into its private `Scripts` directory and repeated the same menu route with Complete data. The log had no `Script error` and the mission reached a character dialogue. The checkpoint is `build/native-campaign-geometry-993edb41b36b49ecaad76ef521fc2ff9/save/default/kr_campaign_control/game.sav`. The exact helper SHA-256 is `1b62925acb1eb60e52b5670b1f4b7cd782a91983fe85d73004b18058d4c1f9bc`. Apply the verified helper selection to the normal stand and run both campaign sides before closing this bug.

## Links

[Win32 startup report](../testcases/reports/2026-12-10_native_main_menu_startup.md) · [Plan 28 player entry](../plans/28_epic16_2_browser_entrance.md#player-entry)
