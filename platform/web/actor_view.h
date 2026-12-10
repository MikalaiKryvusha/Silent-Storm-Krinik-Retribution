#pragma once

#include <array>
#include <deque>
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
  void queueStance(bool crouch, double nowMs, float initialProgress = 0);
  bool draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, double nowMs);
  int activeClip() const { return lastClip_ >= 0 ? clipIds_[lastClip_] : 0; }
  float activeProgress() const { return lastProgress_; }
  unsigned triangles() const;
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
  std::array<ActorClip, 3> clips_;
  std::array<int, 3> clipIds_{};
  struct Transition {
    int index;
    double startMs, endMs;
  };
  std::deque<Transition> transitions_;
  int restingClip_ = 0;
  void settle(double nowMs);
  wgpu::RenderPipeline pipeline_;
  wgpu::Buffer pose_;
  int lastClip_ = -1;
  float lastProgress_ = -1;
  float savedProgress_ = 0;
  bool hasAlternate_ = false;
};
}  // namespace kr::web
