#pragma once

#include <array>
#include <webgpu/webgpu_cpp.h>

#include "actor-pose.h"
#include "scene-squad.h"

namespace kr::web {
// Each actor owns its native rig, sampled pose, body materials and rigid attachments.
// The terrain supplies the shared camera and depth buffer.
class ActorView {
 public:
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat,
                  const wgpu::Buffer& terrainCamera, std::array<float, 3> spawn, float yawRadians = 0);
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat,
                  const wgpu::Buffer& terrainCamera, const SquadActor& member);
  bool draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, bool crouching, float clipSeconds);
  bool drawSavedPose(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass);

 private:
  struct Part {
    wgpu::Buffer vertices, indices;
    wgpu::BindGroup bindings;
    unsigned indexCount = 0;
  };
  bool initializeModel(const wgpu::Device&, wgpu::TextureFormat, const wgpu::Buffer&, const SquadActor&, int alternateClip);
  bool drawAt(const wgpu::Queue&, const wgpu::RenderPassEncoder&, int clip, float progress);
  std::vector<Part> parts_;
  ActorRig rig_;
  std::array<ActorClip, 2> clips_;
  wgpu::RenderPipeline pipeline_;
  wgpu::Buffer pose_;
  int lastClip_ = -1;
  float lastProgress_ = -1;
  float savedProgress_ = 0;
  bool hasAlternate_ = false;
};
}  // namespace kr::web
