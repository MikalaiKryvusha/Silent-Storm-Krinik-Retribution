# Plan 26 — Verify WebGPU unavailability and fractional DPR on the live browser stand

> **Created:** 2026-12-06 · **Parent:** `plans/14_EPIC_ngfx_webgpu.md` and `plans/03_EPIC_virtual_ui_pixels.md` · **Status:** Verified 2026-12-06 03:52 +03:00 · **Outbound:** [browser capability and DPR evidence](../testcases/reports/2026-12-06_browser_capability.md)

## Goal and acceptance

Verify two accepted requirements on the actual Krinik `build/web` page. The WebGPU epic requires the shell to report why it cannot initialize graphics. The virtual pixel epic names DPR 1, 1.25 and 2 as test points.

- A controlled browser with no WebGPU API and a browser with WebGPU reporting no adapter shall each show a terminal error status with an explicit reason.
- The existing input path shall pass at DPR 1.25 and retain its observed CSS-relative behavior at DPR 1 and 2. Record the canvas backing and CSS dimensions separately. Change DPR in the active page and observe the resize at a fixed CSS viewport.
- The existing native core and browser stand shall remain available. Treat controlled capability failures and physical hardware coverage as separate observations.

## Steps and observation

- [x] Inspect browser startup and Emdawn adapter acquisition. Add controlled unavailable-API and unavailable-adapter cases against the real generated page. Correct the startup handler if the observation shows an unhandled exception or stuck status.
- [x] Extend the existing headed browser matrix to include fractional DPR and compare pointer/tap observations.
- [x] Rebuild and run the complete browser suite. Record status text, errors and backing/CSS measurements and re-run the native core checks.
