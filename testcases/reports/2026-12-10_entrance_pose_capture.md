# Test run report — Entrance capture chooses a complete actor pose

**Created:** 2026-12-10 15:03 +03:00 · **Run by:** Codex · **Build:** `29725e2` with the capture changes

## 1. Work

Verify that fresh Entrance capture selects a save with a readable pose before the browser build starts. [Bug 09](../../bugs/09_entrance_empty_pose_cache.md)

## 2. Contour

Windows 11, pinned local Reconstruction and Complete resources, Emscripten and headed Chromium. The retry controls use saves `5891108b…` and `8f6d336d…` from the previous [scenery run](2026-12-10_browser_scenery.md).

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 14:58 | `python -B tools/export-native-actor.py build/native-reference-5891108b9cdf448b8d3818c97f23f921/save/default/kr_entrance/game.sav --complete upstream/Complete` | Before change, the empty pose and other errors both returned 1. |
| 2026-12-10 14:59 | `python -B tools/export-native-actor.py build/native-reference-5891108b9cdf448b8d3818c97f23f921/save/default/kr_entrance/game.sav --complete upstream/Complete` | After change, empty pose returned 3. Repeating with `build/nonexistent/game.sav` returned 1. |
| 2026-12-10 14:59 | `node tools/build.mjs web-entrance` | 0, selected `save/default/kr_entrance/game.sav` from the fresh capture's receipt. |
| 2026-12-10 15:00 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` | 0, actor and scenery visible. Stance checks passed. |
| 2026-12-10 15:03 | `powershell -NoProfile -File tools/native-reference-scene.ps1 -Scene Entrance -TurnBased -StaticProps -RequireActorPose` | 0, second fresh capture and clean native exit. |

## 4. Checks

Hygiene: An isolated PowerShell invocation of the production `Save-EntranceSlot` function supplied local saved slots to the actual Python exporter.

Functional run: Built Entrance from a fresh Win32 capture, opened the resulting WASM page and read the stance controls, 53 AP and the rendered actor in headed Chromium.

| Case | Status | Observation |
|---|---|---|
| Empty pose followed by complete pose | pass | The function selected the second slot. |
| Three empty poses | pass | The function failed after three captures. |
| Invalid input | pass | The function failed after the first capture. |
| Fresh native capture to browser | pass | The generated page opened with stance controls, 53 AP and 224 scenery instances. |

## 5. Found

- [Bug 09](../../bugs/09_entrance_empty_pose_cache.md) — Win32 serializes an empty pose before that pose is sampled. The capture now checks samples before building.

## 6. Traces

- `build/entrance-pose-autocapture.log`
- `build/native-reference-49d0aeeff82848d684959db6cebf8772/entrance-slot.json`
- `build/native-reference-06a774d2c44e492db1137f5356ab3021/entrance-slot.json`

## 7. Verdict

Pass for the verified capture path and the retry controls. Both fresh captures saved a complete pose on the first attempt.
