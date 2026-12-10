# Test run report — Engine startup config in Chromium

**Created:** 2026-12-10 18:42 +03:00 · **Run by:** Codex · **Build:** Entrance WASM with the startup loader from Reconstruction `37357c5`

## 1. Work

Read `start.cfg` through the retained `NGlobal::LoadConfig` in the normal browser entry. Observe the `mainmenu` request and exercise the missing-file path. [Plan 28 player entry](../../plans/28_epic16_2_browser_entrance.md#player-entry)

## 2. Contour

Windows 11 and headed Chromium. The Entrance build used the local Complete data and accepted save `49d0aee…`. Emscripten preloaded the local `start.cfg` at `/start.cfg` alongside the existing data package. The browser test removed that file just before `main()` in its control run.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 18:39 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | The initial embedded-file link failed. |
| 2026-12-10 18:40 | `cmake --build build/web-terrain` with the project Emscripten environment | Linked after adding `start.cfg` to the existing preload package and enabling exceptions on the config library. |
| 2026-12-10 18:40 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --entrance` | The missing-config control stopped startup. The stock config requested `mainmenu` and the existing Entrance scene rendered. |
| 2026-12-10 18:40 | `npm run build:web` | The default build completed. |
| 2026-12-10 18:42 | `node tools/build.mjs web-entrance build/native-reference-49d0aeeff82848d684959db6cebf8772/save/default/kr_entrance/game.sav` | The end-to-end build completed from the local data and pinned source. |
| 2026-12-10 18:43 | `$env:KR_BROWSER_HEADED='1'` then `node tests/browser_mvp.mjs --entrance` and `npm run test:browser` | Startup passed with and without the config as expected. The default browser checks passed at DPR 1, 1.25 and 2. |

## 4. Checks

Hygiene: `node --check` passed for the staging and build scripts. The source receipt lists the retained functions and matching preparations from the pinned revision.

Functional run: Opened the built game page at its normal URL in Chromium. Read the config request from the page, the missing-file error and the actual rendered terrain and scenery.

| Case | Status | Observation |
|---|---|---|
| Standard engine startup config | pass | The loader dispatched `mainmenu` before scene startup. |
| Missing startup config | pass | The page stopped with `Engine startup did not request the main menu`. No startup request marker was set. |
| Scene continues after startup config | pass | Chromium observed 224 scenery instances in 11 batches and a visible terrain mesh. |
| Main menu and campaign creation | skipped | The browser host receives the startup request. The menu handler remains to be connected. |

## 5. Found

- Embedding `start.cfg` separately failed in the full Entrance link. Preloading it with the existing data package built successfully.

## 6. Traces

- `build/port-startup-probe/run-NpqKVA/sources.json`
- `build/startup-config-build.log`
- `build/startup-config-full-build.log`
- Browser check in `tests/browser_mvp.mjs`.

## 7. Verdict

Pass for the startup config reader. The rest of the player entry path remains open in plan 28.
