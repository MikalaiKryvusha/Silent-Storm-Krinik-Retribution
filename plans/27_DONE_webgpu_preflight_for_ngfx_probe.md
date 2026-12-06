# Plan 27 — Share WebGPU capability preflight with the staged NGfx probe

> **Created:** 2026-12-06 · **Parent:** `bugs/08_DONE_missing_webgpu_api_leaves_loading.md` · **Status:** Verified 2026-12-06 03:59 +03:00 · **Outbound:** [common capability and verified probe diagnostics](../testcases/reports/2026-12-06_webgpu_preflight.md)

## Goal and acceptance

Use the browser page's availability check at the other Emdawn adapter-request boundary. A standalone NGfx case running without the browser WebGPU API shall return a clear diagnostic instead of a JavaScript exception. A browser interface with a null adapter shall return the probe's adapter-request diagnostic. The same browser fault controls and regular draw tests shall continue to pass.

- [x] Reproduce the standalone missing-API path using Playwright on the original generated NGfx WASM.
- [x] Share the existing JS availability check between the main browser entry and the NGfx probe. Route the standalone failure through its existing completion protocol.
- [x] Verify missing API, null adapter and all existing NGfx cases. Rebuild and verify the actual browser page, Clang lint and the core guard.
