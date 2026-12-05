# Plan 19 — Measure the accepted slice and inventory resource use

> **Created:** 2026-12-06 · **Parent:** `plans/18_EPIC_distribution_and_targets.md` phase 1 · **Status:** Planned after engine slice acceptance · **Outbound:** effect and resource baseline

## Goal and acceptance

Establish observed upload, loading and frame measurements before choosing optimizations. Parent anchor: “Измерить базовый срез и составить реестр ресурсов.”

- For a fixed scene and action trace, record startup resource IDs and bytes, deferred candidates, the used effect/pipeline pairs and named reference frames. A build identifier and manifest hash shall link each measurement to the same input set.
- Measure cold and warm runs in the same specified browser and device. Record time to ready, frame CPU/GPU timings where available, peak memory, requests, bytes and JS/WASM crossing counts or their instrument gaps.
- The baseline shall state the scope of each available Android probe and identify the same common engine modules in its build inputs. Leave device and toolchain gaps traceable to the next verification step.

## Steps and observation

- [ ] Select the accepted scene receipt and pin source, build, input manifest, device, viewport and DPR. Collect browser requests and screenshots from page-scoped Playwright, and attach tool versions to the baseline.
- [ ] Instrument existing run boundaries for cold and warm starts and the replayed scene. Record the first-response and frame metrics before selecting any threshold. List effects and package/texture identities from the actual scene trace.
- [ ] Verify request and cache observations using the accepted manifest. Prepare a control that changes the manifest and detects stale cache data. Record which measurements require Android hardware or an additional API probe.

Future settings and fallback work cites these measurements. Keep FPS and memory targets unset until the baseline demonstrates what the relevant device can sustain. [Emscripten threads](https://emscripten.org/docs/porting/pthreads.html) · [Playwright visual comparisons](https://playwright.dev/docs/test-snapshots)
