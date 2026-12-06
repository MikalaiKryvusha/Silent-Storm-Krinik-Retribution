# Win32 default mission saved-state replay

## 1. Work

Measure a scripted camera change and an in-game change of stance in the default mission. The existing Lua commands and save system run on the Windows executable. The reference observer reads each named slot after the game reports its save complete. [Launch script](../../tools/native-reference-scene.ps1)

## 2. Contour

Windows, Reconstruction `37357c5`, upstream data `ae92317`. The console loads `map -1`. Every invocation creates a distinct writable run directory with three named slots. In this mode the harness sends script commands through its file channel.

## 3. Runs

`powershell -NoProfile -File tools/native-reference-scene.ps1 -SaveTrace` passed twice on December 6. The default invocation also exited with code 0 and produced the original mission-state receipt.

| Run suffix | Before and idle anchor XYZ | After scripted camera XYZ | Turn | Fritz AP before → after |
|---|---|---|---:|---|
| `5faaca936b894bbe86e9cf23d412a412` | (0, 0, 0) | (0, 0, 1.03236735) | 0 | 53 → 53 |
| `79d954db4c6d403da8a92631768781bc` | (12068833984512, 1.5511521e-29, 0) | (12068833984512, 1.5511521e-29, 1.03236735) | 1 | 53 → 52 |

## 4. Checks

The idle slot matched its own baseline for all eight camera values. After `CameraSet(GetCamera(26))` both runs changed rod distance from 25 to 14.973729 and pitch from −1.134464 to −0.1. Lua emitted one receipt after the camera action and another after `UnitSetPose` and `WaitForUnit` returned. A separate read of the saved graph found the first player-unit tracker in both runs at grid cell (1, 7), with standing pose 2 in the first two slots and crouching pose 1 in the third. Lua independently returned FRITZ at world position (0.625, 4.375, 0) both before and after the action.

## 5. Found

The default map leaves its safe rectangle uninitialized. In the older raw save with anchor X near 3.03e35, the same value is its world rectangle's lower X bound. World field 30 and base-camera field 13 matched byte for byte in the observed records. In Reconstruction, `Misc/Geom.h:468` gives CTRect an empty default constructor. The normal map copies its calculated bounds at `Main/wMain.cpp:1743`, while `CWorld::CreateDefault` omits this step. `Main/iMission.cpp:941` installs the world rectangle on the camera. `Main/Camera.cpp:1230` clamps the free camera's anchor to it. Absolute XY therefore varies between runs. The harness retains those values for diagnosis.

## 6. Traces

The directories `build/native-reference-<suffix>/` contain `saved-state.json` with relative slot paths, SHA-256 digests and decoded camera state, the three `game.sav` files, `mission-state.json`, and the two native logs. All six saved digests matched a separate recomputation. For the turn-1 run the actor's current action-point cell changed from 53 to 52, while its cap stayed 53 and freeze flag stayed zero. The turn-0 run preserved the current value at 53.

## 7. Verdict

Both same-process comparisons verified the camera's rod, pitch and Z transition and the resolved stance change in native saves. Absolute XY and unconditional AP cost are unsuitable cross-run assertions for this scene. The native replay provides a reference for a later browser run.
