#include "terrain_view.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>

#include "terrain-mesh.h"

namespace kr::web {
namespace {
struct Vertex {
  float x, y, z;
  std::array<std::uint8_t, 4> color;
};

constexpr char source[] = R"wgsl(
struct Camera { centerScale: vec4f, direction: vec4f }
@group(0) @binding(0) var<uniform> camera: Camera;
struct V { @builtin(position) clip: vec4f, @location(0) world: vec3f, @location(1) color: vec3f }
@vertex fn vertexMain(@location(0) position: vec3f, @location(1) color: vec4f) -> V {
  let local = (position - camera.centerScale.xyz) * camera.centerScale.w;
  let side = dot(local.xy, camera.direction.xy);
  let away = dot(local.xy, vec2f(-camera.direction.y, camera.direction.x));
  // Orthographic inspection camera, 45 degrees above the horizontal plane.
  return V(vec4f(side * camera.direction.z, (away + local.z) * 0.7071068 * camera.direction.w,
                 0.5 + (away - local.z) * 0.125, 1), position, color.rgb);
}
@fragment fn fragmentMain(input: V) -> @location(0) vec4f {
  let normal = normalize(cross(dpdx(input.world), dpdy(input.world)));
  let diffuse = 0.40 + 0.60 * abs(dot(normal, normalize(vec3f(-0.4, -0.5, 1))));
  return vec4f(input.color * diffuse, 1);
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

bool TerrainView::initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat) {
  int width = 0, height = 0;
  std::ifstream dimensions("/terrain/cells.txt");
  if (!(dimensions >> width >> height) || width <= 0 || height <= 0 || width > 512 || height > 512 ||
      width % terrainGroupCells || height % terrainGroupCells) return false;
  const std::size_t count = (width + 1) * (height + 1);
  std::vector<std::uint16_t> heights(count);
  std::vector<std::array<std::uint8_t, 4>> colors(count);
  std::ifstream heightsFile("/terrain/height.u16le", std::ios::binary);
  std::ifstream colorsFile("/terrain/average.rgba8", std::ios::binary);
  if (!heightsFile.read(reinterpret_cast<char*>(heights.data()), count * 2) ||
      !colorsFile.read(reinterpret_cast<char*>(colors.data()), count * 4)) return false;

  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
  for (int gy = 0; gy < height / terrainGroupCells; ++gy) {
    for (int gx = 0; gx < width / terrainGroupCells; ++gx) {
      TerrainMesh group;
      if (!buildTerrainGroup(heights.data(), count, width, height, gx, gy, group)) return false;
      const auto base = static_cast<std::uint32_t>(vertices.size());
      for (const auto& v : group.vertices) {
        const auto x = gx * terrainGroupCells + static_cast<int>(std::lround(v.u * terrainGroupCells));
        const auto y = gy * terrainGroupCells + static_cast<int>(std::lround(v.v * terrainGroupCells));
        vertices.push_back({v.x, v.y, v.z, colors[y * (width + 1) + x]});
      }
      for (const auto index : group.indices) indices.push_back(base + index);
    }
  }
  const auto [low, high] = std::minmax_element(vertices.begin(), vertices.end(), [](const auto& a, const auto& b) { return a.z < b.z; });
  centerX_ = vertices.back().x / 2;
  centerY_ = vertices.back().y / 2;
  centerZ_ = (high->z + low->z) / 2;
  radius_ = std::hypot(std::hypot(centerX_, centerY_), (high->z - low->z) / 2);
  vertices_ = upload(device, wgpu::BufferUsage::Vertex, vertices.data(), vertices.size() * sizeof(Vertex));
  indices_ = upload(device, wgpu::BufferUsage::Index, indices.data(), indices.size() * sizeof(indices[0]));
  indexCount_ = static_cast<unsigned>(indices.size());
  wgpu::BufferDescriptor uniform{};
  uniform.size = 8 * sizeof(float);
  uniform.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
  camera_ = device.CreateBuffer(&uniform);

  wgpu::ShaderSourceWGSL code{};
  code.code = source;
  wgpu::ShaderModuleDescriptor module{};
  module.nextInChain = &code;
  auto shader = device.CreateShaderModule(&module);
  wgpu::VertexAttribute attributes[2]{};
  attributes[0].format = wgpu::VertexFormat::Float32x3;
  attributes[1].format = wgpu::VertexFormat::Unorm8x4;
  attributes[1].shaderLocation = 1;
  attributes[1].offset = offsetof(Vertex, color);
  wgpu::VertexBufferLayout layout{};
  layout.arrayStride = sizeof(Vertex);
  layout.attributes = attributes;
  layout.attributeCount = 2;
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
  wgpu::BindGroupEntry entry{};
  entry.buffer = camera_;
  entry.size = uniform.size;
  wgpu::BindGroupDescriptor bind{};
  bind.layout = pipeline_.GetBindGroupLayout(0);
  bind.entryCount = 1;
  bind.entries = &entry;
  binding_ = device.CreateBindGroup(&bind);
  return true;
}

void TerrainView::resize(const wgpu::Device& device, unsigned width, unsigned height) {
  wgpu::TextureDescriptor texture{};
  texture.format = wgpu::TextureFormat::Depth24Plus;
  texture.usage = wgpu::TextureUsage::RenderAttachment;
  texture.size = {width, height, 1};
  depth_ = device.CreateTexture(&texture).CreateView();
}

void TerrainView::draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height) const {
  const float aspect = static_cast<float>(width) / height;
  const float fit = 0.94F * zoom_;
  const std::array<float, 8> view{centerX_, centerY_, centerZ_, 1 / radius_, std::cos(angle_), std::sin(angle_),
                                  fit / std::max(aspect, 1.0F), fit * std::min(aspect, 1.0F)};
  queue.WriteBuffer(camera_, 0, view.data(), sizeof(view));
  pass.SetPipeline(pipeline_);
  pass.SetBindGroup(0, binding_);
  pass.SetVertexBuffer(0, vertices_);
  pass.SetIndexBuffer(indices_, wgpu::IndexFormat::Uint32);
  pass.DrawIndexed(indexCount_);
}

void TerrainView::rotate(float radians) { angle_ += radians; }
void TerrainView::zoom(float delta) { zoom_ = std::clamp(zoom_ * std::exp(delta), 0.5F, 4.0F); }
}  // namespace kr::web
