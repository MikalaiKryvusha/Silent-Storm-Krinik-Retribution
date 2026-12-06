#include "terrain_material.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <vector>

#include "terrain-texture.h"

namespace kr::web {
namespace {
constexpr char shaderCode[] = R"wgsl(
struct Vertex {
  @builtin(position) position: vec4f,
  @location(0) uv: vec2f,
}
@vertex fn vertexMain(@builtin(vertex_index) index: u32) -> Vertex {
  let uv = vec2f(f32((index << 1u) & 2u), f32(index & 2u));
  return Vertex(vec4f(uv * vec2f(2, -2) + vec2f(-1, 1), 0, 1), uv);
}
@group(0) @binding(0) var material: texture_2d<f32>;
@fragment fn fragmentMain(input: Vertex) -> @location(0) vec4f {
  let size = vec2i(textureDimensions(material));
  return textureLoad(material, clamp(vec2i(input.uv * vec2f(size)), vec2i(0), size - 1), 0);
}
)wgsl";
}

bool TerrainMaterial::initialize(const wgpu::Device& device, wgpu::TextureFormat surfaceFormat) {
  std::ifstream file("/Textures/1971", std::ios::binary | std::ios::ate);
  const auto size = file.tellg();
  if (size <= 0 || size > 16 * 1024 * 1024) return false;
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
  file.seekg(0);
  if (!file.read(reinterpret_cast<char*>(bytes.data()), size)) return false;
  TerrainTexture image;
  if (!decodeTerrainTexture(bytes.data(), bytes.size(), image)) return false;
  width_ = static_cast<unsigned>(image.width);
  height_ = static_cast<unsigned>(image.height);

  wgpu::TextureDescriptor texture{};
  texture.format = wgpu::TextureFormat::RGBA8Unorm;
  texture.usage = wgpu::TextureUsage::CopyDst | wgpu::TextureUsage::TextureBinding;
  texture.size = {width_, height_, 1};
  wgpu::TexelCopyTextureInfo destination{};
  destination.texture = device.CreateTexture(&texture);
  wgpu::TexelCopyBufferLayout layout{};
  layout.bytesPerRow = width_ * 4;
  device.GetQueue().WriteTexture(&destination, image.rgba.data(), image.rgba.size(), &layout, &texture.size);

  wgpu::ShaderSourceWGSL source{};
  source.code = shaderCode;
  wgpu::ShaderModuleDescriptor module{};
  module.nextInChain = &source;
  const auto shader = device.CreateShaderModule(&module);
  wgpu::ColorTargetState color{};
  color.format = surfaceFormat;
  wgpu::FragmentState fragment{};
  fragment.module = shader;
  fragment.entryPoint = "fragmentMain";
  fragment.targets = &color;
  fragment.targetCount = 1;
  wgpu::RenderPipelineDescriptor descriptor{};
  descriptor.vertex.module = shader;
  descriptor.vertex.entryPoint = "vertexMain";
  descriptor.fragment = &fragment;
  pipeline_ = device.CreateRenderPipeline(&descriptor);

  wgpu::BindGroupEntry entry{};
  entry.textureView = destination.texture.CreateView();
  wgpu::BindGroupDescriptor bind{};
  bind.layout = pipeline_.GetBindGroupLayout(0);
  bind.entryCount = 1;
  bind.entries = &entry;
  binding_ = device.CreateBindGroup(&bind);
  return true;
}

void TerrainMaterial::draw(const wgpu::RenderPassEncoder& pass, unsigned width, unsigned height) const {
  const float fit = std::min(static_cast<float>(width) / width_, static_cast<float>(height) / height_);
  // Keep each source texel a whole number of surface pixels when magnifying the atlas.
  const float scale = fit >= 1 ? std::floor(fit) : fit;
  const float w = width_ * scale;
  const float h = height_ * scale;
  pass.SetViewport((width - w) * 0.5F, (height - h) * 0.5F, w, h, 0, 1);
  pass.SetPipeline(pipeline_);
  pass.SetBindGroup(0, binding_);
  pass.Draw(3);
}
}  // namespace kr::web
