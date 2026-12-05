# Research 01 — source trees and the real build baseline

> **Created:** 2026-11-21 · **Parent:** `GOAL.md` and `MASTER_PLAN.md` phases 0–1 · **Status:** Active recon; dependency restoration started · **Outbound:** choose the MVP integration path from observed source, not from the original technical spec alone

## Observed trees

- `Silent-Storm-Reconstruction/`: separate repository, branch `develop`, clean, commit `ae4c7f2`. Its README reports a behavior-equivalent Silent Storm 1.2 effort and a completed Allied campaign on Steam data. The build is Win32-only with Visual Studio 2022 and CMake.
- `silent-storm-port/`: separate repository, branch `main`, clean, commit `57b49ef`. It contains SDL3 input/platform adapters, a bgfx renderer facade, miniaudio, video, UI and save-game work. Its docs record native builds and visual smoke runs, but those are historical results from another machine, not results of this checkout.
- Both remotes are reachable. The trees remain independent repositories and are excluded from the root repository.

## Dependency state observed here

- `silent-storm-port/third_party/bgfx/` is empty; `git submodule status` reports uninitialized commit `cf47cdd6b2dd1b45d19450b2b4c3a2267b6a9e87`.
- `silent-storm-port/upstream/` is absent, while the CMake files require its Nival source and game-data tree.
- `VCPKG_ROOT` is unset and no vcpkg checkout was found in the configured tools roots.
- The port's manifest requires SDL3, fmt, flatbuffers, FFmpeg and RmlUi.
- `npm run doctor` on 2026-11-21 completed with all 13 checks OK, including Emscripten 7.0.0, LLVM 23.1.6, REA (263 MCP tools), KUIPS (6 MCP tools) and Playwright.

## Architecture facts that affect the MVP

- The Reconstruction tree proves the current Windows game logic baseline; the port supplies modernization adapters. Reuse both instead of writing a replacement game core from scratch.
- The port currently documents SDL3 + bgfx with Vulkan/D3D11 native rendering. This is not yet the requested Emscripten + EmdawnWebGPU browser build.
- The port's CMake assumes `../upstream/Soft/Andy/Jan03/a5dll/` and x86 MSVC. A browser target needs an explicit compatibility inventory; x86 inline assembly and Win32-only paths cannot be assumed portable.
- Original game data remains under its own license. The root project's MIT license applies only to its own work.

## Immediate restoration

1. Clone `https://github.com/TanghaohanSC/Silent-Storm.git` as `<root>/upstream/`. Correction after the first configure: `silent-storm-port/cmake/VendoredJan03.cmake` resolves `silent-storm-port/../upstream`, so a checkout inside the port is not found.
2. Initialize the pinned bgfx submodule recursively.
3. Install vcpkg under `D:/work/ai_sandbox/_tools/vcpkg`, then use its CMake toolchain for the port's existing presets.
4. Run the native configure/build before designing the browser adaptation; record the actual compiler or linker blockers rather than copying historical success claims.

## Unresolved engineering fork

A direct Emscripten port of the Reconstruction tree and an adaptation of the bgfx-based port have different costs and risks. Do not choose between them until the native baseline and the browser-incompatible construct inventory are observed.

## Upstream review, 2026-12-06

Verified remote default-branch tips with `git ls-remote --symref` and inspected the changed files or pinned upstream documentation.

| Source | Observed delta | Relevance to Krinik |
|---|---|---|
| `met-nikita/Silent-Storm-Reconstruction` | Local `develop` `ae4c7f2` is two commits behind remote `37357c5`. `5a7a945` fixes a crash hitting a frozen item. `37357c5` changes AI routing around bodies when the difficulty option is enabled. Only `Main/RPGBullet.cpp`, `Main/aiRouteMisc.cpp` and `Main/aiRouteMisc.h` changed. | Record the routing case for future navigation validation. The crash fix belongs to the later combat baseline. [Routing change](https://github.com/met-nikita/Silent-Storm-Reconstruction/commit/37357c5) · [Crash fix](https://github.com/met-nikita/Silent-Storm-Reconstruction/commit/5a7a945) |
| `TanghaohanSC/silent-storm-port` | This is the actual local `silent-storm-port/` origin. Remote `main` and local `HEAD` both point to `57b49ef` from 2026-05-21. The local `.gitignore` has edits. | No newer commits on the tracked branch. It remains the SDL3/bgfx reference already inspected for the native MVP. [Tracked tip](https://github.com/TanghaohanSC/silent-storm-port/commit/57b49ef) |
| `timskap/silent-storm-port` | Distinct Nival fork named in the technical brief. Its default `android-port` branch points to `23fec86` from 2026-10-06. It stages selected legacy modules for Android NDK, has a GLES adapter and touch gestures, and imports Reconstruction with an explicit list of Android-enabled patches. Its authors document on-device mission runs. | Use the staging inventory to identify x86 assembly, MSVC-only code and platform assumptions before WASM integration. Use the Android run notes as evidence of what the authors measured on their device. Browser behavior remains a separate verification. [Android port notes](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/PORTING.md) · [Reconstruction integration](https://github.com/timskap/silent-storm-port/blob/23fec86/android/docs/RECONSTRUCTION.md) |

Both fractional UI geometry (`5b7ed05`) and resolution-independent dialog pagination (`e9f4cdd`) were found during the Android branch review. `git merge-base --is-ancestor <sha> HEAD` returned 0 for each in the local Reconstruction checkout. These are existing examples for the virtual-pixel epic and are already available locally. [Fractional UI geometry](https://github.com/met-nikita/Silent-Storm-Reconstruction/commit/5b7ed05) · [Dialog pagination](https://github.com/met-nikita/Silent-Storm-Reconstruction/commit/e9f4cdd)

After the owner said «гоу, тяни полезное» on 2026-12-06 at 00:23 +03:00, the clean local Reconstruction checkout fast-forwarded from `ae4c7f2` to `37357c5`. This updates the local reference tree. The main Krinik repository does not track that checkout.

## Browser-port inventory from the Android staging rules

The Android `prepare_sources.py` separates source preparation from platform adapters. Its list covers include path normalization, older MSVC language extensions, inline x86 assembly, 16-bit text assumptions, and replacement of STLport with libc++. Its documented `--report` describes which rules match the source being staged. [Pinned staging script](https://github.com/timskap/silent-storm-port/blob/23fec86/android/tools/prepare_sources.py)

| Adaptation family | Example observed locally | Where to start in the WASM inventory |
|---|---|---|
| x86 assembly and timing | January source `Misc/HPTimer.cpp` and `Misc/Tools.h` | Isolate the clock and CPU-specific helpers before timing gameplay. |
| Software rendering assembly | `Main/2DSceneSW.cpp`, `Main/GfxBuffers.cpp`, and `Main/SWTexture.cpp` | Record the affected draw and texture paths alongside the renderer integration boundary. |
| Win32 and graphics types in headers | Header scan matched `Misc/StdAfx.h`, `Main/StdAfx.h`, and `Main/GfxShadersDescr.h` | Trace each include to the smallest platform-facing module before compiling it with Emscripten. |

The scoped `rg` scan covered the local `upstream/Soft/Andy/Jan03/a5dll/{Main,Misc}` tree. Android uses NDK and GLES. The direct evidence for Krinik is the classification of portability work and the current source references.

## Silent Storm and Sentinels source inventory, 2026-12-06

- Nival describes [`nival/Silent-Storm`](https://github.com/nival/Silent-Storm) as the 2003 game. `git ls-remote --heads --tags` showed the public `main` branch at `bfdd464e` and no tags. The local mirror contains C++ snapshots such as `Soft/Andy/Jan03` and release artifact folders for English and Russian Gold and Russian Patch 1. No standalone Sentinels C++ tree was identified in the checked paths.
- [Silent-Storm-Reconstruction](https://github.com/met-nikita/Silent-Storm-Reconstruction) targets Silent Storm v1.2 and describes multiple-resolution behavior patterned after Sentinels. The README's accepted run uses Steam data for the original game.
- The local `D:/Games/Silent Storm - Sentinels - Redesigned - 2.26e` installation contains `SENTINELS.EXE`, `sentinels.db`, resources, and mod materials. A recursive file-name scan counted zero C/C++ headers, translation units, assembly sources or VS project files under the installation. Windows launched the executable and rendered a frame. This is a working native reference for the [standalone expansion](https://store.steampowered.com/app/254980/Silent_Storm_Sentinels/). [Run report](../testcases/reports/2026-12-06_native_source_baseline.md)
- Novik reported having the full S3 sources, SDK and tools. Novik subsequently attributed the publication decision to Nival. No public archive was linked in the checked discussion. [Archive report](https://github.com/nival/Silent-Storm/issues/3#issuecomment-4765831118) · [Publication follow-up](https://github.com/nival/Silent-Storm/issues/3#issuecomment-4969806012)
- An explicit Sentinels-derived widescreen font-scaling change is already present in the local Reconstruction `Main/UIML.cpp:58–62`. It is traceable to [`a8c50bf2`](https://github.com/met-nikita/Silent-Storm-Reconstruction/commit/a8c50bf2). Technical reuse for Krinik follows R3. [Decision and provenance](05_owner_source_reuse.md)
