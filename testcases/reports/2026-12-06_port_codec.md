# Pinned Reconstruction codec in Win32 and Chromium

**Created:** 2026-12-06 · **Run by:** Codex · **Source:** Reconstruction `37357c5bdd414737d0b6f7825fb3d09d4e32a42b`

## 1. Work

Verify the first mechanical staging and browser execution step from [plan 13](../../plans/13_DONE_epic12_1_first_pal_module.md) on an authored buffer.

## 2. Contour

Windows local stage. MSVC Win32 and Emscripten compiled the pinned upstream in-memory zlib code. Headless Chromium fetched the generated JavaScript and WASM from test-controlled request routes without a desktop window.

## 3. Runs

| Moment | Command | Result |
|---|---|---|
| 2026-12-06 01:45:26 +03:00 | `em++.exe -std=c++20 -fsyntax-only Silent-Storm-Reconstruction/FileIO/FilesPackage.cpp` | Exit 1. Missing `vcruntime_typeinfo.h` from `FileIO/StdAfx.h:14`. |
| 2026-12-06 01:47:06 +03:00 | `node tools/test-port-codec.mjs` | Win32 built; WASM rejected legacy `__declspec(dllimport)` from zconf. |
| 2026-12-06 01:47:56 +03:00 | `node tools/test-port-codec.mjs` | Exit 0 after applying one named WASM static-linkage staging rule. |
| 2026-12-06 01:48:57 +03:00 | `node tools/test-port-codec.mjs` | Exit 0 on the verification rerun with matching native and Chromium output. |

## 4. Checks

Hygiene: source SHA and clean codec subtree checked. Stage receipts reproduced file hashes on both targets. Win32 retained its original linkage header. WASM staging reported its `wasm-static-linkage` rule against `zconf.h`.

Functional run: opened the probe page in Chromium and read the output emitted by the compiled WASM through its normal Emscripten entry point. The same 20-byte compression and decompression fixture returned `upstream zlib 1.1.3: bytes=20 crc32=5506aeb4` as on Win32. The runner compared CRC32 against Node zlib and observed no browser errors.

## 5. Found

- The direct FileIO compilation depends on MSVC headers before reaching platform calls.
- The legacy codec header selects DLL linkage unconditionally. The WASM stage normalizes only the incompatible declarations. Legacy C definitions still emit non-prototype warnings under Clang.

## 6. Traces

- `build/port-codec-probe/sources.json` contains the exact revision and staged source hashes.
- `tools/test-port-codec.mjs` rebuilds and exercises both platforms.

## 7. Verdict

pass — the sourced codec executes in the browser with identical fixture output. Full FileIO and engine bring-up stay open.
