# Plan 13 — Stage the first engine module behind a PAL boundary

> **Created:** 2026-12-06 · **Parent:** `plans/12_EPIC_pal_wasm.md` phase 1 · **Status:** Native phase verified at 2026-12-06 02:12 +03:00 · **Outbound:** [staging and native reading report](../testcases/reports/2026-12-06_port_fileio.md)

## Goal and acceptance

Prepare the first actual upstream module for native and browser builds while exposing the smallest platform dependency. Parent anchor: “Выделить границу PAL и подготовить первый модуль.”

- Stage from the accepted source SHA into an ignored build directory. Two runs against unchanged inputs shall produce identical normalized reports and hashes. The report shall list original files, author-created adapters and every applied rule.
- The first existing `FileIO` read seam shall build and read one authored compatible package natively, or its build probe shall name the concrete remaining dependency by source line and compiler output. If a smaller C toolchain probe is needed, use the pinned codec as a separate mechanical check, then return to `FileIO`.
- Check the module on a valid input, missing package and malformed header. Observe load success with record ID, length and digest and distinct diagnostic errors.

## Steps and observation

- [x] Read `FileIO/FilesPackage.cpp`, `FileIO/Streams.cpp`, `FileIO/BasicChunk1.cpp` and their reachable headers from the selected baseline. List required filesystem calls, integer widths, serialization and headers in a module input inventory. Compare with the Android staging rules. [FileIO read seam](../researches/10_port_compatibility.md#fileio-read-seam)
- [x] Create an opt-in staging command and build target. Quote the accepted SHA and make the generator report each rule. Keep staged source and test outputs in ignored build directories. Run preparation twice and compare file hashes.
- [x] Wire a single authored `.res` fixture to the same reader under native CTest. Check the valid record plus missing and malformed inputs. Record the compile/link/runtime receipts, any blocked dependency and the precise seam for the next WASM plan.

The phase closes after the native read succeeds on the fixture. A failed build probe records the blocking dependency and leaves the phase open. Capability selection for threads, audio and storage follows the module that needs each service. [Evidence baseline](../researches/08_engine_port_phase_baseline.md)

### Native observation set

| Case | Dimension | Input | Expected |
|---|---|---|---|
| `fileio_record` | smoke | The source-built, authored `.res` from the compatibility note | Exit 0. ID 67. Payload 20 bytes and SHA-256 `bb6a02afe8caddb5fdd61be04b094c28ebd066644cca66accf98d440b55fab45`. |
| `fileio_missing` | missing file | Absent package path | Exit 2 with `package missing`. |
| `fileio_bad_signature` | invalid header | Authored fixture with a changed signature byte | Exit 3 with `invalid package`. |
| `fileio_payload_control` | stimulus | Authored fixture with the first payload byte changed | Exit 0. ID 67. Payload `JRINIK-PORT-PROBE-V1` and its SHA-256. |

## First staging receipt

Direct Emscripten syntax check of `FileIO/FilesPackage.cpp` reached `FileIO/StdAfx.h:14` and failed on the MSVC-only `vcruntime_typeinfo.h`. The separate C codec probe established equal native and browser output. [Codec report](../testcases/reports/2026-12-06_port_codec.md)

`node tools/test-port-fileio.mjs` stages the five upstream translation units from `37357c5bdd414737d0b6f7825fb3d09d4e32a42b` and uses the existing stdio stream, package reader and index deserializer. Win32 CTest observed all four cases. Browser bring-up will build the same reader with Emscripten exceptions enabled and supply the authored fixture through its virtual filesystem. [Phase 2 plan](21_epic12_2_wasm_bringup.md)
