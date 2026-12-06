# Plan 25 — Lint the verified C++ adapters

> **Created:** 2026-12-06 · **Parent:** `STATUS.md` autonomous pool · **Status:** Verified 2026-12-06 03:40 +03:00 · **Outbound:** [lint and regression receipt](../testcases/reports/2026-12-06_cpp_adapter_lint.md)

## Goal and acceptance

Achieve a repeatable Clang formatting and analysis check for the authored C++ under `platform/web/` and the three standalone port probes. Use the existing toolchain registry and staged upstream headers for semantic analysis. Keep other source trees outside the formatting operation.

- `npm run lint` shall check formatting and run selected Clang diagnostics on each authored adapter translation unit. It shall exit nonzero for a deliberate format violation and for a representative selected diagnostic.
- The command shall use the Emscripten target, sysroot and package include roots. It shall write any build or staging evidence below `build/` and preserve repository sources during its normal check run.
- Existing CTest, browser, FileIO, Lua and NGfx probes shall retain their observed behavior after any format-only updates.

## Steps and observation

- [x] Confirm the installed Clang versions, Emscripten front-end flags and current adapter boundary.
- [x] Add `.clang-format`, `.clang-tidy` and the package command. Constrain the command to the verified adapter source files. Apply formatter updates to this selected set.
- [x] Observe both negative controls and a green lint run. Run the existing native and browser stages plus the three probes. Record the observed scope, diagnostics and artifact paths.
