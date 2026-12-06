# Fritz body clip and skinning palette

## 1. Work

Read Skeletons/8, Binds/1793 and Animations/687 and 685, then compute the 46 transforms consumed by Fritz's four skinned body mesh parts. The [actor exporter](../../tools/export-native-actor.py) identifies the first player-unit tracker and its animation from the saved Win32 world.

## 2. Source

Reconstruction `37357c5`; local Complete `ae92317`. GAnimFormat.cpp reads skeleton tag 1 and animation tags 1–5, and GBind.cpp reads inverse binds from tag 4. The staged C++ compiles the original frame-pair calculation from CAnimation::GetBoneFrame, the hierarchy loop from CBind::Recalc and the quaternion/matrix functions from Misc/Geom.h. The actor path supports unscaled non-MSR character clips whose extra attachment channels fall beyond the bound geometry.

## 3. Replay

- `node tools/test-actor-pose.mjs` runs the authored control in Win32 and Chromium WASM.
- `node tools/test-actor-pose.mjs --complete upstream/Complete` additionally checks four pinned resource digests and writes the two end-pose palettes under the printed build directory. The scripts do not publish those matrices or inputs.
- `python -B port/actor-pose/check-native.py <palettes.json> <kr_before/game.sav> <kr_script/game.sav> --complete upstream/Complete` compares the matrices against the selected unit's native CAPoseMemorizer records.
- `python -B tools/export-native-actor.py <game.sav> --complete upstream/Complete` prints actor metadata, placement, body clip and normalized progress; a different animation graph or unsupported input exits with a diagnostic.

## 4. Controls

The authored two-bone case checks halfway quaternion interpolation, the fractional final key, parent multiplication, scale before inverse bind, child independence from parent scale and rejection of an invalid time. Truncated rig, bind and clip inputs are rejected. The real stand clip has 1 frame, the crouch clip has 36 frames. The rig has 63 bones and 46 inverse binds. All 1,472 reported rounded matrix components for the two end poses agreed across Win32 and Chromium.

## 5. Native comparison

The independent reader rebuilds transforms from the native slot's 63 cached bones, checks the active DB clip in the saved sequence, and applies the saved per-bone scale and real inverse binds. It then compares with the portable palette transformed by the exported world placement. For each end pose, all 36 bones outside the left and right thigh subtrees agreed within 0.000001 per matrix element. Standing 687 had max error 7.13e−7, crouched 685 had 6.96e−7. Native CATerrain::GetFrame subsequently solves both legs against terrain normals and heights. The ten leg/foot descendants differ by up to 0.158 and 0.121 respectively.

The optional head attachment follows RWGame.cpp:453 and GAnimation.cpp:1195. It returns unscaled global bone 12 before inverse bind and actor placement. Win32 and Chromium matched on both endpoints. Against the stored native world transform its maximum component error was 3.60e−7 standing and 3.05e−7 crouching.

## 6. Traces

`build/port-actor-pose/run-uDEsfW/` contains the compilation receipt, native and WASM probes, and local `palettes.json` and `head-attachments.json`. Reference slots came from `build/native-reference-4ba619b7c112487e9c87522ce70ba9ad/save/default/`. The first player tracker resolved to Fritz, persona 54, geometry 1793 and skeleton 8. Binds/1793 SHA-256 is `fa5365125670f5fefeb7f2eacd6a1c0c70dc4d4a2f992bed3b86104292a03e86`. [Other resource digests and scene trace](../../researches/13_native_scene_entry.md#selected-authored-mission--entrance)

## 7. Verdict

The clip-level palette is verified in model units with row-major matrices, column-vector positions and translation in elements 3/7/11. World yaw +2.3561945 radians is read from the saved CStandAnimator; on the Entrance root layer it corresponds to grid direction 3 (aiGrid.h:230). The world translation was (32.5, 2.5, 4.6587073) before and (32.5, 2.5, 4.6656942) after. Its Z reconstructs the native terrain-adjusted hip height from the saved pose and the local root key. Native crouch playback in this pair spans 685 ms on the action clock. Whole-character terrain IK, head morph, equipment and mission simulation remain separate integration work.
