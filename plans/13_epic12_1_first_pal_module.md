# Plan 13 — Stage the first engine module behind a PAL boundary

> **Created:** 2026-12-06 · **Parent:** `plans/12_EPIC_pal_wasm.md` phase 1 · **Status:** Planned after epic 10 baseline · **Outbound:** port staging receipt and native fixture

## Goal and acceptance

Prepare the first actual upstream module for native and browser builds while exposing the smallest platform dependency. Parent anchor: “Выделить границу PAL и подготовить первый модуль.”

- Stage from the accepted source SHA into an ignored build directory. Two runs against unchanged inputs shall produce identical normalized reports and hashes. The report shall list original files, author-created adapters and every applied rule.
- The first existing `FileIO` read seam shall build and read one authored compatible package natively, or its build probe shall name the concrete remaining dependency by source line and compiler output. If a smaller C toolchain probe is needed, use the pinned codec as a separate mechanical check, then return to `FileIO`.
- Check the module on a valid input, missing package and malformed header. Observe load success with record ID, length and digest and distinct diagnostic errors.

## Steps and observation

- [ ] Read `FileIO/FilesPackage.cpp`, `FileIO/Streams.cpp`, `FileIO/BasicChunk1.cpp` and their reachable headers from the selected baseline. List required filesystem calls, integer widths, serialization and headers in a module input inventory. Compare with the Android staging rules.
- [ ] Create an opt-in staging command and build target. Quote the accepted SHA and make the generator report each rule. Keep staged source and test outputs in ignored build directories. Run preparation twice and compare file hashes.
- [ ] Wire a single authored `.res` fixture to the same reader under native CTest. Check the valid record plus missing and malformed inputs. Record the compile/link/runtime receipts, any blocked dependency and the precise seam for the next WASM plan.

The phase closes after the native read succeeds on the fixture. A failed build probe records the blocking dependency and leaves the phase open. Capability selection for threads, audio and storage follows the module that needs each service. [Evidence baseline](../researches/08_engine_port_phase_baseline.md)

## First staging receipt

Direct Emscripten syntax check of `FileIO/FilesPackage.cpp` reached `FileIO/StdAfx.h:14` and failed on the MSVC-only `vcruntime_typeinfo.h`. The separate C codec probe builds and executes the pinned upstream zlib source in Win32 and WASM. `node tools/test-port-codec.mjs` verifies equal output. Next activity is staging the selected FileIO headers and stream adapter for record 67. [Codec report](../testcases/reports/2026-12-06_port_codec.md)
