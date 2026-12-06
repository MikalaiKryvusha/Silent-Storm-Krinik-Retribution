# Clang checks for the verified C++ adapters

## 1. Work

Run the new [plan 25](../../plans/25_DONE_cpp_adapter_lint.md) tool on the authored adapter sources and observe both failure controls.

## 2. Contour

Windows local checkout, Clang 23.1.6, Emscripten 7.0.0. `npm run lint` uses the Emscripten target, sysroot and installed Emdawn include paths printed by `em++ --cflags`, then adds the adapter's C++ standard and staged header directories. Clang-format checks nine authored files. Clang-tidy analyzes five translation units. Staged upstream headers are inputs to compilation and the selected treatment of formatting applies to the authored adapters.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 03:35 +03:00 | `npm run lint` before wiring the entry point | Exit 1, npm reported the missing script. |
| 2026-12-06 03:37 +03:00 | `npm run lint` before selective formatting | Exit 1 with `-Wclang-format-violations`. |
| 2026-12-06 03:38 +03:00 | `npm run lint` in `build/lint-control-a1826ac8` | Formatting passed. Clang-tidy returned exit 1 for `bugprone-use-after-move` from the intentionally incorrect, formatted control. |
| 2026-12-06 03:40 +03:00 | `npm run lint` in the project | Exit 0. Nine formatted files and five translation units checked. Independent before/after hashes of the nine files were identical. |
| 2026-12-06 03:39 +03:00 | `npm run test:native`, `npm run build:web`, `$env:KR_BROWSER_HEADED='1'; npm run test:browser` | Native core and build passed. Browser C1–C10 and K1 passed at DPR 1 and 2. |
| 2026-12-06 03:39 +03:00 | `node tools/test-port-fileio.mjs --wasm`, `node tools/test-port-lua.mjs`, `node tools/test-ngfx-wasm.mjs` | Four parity cases for FileIO and three for Lua matched across Win32 and Chromium. NGfx passed all 30 headed Chromium cases. |

## 4. Checks

Hygiene: compared the source diff and kept the formatting edit to `port/ngfx-probe/ngfx-contract.h` and `port/ngfx-probe/probe.cpp`. Retained existing browser macro formatting and staged Git blob revisions. The formatter runs in check mode. Clang-tidy enables the core analyzer, suspicious-semicolon and use-after-move diagnostics, and escalates the selected diagnostics to errors.

Functional run: invoked `npm run lint` through the package entry point, read each verified scope and its normal exit status, then observed distinct red runs for formatting and for use after move. The native and browser commands exercised the same existing feature paths after formatter changes.

## 5. Found

The Emscripten build reports two existing `$` identifier-extension warnings in the inline status macro. The web build and browser run completed. The standalone linter run did not emit these warnings.

## 6. Traces

- `tools/lint-adapters.mjs` and the repository Clang configuration files define the checks.
- `build/lint-control-a1826ac8/` contains the isolated negative example.
- Staged header receipts are generated under `build/port-fileio-probe/` and `build/port-lua-probe/`.

## 7. Verdict

Pass for the nine authored C++ files and both CLI failure controls.
