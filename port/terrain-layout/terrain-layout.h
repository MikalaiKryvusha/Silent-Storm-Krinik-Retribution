#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
struct TerrainAtlasView {
    int id, width, height;
    const std::uint8_t* rgba;
    std::size_t size;
};

// For the pinned game's TerrainTiles. Each group covers eight cells per side.
// Diffuse atlases use level zero, transition masks use level one. Output is
// the 256-by-256 diffuse layer before grass, spot, vertex color and lighting passes.
bool bakeTerrainGroup(const std::uint8_t* tiles, std::size_t tileCount, int cellsX, int cellsY,
                      int groupX, int groupY, const TerrainAtlasView* atlases, std::size_t atlasCount,
                      std::vector<std::uint8_t>& rgba);
}
