#pragma once

#include <webgpu/webgpu_cpp.h>

namespace kr::web {

class TerrainView {
 public:
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat);
  void resize(const wgpu::Device& device, unsigned width, unsigned height);
  wgpu::TextureView depth() const { return depth_; }
  void draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height) const;
  void rotate(float radians);
  void zoom(float delta);

 private:
  wgpu::RenderPipeline pipeline_;
  wgpu::BindGroup binding_;
  wgpu::Buffer vertices_, indices_, camera_;
  wgpu::TextureView depth_;
  unsigned indexCount_ = 0;
  float centerX_ = 0, centerY_ = 0, centerZ_ = 0, radius_ = 1;
  float angle_ = -0.65F, zoom_ = 1;
};

}  // namespace kr::web
