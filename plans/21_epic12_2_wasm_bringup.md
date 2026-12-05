# Plan 21 — Execute the staged FileIO reader and Lua 4.0 in Chromium

> **Created:** 2026-12-06 · **Parent:** `plans/12_EPIC_pal_wasm.md` phase 2 · **Status:** Planned after native FileIO verification · **Outbound:** Win32 and Chromium parity report

## Goal and acceptance

Achieve the phase 2 gate on independently authored inputs. Use only the package reader and Lua language runtime from the fixed source baseline. Parent anchor: “Выполнить код движка в браузере.”

- The Chromium page shall execute the staged FileIO reader and return the native ID 67, 20 bytes and the native payload digest. Missing and bad-signature cases shall return the same distinct diagnostics in both runtimes.
- The pinned Lua 4.0 VM shall execute one authored expression in Win32 and Chromium, returning 42. A malformed script shall fail in both runtimes with a syntax diagnostic.
- Each run shall identify the staged source commit and hashes. The WebGPU stand shall continue to pass its existing browser tests at DPR 1 and 2.

## Steps and observation

- [ ] “Использовать Emscripten, минимальный файловый слой”: build the existing FileIO probe with Emscripten exceptions and put the generated case bytes in the Emscripten filesystem. Drive the cases from Playwright and compare the results with the Win32 CTest criteria.
- [ ] “Выход — C++ модуль и Lua в браузерном отчёте с результатом native для сравнения”: inventory the pinned Lua VM source and host API, then add a native and WASM probe for an authored expression and syntax error. Capture both environments in the test report.
- [ ] “Выход — C++ модуль и Lua в браузерном отчёте с результатом native для сравнения”: run both parity probes twice, then run `npm run test:native`, `npm run build:web` and the headed `npm run test:browser`. Close only on observed results for both modules.

The risk is widening FileIO to saves or Lua to game scripts before confirming the standalone runtimes. Keep the fixture a byte record and the Lua script a plain expression. Give each run a fresh browser page and filesystem.
