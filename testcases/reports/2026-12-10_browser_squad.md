# Test run report — Saved companions in the browser scene

**Created:** 2026-12-10 16:20 +03:00 · **Run by:** Codex · **Build:** `f46eae4` with the companion draw path

## 1. Work

Load the saved companion models and verify their effect on the browser frame. [Plan 34](../../plans/34_epic16_2_saved_companions.md)

## 2. Contour

Windows 11, pinned local Complete data, headed Chromium and captured Entrance save `49d0aee…`. The prepared squad files are local build inputs.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10, baseline | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --squad` | 1, no companion pipeline rendered. |
| 2026-12-10 16:17 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | 1, the Windows link command exceeded its length limit with the extra file flags. |
| 2026-12-10 16:19 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | 0 with one staged actor-directory mapping. |
| 2026-12-10 16:20 | `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --squad`, `--native-hud`, `--cadence` and `--entrance` | 0 each. Both companions rendered, and the original panel and cadence cases passed. |

## 4. Checks

Hygiene: C++ formatting and static analysis passed. The staged resource list still supplies individual link dependencies.

Functional run: Opened the produced browser scene, read the WebGPU companion draws, and sampled the overview with those draws enabled and disabled.

| Case | Status | Observation |
|---|---|---|
| Saved companions | pass | Both named pipelines drew in the frame. Suppressing their draws changed the pixel hash, and restoring them recovered the hash. |
| Original HUD and cadence | pass | The current stance command still changed AP from 53 to 52, with the same pose samples at the 30 and 600 FPS targets. |
| Squad selection | skipped | The browser currently displays the saved actors. Tabs and commands to other members are separate work. |

## 5. Found

- The per-file preload flags made the Windows link command too long. A staged directory mapping resolves the packaging failure.

## 6. Traces

`build/native-squad-build.log`, `build/native-squad-final-build.log`, `build/entrance-saved-squad.png`.

## 7. Verdict

Pass on the saved companion rendering and the standing scene's checks.
