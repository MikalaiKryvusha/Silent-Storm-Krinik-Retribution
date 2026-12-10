#pragma once

#include "../terrain-texture/terrain-texture.h"
#include <cstdint>
#include <map>
#include <vector>

namespace kr {
struct TerrainSpot {
    int material;
    float x, y, width, height, angle;
};
using SpotTexture = std::vector<TerrainTexture>;

// Draw the serialized STerrainSpot list in authored order over a 256-square diffuse group.
bool bakeTerrainSpots(int groupX, int groupY, const std::vector<TerrainSpot>& spots,
                      const std::map<int, int>& materials, const std::map<int, SpotTexture>& textures,
                      std::vector<std::uint8_t>& rgba);
}
