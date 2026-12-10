#pragma once

#include <webgpu/webgpu_cpp.h>
#include "mission-projection.h"
#ifdef KR_STATIC_SCENERY
#include "scenery_view.h"
#endif
#ifdef KR_ENTRANCE_SCRIPT
#include "scene-script.h"
#endif
#ifdef KR_REFERENCE_ACTOR
#include "actor_view.h"
#include "stance.h"
#endif

namespace kr::web {

class TerrainView {
 public:
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat, int introVariant, int introScript);
  void resize(const wgpu::Device& device, unsigned width, unsigned height);
  wgpu::TextureView depth() const { return depth_; }
  void draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height);
  void rotate(float radians);
  void zoom(float delta);
  bool pendingIntroSequence() const;
  int introSequenceRequest() const;
  bool queueIntroInterfaceEvent(int request);
#ifdef KR_REFERENCE_ACTOR
  void focusActor() {
    focused_ = !focused_;
    missionCamera_ = false;
  }
  void toggleMissionCamera() {
    missionCamera_ = !missionCamera_;
    focused_ = false;
  }
  bool missionCamera() const { return missionCamera_; }
  void setCrouched(bool crouch);
  bool focused() const { return focused_; }
  bool crouching() const { return stance_.pose == Stance::crouch; }
  int actionPoints() const { return displayedAP_; }
  bool realTime() const { return stance_.realTime; }
  bool canChangeStance() const;
#endif

 private:
  wgpu::RenderPipeline pipeline_;
  wgpu::BindGroup binding_;
  wgpu::Buffer vertices_, indices_, camera_;
  wgpu::TextureView depth_;
  unsigned indexCount_ = 0;
  float centerX_ = 0, centerY_ = 0, centerZ_ = 0, radius_ = 1;
  float angle_ = -0.65F, zoom_ = 1;
  MissionCamera savedCamera_{};
  bool missionCamera_ = false;
  bool introTerrain_ = false;
  unsigned visibleFloors_ = 0xffU;
#ifdef KR_STATIC_SCENERY
  SceneryView scenery_;
#endif
#ifdef KR_ENTRANCE_SCRIPT
  EntranceScriptState scriptState_;
  std::shared_ptr<IntroScriptSession> introScript_;
#endif
#ifdef KR_REFERENCE_ACTOR
  ActorView actor_;
  std::vector<ActorView> companions_;
  std::array<float, 3> spawn_{};
  bool focused_ = false;
  StanceState stance_{};
  int displayedAP_ = 0;
  double clipStart_ = 0;
#endif
};

}  // namespace kr::web
