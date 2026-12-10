# Test run report — Original lower combat panel in the browser

**Created:** 2026-12-10 15:58 +03:00 · **Run by:** Codex · **Build:** `d48581c` with the combat panel changes

## 1. Work

Verify the original lower combat panel from local mission templates and textures. [Plan 31](../../plans/31_epic03_3_native_combat_panel.md)

## 2. Contour

Windows 11 and headed Chromium. The local browser build uses the accepted capture `49d0aee…`. It reads Nival Complete UI data and decodes the original MMP textures for the browser.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10, baseline | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` | 1, the original-data panel was absent. |
| 2026-12-10, staging probe | `python -B tools/prepare-mission-ui.py upstream/Complete build/native-ui-manifest-probe` | 0, 13 textures and eight slot rectangles exported. |
| 2026-12-10 15:55 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | 0, original lower UI served with the local browser scene. |
| 2026-12-10 15:56 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud`, `--entrance` and `--cadence` | 0 each, actual panel and AP, Entrance interaction and animation timing. |
| 2026-12-10 15:57 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --native-hud` and `node tests/browser_mvp.mjs --hud` | 0 each, original panel states and diagnostic fallback. |

## 4. Checks

Hygiene: Verified syntax of new JavaScript and read the asset hashes and build output.

Functional run: Opened the built scene and clicked the original stance icon, then clicked crouch. Measured the template geometry, inspected the saved frame and read AP.

| Case | Status | Observation |
|---|---|---|
| Original frame | pass | Source file 1994, draw area 1024×172 at position (0, 596) in a 1024×768 viewport. |
| Command states | pass | Unsupported attack and prone are disabled. The stance selector opens the menu. Choosing crouch changes the selected icon and AP from 53 to 52. |
| Wide viewport | pass | At 1600×900 the panel stayed on screen and retained its source aspect ratio. |
| Frame-rate setting | pass | Animation and AP matched on the 30 and 600 FPS virtual timelines. |
| Full native UI | skipped | The lower frame and stance commands are connected. Portrait, upper bar, party tabs, other commands and windows are pending. |

## 5. Found

None in the verified panel. The diagnostic HUD from the baseline is a fallback when the native asset manifest is unavailable.

## 6. Traces

- `build/entrance-native-combat-panel.png`
- `build/native-hud-build.log`
- `build/web-terrain/native-ui/layout.json` and the generated local textures

## 7. Verdict

Pass on the lower combat panel and stance slice.
