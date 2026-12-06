# Browser graphics availability and fractional DPR

## 1. Work

Verify [plan 26](../../plans/26_DONE_browser_capability_and_fractional_dpr.md) against the actual Krinik `build/web` page after the startup correction in [bug 08](../../bugs/08_DONE_missing_webgpu_api_leaves_loading.md).

## 2. Contour

Windows local stage, Emscripten 7.0.0 with installed EmdawnWebGPU, headed Chromium. The unsupported cases use Playwright init scripts before loading the real generated page. The supported cases use the installed GPU and browser-emulated touch at DPR 1, 1.25 and 2.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 03:45 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` before the API guard | Missing API left `Requesting WebGPU…` onscreen, with a JavaScript error reading `requestAdapter`. |
| 2026-12-06 03:46 +03:00 | `npm run build:web` during implementation | The link refused inline JS operators split by C++ formatting. A compatible expression rebuilt successfully. |
| 2026-12-06 03:48 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` with measured DPR | Both capability controls and C1–C10/K1 passed at all three DPRs. |
| 2026-12-06 03:52 +03:00 | `$env:KR_BROWSER_HEADED='1'; npm run test:browser` with the live DPR case after the ordinary DPR-1 cases | Exit 0. No unintended DPR change, and the same CSS point was observed from a real mouse move after each live transition. Independent run matched. |
| 2026-12-06 03:46 +03:00 | `npm run test:native` | Core CTest target passed. |
| 2026-12-06 03:48 +03:00 | `npm run lint` | Scoped adapter checks passed. |
| 2026-12-06 10:26 +03:00 | `npm run build:web` and `$env:KR_BROWSER_HEADED='1'; npm run test:browser` on `a823f8f` | Both commands exited 0. Headed Chromium reproduced both startup controls, C1–C10 and K1 at all three DPRs, and the live DPR transition. |
| 2026-12-06 10:27 +03:00 | `npm run build:web` and `$env:KR_BROWSER_HEADED='1'; npm run test:browser` on `a823f8f` | The verification rerun reproduced the same results. |

## 4. Checks

Hygiene: rebuilt the generated page and kept the library bridge's controlled unavailable result distinct from absent browser capability. Clang lint passed. The inline status macro still has its existing `$` identifier-extension warnings in the Emscripten build.

Functional run: queried the rendered status after simulating missing `navigator.gpu` and a null `requestAdapter` result. Both contexts ended at `data-state=error` and produced no page exceptions. The full supported matrix observed the live WebGPU frame, CSS-normalized input and backing dimensions.

| Case | Status | Observation |
|---|---|---|
| Missing API | pass | `WebGPU API is unavailable` |
| Null adapter | pass | `No WebGPU adapter is available` |
| Supported inputs | pass | C1–C10 and K1 at all three DPRs. C7 observed the same CSS-normalized mouse and touch positions. |
| Active-page density | pass | At fixed CSS 800×600, backing changed from 800×600 to 1000×750 and back. The measured core mouse position stayed 400×300 in CSS units. |
| Fractional portrait | pass | CSS 390×844, backing 487×1055 at measured DPR `1.2499999701976776`. |

## 5. Found

The missing-API path previously produced an uncaught page exception. The corrected guard reaches a rendered terminal status. The fractional test derives backing size from measured DPR. Temporary CDP overrides remain isolated at the end of the DPR-1 context so its ordinary cases keep the requested DPR.

## 6. Traces

- `tests/browser_mvp.mjs` contains the startup controls and the three-DPR matrix.
- `build/browser-input-dpr-1.25.png` and the existing DPR 1 and 2 captures show the supported runs.

## 7. Verdict

Pass for the generated browser page and its listed controlled cases.
