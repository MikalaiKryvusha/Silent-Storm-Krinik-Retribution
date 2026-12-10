#pragma once

#include <string>
#include <vector>
#include <webgpu/webgpu_cpp.h>

namespace kr::web {

class SceneryView {
 public:
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat, const wgpu::Buffer& camera,
                  const std::string& directory);
  void draw(const wgpu::RenderPassEncoder& pass, unsigned visibleFloors) const;

 private:
  struct Batch {
    wgpu::Buffer vertices, indices, instances;
    wgpu::BindGroup material;
    unsigned indexCount, instanceCount, floorFlags;
  };
  wgpu::RenderPipeline pipeline_;
  std::vector<Batch> batches_;
};

}  // namespace kr::web
