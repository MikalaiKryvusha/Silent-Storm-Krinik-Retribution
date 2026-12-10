#include "scenery_view.h"

// [TESTED: 2026-12-10 · 224 instances in 11 draws, canvas omission control · testcases/reports/2026-12-10_browser_scenery.md]

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>
#include <utility>

#include "scene_gpu_resources.h"
#include "static-geometry.h"

namespace kr::web {
namespace {

// KRP1 records produced by export-native-props.py are little-endian.
struct SavedInstance {
  std::uint32_t geometry, material, texture, flags;
  std::array<float, 16> worldRows;
};
static_assert(sizeof(SavedInstance) == 80);

struct Instance {
  std::array<std::array<float, 4>, 3> rows;
  std::uint32_t alphaTest;
};

constexpr auto source = R"wgsl(
@group(0) @binding(0) var<uniform> camera: mat4x4f;
@group(0) @binding(1) var diffuse: texture_2d<f32>;
@group(0) @binding(2) var materialSampler: sampler;

struct Projected {
  @builtin(position) clip: vec4f,
  @location(0) world: vec3f,
  @location(1) uv: vec2f,
  @location(2) @interpolate(flat) alphaTest: u32,
}

@vertex fn vertexMain(@location(0) position: vec3f, @location(1) uv: vec2f,
                      @location(2) rowX: vec4f, @location(3) rowY: vec4f, @location(4) rowZ: vec4f,
                      @location(5) alphaTest: u32) -> Projected {
  let local = vec4f(position, 1);
  let world = vec3f(dot(rowX, local), dot(rowY, local), dot(rowZ, local));
  return Projected(camera * vec4f(world, 1), world, uv, alphaTest);
}

@fragment fn fragmentMain(input: Projected) -> @location(0) vec4f {
  let normal = normalize(cross(dpdx(input.world), dpdy(input.world)));
  let texel = textureSample(diffuse, materialSampler, input.uv);
  if (input.alphaTest != 0u && texel.a <= 120.0 / 255.0) { discard; }
  let light = 0.4 + 0.6 * abs(dot(normal, normalize(vec3f(-0.4, -0.5, 1))));
  return vec4f(texel.rgb * light, 1);
}
)wgsl";

wgpu::RenderPipeline sceneryPipeline(const wgpu::Device& device, wgpu::TextureFormat format) {
  wgpu::ShaderSourceWGSL code{};
  code.code = source;
  wgpu::ShaderModuleDescriptor module{};
  module.nextInChain = &code;
  const auto shader = device.CreateShaderModule(&module);

  const wgpu::VertexAttribute vertices[] = {
      {.format = wgpu::VertexFormat::Float32x3, .offset = offsetof(StaticVertex, position), .shaderLocation = 0},
      {.format = wgpu::VertexFormat::Float32x2, .offset = offsetof(StaticVertex, uv), .shaderLocation = 1},
  };
  const wgpu::VertexAttribute instances[] = {
      {.format = wgpu::VertexFormat::Float32x4, .offset = 0, .shaderLocation = 2},
      {.format = wgpu::VertexFormat::Float32x4, .offset = 16, .shaderLocation = 3},
      {.format = wgpu::VertexFormat::Float32x4, .offset = 32, .shaderLocation = 4},
      {.format = wgpu::VertexFormat::Uint32, .offset = offsetof(Instance, alphaTest), .shaderLocation = 5},
  };
  const wgpu::VertexBufferLayout layouts[] = {
      {.stepMode = wgpu::VertexStepMode::Vertex, .arrayStride = sizeof(StaticVertex), .attributeCount = std::size(vertices), .attributes = vertices},
      {.stepMode = wgpu::VertexStepMode::Instance, .arrayStride = sizeof(Instance), .attributeCount = std::size(instances), .attributes = instances},
  };
  wgpu::ColorTargetState target{};
  target.format = format;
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
  descriptor.label = "Static scenery";
  descriptor.vertex.module = shader;
  descriptor.vertex.entryPoint = "vertexMain";
  descriptor.vertex.bufferCount = std::size(layouts);
  descriptor.vertex.buffers = layouts;
  descriptor.fragment = &fragment;
  descriptor.depthStencil = &depth;
  return device.CreateRenderPipeline(&descriptor);
}

}  // namespace

bool SceneryView::initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat, const wgpu::Buffer& camera,
                             const std::string& directory) {
  // [TESTED: 2026-12-10 · isolated scenery data for both intro variants and Entrance · testcases/reports/2026-12-10_browser_main_menu.md]
  const auto bytes = asset("/" + directory + "/instances.bin");
  if (bytes.size() < 8) return false;
  const bool allFloors = std::memcmp(bytes.data(), "KRP2", 4) == 0;
  if (!allFloors && std::memcmp(bytes.data(), "KRP1", 4) != 0) return false;
  std::uint32_t count;
  std::memcpy(&count, bytes.data() + 4, sizeof(count));
  if (bytes.size() - 8 != std::uint64_t{count} * sizeof(SavedInstance)) return false;
  if (count == 0) return true;

  std::map<std::tuple<int, int, bool, unsigned>, std::vector<Instance>> groups;
  for (std::size_t i = 0; i < count; ++i) {
    SavedInstance saved;
    std::memcpy(&saved, bytes.data() + 8 + i * sizeof(saved), sizeof(saved));
    if (!std::in_range<int>(saved.geometry) || !std::in_range<int>(saved.texture) || !saved.geometry || !saved.texture ||
        !saved.material || (saved.flags & ~(allFloors ? 0xff03U : 3U)) ||
        !std::ranges::all_of(saved.worldRows, [](float x) { return std::isfinite(x); }) ||
        std::array{saved.worldRows[12], saved.worldRows[13], saved.worldRows[14], saved.worldRows[15]} !=
            std::array{0.0F, 0.0F, 0.0F, 1.0F}) {
      return false;
    }
    Instance instance{};
    for (std::size_t row = 0; row < instance.rows.size(); ++row) {
      std::copy_n(saved.worldRows.data() + row * 4, 4, instance.rows[row].begin());
    }
    instance.alphaTest = saved.flags & 1;
    const unsigned floorFlags = allFloors ? saved.flags >> 8 : 0xffU;
    groups[{static_cast<int>(saved.geometry), static_cast<int>(saved.texture), (saved.flags & 2) != 0, floorFlags}].push_back(instance);
  }

  const auto pipeline = sceneryPipeline(device, surfaceFormat);
  if (!pipeline) return false;
  const auto layout = pipeline.GetBindGroupLayout(0);
  std::map<int, wgpu::TextureView> textures;
  std::map<std::pair<int, bool>, wgpu::BindGroup> materials;
  std::vector<Batch> batches;
  batches.reserve(groups.size());
  const auto textureDir = directory + "/Textures";
  const auto geometryDir = directory + "/Geometries";
  for (const auto& [key, transforms] : groups) {
    const auto [geometry, diffuse, wrap, floorFlags] = key;
    auto& material = materials[{diffuse, wrap}];
    if (!material) {
      auto& texture = textures[diffuse];
      if (!texture) texture = loadDiffuse(device, diffuse, textureDir.c_str());
      if (!texture) return false;
      wgpu::SamplerDescriptor sampling{};
      sampling.addressModeU = sampling.addressModeV = wrap ? wgpu::AddressMode::Repeat : wgpu::AddressMode::ClampToEdge;
      sampling.magFilter = sampling.minFilter = wgpu::FilterMode::Linear;
      const wgpu::BindGroupEntry entries[] = {
          {.binding = 0, .buffer = camera, .size = 64},
          {.binding = 1, .textureView = texture},
          {.binding = 2, .sampler = device.CreateSampler(&sampling)},
      };
      wgpu::BindGroupDescriptor bind{};
      bind.layout = layout;
      bind.entryCount = std::size(entries);
      bind.entries = entries;
      material = device.CreateBindGroup(&bind);
    }
    const auto data = asset(geometryDir.c_str(), geometry);
    StaticMesh mesh;
    if (!decodeStaticPart(data.data(), data.size(), mesh) || mesh.indices.empty()) return false;
    batches.push_back({
        staticBuffer(device, wgpu::BufferUsage::Vertex, mesh.vertices.data(), mesh.vertices.size() * sizeof(StaticVertex)),
        staticBuffer(device, wgpu::BufferUsage::Index, mesh.indices.data(), mesh.indices.size() * sizeof(std::uint16_t)),
        staticBuffer(device, wgpu::BufferUsage::Vertex, transforms.data(), transforms.size() * sizeof(Instance)),
        material,
        static_cast<unsigned>(mesh.indices.size()),
        static_cast<unsigned>(transforms.size()),
        floorFlags,
    });
  }
  pipeline_ = pipeline;
  batches_ = std::move(batches);
  return true;
}

void SceneryView::draw(const wgpu::RenderPassEncoder& pass, unsigned visibleFloors) const {
  if (batches_.empty()) return;
  pass.SetPipeline(pipeline_);
  for (const auto& batch : batches_) {
    if (!(batch.floorFlags & visibleFloors)) continue;
    pass.SetBindGroup(0, batch.material);
    pass.SetVertexBuffer(0, batch.vertices);
    pass.SetVertexBuffer(1, batch.instances);
    pass.SetIndexBuffer(batch.indices, wgpu::IndexFormat::Uint16);
    pass.DrawIndexed(batch.indexCount, batch.instanceCount);
  }
}

}  // namespace kr::web
