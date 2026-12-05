# Plan 21 — Execute the staged FileIO reader and Lua 4.0 in Chromium

> **Created:** 2026-12-06 · **Parent:** `plans/12_EPIC_pal_wasm.md` phase 2 · **Status:** Verified 2026-12-06 02:33 +03:00 · **Outbound:** [Win32 and Chromium parity report](../testcases/reports/2026-12-06_port_wasm.md)

## Goal and acceptance

Achieve the phase 2 gate on independently authored inputs. Use only the package reader and Lua language runtime from the fixed source baseline. Parent anchor: “Выполнить код движка в браузере.”

- The Chromium page shall execute the staged FileIO reader and return the native ID 67, 20 bytes and the native payload digest. Missing and bad-signature cases shall return the same distinct diagnostics in both runtimes.
- The pinned Lua 4.0 VM shall execute one authored expression in Win32 and Chromium, returning 42. A malformed script shall fail in both runtimes with a syntax diagnostic.
- Each run shall identify the staged source commit and hashes. The WebGPU stand shall continue to pass its existing browser tests at DPR 1 and 2.

## Steps and observation

- [x] “Использовать Emscripten, минимальный файловый слой”: build the existing FileIO probe with Emscripten exceptions and put the generated case bytes in the Emscripten filesystem. Drive the cases from Playwright and compare the results with the Win32 CTest criteria.
- [x] “Выход — C++ модуль и Lua в браузерном отчёте с результатом native для сравнения”: inventory the pinned Lua VM source and host API, then add a native and WASM probe for an authored expression and syntax error. Capture both environments in the test report.
- [x] “Выход — C++ модуль и Lua в браузерном отчёте с результатом native для сравнения”: run both parity probes twice, then run `npm run test:native`, `npm run build:web` and the headed `npm run test:browser`. Close only on observed results for both modules.

The risk is widening FileIO to saves or Lua to game scripts before confirming the standalone runtimes. Keep the fixture a byte record and the Lua script a plain expression. Give each run a fresh browser page and filesystem.

## Cases

The FileIO cases from [plan 13](13_DONE_epic12_1_first_pal_module.md#native-observation-set) apply to both targets. Run them with `node tools/test-port-fileio.mjs --wasm`. Run the following Lua cases with `node tools/test-port-lua.mjs`.

| Case | Dimension | Input | Expected in Win32 and Chromium |
|---|---|---|---|
| `lua_expression` | smoke | `kr_probe_result = 6 * 7` | Exit 0 and `Lua 4.0 value=42` |
| `lua_syntax` | syntax failure | `return (` | Exit 3 and `<expression> expected` with the last token `<eof>` |
| `lua_expression_control` | stimulus | `kr_probe_result = 6 * 8` | Exit 0 and `Lua 4.0 value=48` |
