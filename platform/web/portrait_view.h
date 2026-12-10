#pragma once

#include "actor_view.h"
#include "mission-projection.h"

namespace kr::web {

class PortraitView {
 public:
  bool initialize(const wgpu::Instance&, const wgpu::Adapter&, const wgpu::Device&,
                  const MissionCamera&, std::array<unsigned, 2> screen, std::array<unsigned, 2> crop);
  void draw(const wgpu::Device&, const wgpu::Queue&, const wgpu::CommandEncoder&);

 private:
  ActorView actor_;
  wgpu::Surface surface_;
  wgpu::TextureView depth_;
  wgpu::TextureFormat format_ = wgpu::TextureFormat::Undefined;
  unsigned width_ = 0, height_ = 0;
};

}  // namespace kr::web
