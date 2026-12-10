# Test run report — Native mission strip and selected tab

**Created:** 2026-12-10 16:08 +03:00 · **Run by:** Codex · **Build:** `c0cb990` with the header changes

## 1. Work

Load the original upper mission strip, selected unit tab and turn button frame. [Plan 32](../../plans/32_epic03_3_native_header.md)

## 2. Contour

Windows 11 and headed Chromium. Local Complete data and captured Entrance save `49d0aee…`. Viewport 1024×768 at DPR 1 and a second wide viewport.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 16:04 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 1 on the baseline, the native mission strip was absent. |
| 2026-12-10 16:07 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | 0, staged 17 source textures. |
| 2026-12-10 16:08 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 0, native strip geometry, frame assets, disabled buttons and AP verified. |

## 4. Checks

Hygiene: Read the source asset IDs and template rectangles from the loaded manifest.

Functional run: Opened the mission in Chromium, measured both native strips and displayed the supplied selected-tab image. Opened the original stance selector and read AP after selecting crouch.

| Case | Status | Observation |
|---|---|---|
| Upper strip | pass | Source file 2020 visible at (0, 0), 1024×32. |
| Selected tab | pass | The independently loaded original tab image appears above the actor frame. |
| Turn state | pass | The browser shows the original frame and disabled «Конец хода» in the turn-based save. |
| Stance and scale | pass | 53 → 52 AP. The native proportion survives wider viewport. |
| Other menu actions | skipped | The native menu labels appear on passive buttons. Interaction is outside this slice. |

## 5. Found

None in the verified scenarios.

## 6. Traces

`build/native-header-build.log`, `build/web-terrain/native-ui/layout.json`, `build/entrance-native-combat-panel.png`.

## 7. Verdict

Pass on the visible native strips, active tab and turn-button appearance.
