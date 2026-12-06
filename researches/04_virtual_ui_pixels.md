# Research 04 — Virtual UI pixels and render resolution

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` · **Status:** Layout comparison verified 2026-12-06 03:33 +03:00 · **Outbound:** `plans/03_EPIC_virtual_ui_pixels.md`

## Owner requirement

Verbatim messages from 2026-12-06 00:12 +03:00, preserved in `79f0743`.

> очень важно отвязаить игру от физических пикселей - так раньше часто делали, и перевести на современные "виртуальные" пиксели. Это очен важно для того, чтобы при любом выставленном разрешении игры UI элементы корректно масштабировались

> это отдельный эпик

This gives an implementation boundary to `GOAL.md`'s existing resolution, aspect ratio and touch requirements. The browser remains the main platform and the C++ simulation remains platform independent.

## What established implementations do

- Unity's Scale With Screen Size expresses positions and sizes against a reference resolution. Its screen matching policies account for aspect-ratio changes while preserving uniform scaling. [Unity Canvas Scaler](https://docs.unity.cn/6000.0/Documentation/Manual/script-CanvasScaler.html#details)
- Godot separates scaling the canvas items from rendering into a base-size viewport and enlarging that image. Canvas-item scaling permits UI to be rasterized at output resolution. Its aspect policies separately decide when to preserve, expand or stretch content. [Godot Multiple Resolutions](https://docs.godotengine.org/en/stable/tutorials/rendering/multiple_resolutions.html#stretch-settings)
- Browsers have CSS display sizes and raster buffer sizes. DPR links their density and browser zoom can change it. Canvas configuration should also respect device texture limits. [MDN DPR](https://developer.mozilla.org/en-US/docs/Web/API/Window/devicePixelRatio#examples) · [WebGPU canvas resizing](https://webgpufundamentals.org/webgpu/lessons/webgpu-resizing-the-canvas.html)

## Local evidence

- `platform/web/main.cpp` reads CSS dimensions and sets the input viewport in those units. It configures the WebGPU surface with rounded CSS dimensions times DPR. The same center response across both DPRs and after resize is observed in [the browser report](../testcases/reports/2026-12-06_browser_dpr.md).
- `web/index.html` contains a DOM status HUD with CSS sizes and safe-area insets. It has no interactive game controls or in-game resolution setting. `core/kr_core.h` stores the prototype pointer state and has no screen layout model.
- The local `Silent-Storm-Reconstruction/Main/UIWindow.cpp:257–273` already has `CWindow::VirtualToScreen` for points and rectangles. It divides viewport width by 1024 and height by 768 independently. `Main/iCommonUI.cpp:739–750` combines this conversion with a separate dimension calculation for a 3D portrait. These call sites are evidence for the migration inventory, including old aspect-sensitive behavior.
- The [upstream review](01_source_and_toolchain_recon.md#upstream-review-2026-12-06) identifies two commits already available in the local Reconstruction tree for fractional UI geometry and resolution-independent dialog pagination.

## Implications

- Track game coordinates, virtual UI coordinates, CSS viewport coordinates and raster sizes by their separate units. Draw and hit-test a control through the same transform and its inverse. Avoid applying DPR twice or using raster dimensions for layout.
- Treat DPR, selected scene render resolution and available UI area as separate test axes. At fixed viewport and UI scale, changing raster resolution should preserve geometry and input. When viewport aspect changes, apply a layout policy while retaining a uniform scale for text, icons and target shapes.
- Compare a reference UI with anchors and a responsive layout on wide and portrait fixtures before setting an application-wide policy. Keep chosen reference dimensions and portrait behavior open until the comparison is visible. Inspect existing virtual-coordinate call sites before choosing migration work.

## Resize, draw and reverse-input inventory

| Boundary | Unit and owner | Conversion or reverse path |
|---|---|---|
| `web/index.html:9–25` | CSS box from HTML/CSS | Canvas fills its viewport. The DOM HUD uses CSS lengths and safe-area insets. |
| `platform/web/main.cpp:52–56,100–121,124–147` | CSS dimensions at the WebGPU adapter, physical raster at the surface | Read the CSS canvas size, feed rounded width/height to `kr::setViewport`, and set the backing extent to `round(css × DPR)`. The viewport and backing extent are read again in the browser loop. |
| `platform/web/main.cpp:150–200`, `core/kr_core.cpp:15–25` | Canvas-relative CSS input | Emscripten mouse/touch `targetX` and `targetY` are used without multiplying by DPR. Core clamps them to rounded CSS bounds. The single-touch tap compares its saved CSS viewport against the release viewport. |
| `platform/web/grid_renderer.cpp:69–95,160–192` | Cell coordinates and CSS projection | Rendering and hit testing use the same grid projection in CSS units. Emission normalizes the drawn positions to clip coordinates. Hit testing resolves projected geometry back to a map cell. |
| Reconstruction `Main/Cursor.cpp:157–179`, `Main/UIInterface.cpp:521–546,604–618` | Desktop pixels, client pixels and integer 1024×768 virtual root | Win32 maps desktop position to client bounds. UI input computes `int(x / viewW × 1024)` and `int(y / viewH × 768)` before the click and hover tests. |
| Reconstruction `Main/UIWindow.cpp:191–255,259–273` | Virtual-local, virtual-root and fractional raster | Layout-to-root translation walks the parents and applies clipping. `CWindow::ScreenToClient` subtracts the virtual window origin. `VirtualToScreen` multiplies each axis by its own viewport-to-reference ratio. |
| Reconstruction `Main/iCommonUI.cpp:728–790` | Virtual portrait bounds and raster viewport | The unobscured virtual origin determines placement. Parent clipping defines the normalized viewport used for the 3D draw. |

The native entries above are observations of the pinned source. The headed browser regression supplies live evidence for CSS canvas sizing and browser pointer handling. The Emscripten implementation in the installed SDK takes DOM client coordinates minus the target rectangle origin (`src/lib/libhtml5.js:498–500,1753–1754`). This is one layer earlier than the Krinik hit-test projection.

## Authored comparison

`node tools/test-virtual-layout.mjs` measures the same controls in a fitted 960×540 reference and a CSS-anchored layout. At 1260×540 the fitted layout leaves 150 CSS pixels on each side. At 390×844 the fixed frame is 390×219.375 and the confirm target is 19.5 CSS pixels high. Anchors use the full viewport and keep the target at 48 CSS pixels. Both have measured unobstructed control bounds in the three views. Changing backing scale or browser DPR preserves the control bounds.

Headless Chromium sometimes adjusts a touch aimed immediately outside the visible button to that nearby target, while the tested mouse coordinate remains outside. The comparison records near-edge touches separately from empty-area misses. Phase 2 needs to decide how the product maps and verifies input near edges. The fixture samples `devicePixelRatio` before each frame's resize check and reallocates the backing buffer only when density or an explicit scale changes. [Comparison report](../testcases/reports/2026-12-06_virtual_layout_comparison.md)

## 4K asset audit, December 6

The original Jan03 UIInterface.cpp:310 creates a 1024 by 768 root. UIWindow.cpp:212-227 maps X and Y independently. In the pinned Nival Complete/game.db, all 628 UITextures rows have a positive R_1024x768 reference; none have a positive reference in the 800x600, 1280x960 or 1600x1200 columns. The MMP headers of Command Pose Crouch (2097) and Command Attack Grenade (2099) are 48 by 48. Inventory Background (3959) is 512 by 1024. Fonts are stored with a texture ID and per-character atlas bounds, advances and kerning. 3D portraits have their own viewport. This checks stored data and source, not a physical 4K TV. The owner raised the choice of porting or redrawing and at 11:57 +03:00 accepted the direction: keep the original look and behaviour, make layout and text anew, redraw graphics selectively, start with the Entrance bottom combat panel. [Decisions D1–D4](14_owner_ui_direction.md)
