# Bug 08 — Missing WebGPU API leaves the browser on the loading status

**Status:** ✅ DONE on the Krinik browser page · **Severity:** S2 · **Version/build:** `d393397`, Emscripten 7.0.0, installed EmdawnWebGPU and headed Chromium · **When/context:** 2026-12-06 03:45 +03:00, plan 26 browser cases

## Goal and acceptance

When `navigator.gpu` is unavailable, the generated browser page shall show `WebGPU API is unavailable`. When `requestAdapter` returns no adapter, it shall show `No WebGPU adapter is available`. Both shall finish in the rendered error state without a page exception. A supported browser shall retain the existing WebGPU, input and resize behavior.

## Symptom and reproduction

Run the `missing-api` case of `npm run test:browser` against the generated page with `navigator.gpu` set to undefined before page startup. The old page remained at `Requesting WebGPU…`. Chromium reported `Cannot read properties of undefined (reading 'requestAdapter')`. The wait for the error state timed out.

## Root cause and fix plan

`platform/web/main.cpp` sets the loading state and calls `instance.RequestAdapter`. The Emdawn SDK bridge in `webgpu/src/library_webgpu.js:2077` calls `navigator.gpu.requestAdapter` directly. The exception leaves the asynchronous C++ adapter callback with no result. Check presence of the request method before entering the SDK, and keep normal adapter diagnostics in `onAdapter`.

- [x] Observe missing API and missing adapter with explicit terminal status and no page exceptions.
- [x] Rebuild and observe supported startup and input at all three DPRs.

TWINS-MECH: a native-to-browser graphics request can enter a bridge whose browser object is absent before the success or failure callback can execute.

TWINS: searched `RequestAdapter|requestAdapter|navigator.gpu` across `platform/`, `port/`, `web/` and `tests/`. The standalone NGfx probe had the same unguarded call and now uses the shared capability check. The authored JS reference checks the optional browser API directly. [Plan 27](../plans/27_DONE_webgpu_preflight_for_ngfx_probe.md)

## Decisions made without the owner

- `[AI]` Distinct error text for absent API, unavailable adapter and a rejected adapter request. The status UI uses the existing error rendering.

## ✅ STATUS: DONE (2026-12-06 03:52 +03:00)

Hygiene: web and native builds succeeded and Clang lint passed.

Functional run: the generated browser page displayed both expected unavailable messages without page errors. Supported startup and browser input ran unchanged at DPR 1, 1.25 and 2. [Run receipt](../testcases/reports/2026-12-06_browser_capability.md)
