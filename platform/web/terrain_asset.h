#pragma once

#include "terrain-texture.h"
#include <map>
#include <string>

namespace kr::web {
bool loadTerrainTexture(int id, int mip, TerrainTexture& image);
bool loadTerrainSpotTextures(const std::string& directory, std::map<int, int>& materials, std::map<int, std::vector<TerrainTexture>>& textures);
TerrainTexture terrainChecker();
}
