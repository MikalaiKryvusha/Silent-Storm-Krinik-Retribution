#include "actor_view.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "actor-geometry.h"
#include "scene_gpu_resources.h"

namespace kr::web {
namespace {
constexpr unsigned boneCount = 46;
constexpr unsigned paletteSize = boneCount + 1;  // One rigid, unscaled global head-bone placement.
// SPartKey(nID=1793, nPart=0..3), in CGameView::CreateSkin material order.
constexpr std::array<const char*, 7> geometry{"/Geometries/1793", "/Geometries/67329", "/Geometries/132865", "/Geometries/198401",
                                              "/Fritz/face.geom", "/Fritz/glasses-frame.geom", "/Fritz/glasses-lenses.geom"};
constexpr std::array<int, 7> diffuse{1882, 6761, 1884, 1885, 2176, 2198, 2197};

// The terrain and actor share the same camera buffer, projection and depth range.
constexpr char source[] = R"wgsl(
struct Camera { viewProjection: mat4x4f }
struct Pose { rows: array<vec4f,188>, placement: vec4f }
@group(0) @binding(0) var<uniform> camera: Camera;
@group(0) @binding(1) var<uniform> pose: Pose;
@group(0) @binding(2) var diffuse: texture_2d<f32>;
@group(0) @binding(3) var materialSampler: sampler;
struct V { @builtin(position) clip: vec4f, @location(0) world: vec3f, @location(1) uv: vec2f,
           @location(2) worldNormal: vec3f }
@vertex fn vertexMain(@location(0) bind: vec3f, @location(1) uv: vec2f,
                      @location(2) weights: vec4f, @location(3) bones: vec4u, @location(4) normal: vec3f) -> V {
  var skinned = vec3f(0);
  var x = vec3f(0); var y = vec3f(0); var z = vec3f(0);
  let point = vec4f(bind,1);
  for (var k = 0u; k < 4u; k++) {
    let b = bones[k] * 4u;
    skinned += weights[k] * vec3f(dot(pose.rows[b], point), dot(pose.rows[b+1u], point),
                                  dot(pose.rows[b+2u], point));
    x += weights[k] * pose.rows[b].xyz;
    y += weights[k] * pose.rows[b+1u].xyz;
    z += weights[k] * pose.rows[b+2u].xyz;
  }
  let cs = cos(pose.placement.w);
  let sn = sin(pose.placement.w);
  let world = vec3f(cs*skinned.x-sn*skinned.y, sn*skinned.x+cs*skinned.y, skinned.z) + pose.placement.xyz;
  // Inverse transpose of the blended skin transform, up to scale; translation never affects a normal.
  let c0 = cross(y,z);
  let n = vec3f(dot(c0,normal), dot(cross(z,x),normal), dot(cross(x,y),normal)) * sign(dot(x,c0));
  let rotated = vec3f(cs*n.x-sn*n.y, sn*n.x+cs*n.y, n.z);
  return V(camera.viewProjection * vec4f(world,1),world,uv,rotated*inverseSqrt(max(dot(rotated,rotated),1e-20)));
}
@fragment fn fragmentMain(input: V) -> @location(0) vec4f {
  let face = cross(dpdx(input.world), dpdy(input.world));
  let n = select(face, input.worldNormal, dot(input.worldNormal,input.worldNormal)>1e-10);
  let normal = n * inverseSqrt(max(dot(n,n),1e-20));
  let texel = textureSample(diffuse, materialSampler, input.uv);
  if (texel.a < 0.5) { discard; }
  let lighting = 0.4 + 0.6 * abs(dot(normal,normalize(vec3f(-0.4,-0.5,1))));
  return vec4f(texel.rgb * lighting,1);
}
)wgsl";
}

bool ActorView::initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat,
                           const wgpu::Buffer& terrainCamera, std::array<float, 3> spawn, float yawRadians) {
  SquadActor fritz{};
  fritz.name = "Fritz";
  fritz.skeleton = 8;
  fritz.bind = 1793;
  fritz.clip = 687;
  fritz.position = spawn;
  fritz.yaw = yawRadians;
  for (unsigned i = 0; i < geometry.size(); ++i) fritz.parts.push_back({geometry[i], diffuse[i], i >= 4});
  return initializeModel(device, surfaceFormat, terrainCamera, fritz, 685);
}

bool ActorView::initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat,
                           const wgpu::Buffer& terrainCamera, const SquadActor& member) {
  return initializeModel(device, surfaceFormat, terrainCamera, member, 0);
}

bool ActorView::initializeModel(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat,
                                const wgpu::Buffer& terrainCamera, const SquadActor& model, int alternateClip) {
  const auto skeleton = asset("Skeletons", model.skeleton);
  const auto binds = asset("Binds", model.bind);
  if (!decodeActorRig({skeleton.data(), skeleton.size()}, {binds.data(), binds.size()}, rig_) ||
      rig_.inverseBinds.size() != boneCount) return false;
  hasAlternate_ = alternateClip > 0;
  clipIds_ = {model.clip, alternateClip, hasAlternate_ ? 661 : 0};
  transitions_.clear();
  restingClip_ = 0;
  savedProgress_ = model.progress;
  for (unsigned i = 0; i < (hasAlternate_ ? 3u : 1u); ++i) {
    const auto bytes = asset("Animations", clipIds_[i]);
    if (!decodeActorClip({bytes.data(), bytes.size()}, rig_, clips_[i])) return false;
  }
  wgpu::ShaderSourceWGSL code{};
  code.code = source;
  wgpu::ShaderModuleDescriptor module{};
  module.nextInChain = &code;
  auto shader = device.CreateShaderModule(&module);
  std::array<wgpu::VertexAttribute, 5> attributes{};
  const wgpu::VertexFormat formats[] = {wgpu::VertexFormat::Float32x3, wgpu::VertexFormat::Float32x2,
                                        wgpu::VertexFormat::Float32x4, wgpu::VertexFormat::Uint8x4, wgpu::VertexFormat::Float32x3};
  const std::size_t offsets[] = {offsetof(ActorVertex, position), offsetof(ActorVertex, uv),
                                 offsetof(ActorVertex, weights), offsetof(ActorVertex, bones), offsetof(ActorVertex, normal)};
  for (unsigned i = 0; i < attributes.size(); ++i) {
    attributes[i].format = formats[i];
    attributes[i].offset = offsets[i];
    attributes[i].shaderLocation = i;
  }
  wgpu::VertexBufferLayout layout{};
  layout.arrayStride = sizeof(ActorVertex);
  layout.attributeCount = attributes.size();
  layout.attributes = attributes.data();
  wgpu::ColorTargetState target{};
  target.format = surfaceFormat;
  wgpu::FragmentState fragment{};
  fragment.module = shader;
  fragment.entryPoint = "fragmentMain";
  fragment.targetCount = 1;
  fragment.targets = &target;
  wgpu::DepthStencilState depth{};
  depth.format = wgpu::TextureFormat::Depth24Plus;
  depth.depthWriteEnabled = true;
  depth.depthCompare = wgpu::CompareFunction::Less;
  wgpu::RenderPipelineDescriptor descriptor{};
  if (!model.name.empty()) descriptor.label = model.name.c_str();
  descriptor.vertex.module = shader;
  descriptor.vertex.entryPoint = "vertexMain";
  descriptor.vertex.buffers = &layout;
  descriptor.vertex.bufferCount = 1;
  descriptor.fragment = &fragment;
  descriptor.depthStencil = &depth;
  pipeline_ = device.CreateRenderPipeline(&descriptor);

  wgpu::BufferDescriptor uniform{};
  uniform.size = paletteSize * sizeof(ActorMatrix) + 4 * sizeof(float);
  uniform.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
  pose_ = device.CreateBuffer(&uniform);
  const std::array<float, 4> placement{model.position[0], model.position[1], model.position[2], model.yaw};
  device.GetQueue().WriteBuffer(pose_, paletteSize * sizeof(ActorMatrix), placement.data(), sizeof(placement));
  wgpu::SamplerDescriptor sampling{};
  sampling.magFilter = wgpu::FilterMode::Linear;
  sampling.minFilter = wgpu::FilterMode::Linear;
  const auto sampler = device.CreateSampler(&sampling);
  parts_.resize(model.parts.size());
  for (unsigned slot = 0; slot < parts_.size(); ++slot) {
    const auto& material = model.parts[slot];
    const auto bytes = asset(material.path);
    ActorPart mesh;
    if (!decodeActorPart(bytes.data(), bytes.size(), material.rigid ? paletteSize : boneCount, mesh)) return false;
    auto& p = parts_[slot];
    p.vertices = staticBuffer(device, wgpu::BufferUsage::Vertex, mesh.vertices.data(), mesh.vertices.size() * sizeof(ActorVertex));
    p.indices = staticBuffer(device, wgpu::BufferUsage::Index, mesh.indices.data(), mesh.indices.size() * sizeof(std::uint16_t));
    p.indexCount = static_cast<unsigned>(mesh.indices.size());
    std::array<wgpu::BindGroupEntry, 4> entries{};
    for (unsigned i = 0; i < entries.size(); ++i) entries[i].binding = i;
    entries[0].buffer = terrainCamera;
    entries[0].size = 64;
    entries[1].buffer = pose_;
    entries[1].size = uniform.size;
    entries[2].textureView = loadDiffuse(device, material.diffuse);
    if (!entries[2].textureView) return false;
    entries[3].sampler = sampler;
    wgpu::BindGroupDescriptor bind{};
    bind.layout = pipeline_.GetBindGroupLayout(0);
    bind.entries = entries.data();
    bind.entryCount = entries.size();
    p.bindings = device.CreateBindGroup(&bind);
  }
  lastClip_ = -1;
  return true;
}

unsigned ActorView::triangles() const {
  unsigned count = 0;
  for (const auto& part : parts_) count += part.indexCount / 3;
  return count;
}

void ActorView::settle(double nowMs) {
  while (!transitions_.empty() && transitions_.front().endMs <= nowMs) {
    restingClip_ = transitions_.front().index == 1 ? 1 : 0;
    transitions_.pop_front();
  }
}

void ActorView::queueStance(bool crouch, double nowMs, float initialProgress) {
  if (!hasAlternate_) return;
  settle(nowMs);
  const int index = crouch ? 1 : 2;
  const auto& clip = clips_[index];
  const double duration = 1000.0 * clip.length / clip.framesPerSecond;
  const double start = transitions_.empty() ? nowMs - duration * std::clamp(initialProgress, 0.0F, 1.0F) : transitions_.back().endMs;
  transitions_.push_back({index, start, start + duration});
}

bool ActorView::draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, double nowMs) {
  settle(nowMs);
  if (transitions_.empty()) return drawAt(queue, pass, restingClip_, restingClip_ == 1 ? 1.0F : savedProgress_);
  const auto& active = transitions_.front();
  return drawAt(queue, pass, active.index, static_cast<float>(std::clamp((nowMs - active.startMs) / (active.endMs - active.startMs), 0.0, 1.0)));
}

bool ActorView::drawSavedPose(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass) {
  return drawAt(queue, pass, 0, savedProgress_);
}

bool ActorView::drawAt(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, int index, float progress) {
  const auto& clip = clips_[index];
  if (index != lastClip_ || progress != lastProgress_) {
    std::vector<ActorMatrix> palette;
    ActorMatrix head;
    if (!sampleActorPalette(rig_, clip, progress, palette, &head) || palette.size() != boneCount) return false;
    palette.push_back(head);
    queue.WriteBuffer(pose_, 0, palette.data(), palette.size() * sizeof(ActorMatrix));
    lastClip_ = index;
    lastProgress_ = progress;
  }
  pass.SetPipeline(pipeline_);
  for (const auto& part : parts_) {
    pass.SetBindGroup(0, part.bindings);
    pass.SetVertexBuffer(0, part.vertices);
    pass.SetIndexBuffer(part.indices, wgpu::IndexFormat::Uint16);
    pass.DrawIndexed(part.indexCount);
  }
  return true;
}
}  // namespace kr::web
