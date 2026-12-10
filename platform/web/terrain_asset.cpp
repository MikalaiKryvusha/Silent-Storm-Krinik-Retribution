#include "terrain_asset.h"

#include <fstream>
#include <string>

namespace kr::web {
// CSWTexture::CreateChecker is the original fallback for an absent or unsupported software texture.
TerrainTexture terrainChecker() {
  TerrainTexture image{128, 128, 1, std::vector<std::uint8_t>(128 * 128 * 4)};
  for (int y = 0; y < image.height; ++y) {
    for (int x = 0; x < image.width; ++x) {
      auto* pixel = &image.rgba[4 * (y * image.width + x)];
      pixel[0] = pixel[1] = pixel[2] = ((x & 4) == 0 && (y & 4) == 0) ? 255 : 0;
      pixel[3] = 255;
    }
  }
  return image;
}

bool loadTerrainSpotTextures(const std::string& directory, std::map<int, int>& materials, std::map<int, std::vector<TerrainTexture>>& textures) {
  std::ifstream manifest(directory + "/materials.txt");
  if (!manifest) return false;
  for (;;) {
    manifest >> std::ws;
    if (manifest.eof()) break;
    int material, id;
    if (!(manifest >> material >> id) || material <= 0 || !materials.emplace(material, id).second) return false;
    if (id == 0 || textures.count(id)) continue;
    auto& levels = textures[id];
    if (id < 0) {
      levels.push_back(terrainChecker());
      continue;
    }
    std::ifstream file(directory + "/" + std::to_string(id), std::ios::binary | std::ios::ate);
    auto size = file.tellg();
    if (size <= 0 || size > 16 * 1024 * 1024) return false;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), size) || !decodeTerrainTextureMips(bytes.data(), bytes.size(), levels)) return false;
    if ((levels[0].width & (levels[0].width - 1)) || (levels[0].height & (levels[0].height - 1))) return false;
  }
  return true;
}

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
