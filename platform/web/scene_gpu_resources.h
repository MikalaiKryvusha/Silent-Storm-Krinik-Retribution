#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <webgpu/webgpu_cpp.h>

namespace kr::web {
std::vector<std::uint8_t> asset(const std::string& path);
std::vector<std::uint8_t> asset(const char* category, int id);
wgpu::TextureView loadDiffuse(const wgpu::Device& device, int id, const char* category = "Textures");
wgpu::Buffer staticBuffer(const wgpu::Device& device, wgpu::BufferUsage usage, const void* src, std::size_t bytes);
}  // namespace kr::web
