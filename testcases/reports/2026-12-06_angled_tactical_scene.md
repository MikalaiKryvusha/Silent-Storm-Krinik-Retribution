# Angled tactical scene at DPR 1 and 2

**Created:** 2026-12-06 · **Run by:** Codex · **Build:** local phase 2 angle projection after `89f8d95`

## 1. Work

Verify [plan 08](../../plans/08_DONE_angled_tactical_scene.md) and [C7–C9](../TC_browser_input.md). The scene presents an original shaded floor, walls and unit silhouette. The move rules remain in the core.

## 2. Contour

Local Windows stage, Emscripten Release, MSVC Win32 Debug, and headed Chromium. Playwright drove fresh contexts at DPR 1 and 2 and captured only browser page pixels.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 01:11:27 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 1. The old render build did not expose the new CSS-coordinate observations for C7. |
| 2026-12-06 01:12:54 +03:00 | `npm run build:web` and `npm run test:native` | Both exit 0. CTest passed. |
| 2026-12-06 01:13:08 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0 for the angled floor and original input checks. |
| 2026-12-06 01:15:19 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 1. C9 proved that floor-only picking could spend AP on a press of the upright unit. |
| 2026-12-06 01:16:16 +03:00 | `npm run build:web` | Exit 0 with shared actor geometry. Two existing `EM_ASM` warnings in the status adapter. |
| 2026-12-06 01:16:28 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0 including C9 actor priority. |
| 2026-12-06 01:16:53 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` on the backing-dimensions mutant | Exit 1 in C7 at DPR 2. Pointer was `(400,450)`, core viewport `1600×1200`, expected `800×600`. |
| 2026-12-06 01:18:50 +03:00 | `npm run build:web` | Exit 0 after restoring the CSS viewport. |
| 2026-12-06 01:18:58 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0 in both DPR contexts on the restored build. |

## 4. Checks

Hygiene: native CTest and the Emscripten build passed. Both actual red runs hit their intended C7 and C9 assertions.

Functional run: opened the WASM scene, read the floor, actor and HUD, clicked and tapped at reviewed CSS positions, resized during a held touch, sampled the visible result and verified the console.

| Cases | Status | Observation |
|---|---|---|
| C1–C6 and K1 | pass | Existing ready, wheel, pinch, viewport and touch checks passed at both DPRs. |
| C7 | pass | At DPR 2 the GPU backing size changed with density. The delivered `(400,450)` and `(195,633)` reached the C++ state in CSS coordinates along with their logical viewport sizes. Stable background across pointer input. |
| C8 | pass | Flat ground color `92,84,71` and selected color `178,135,76` at both DPRs. A point inside the board's screen bounds and outside its angled floor restored the exact unselected canvas. |
| C9 | pass | Pressing the actor kept AP 3. The next valid mouse and touch actions moved the actor three times. Distant input, staggered touch, resize and zero AP retained its position. |

## 5. Found

- [Bug 06](../../bugs/06_DONE_unit_silhouette_picks_ground.md) — a visible raised actor overlapped another ground cell. Draw and hit testing now share the silhouette and give it priority.

## 6. Traces

- `build/browser-scene-dpr-1.png` and `build/browser-scene-dpr-2.png` show the angled prototype in a wide viewport.
- `build/browser-movement-dpr-1.png` and `build/browser-movement-dpr-2.png` show the portrait viewport and exhausted movement budget.

## 7. Verdict

pass — the new scene and its browser controls passed at DPR 1 and 2 with emulated touch.
