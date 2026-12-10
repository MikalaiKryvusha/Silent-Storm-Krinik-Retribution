# Bug 09 — Fresh Entrance capture can save an empty actor pose

**Status:** Capture retries an empty pose and verifies the selected save before building.

**Build:** `bae81d0` plus the scenery changes · **When/context:** 2026-12-10, browser scenery

**Environment:** Windows 11, local Emscripten build and headed Chromium, fresh native capture.

**Evidence:** `build/scenery-web-entrance.log` and `build/scenery-reject-empty-pose.log`.

**Severity:** S2

## Description

The Entrance build could return zero and open a scene where the actor controls were absent. This behaved like a successful terrain diagnostic.

## Steps to reproduce

1. Use the failed run's save with `node tools/build.mjs web-entrance build/native-reference-5891108b9cdf448b8d3818c97f23f921/save/default/kr_entrance/game.sav`.
2. Before the guard, open the produced page with `tools/play-web.cmd` or run `node tests/browser_mvp.mjs --entrance` with `KR_BROWSER_HEADED=1`.

## Expected result

Fresh `web-entrance` captures the player with a complete pose consistently. The generated browser page offers the stance command and shows the starting 53 AP.

## Actual result

Before the guard, the build printed `Terrain-only build: Cannot export actor: empty native terrain-adjusted pose cache` and returned zero. Headed Chromium timed out waiting for the actor focus button.

The dedicated build rejects an explicitly supplied empty save before linking. Fresh native captures now retry up to three named slots, accept only a slot with a readable pose, and pass that exact slot to the build. `web-terrain` still supports a terrain diagnostic.

## Forensics

- The first fresh Win32 capture exported 224 scenery instances and reported a player turn. Its serialized `CAPoseMemorizer::memory` had a zero bone count.
- A second fresh capture produced a populated pose, and the same exporter accepted it.
- The pinned `CAPoseMemorizer::GetFrame` populates `memory` lazily. Its serializer writes the current vector as field 4. The mission and turn receipts do not observe that field.

## Verification

With two recorded saves, the capture rejected the empty pose and selected the populated second slot. Three empty slots produced a capture error and malformed input stopped after one attempt. A fresh capture built the complete scene and the browser started with 53 AP. Win32 can still serialize an empty cache outside the verified capture path. [Capture run](../testcases/reports/2026-12-10_entrance_pose_capture.md)

## Links

[Scenery run](../testcases/reports/2026-12-10_browser_scenery.md) · [Plan 28](../plans/28_epic16_2_browser_entrance.md)
