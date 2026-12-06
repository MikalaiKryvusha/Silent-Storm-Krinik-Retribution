#pragma once

#include <webgpu/webgpu_cpp.h>

namespace kr::web {

// Native terrain material viewed before lighting or terrain blending.
class TerrainMaterial {
 public:
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat);
  void draw(const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height) const;

 private:
  wgpu::RenderPipeline pipeline_;
  wgpu::BindGroup binding_;
  unsigned width_ = 0;
  unsigned height_ = 0;
};

}  // namespace kr::web
