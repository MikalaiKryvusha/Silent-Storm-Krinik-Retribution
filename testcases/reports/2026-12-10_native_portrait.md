# Test run report — 3D portrait from the native camera record

**Created:** 2026-12-10 16:14 +03:00 · **Run by:** Codex · **Build:** `698238f` with the portrait pass

## 1. Work

Render the loaded model in the native face rectangle, using camera 5025, and verify that world and portrait draws share render cadence. [Plan 33](../../plans/33_epic03_3_live_portrait.md)

## 2. Contour

Windows 11 and headed Chromium. Local Complete data, captured Entrance save `49d0aee…`. The native slot is 82×106 virtual pixels in a 1024×768 window.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10, baseline | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 1, the native portrait canvas was absent. |
| 2026-12-10 16:13 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 0, the portrait canvas had the source dimensions and colored rendered pixels. |
| 2026-12-10 16:13 | `python -B tools/extract-raster-assets.py --source upstream/Complete --out build/native-portrait-raster-regression --limit 2` | 0, two textures extracted and decoded. |
| 2026-12-10 16:14 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` and `node tests/browser_mvp.mjs --cadence` | 0 each, world scenery and multiple render passes coexist, AP and animation timings agree. |
| 2026-12-10 16:14 | `node tools/lint-adapters.mjs` | 0, 15 translation units checked. |

## 4. Checks

Hygiene: C++ formatting and static analysis passed. The previous asset extraction entry still decoded its sample files.

Functional run: Opened the mission, inspected the portrait pixels and the saved browser frame, clicked crouch in the original UI and read AP. The native camera came from the existing database row.

| Case | Status | Observation |
|---|---|---|
| 3D surface | pass | 82×106 backing canvas at DPR 1 and more than 200 nontransparent colored pixels. The selected character's head is visible. |
| World scenery with portrait | pass | 224 instances in 11 batches remain visible. Rendering statistics are read across the complete submission. |
| Timing | pass | 3 and 60 submissions over 100 ms of a virtual display timeline. Pose samples and 52 AP matched. |
| Portrait expressions and speech | skipped | The loaded idle pose is rendered. The original facial sequences remain a separate task. |

## 5. Found

The scenery assertion used to observe the last pass instead of the full WebGPU submission. The added portrait pass exposed that assumption, and the test now collects the submitted frame's scenery draws.

## 6. Traces

`build/native-portrait-build.log`, `build/native-portrait-lint.log`, `build/entrance-native-combat-panel.png`.

## 7. Verdict

Pass on the selected portrait, native camera and measured cadence.
