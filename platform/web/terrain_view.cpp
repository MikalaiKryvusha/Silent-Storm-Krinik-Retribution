#include "terrain_view.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>
#include <emscripten/emscripten.h>

#include "terrain-mesh.h"
#include "terrain-holes.h"
#include "saved-scene.h"
#include "terrain-layout.h"
#include "terrain_asset.h"
#ifdef KR_ENTRANCE_SCRIPT
#include "scene-script.h"
#endif

namespace kr::web {
namespace {
#ifdef KR_ENTRANCE_SCRIPT
bool startEntrance(EntranceScriptState& scene) {
  std::ifstream script("/script/entrance.lua", std::ios::binary);
  std::ifstream objects("/script/objects.txt");
  if (!script || !objects) return false;
  const std::string source((std::istreambuf_iterator<char>(script)), {});
  SceneScriptObject obj;
  while (objects >> obj.name >> obj.classId >> obj.stage >> obj.maxStage >> obj.hp >> obj.maxHp) scene.objects.push_back(obj);
  std::string error;
  if (!objects.eof() || scene.objects.empty() || !runEntranceStartup(source, scene, error)) {
    std::fprintf(stderr, "Entrance script: %s\n", error.c_str());
    return false;
  }
  const auto platform = scene.variables.find("PlatformPlace");
  const auto store = scene.variables.find("ETStoreState");
  if (platform == scene.variables.end() || store == scene.variables.end()) return false;
  std::printf("[KR] Entrance OnEnterZone: PlatformPlace=%s ETStoreState=%s object stage calls=%d\n",
              platform->second.c_str(), store->second.c_str(), scene.stageCalls);
  return true;
}
#endif
struct Vertex {
  float x, y, z;
  std::array<std::uint8_t, 4> color;
  float u, v;
  std::uint32_t layer;
};

constexpr char source[] = R"wgsl(
@group(0) @binding(0) var<uniform> camera: mat4x4f;
@group(0) @binding(1) var diffuseAtlas: texture_2d_array<f32>;
@group(0) @binding(2) var linearSampler: sampler;
struct V { @builtin(position) clip: vec4f, @location(0) world: vec3f, @location(1) color: vec3f,
           @location(2) uv: vec2f, @location(3) @interpolate(flat) layer: u32 }
@vertex fn vertexMain(@location(0) position: vec3f, @location(1) color: vec4f,
                      @location(2) uv: vec2f, @location(3) layer: u32) -> V {
  return V(camera * vec4f(position, 1), position, color.rgb, uv, layer);
}
@fragment fn fragmentMain(input: V) -> @location(0) vec4f {
  let normal = normalize(cross(dpdx(input.world), dpdy(input.world)));
  let diffuse = 0.40 + 0.60 * abs(dot(normal, normalize(vec3f(-0.4, -0.5, 1))));
  let hasMaterial = input.layer != 0xffffffffu;
  let albedo = textureSample(diffuseAtlas, linearSampler, input.uv, select(0u, input.layer, hasMaterial));
  return vec4f(select(input.color, albedo.rgb, hasMaterial) * diffuse, 1);
}
)wgsl";

wgpu::Buffer upload(const wgpu::Device& device, wgpu::BufferUsage usage, const void* data, std::size_t size) {
  wgpu::BufferDescriptor descriptor{};
  descriptor.usage = usage | wgpu::BufferUsage::CopyDst;
  descriptor.size = size;
  auto buffer = device.CreateBuffer(&descriptor);
  device.GetQueue().WriteBuffer(buffer, 0, data, size);
  return buffer;
}
}

bool TerrainView::initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat, const std::shared_ptr<IntroCampaign>& campaign) {
  // [TESTED: 2026-12-10 · both intro terrains and Entrance in Chromium · testcases/reports/2026-12-10_browser_main_menu.md]
  const auto* launch = campaign ? &campaign->launch : nullptr;
  introTerrain_ = launch != nullptr;
  actorTargets_.clear();
  actorTriangles_.clear();
  const std::string scene = launch ? "/campaign-intro/" + std::to_string(launch->variant) : "/terrain";
#ifdef KR_ENTRANCE_SCRIPT
  if (!introTerrain_ && !startEntrance(scriptState_)) return false;
#endif
  std::ifstream slot(scene + "/mission.sav", std::ios::binary | std::ios::ate);
  const auto length = slot.tellg();
  if (length <= 0 || length > 64 * 1024 * 1024) return false;
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
  slot.seekg(0);
  SavedTerrain saved;
  SavedWorldIndex world;
  if (!slot.read(reinterpret_cast<char*>(bytes.data()), length) ||
      !readSavedTerrain(bytes.data(), bytes.size(), saved, introTerrain_ ? &world : nullptr)) return false;
  if (launch) {
    const auto introVariant = launch->variant;
    if (saved.variant != static_cast<unsigned>(introVariant)) return false;
    std::printf("[KR] Intro world %d: side=%d difficulty=%d hero=%d nationality=%d map=%d scenario=%d zone=%d mission=%d script=%d\n",
                introVariant, launch->side, launch->difficulty, launch->hero, launch->nationality,
                launch->globalMap, launch->scenario, launch->zone, launch->mission, launch->script);
    const bool allied = introVariant == 6102;
    const int groupId = allied ? 123 : 125;
    const auto group = world.unitGroups.find(groupId);
    if (group == world.unitGroups.end()) return false;
    const std::array names = allied ? std::array{"en1", "en2", "en3"} : std::array{"rf1", "rf2", "rf3"};
    for (const char* name : names) {
      const auto member = world.unit(name);
      if (!member || std::find(group->second.begin(), group->second.end(), member) == group->second.end()) return false;
    }
    std::printf("[KR] Intro world %d: group %d has %zu members, %zu named members resolved\n",
                introVariant, groupId, group->second.size(), names.size());
#ifdef KR_ENTRANCE_SCRIPT
    IntroPrelude prelude;
    const auto memberCount = group->second.size();
    const auto player = world.playerUnits.find(2);
    if (!allied && player == world.playerUnits.end()) return false;
    const auto playerCount = allied ? 0 : player->second.size();
    introScript_ = startIntroScript(std::move(world), campaign, prelude);
    if (!pendingIntroSequence() || prelude.memberCount < 0 ||
        static_cast<std::size_t>(prelude.memberCount) != memberCount) return false;
    const auto state = campaignCheckpoint(*campaign);
    std::printf("[KR] Intro world %d: current map=%d scenario=%d difficulty=%d zone=%d passed=%d template=%d\n",
                introVariant, state.map, state.scenario, state.difficulty, state.zone, state.zonePassed, state.mission);
    for (const auto& goal : currentIntroGoals(*campaign)) {
      std::string tasks;
      for (const auto& task : goal.tasks) {
        if (!tasks.empty()) tasks += ",";
        tasks += std::to_string(task.record) + (task.visible ? ":visible" : ":hidden");
      }
      std::printf("[KR] Intro world %d: zone %d goal %d state=%d tasks=%s\n", introVariant, state.zone,
                  goal.record, goal.state, tasks.c_str());
    }
    std::printf("[KR] Intro world %d: local party size=%d hero=%d UnitHero=(%u,%u)\n",
                introVariant, prelude.partySize, prelude.heroPersonage,
                prelude.heroDeployPlace & 255U, (prelude.heroDeployPlace >> 8) & 255U);
    std::printf("[KR] Intro Lua %d: authored prelude resolved %d group members\n", introVariant, prelude.memberCount);
    if (!allied) {
      if (prelude.playerUnitCount < 0 || static_cast<std::size_t>(prelude.playerUnitCount) != playerCount) return false;
      std::printf("[KR] Intro Lua %d: PlayerGetUnits(2) resolved %d units\n", introVariant, prelude.playerUnitCount);
    }
    for (const auto& command : prelude.commands) {
      if (command.kind == IntroUiCommand::floor) {
        std::printf("[KR] Intro Lua %d: queued Floor(%d)\n", introVariant, command.value);
        int minimum, maxExclusive;
        std::ifstream floors(scene + "/floors.txt");
        if (!(floors >> minimum >> maxExclusive) || maxExclusive <= -3) return false;
        minimum = std::max(minimum, -3);
        const int maximum = std::min(maxExclusive - 1, 4);
        if (minimum > maximum) return false;
        const int floor = std::clamp(command.value, minimum, maximum);
        visibleFloors_ = (1U << (floor + 4)) - 1;
        std::printf("[KR] Intro Lua %d: applied floor %d within %d..%d\n", introVariant, floor, minimum, maximum);
      } else {
        std::printf("[KR] Intro Lua %d: queued SetLeaveZoneMode(%d, %d)\n", introVariant, command.value, command.reason);
      }
    }
    std::printf("[KR] Intro Lua %d: startup frozen, sequence request %d pending, skip fade-out %d\n",
                introVariant, prelude.sequenceRequest, prelude.sequenceSkipsFadeOut);
#endif
  }
  variant_ = saved.variant;
  const int width = saved.width, height = saved.height;
  if (width % terrainGroupCells || height % terrainGroupCells) return false;
  const auto& heights = saved.heights;
  const auto& tiles = saved.tiles;
  const auto& colors = saved.average;
  const auto count = heights.size();
  // Only the two rectangular invisible Entrance holes have a verified clipping contract.
  const std::vector<TerrainHole> empty;
  const auto& holes = saved.variant == 3845 ? saved.holes : empty;
  std::printf("[KR] Native save variant %u: %dx%d cells, %zu heights, %zu holes\n", saved.variant, width, height, count, holes.size());
  const unsigned layers = (width / terrainGroupCells) * (height / terrainGroupCells);
  const bool spotGround = introTerrain_ && layers <= 256 && !saved.spots.empty() &&
                          std::all_of(tiles.begin(), tiles.end(), [](auto tile) { return tile == 11; });
  const bool supported = spotGround || (layers <= 256 && std::all_of(tiles.begin(), tiles.end(), [](auto tile) {
                                          return tile == 74 || tile == 76 || tile == 79;
                                        }));
  const std::array<int, 3> ids{1913, 1971, 1716};
  std::array<TerrainTexture, 3> images;
  std::vector<TerrainAtlasView> atlases;
  std::map<int, int> spotMaterials;
  std::map<int, SpotTexture> spotTextures;
  if (spotGround) {
    // Both authored intros use tile 11. Its DXT1 base goes through CSWTexture's checker fallback.
    images[0] = terrainChecker();
    atlases.push_back({10, images[0].width, images[0].height, images[0].rgba.data(), images[0].rgba.size()});
    if (!loadTerrainSpotTextures(scene + "/spots", spotMaterials, spotTextures)) {
      emscripten_log(EM_LOG_ERROR, "[KR] Could not load terrain spot materials for variant %u", saved.variant);
      return false;
    }
  } else if (supported) {
    for (std::size_t i = 0; i < ids.size(); ++i) {
      if (!loadTerrainTexture(ids[i], ids[i] == 1716 ? 1 : 0, images[i])) return false;
      atlases.push_back({ids[i], images[i].width, images[i].height, images[i].rgba.data(), images[i].rgba.size()});
    }
  }
  // WebGPU guarantees at least 256 array layers. Other maps retain their stored average colors.
  wgpu::TextureDescriptor texture{};
  texture.label = spotGround ? "Campaign ground" : "Terrain materials";
  texture.format = wgpu::TextureFormat::RGBA8Unorm;
  texture.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
  texture.size = supported ? wgpu::Extent3D{256, 256, layers} : wgpu::Extent3D{1, 1, 1};
  auto ground = device.CreateTexture(&texture);
  wgpu::TexelCopyTextureInfo destination{};
  destination.texture = ground;
  wgpu::TexelCopyBufferLayout row{};
  row.bytesPerRow = 256 * 4;
  const wgpu::Extent3D oneGroup{256, 256, 1};

  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
  for (int gy = 0; gy < height / terrainGroupCells; ++gy) {
    for (int gx = 0; gx < width / terrainGroupCells; ++gx) {
      TerrainMesh group;
      if (!buildTerrainTopGroup(heights.data(), count, width, height, gx, gy, holes.data(), holes.size(), group)) return false;
      if (group.indices.empty()) continue;
      const auto base = static_cast<std::uint32_t>(vertices.size());
      const auto layer = supported ? static_cast<unsigned>(gy * (width / terrainGroupCells) + gx) : UINT32_MAX;
      if (supported) {
        std::vector<std::uint8_t> baked;
        if (!bakeTerrainGroup(tiles.data(), count, width, height, gx, gy, atlases.data(), atlases.size(), baked)) return false;
        if (spotGround && !bakeTerrainSpots(gx, gy, saved.spots, spotMaterials, spotTextures, baked)) return false;
        destination.origin.z = layer;
        device.GetQueue().WriteTexture(&destination, baked.data(), baked.size(), &row, &oneGroup);
      }
      for (const auto& v : group.vertices) {
        const auto x = gx * terrainGroupCells + static_cast<int>(std::lround(v.u * terrainGroupCells));
        const auto y = gy * terrainGroupCells + static_cast<int>(std::lround(v.v * terrainGroupCells));
        vertices.push_back({v.x, v.y, v.z, colors[y * (width + 1) + x], v.u, v.v, layer});
      }
      for (const auto index : group.indices) indices.push_back(base + index);
    }
  }
  if (indices.empty()) return false;
  if (spotGround) std::printf("[KR] Terrain spots %u: %zu records, %zu materials, %u diffuse layers\n", saved.variant, saved.spots.size(), spotMaterials.size(), layers);
  const auto [low, high] = std::minmax_element(vertices.begin(), vertices.end(), [](const auto& a, const auto& b) { return a.z < b.z; });
  const auto [left, right] = std::minmax_element(vertices.begin(), vertices.end(), [](const auto& a, const auto& b) { return a.x < b.x; });
  const auto [near, far] = std::minmax_element(vertices.begin(), vertices.end(), [](const auto& a, const auto& b) { return a.y < b.y; });
  centerX_ = (left->x + right->x) / 2;
  centerY_ = (near->y + far->y) / 2;
  centerZ_ = (high->z + low->z) / 2;
  terrainCenter_ = {centerX_, centerY_, heights[(height / 2) * (width + 1) + width / 2] / 64.0F};
  radius_ = std::hypot(std::hypot(centerX_, centerY_), (high->z - low->z) / 2);
  vertices_ = upload(device, wgpu::BufferUsage::Vertex, vertices.data(), vertices.size() * sizeof(Vertex));
  indices_ = upload(device, wgpu::BufferUsage::Index, indices.data(), indices.size() * sizeof(indices[0]));
  indexCount_ = static_cast<unsigned>(indices.size());
  wgpu::BufferDescriptor uniform{};
  uniform.label = "Mission view projection";
  uniform.size = 16 * sizeof(float);
  uniform.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
  camera_ = device.CreateBuffer(&uniform);

  wgpu::ShaderSourceWGSL code{};
  code.code = source;
  wgpu::ShaderModuleDescriptor module{};
  module.nextInChain = &code;
  auto shader = device.CreateShaderModule(&module);
  wgpu::VertexAttribute attributes[4]{};
  attributes[0].format = wgpu::VertexFormat::Float32x3;
  attributes[1].format = wgpu::VertexFormat::Unorm8x4;
  attributes[1].shaderLocation = 1;
  attributes[1].offset = offsetof(Vertex, color);
  attributes[2].format = wgpu::VertexFormat::Float32x2;
  attributes[2].shaderLocation = 2;
  attributes[2].offset = offsetof(Vertex, u);
  attributes[3].format = wgpu::VertexFormat::Uint32;
  attributes[3].shaderLocation = 3;
  attributes[3].offset = offsetof(Vertex, layer);
  wgpu::VertexBufferLayout layout{};
  layout.arrayStride = sizeof(Vertex);
  layout.attributes = attributes;
  layout.attributeCount = 4;
  wgpu::ColorTargetState target{};
  target.format = surfaceFormat;
  wgpu::FragmentState fragment{};
  fragment.module = shader;
  fragment.entryPoint = "fragmentMain";
  fragment.targets = &target;
  fragment.targetCount = 1;
  wgpu::DepthStencilState depth{};
  depth.format = wgpu::TextureFormat::Depth24Plus;
  depth.depthWriteEnabled = true;
  depth.depthCompare = wgpu::CompareFunction::Less;
  wgpu::RenderPipelineDescriptor descriptor{};
  descriptor.vertex.module = shader;
  descriptor.vertex.entryPoint = "vertexMain";
  descriptor.vertex.buffers = &layout;
  descriptor.vertex.bufferCount = 1;
  descriptor.fragment = &fragment;
  descriptor.depthStencil = &depth;
  pipeline_ = device.CreateRenderPipeline(&descriptor);
  wgpu::BindGroupEntry entries[3]{};
  entries[0].buffer = camera_;
  entries[0].size = uniform.size;
  wgpu::TextureViewDescriptor view{};
  view.dimension = wgpu::TextureViewDimension::e2DArray;
  entries[1].binding = 1;
  entries[1].textureView = ground.CreateView(&view);
  wgpu::SamplerDescriptor sampling{};
  sampling.magFilter = wgpu::FilterMode::Linear;
  sampling.minFilter = wgpu::FilterMode::Linear;
  entries[2].binding = 2;
  entries[2].sampler = device.CreateSampler(&sampling);
  wgpu::BindGroupDescriptor bind{};
  bind.layout = pipeline_.GetBindGroupLayout(0);
  bind.entryCount = 3;
  bind.entries = entries;
  binding_ = device.CreateBindGroup(&bind);
  std::ifstream cameraFile(scene + "/camera.txt");
  auto& c = savedCamera_;
  if (!(cameraFile >> c.anchor[0] >> c.anchor[1] >> c.anchor[2] >> c.rod >> c.pitch >> c.yaw >> c.roll >>
        c.fov >> c.nearClip >> c.farClip)) return false;
  for (auto& value : c.screenRect)
    if (!(cameraFile >> value)) return false;
  for (auto& value : c.shake)
    if (!(cameraFile >> value)) return false;
  cameraPresets_.clear();
  if (introTerrain_) {
    std::ifstream presets(scene + "/cameras.txt");
    if (!presets) return false;
    for (;;) {
      presets >> std::ws;
      if (presets.eof()) break;
      int id;
      MissionCamera pose = c;
      if (!(presets >> id >> pose.anchor[0] >> pose.anchor[1] >> pose.anchor[2] >> pose.rod >>
            pose.pitch >> pose.yaw >> pose.roll >> pose.fov) ||
          id <= 0 || !cameraPresets_.emplace(id, pose).second)
        return false;
    }
  }
  auto& limits = cameraLimits_;
  limits.zone = {left->x, near->y, right->x, far->y};
  cameraFile >> std::ws;
  if (!cameraFile.eof()) {
    if (!(cameraFile >> limits.minRod >> limits.maxRod >> limits.minPitch >> limits.maxPitch >>
          limits.softMinRod >> limits.softMaxRod >> limits.softMinPitch >> limits.softMaxPitch >>
          limits.scrollAcceleration >> limits.scrollSpeed >> limits.zoomAcceleration >> limits.zoomSpeed >>
          limits.yawSpeed >> limits.yawAcceleration >> limits.pitchSpeed)) return false;
    for (auto& bound : limits.zone)
      if (!(cameraFile >> bound)) return false;
    if (!(limits.minRod > 0 && limits.minRod <= limits.softMinRod && limits.softMinRod < limits.softMaxRod &&
          limits.softMaxRod <= limits.maxRod && limits.minPitch <= limits.softMinPitch &&
          limits.softMinPitch <= limits.softMaxPitch && limits.softMaxPitch <= limits.maxPitch &&
          limits.zone[0] <= limits.zone[2] && limits.zone[1] <= limits.zone[3])) return false;
  }
#ifdef KR_STATIC_SCENERY
  const auto sceneryDirectory = introTerrain_ ? scene.substr(1) + "/scenery" : "scenery";
  if (!scenery_.initialize(device, surfaceFormat, camera_, sceneryDirectory)) {
    emscripten_log(EM_LOG_ERROR, "[KR] Could not load the saved scenery");
    return false;
  }
#endif
  if (introTerrain_) {
    missionCamera_ = true;
    return true;
  }
#ifdef KR_REFERENCE_ACTOR
  float yaw, progress;
  int clip;
  std::ifstream placement("/placement.txt");
  if (!(placement >> spawn_[0] >> spawn_[1] >> spawn_[2] >> yaw >> clip >> progress)) return false;
  std::ifstream rpg("/stance.txt");
  int pose;
  if (!(rpg >> pose >> stance_.currentAP >> stance_.maxAP >> stance_.frozenToMax >> stance_.realTime >>
        stance_.cheatFlags >> stance_.hasCheapPose >> stance_.cheapPoseParameter >> stance_.baseCostPresent >> stance_.baseCostAP)) return false;
  stance_.pose = static_cast<Stance>(pose);
  const auto initial = kr::changeStance(stance_, stance_.pose);
  if (initial.status != StanceStatus::unchanged || (crouching() ? 685 : 687) != clip) return false;
  displayedAP_ = initial.displayedAP;
  if (!actor_.initialize(device, surfaceFormat, camera_, spawn_, yaw)) return false;
  if (crouching()) actor_.queueStance(true, emscripten_get_now(), progress);
  actorTargets_.emplace("unit.Fritz", spawn_);
  actorTriangles_.emplace("Fritz", actor_.triangles());
  if (std::ifstream squadFile("/squad.txt"); squadFile) {
    std::vector<SquadActor> members;
    if (!readSquad(squadFile, members)) return false;
    companions_.resize(members.size());
    for (std::size_t i = 0; i < members.size(); ++i) {
      if (!companions_[i].initialize(device, surfaceFormat, camera_, members[i])) return false;
      actorTargets_.emplace("unit." + members[i].name, members[i].position);
      actorTriangles_.emplace(members[i].name, companions_[i].triangles());
    }
  }
  missionCamera_ = true;
#endif
  return true;
}

void TerrainView::resize(const wgpu::Device& device, unsigned width, unsigned height) {
  wgpu::TextureDescriptor texture{};
  texture.format = wgpu::TextureFormat::Depth24Plus;
  texture.usage = wgpu::TextureUsage::RenderAttachment;
  texture.size = {width, height, 1};
  depth_ = device.CreateTexture(&texture).CreateView();
}

void TerrainView::draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height) {
  const float aspect = static_cast<float>(width) / height;
  float fit = 0.94F * zoom_;
  std::array<float, 3> center{centerX_, centerY_, centerZ_};
#ifdef KR_REFERENCE_ACTOR
  if (focused_) {
    center = spawn_;
    center[2] += 0.85F;
    fit = radius_ * zoom_ / 1.8F;
  }
#endif
  center[0] += overviewOffset_[0];
  center[1] += overviewOffset_[1];
  const float cs = std::cos(angle_), sn = std::sin(angle_);
  const float sx = fit / (radius_ * std::max(aspect, 1.0F));
  const float sy = fit * std::min(aspect, 1.0F) / radius_;
  const float dz = 0.1767767F / radius_;
  const float elevationSin = std::sin(-overviewPitch_), elevationCos = std::cos(overviewPitch_);
  std::array<float, 16> view{cs * sx, -sn * sy * elevationSin, -sn * dz * elevationCos, 0,
                             sn * sx, cs * sy * elevationSin, cs * dz * elevationCos, 0,
                             0, sy * elevationCos, -dz * elevationSin, 0,
                             0, 0, 0.5F, 1};
  for (int i = 0; i < 3; ++i) view[12 + i] -= view[i] * center[0] + view[4 + i] * center[1] + view[8 + i] * center[2];
  if (missionCamera_ && !missionViewProjection(savedCamera_, width, height, view)) return;
  queue.WriteBuffer(camera_, 0, view.data(), sizeof(view));
  pass.SetPipeline(pipeline_);
  pass.SetBindGroup(0, binding_);
  pass.SetVertexBuffer(0, vertices_);
  pass.SetIndexBuffer(indices_, wgpu::IndexFormat::Uint32);
  pass.DrawIndexed(indexCount_);
#ifdef KR_STATIC_SCENERY
  scenery_.draw(pass, visibleFloors_);
#endif
  if (introTerrain_) return;
#ifdef KR_REFERENCE_ACTOR
  actor_.draw(queue, pass, emscripten_get_now());
  for (auto& companion : companions_) companion.drawSavedPose(queue, pass);
#endif
}

#ifdef KR_REFERENCE_ACTOR
void TerrainView::setCrouched(bool crouch) {
  const auto next = crouch ? Stance::crouch : Stance::stand;
  const auto action = kr::changeStance(stance_, next);
  if (action.status != StanceStatus::changed) return;
  displayedAP_ = action.displayedAP;
  actor_.queueStance(crouch, emscripten_get_now());
}

bool TerrainView::canChangeStance() const {
  auto probe = stance_;
  return kr::changeStance(probe, crouching() ? Stance::stand : Stance::crouch).status == StanceStatus::changed;
}
#endif

void TerrainView::moveCamera(CameraMotion motion, float elapsedMs) {
  if (inspectionHold_) {
    // An explicitly placed debug shot must survive idle frames, including inside the soft zoom band.
    if (!motion.strafe && !motion.forward && !motion.yaw && !motion.pitch && !motion.zoom) return;
    inspectionHold_ = false;
  }
  if (missionCamera_) {
    moveMissionCamera(savedCamera_, cameraLimits_, motion, elapsedMs);
    return;
  }
  angle_ += motion.yaw;
  overviewPitch_ = std::clamp(overviewPitch_ + motion.pitch, cameraLimits_.minPitch, cameraLimits_.maxPitch);
  zoom_ = std::clamp(zoom_ * std::exp(-motion.zoom * 0.5F), 0.5F, 4.0F);
  if (!motion.strafe && !motion.forward) return;
  float x = centerX_, y = centerY_;
#ifdef KR_REFERENCE_ACTOR
  if (focused_) {
    x = spawn_[0];
    y = spawn_[1];
  }
#endif
  const float cs = std::cos(angle_), sn = std::sin(angle_);
  overviewOffset_[0] = std::clamp(x + overviewOffset_[0] + (cs * motion.strafe - sn * motion.forward) / zoom_,
                                  cameraLimits_.zone[0], cameraLimits_.zone[2]) -
                       x;
  overviewOffset_[1] = std::clamp(y + overviewOffset_[1] + (sn * motion.strafe + cs * motion.forward) / zoom_,
                                  cameraLimits_.zone[1], cameraLimits_.zone[3]) -
                       y;
}

MissionCamera TerrainView::inspectionCamera() const {
  auto pose = savedCamera_;
  if (missionCamera_) return pose;
  pose.anchor = {centerX_, centerY_, centerZ_};
#ifdef KR_REFERENCE_ACTOR
  if (focused_) {
    pose.anchor = spawn_;
    pose.anchor[2] += 0.85F;
  }
#endif
  pose.anchor[0] += overviewOffset_[0];
  pose.anchor[1] += overviewOffset_[1];
  pose.yaw = angle_;
  pose.pitch = overviewPitch_;
  pose.roll = 0;
  return pose;
}

bool TerrainView::setInspectionCamera(const MissionCamera& pose) {
  if (!std::all_of(pose.anchor.begin(), pose.anchor.end(), [](float v) { return std::isfinite(v); }) ||
      !std::isfinite(pose.rod) || !(pose.rod > 0) || !std::isfinite(pose.yaw) || !std::isfinite(pose.pitch) ||
      !std::isfinite(pose.roll) || !(pose.fov > 0 && pose.fov < 180)) return false;
  std::array<float, 16> projection;
  if (!missionViewProjection(pose, 1024, 768, projection)) return false;
  savedCamera_ = pose;
  missionCamera_ = true;
  inspectionHold_ = true;
  return true;
}

std::map<std::string, std::array<float, 3>> TerrainView::inspectionTargets() const {
  auto targets = actorTargets_;
  targets.emplace("center", terrainCenter_);
#ifdef KR_ENTRANCE_SCRIPT
  if (introScript_) {
    for (const auto& entry : introWorld(*introScript_).waypointPositions)
      targets.emplace("waypoint." + entry.first, entry.second);
  }
#endif
#ifdef KR_REFERENCE_ACTOR
  if (!introTerrain_) targets.emplace("hero", spawn_);
#endif
  return targets;
}

bool TerrainView::frameTarget(const std::string& name) {
  const auto targets = inspectionTargets();
  const auto found = targets.find(name);
  if (found == targets.end()) return false;
  auto pose = savedCamera_;
  pose.anchor = found->second;
  return setInspectionCamera(pose);
}

bool TerrainView::pendingIntroSequence() const {
  return introSequenceRequest() != 0;
}

int TerrainView::introSequenceRequest() const {
#ifdef KR_ENTRANCE_SCRIPT
  return introScript_ ? kr::introSequenceRequest(*introScript_) : 0;
#else
  return 0;
#endif
}

bool TerrainView::queueIntroInterfaceEvent(int request) {
#ifdef KR_ENTRANCE_SCRIPT
  return introScript_ && kr::queueIntroInterfaceEvent(*introScript_, request);
#else
  (void)request;
  return false;
#endif
}
}  // namespace kr::web
