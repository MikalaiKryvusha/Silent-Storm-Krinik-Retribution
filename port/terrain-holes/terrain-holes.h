#pragma once

#include "terrain-mesh.h"

namespace kr {
struct TerrainHolePoint {
    float x, y;
};
struct TerrainHole {
    int height;
    bool visible;
    std::vector<TerrainHolePoint> polygon;
};

// Build the visible ground surface for separated invisible rectangles, including
// subdivided edges, on the engine's 1/4096-cell clipping grid. A group
// entirely inside a hole succeeds with an empty mesh. Wall geometry is separate.
bool buildTerrainTopGroup(const std::uint16_t* heights, std::size_t sampleCount, int cellsX, int cellsY,
                          int groupX, int groupY, const TerrainHole* holes, std::size_t holeCount, TerrainMesh& mesh);
}
