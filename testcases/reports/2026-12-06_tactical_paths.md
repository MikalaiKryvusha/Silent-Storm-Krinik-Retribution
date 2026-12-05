# Prototype route checks

**Created:** 2026-12-06 · **Run by:** Codex · **Build:** local browser harness after `93f70b1`

## 1. Work

Verify [C10 and plan 09](../../plans/09_DONE_tactical_paths.md) in the original browser test stand.

## 2. Contour

Windows local stage. Win32 native Catch2 and Emscripten Release browser build. Headed Chromium at DPR 1 and 2 with emulated touch.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 01:22:57 +03:00 | `npm run test:native` | Exit 1 before implementation. Missing `tactical_pathfinding.h`. |
| 2026-12-06 01:22:57 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 1 in C10 on the board without a blocked tile. |
| 2026-12-06 01:24:18 +03:00 | `npm run build:web` and `npm run test:native` | Both exit 0. |
| 2026-12-06 01:26:20 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Exit 0. C10 and existing cases passed in both contexts. |
| 2026-12-06 01:30:02 +03:00 | `./build/native/tests/Debug/kr_core_test.exe` | 156 assertions across 15 cases passed. |

## 4. Checks

Hygiene: Catch2 confirmed a deterministic four-step route, rejection at three AP, origin exclusion and atomic failure on a blocked later step. The wide-index fixture exercised the range above 2³².

Functional run: opened the WASM test stand, pressed a blocked cell and a destination whose detour exceeded AP, and tapped a reachable two-step destination. Read the marker, path highlight and HUD at DPR 1 and 2.

## 5. Found

None. Both rejected actions preserved AP 3. The two-step route moved the marker, tinted an intermediate cell and left AP 1.

## 6. Traces

- `build/browser-path-dpr-1.png` and `build/browser-path-dpr-2.png` preserve the browser check frame.
- `tests/tactical_pathfinding_test.cpp` and `tests/browser_mvp.mjs` retain the fixtures.

## 7. Verdict

pass — route behavior passed on the browser test stand and is retained for adapter regression checks.
