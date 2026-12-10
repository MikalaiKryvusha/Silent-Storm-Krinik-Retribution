#include "scene_gpu_resources.h"

#include <array>
#include <cstring>
#include <fstream>

namespace kr::web {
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

namespace {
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

}  // namespace

wgpu::TextureView loadDiffuse(const wgpu::Device& device, int id, const char* category) {
  unsigned width, height;
  std::vector<Color> pixels;
  if (!unpackDiffuse(asset(category, id), width, height, pixels)) return {};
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
}  // namespace kr::web
