# Research 08 — Evidence behind the engine port phases

> **Created:** 2026-12-06 · **Parent:** `Krinik_Reforged_TZ_Stack_and_Plan.md` §§2–10 · **Status:** Initial port evidence recorded · **Outbound:** `MASTER_PLAN.md` and epics 10, 12, 14, 16, 18

The owner made the eight phases in the technical specification the source for planning and execution. [Verbatim provenance](07_owner_port_priority.md)

## Phases 0–2 — Source baseline, platform boundary and WASM

| Source or stand | Revision or observed state | Consequence |
|---|---|---|
| Official Nival | `nival/Silent-Storm` main `bfdd464e0565f449f2dcda3cc011dad07dc33d8c` | Upstream reference. Local `upstream/` is `TanghaohanSC/Silent-Storm` at `ae9231708a0c5e375c67e3bd4615c59fe113cb11`. Keep origins distinct. [Official repository](https://github.com/nival/Silent-Storm) |
| Local Reconstruction | `met-nikita/Silent-Storm-Reconstruction` develop `37357c5bdd414737d0b6f7825fb3d09d4e32a42b` | Win32 builds, renders the diagnostic `INTERMISSION` and quits. Main menu faults on the available development data. [Native report](../testcases/reports/2026-12-06_native_source_baseline.md) |
| Android reference named in the specification | `timskap/silent-storm-port` android-port `23fec864600308b52bb3037353bcd64f86f37140` | Runtime stages January 2003. Imported Reconstruction `61b033f25a299389a648c0f84dc0f8140a6c7ef7` is a separate tree. The author documents missions running on Android. Local `silent-storm-port/` instead tracks `TanghaohanSC/silent-storm-port` at `57b49ef544d21385221bf54f27d001ba56b74c73`. [Pinned Android integration notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RECONSTRUCTION.md) · [Local comparison](01_source_and_toolchain_recon.md) |
| Browser verification stand | `platform/web/CMakeLists.txt` links `kr_core`; Playwright passed C1–C10 and K1 at DPR 1 and 2 | Reuse the browser harness, async adapter startup and CSS/DPR tests. The port's first engine receipts must come from an executable target linked to staged upstream code. [Browser report](../testcases/reports/2026-12-06_tactical_paths.md) |

Staging can preserve named, revision-specific changes and report unmatched rules. The first technical probes can exercise a generic codec, then an existing `FileIO` read path and the existing Lua 4.0 VM on controlled fixtures. `FileIO/FilesPackage.cpp` separates reading a header from scanning directories with `FindFirstFile`; `FileIO/Streams.cpp` and `Script/StdAfx.h` need dependency review before selecting a translation-unit set. Direct browser file access is virtualized through Emscripten FS. Start single-threaded and use the browser main loop. [Android staging script](https://github.com/timskap/silent-storm-port/blob/23fec86/android/tools/prepare_sources.py) · [Emscripten file systems](https://emscripten.org/docs/porting/files/file_systems_overview.html) · [Emscripten runtime](https://emscripten.org/docs/porting/emscripten-runtime-environment.html)

## Phases 3–5 — NGfx, test scene and Reconstruction integration

`Main/Gfx.h` exposes `HWND` at device initialization. Move the surface/window dependency behind the PAL. Trace existing NGfx callers such as buffer create/lock/unlock before adapting them. Map device, formats, pipeline states, render targets, textures and draw operations to WebGPU by semantics. Use documented GLES behavior and a fixed fixture to compare the backend. Emscripten documents EmdawnWebGPU and the current build already uses `--use-port=emdawnwebgpu`. [Android renderer notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RENDERER.md) · [Emscripten WebGPU](https://emscripten.org/docs/porting/multimedia_and_graphics/WebGPU-support.html) · [WebGPU specification](https://www.w3.org/TR/webgpu/)

Use the existing loader and engine loop for one local permitted test scene. Compare functional state under a fixed input trace and measure render output separately. Stage Reconstruction module by module after checking dependencies, data and save formats. The distinction between the imported tree and the active Android engine is observable in the pinned Android integration notes above.

## Phases 6–7 — Resources, quality and targets

Build an effect inventory and test each adopted effect on controlled geometry. Separate the startup resource set from subsequent requests. Verify request order, warm-cache reuse and offline startup over the same versioned manifest. Pin the screenshot environment because browser raster output varies across machines. Threads in the browser require appropriate cross-origin isolation; decide from profiling results. Freeze device-specific performance targets after measurement. [Playwright visual comparisons](https://playwright.dev/docs/test-snapshots) · [Emscripten pthreads](https://emscripten.org/docs/porting/pthreads.html)

## Boundaries for planning and distribution

Use self-authored technical fixtures for committed tests. Record provenance separately for local game data, overlays and third-party code. The upstream project publishes its own terms; the technical specification §10 calls for review before distribution. The current stand runs locally. [Upstream license text](https://github.com/nival/Silent-Storm/blob/main/LICENSE.md)

`FORK:` make the first reusable build from one pinned baseline and test each transplant, or combine unverified trees at once. Price of error — mixing build or data incompatibility with browser defects. Consulted the owner's §8 ordering and the pinned Android integration notes. Plan the staged baseline and explicit compatibility gates.
