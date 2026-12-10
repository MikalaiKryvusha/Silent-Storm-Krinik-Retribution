#pragma once
#include "../../port/scene-script/intro-campaign.h"

#include <webgpu/webgpu_cpp.h>
#include <map>
#include <string>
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
  bool initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat, const std::shared_ptr<IntroCampaign>& campaign);
  void resize(const wgpu::Device& device, unsigned width, unsigned height);
  wgpu::TextureView depth() const { return depth_; }
  void draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height);
  void moveCamera(CameraMotion motion, float elapsedMs = 0);
  MissionCamera inspectionCamera() const;
  bool perspectiveView() const { return missionCamera_; }
  unsigned variant() const { return variant_; }
  float overviewZoom() const { return zoom_; }
  bool setInspectionCamera(const MissionCamera& pose);
  bool frameTarget(const std::string& name);
  std::map<std::string, std::array<float, 3>> inspectionTargets() const;
  const std::map<int, MissionCamera>& cameraPresets() const { return cameraPresets_; }
  const std::map<std::string, unsigned>& actorTriangles() const { return actorTriangles_; }
  bool pendingIntroSequence() const;
  int introSequenceRequest() const;
  bool queueIntroInterfaceEvent(int request);
#ifdef KR_REFERENCE_ACTOR
  int actorClip() const { return actor_.activeClip(); }
  float actorProgress() const { return actor_.activeProgress(); }
  void focusActor() {
    inspectionHold_ = false;
    focused_ = !focused_;
    overviewOffset_ = {};
    missionCamera_ = false;
  }
  void toggleMissionCamera() {
    inspectionHold_ = false;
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
  unsigned variant_ = 0;
  float centerX_ = 0, centerY_ = 0, centerZ_ = 0, radius_ = 1;
  float angle_ = -0.65F, zoom_ = 1;
  float overviewPitch_ = -0.78539816F;
  MissionCamera savedCamera_{};
  std::map<int, MissionCamera> cameraPresets_;
  std::map<std::string, std::array<float, 3>> actorTargets_;
  std::map<std::string, unsigned> actorTriangles_;
  std::array<float, 3> terrainCenter_{};
  CameraLimits cameraLimits_{};
  std::array<float, 2> overviewOffset_{};
  bool missionCamera_ = false;
  bool inspectionHold_ = false;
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
#endif
};

}  // namespace kr::web
