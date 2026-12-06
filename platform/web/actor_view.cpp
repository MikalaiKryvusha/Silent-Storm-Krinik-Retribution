#include "actor_view.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "actor-geometry.h"

namespace kr::web {
namespace {
constexpr unsigned boneCount = 46;
constexpr unsigned paletteSize = boneCount + 1;  // One rigid, unscaled global head-bone placement.
// SPartKey(nID=1793, nPart=0..3), in CGameView::CreateSkin material order.
constexpr std::array<const char*, 7> geometry{"/Geometries/1793", "/Geometries/67329", "/Geometries/132865", "/Geometries/198401",
                                              "/Fritz/face.geom", "/Fritz/glasses-frame.geom", "/Fritz/glasses-lenses.geom"};
constexpr std::array<int, 7> diffuse{1882, 6761, 1884, 1885, 2176, 2198, 2197};

std::vector<std::uint8_t> asset(const std::string& path) {
  std::ifstream input(path, std::ios::binary | std::ios::ate);
  const auto size = input.tellg();
  if (size <= 0 || size > 16 * 1024 * 1024) return {};
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
  input.seekg(0);
  if (!input.read(reinterpret_cast<char*>(bytes.data()), size)) return {};
  return bytes;
}

std::vector<std::uint8_t> asset(const char* category, int id) {
  return asset(std::string("/") + category + "/" + std::to_string(id));
}

using Color = std::array<std::uint8_t, 4>;

Color rgb565(unsigned word) {
  const unsigned r = word >> 11;
  const unsigned g = (word >> 5) & 63;
  const unsigned b = word & 31;
  return {static_cast<std::uint8_t>((r << 3) | (r >> 2)), static_cast<std::uint8_t>((g << 2) | (g >> 4)),
          static_cast<std::uint8_t>((b << 3) | (b >> 2)), 255};
}

// NGfx::SPixelDXT1 holds two little-endian RGB565 endpoints and sixteen
// two-bit selectors. Original GTexture.cpp sends these blocks straight to D3D.
// Expand base mip for WebGPU devices without optional BC texture compression.
bool unpackDiffuse(const std::vector<std::uint8_t>& bytes, unsigned& width, unsigned& height, std::vector<Color>& pixels) {
  std::array<std::uint32_t, 6> header;
  if (bytes.size() < sizeof(header)) return false;
  std::memcpy(header.data(), bytes.data(), sizeof(header));
  if (header[0] != 0x00504d4d || header[1] != 1 || !header[5]) return false;
  width = header[3];
  height = header[4];
  if (!width || !height || width > 2048 || height > 2048) return false;
  std::size_t expected = sizeof(header);
  unsigned w = width, h = height;
  for (unsigned level = 0; level < header[5]; ++level) {
    if (w < 4 || h < 4 || w % 4 || h % 4) return false;
    expected += static_cast<std::size_t>(w / 4) * (h / 4) * 8;
    w /= 2;
    h /= 2;
  }
  if (bytes.size() != expected) return false;
  pixels.resize(width * height);
  const auto* block = bytes.data() + sizeof(header);
  for (unsigned y = 0; y < height; y += 4) {
    for (unsigned x = 0; x < width; x += 4, block += 8) {
      const unsigned first = block[0] | (block[1] << 8);
      const unsigned second = block[2] | (block[3] << 8);
      std::array<Color, 4> table{rgb565(first), rgb565(second), {}, {}};
      table[2][3] = 255;
      if (first > second) table[3][3] = 255;
      for (unsigned c = 0; c < 3; ++c) {
        const unsigned a = table[0][c], b = table[1][c];
        table[2][c] = static_cast<std::uint8_t>(first > second ? (2 * a + b) / 3 : (a + b) / 2);
        if (first > second) table[3][c] = static_cast<std::uint8_t>((a + 2 * b) / 3);
      }
      for (unsigned row = 0; row < 4; ++row) {
        const unsigned selectors = block[4 + row];
        for (unsigned col = 0; col < 4; ++col)
          pixels[(y + row) * width + x + col] = table[(selectors >> (2 * col)) & 3];
      }
    }
  }
  return true;
}

wgpu::TextureView loadDiffuse(const wgpu::Device& device, int id) {
  unsigned width, height;
  std::vector<Color> pixels;
  if (!unpackDiffuse(asset("Textures", id), width, height, pixels)) return {};
  wgpu::TextureDescriptor texture{};
  texture.format = wgpu::TextureFormat::RGBA8Unorm;
  texture.usage = wgpu::TextureUsage::CopyDst | wgpu::TextureUsage::TextureBinding;
  texture.size = {width, height, 1};
  wgpu::TexelCopyTextureInfo destination{};
  destination.texture = device.CreateTexture(&texture);
  wgpu::TexelCopyBufferLayout layout{};
  layout.bytesPerRow = width * sizeof(Color);
  device.GetQueue().WriteTexture(&destination, pixels.data(), pixels.size() * sizeof(Color), &layout, &texture.size);
  return destination.texture.CreateView();
}

wgpu::Buffer staticBuffer(const wgpu::Device& device, wgpu::BufferUsage usage, const void* src, std::size_t bytes) {
  wgpu::BufferDescriptor d{};
  d.usage = usage;
  d.mappedAtCreation = true;
  d.size = (bytes + 3) & ~std::size_t{3};
  auto buffer = device.CreateBuffer(&d);
  std::memcpy(buffer.GetMappedRange(), src, bytes);
  buffer.Unmap();
  return buffer;
}

// The terrain and actor share the same camera buffer, projection and depth range.
constexpr char source[] = R"wgsl(
struct Camera { viewProjection: mat4x4f }
struct Pose { rows: array<vec4f,188>, placement: vec4f }
@group(0) @binding(0) var<uniform> camera: Camera;
@group(0) @binding(1) var<uniform> pose: Pose;
@group(0) @binding(2) var diffuse: texture_2d<f32>;
@group(0) @binding(3) var materialSampler: sampler;
struct V { @builtin(position) clip: vec4f, @location(0) world: vec3f, @location(1) uv: vec2f }
@vertex fn vertexMain(@location(0) bind: vec3f, @location(1) uv: vec2f,
                      @location(2) weights: vec4f, @location(3) bones: vec4u) -> V {
  var skinned = vec3f(0);
  let point = vec4f(bind,1);
  for (var k = 0u; k < 4u; k++) {
    let b = bones[k] * 4u;
    skinned += weights[k] * vec3f(dot(pose.rows[b], point), dot(pose.rows[b+1u], point),
                                  dot(pose.rows[b+2u], point));
  }
  let cs = cos(pose.placement.w);
  let sn = sin(pose.placement.w);
  let world = vec3f(cs*skinned.x-sn*skinned.y, sn*skinned.x+cs*skinned.y, skinned.z) + pose.placement.xyz;
  return V(camera.viewProjection * vec4f(world,1),world,uv);
}
@fragment fn fragmentMain(input: V) -> @location(0) vec4f {
  let normal = normalize(cross(dpdx(input.world), dpdy(input.world)));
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
  savedProgress_ = model.progress;
  for (unsigned i = 0; i < (hasAlternate_ ? 2u : 1u); ++i) {
    const auto bytes = asset("Animations", i == 0 ? model.clip : alternateClip);
    if (!decodeActorClip({bytes.data(), bytes.size()}, rig_, clips_[i])) return false;
  }
  wgpu::ShaderSourceWGSL code{};
  code.code = source;
  wgpu::ShaderModuleDescriptor module{};
  module.nextInChain = &code;
  auto shader = device.CreateShaderModule(&module);
  std::array<wgpu::VertexAttribute, 4> attributes{};
  const wgpu::VertexFormat formats[] = {wgpu::VertexFormat::Float32x3, wgpu::VertexFormat::Float32x2,
                                        wgpu::VertexFormat::Float32x4, wgpu::VertexFormat::Uint8x4};
  const std::size_t offsets[] = {offsetof(ActorVertex, position), offsetof(ActorVertex, uv),
                                 offsetof(ActorVertex, weights), offsetof(ActorVertex, bones)};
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

bool ActorView::draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, bool crouching, float clipSeconds) {
  const int index = crouching ? 1 : 0;
  if (crouching && !hasAlternate_) return false;
  const auto& clip = clips_[index];
  if (!std::isfinite(clipSeconds)) return false;
  const float progress = clip.length > 0 ? std::clamp(clipSeconds * clip.framesPerSecond / clip.length, 0.0F, 1.0F) : 0;
  return drawAt(queue, pass, index, progress);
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
