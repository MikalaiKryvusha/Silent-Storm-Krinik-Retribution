# Test run report — Saved party tabs and health

**Created:** 2026-12-10 16:27 +03:00 · **Run by:** Codex · **Build:** `45f3e61` with the party tabs

## 1. Work

Read each saved combatant's health and show it on the original tab geometry alongside the loaded party. [Plan 35](../../plans/35_epic03_3_saved_party_tabs.md)

## 2. Contour

Windows 11 and headed Chromium. Local Complete data and captured Entrance save `49d0aee…`. HP comes from the saved `ST_VP` skill cells. The game state has not entered a new turn.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10, baseline | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --squad` | 1, the HUD showed only the first name despite both companion draws. |
| 2026-12-10 16:23 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | 0, staged the roster and its tab and health-bar textures. |
| 2026-12-10 16:26 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --squad` and `node tests/browser_mvp.mjs --native-hud` | 0 each, names and saved health values match and the stance command still works. |

## 4. Checks

Hygiene: Read the saved skill cells separately and compared them with the generated UI manifest.

Functional run: Opened the produced scene and read the original tabs and health meters. Clicked stance and read AP.

| Case | Status | Observation |
|---|---|---|
| Roster | pass | Фриц, Рокко and Клаус in the saved party order. |
| Health | pass | 137/137, 147/147 and 104/104, matching the three saved skill cells. |
| Selected and ordinary tabs | pass | Used the corresponding templates from the local data. |
| Stance and WebGPU rendering | pass | Existing stance, camera, environment and companion draw checks passed. |
| Selecting another unit | skipped | The tabs display the loaded roster; changing the controlled unit is separate work. |

## 5. Found

None after connecting the saved stats and tabs.

## 6. Traces

`build/native-roster-build.log`, `build/web-terrain/native-ui/layout.json`, `build/entrance-native-combat-panel.png`.

## 7. Verdict

Pass on the visible saved roster and health.
