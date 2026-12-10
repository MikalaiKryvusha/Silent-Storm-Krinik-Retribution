# Test run report — Entrance scenery in Chromium

**Created:** 2026-12-10 14:52 +03:00 · **Run by:** Codex · **Version/build:** `bae81d0` plus scenery changes

## 1. Work

Verify the ordinary saved scenery in the playable browser build and keep the existing scene checks passing. [Plan 28](../../plans/28_epic16_2_browser_entrance.md)

## 2. Contour

Windows 11, local Emscripten/Emdawn build and headed Playwright Chromium, viewport 800×600 at DPR 1. The native Entrance captures use pinned Complete data. The older scenery capture is `3a3cd463…`, the fresh successful capture is `8f6d336d…`.

## 3. Runs

| Moment (+03:00) | Command | Exit / outcome |
|---|---|---|
| 2026-12-10 14:43 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` | 1, the baseline submitted zero scenery batches |
| 2026-12-10 14:44 | `node tools/build.mjs web-terrain build/native-reference-3a3cd4636eae464aae0897186d2dca53/save/default/kr_entrance/game.sav` | 0, exported 224 instances and two materials |
| 2026-12-10 14:45 | `npm run lint` and `npm run test:native` | 0 each, 27 files, 14 translation units, 1 CTest target |
| 2026-12-10 14:45 | `npm run build:web` and `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | 0 each, graphics controls and input at DPR 1, 1.25, 2 passed |
| 2026-12-10 14:46 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` | 0, scenery draws and canvas change observed with the older capture |
| 2026-12-10 14:46 | `node tools/build.mjs web-entrance` | First fresh capture returned zero with terrain and scenery only because the pose cache was empty. The browser check failed on the missing actor controls. |
| 2026-12-10 14:49 | `node tools/build.mjs web-entrance` | 0, second fresh capture and full build succeeded |
| 2026-12-10 14:50 | `node tools/build.mjs web-entrance build/native-reference-5891108b9cdf448b8d3818c97f23f921/save/default/kr_entrance/game.sav` | 1, explicit empty-pose error before CMake |
| 2026-12-10 14:51 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` | 0 after correcting the assertion to match the observed invariant across saves |
| 2026-12-10 14:51 | `node tools/build.mjs web-entrance build/native-reference-8f6d336d5cfa4f09a3fd78700e326550/save/default/kr_entrance/game.sav` | 0, the strict route accepted the populated pose and built the full scene |
| 2026-12-10 14:52 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` | 0, repeated browser check on the final build |

## 4. Checks

Hygiene: C++ formatting and static analysis passed, and the native test target passed.

Functional run: Opened the produced browser scene, selected the saved camera and read the canvas with and without scenery draws. The known pose, AP, camera and touch cases ran on that same page.

| Case | Status | Observation |
|---|---|---|
| Scenery batches | pass | 224 instances in 11 indexed draws. Two tree variants exchanged three instances across captures. |
| Canvas | pass | Withholding the scenery changed the pixel hash. Restoring it recovered the original hash. |
| Stance and movement of the camera | pass | Started at 53 AP. Crouch charged one and repeat was free. Standing restored the mesh. Orbit and pinch changed the ground projection. |
| Missing pose on dedicated build route | pass | Reused the failed save and observed a nonzero exit with an explicit error. |
| Canopy and native lighting | skipped | The renderer handles ordinary unskinned geometry. The native reference shows canopy beyond that geometry. |

## 5. Found

- [Bug 09](../../bugs/09_entrance_empty_pose_cache.md) — a fresh capture can serialize an empty actor pose. The dedicated build now rejects that input.

## 6. Traces

- `build/entrance-native-perspective.png` and `build/entrance-height-field.png`
- `build/scenery-web-entrance.log`, `build/scenery-web-entrance-repeat.log` and `build/scenery-reject-empty-pose.log`
- `build/scenery-web-entrance-final.log`
- `build/native-reference-8f6d336d5cfa4f09a3fd78700e326550/props.json`

## 7. Verdict

Pass for the ordinary scenery layer and the browser regressions on the measured captures.
