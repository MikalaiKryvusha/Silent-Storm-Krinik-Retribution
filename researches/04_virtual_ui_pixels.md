# Research 04 — Virtual UI pixels and render resolution

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` · **Status:** Initial research recorded 2026-12-06 00:14 +03:00 · **Outbound:** `plans/03_EPIC_virtual_ui_pixels.md`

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
