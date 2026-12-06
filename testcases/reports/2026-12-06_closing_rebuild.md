# Test run report — closing rebuild over Codex's uncommitted working tree

**Created:** 2026-12-06 12:21 +03:00 · **Run by:** Claude Code (Opus 5.5), `/end-chat-soft` step 3 ·
**Version/build:** HEAD `0e33d64` plus Codex's uncommitted working tree (see `STATUS.md` → «Работа Codex на полпути»)

## 1. Work

The closing ritual's rebuild set (`end-chat-soft` step 3) over the tree Codex left at 12:00 +03:00, with a control run that isolates the one red case. Basis: the browser harness cases C1–C10 and K1, the live-DPR case and the two graphics-unavailable cases (`HOUSE_RULES.md` §3), plus the native core suite.

## 2. Contour

Windows 11 Pro, headed Chromium (Playwright) with WebGPU on the logged-in desktop, MSVC 14.44, Emscripten 7.0.0. `build/web` was built from the working tree, which includes Codex's uncommitted `web/index.html` (it links `entrance-hud.css`) and the uncommitted `platform/web/*` changes. The control run replaced only `build/web/index.html` with `git show HEAD:web/index.html`; the working tree was not touched.

## 3. Runs

| # | Moment | Command | Exit / outcome |
|---|---|---|---|
| 1 | 2026-12-06 12:19 +03:00 | `npm run check:core` | 0 · core platform boundary OK |
| 2 | 2026-12-06 12:19 +03:00 | `npm run test:native` | 0 · 1/1 CTest suite passed |
| 3 | 2026-12-06 12:19 +03:00 | `npm run build:web` | 0 · `kr.js` linked, two compiler warnings |
| 4 | 2026-12-06 12:19 +03:00 | `KR_BROWSER_HEADED=1 npm run test:browser` | 1 · C1 console check failed on two 404 errors |
| 5 | 2026-12-06 12:20 +03:00 | `npm run kimi:skills` | 0 · 38 valid skill files |
| 6 | 2026-12-06 12:20 +03:00 | `npm run doctor` | 0 · all tools OK |
| 7 | 2026-12-06 12:21 +03:00 | `git show HEAD:web/index.html > build/web/index.html` then `KR_BROWSER_HEADED=1 npm run test:browser` | 0 · every case passed |

## 4. Checks

Hygiene: core boundary check 1/1 · CTest 1/1 · Kimi skill validation 38/38 · doctor all tools OK
Functional run: headed Chromium opened the built page and walked C1–C10, K1, live DPR and the two graphics-unavailable cases; the harness output and the browser console were read (run 4 and run 7).

| Case | Status | Observation |
|---|---|---|
| Graphics missing-api / missing-adapter | pass | both runs |
| K1, C2–C6, C8–C10, live DPR | pass | run 4 and run 7 print `pass` for each, with the same values (e.g. C9 AP 3 → 2 → 1 → 0) |
| C1 — WebGPU ready, no browser errors | fail in run 4 · pass in run 7 | run 4: the console carried `Failed to load resource: … 404 (Not Found)` once per page load; `build/web` has no `entrance-hud.css` because `tools/build.mjs` copies only `index.html` (line 67). Run 7 with the committed `index.html`: «WebGPU ready, scene rendered, no browser or WebGPU errors» |

## 5. Found

- The uncommitted combat-panel skeleton (`web/index.html` + `web/entrance-hud.css`, Codex 12:00) links a stylesheet that the web build does not copy, so C1 fails with two 404s. It belongs to unfinished work and is recorded in `STATUS.md` as the next step of that work. No bug document was filed: S3 inside work in progress.

## 6. Traces

`F:/Temp/claude/s/323407726546/scratchpad/closing/*.log` (session scratchpad; the relevant lines are quoted above) · `build/web/` (git-ignored).

## 7. Verdict

partial — the committed product passes every browser case (run 7). Run 4 shows the working tree's panel skeleton breaks C1 until `tools/build.mjs` copies its stylesheet.
