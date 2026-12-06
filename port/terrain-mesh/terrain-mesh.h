#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
constexpr int terrainGroupsPerAxis = 16; // map -1
constexpr int terrainGroupCells = 8;

struct TerrainVertex {
    float x, y, z, u, v;
};
struct TerrainMesh {
    std::vector<TerrainVertex> vertices;
    std::vector<std::uint16_t> indices;
};

// Heights use the engine's uint16 row-major vertex grid: (cellsX+1) by (cellsY+1).
// Group coordinates count 8-cell groups from the origin. Failure leaves mesh intact.
bool buildTerrainGroup(const std::uint16_t* heights, std::size_t sampleCount, int cellsX, int cellsY,
                       int groupX, int groupY, TerrainMesh& mesh);
bool buildDefaultTerrainGroup(int groupX, int groupY, TerrainMesh& mesh);
}
