# Research 03 — Browser wheel and pinch input

> **Created:** 2026-12-05 · **Parent:** `STATUS.md` phase 1 · **Status:** Recon complete 2026-12-05 · **Outbound:** `plans/02_DONE_browser_input.md`

## Question

How should the browser vertical slice capture wheel and two-finger pinch input without assigning unverified camera behavior before a game scene exists?

## Industry and API sources

- The installed Emscripten 7.0.0 header, `D:/work/ai_sandbox/_tools/emsdk/upstream/emscripten/system/include/emscripten/html5.h`, declares `EmscriptenWheelEvent` with `deltaX`, `deltaY`, `deltaZ`, and `deltaMode` (lines 154–160), plus `emscripten_set_wheel_callback` (lines 163–164 and convenience macro at 446). It exposes touch start, end, move, and cancel callbacks (lines 354–369 and 460–463); each `EmscriptenTouchEvent` reports `numTouches` and up to 32 touch points (lines 354–362).
- Emscripten's [HTML5 API reference](https://emscripten.org/docs/api_reference/html5.h.html) documents the wheel callback and says the handler returns true when it consumes the event.
- MDN documents that `WheelEvent.deltaY` is measured in the unit named by `deltaMode`; the values may be pixels, lines, or pages. The adapter must preserve both fields and must not assume pixels: [deltaY](https://developer.mozilla.org/en-US/docs/Web/API/WheelEvent/deltaY) · [deltaMode](https://developer.mozilla.org/en-US/docs/Web/API/WheelEvent/deltaMode).
- The [W3C Pointer Events specification](https://www.w3.org/TR/pointerevents/) defines `touch-action` as the control for browser-provided touch panning and zooming. `web/index.html` already sets `touch-action: none` on the canvas, so the browser leaves those gestures available to the app.

## Local source evidence

- `silent-storm-port/src/platform/sdl_input_bridge.cpp:177–183` converts SDL3 vertical wheel movement to the existing DirectInput Z axis, multiplying by 120 per SDL wheel unit.
- `Silent-Storm-Reconstruction/Main/UIInterface.cpp:547–559` accumulates wheel input, retains fractional remainder, and dispatches whole steps as `EVENT_SCROLL` with a `-0.01` parameter per step. `Silent-Storm-Reconstruction/Main/iCommonUI.cpp:526–535` shows `CScrollWindowBase` applying that event to its vertical value. This proves a scroll path, not a camera-zoom rule.
- A scoped search of `Silent-Storm-Reconstruction/Input`, `Silent-Storm-Reconstruction/Main`, and `silent-storm-port/src/platform` for `pinch`, touch-gesture handlers, and Windows gesture messages found no existing pinch mapping.
- The current browser adapter in `platform/web/main.cpp` handles pointer and touch coordinates; `core/kr_core.h` stores only viewport and pointer state. The browser canvas is still a WebGPU clear-frame prototype, as recorded by `PROJECT_ARCHITECTURE_INTERNAL_MAP.md`.

## Findings and implications

1. Wheel deltas have units; store the latest `deltaY` together with `deltaMode` instead of normalizing from a guessed browser setting.
2. Pinch has no established project mapping. Capture the ratio between consecutive two-finger distances as a separate unitless input value; do not convert it to wheel units or claim it controls a game camera yet.
3. Keep the captured values in the platform-independent core state and expose them as browser evidence attributes, matching the existing pointer-count observation path.
4. Reset the gesture baseline when fewer than two touches remain or the browser cancels the gesture. Ignore zero-distance baselines so the ratio remains finite.

## Limits

The API source and local browser harness establish event capture, not behavior on physical touch hardware. This recon does not set camera sensitivity, zoom limits, or map semantics; those require a rendered scene and acceptance criteria.

## CSS and backing pixel coordinates

- Emscripten 7.0.0 fills `EmscriptenMouseEvent.targetX/Y` and `EmscriptenTouchPoint.targetX/Y` in installed `src/lib/libhtml5.js` using DOM `clientX/Y` minus the target's bounding rectangle. These are CSS-space coordinates. Chromium distinguishes DOM layout and pointer coordinates from physical raster pixels. [Chrome coordinate model](https://developer.chrome.com/docs/web-platform/html-in-canvas/concepts#coordinate-systems)
- The canvas backing resolution scales with `devicePixelRatio`. The input viewport and pointer coordinates share CSS units so the same CSS position gives the same normalized result at different densities. [MDN canvas DPR example](https://developer.mozilla.org/en-US/docs/Web/API/Window/devicePixelRatio#examples)
- In headed Chromium on this machine, Playwright's DPR 1 and 2 contexts reported `1.0000000298023224` and `2.0000000596046448`. The browser harness allows a narrow tolerance for DPR and checks CSS and backing dimensions exactly. [Playwright Browser.newContext](https://playwright.dev/docs/api/class-browser#browser-new-context-option-device-scale-factor)
