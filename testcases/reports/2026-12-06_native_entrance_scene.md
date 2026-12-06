# Entrance mission, Win32 reference

## 1. Work

Load the authored Entrance mission, verify its own Lua script, save its native thumbnail and replay the camera and crouch commands. [Reference manifest](../../researches/13_native_scene_entry.md#selected-authored-mission--entrance)

## 2. Contour

Reconstruction `37357c5`, upstream Complete `ae92317`, Win32 RelWithDebInfo. All outputs live under a fresh `build/native-reference-<suffix>`. The original game data stay in the local checkout.

## 3. Runs

`powershell -NoProfile -File tools/native-reference-scene.ps1 -Scene Entrance -SaveTrace` passed twice. The same script with no arguments still ran `map -1`, observed Lua state and exited with code 0.

| Run suffix | Camera anchor before and idle | After record 26 | Named entrance slot SHA-256 |
|---|---|---|---|
| `4eb9e611173747efa7c2a7a4485389d3` | (32.5, 3.125, 4.574138) | (15.756587, 6.080007, 4.645042) | `c96625c44bb9dbb1a763967d70c310dc49b12ce98ebce3b6476cf86f13192601` |
| `4ba619b7c112487e9c87522ce70ba9ad` | (32.5, 3.125, 4.574137) | (15.756587, 6.080007, 4.639690) | `40956962565cac057d36df595ff8094d1ab8b51e873fc43f9c2ce8407a933cc5` |

## 4. Checks

The harness required script 60's globals, both named objects and their destroy stage, three party members, FRITZ at (32.500, 2.500, 4.656), the saved camera's spawn XY, a 56×120 terrain grid and its tile digest. Both saves contained the same world safe rectangle (1.875, 1.875, 33.125, 73.125). Both native console logs recorded AI visibility/interrupt processing. The engine finished each named save and consumed `quit`.

The camera changed from rod 25 and pitch −1.134464 to rod about 16.63 and pitch about −0.454. In both runs the actor stayed on path-grid cell (53, 5), changed stance from standing to crouching and switched animation 687 to 685. AP went from 53 to 52 in these two runs. Earlier runs had a different AP outcome, so a browser comparison should key on pose and clip and record AP separately. Terrain following adjusts camera Z over time. The scripted XY displacement is reproducible.

## 5. Found

Variant 3845 rebuilt two ladders, placed opponents and ran the Entrance script. Earlier diagnostic runs returned optional `OnStartTurn` and `false` warnings. An exploratory run of variant 5246 (EBase) instead raised a script error calling missing `DelayGameStartEx`. An ablation run of 3845 reached the same script and spawn checks with no additional `Complete/*.res` packages.

## 6. Traces

`entrance.png` is the 320×200 BGRA thumbnail from `save/default/kr_entrance/game.sav`, exported in RGB. A separate pixel comparison matched both PNGs to the bytes from the slot header. They show terrain, actors and the tactical HUD. `entrance-slot.json`, `saved-state.json`, `mission-state.json`, the native logs, named saves and terrain export remain local. The six before/idle/after file digests matched their JSON receipts.

## 7. Verdict

Entrance supplies native scene identity, terrain, camera, scripting, AI activity, a tactical action and observed animation IDs for the browser comparison. Pixel parity, complete meshes and browser execution of these systems require separate checks.

The follow-up run `277bd7d194bc48c3ad36aba1bbbb50b5` also consumed quit and exited normally. One earlier verification completed the camera and actor observations, then timed out without a quit receipt. The harness now publishes the initial map and final quit commands by an atomic same-directory rename, as it does the intermediate commands.
