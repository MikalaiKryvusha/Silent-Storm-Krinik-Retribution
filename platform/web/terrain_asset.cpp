#include "terrain_asset.h"

#include <fstream>
#include <string>

namespace kr::web {
bool loadTerrainTexture(int id, int mip, TerrainTexture& image) {
  std::ifstream file("/Textures/" + std::to_string(id), std::ios::binary | std::ios::ate);
  const auto size = file.tellg();
  if (size <= 0 || size > 16 * 1024 * 1024) return false;
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
  file.seekg(0);
  return file.read(reinterpret_cast<char*>(bytes.data()), size) &&
         decodeTerrainTextureMip(bytes.data(), bytes.size(), mip, image);
}
}
