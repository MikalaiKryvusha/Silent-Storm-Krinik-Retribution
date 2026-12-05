#pragma once

#include <webgpu/webgpu_cpp.h>

#include <optional>
#include <span>

#include "tactical_pathfinding.h"

// Draws the temporary board and maps CSS-relative pointer positions to map cells.
// [TESTED: 2026-12-06 · projected picking and movement at DPR 1 and 2 · testcases/reports/2026-12-06_angled_tactical_scene.md]
class GridRenderer {
 public:
  void initialize(const wgpu::Device& device, wgpu::TextureFormat format);
  [[nodiscard]] const kr::TacticalGrid& map() const;
  [[nodiscard]] std::optional<kr::GridCell> hitTest(int width, int height, int x, int y, kr::GridCell unitCell) const;
  void draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, int width, int height,
            std::optional<kr::GridCell> selected, const kr::TacticalUnit& unit, const kr::MovementRange& range,
            std::span<const kr::GridCell> blocked, std::span<const kr::GridCell> lastRoute) const;

 private:
  wgpu::RenderPipeline pipeline_;
  wgpu::Buffer vertices_;
};
