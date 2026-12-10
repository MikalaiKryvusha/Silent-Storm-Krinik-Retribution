#pragma once

#include "terrain-holes.h"
#include "../terrain-layout/terrain-spots.h"
#include "saved-world-index.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
struct SavedTerrain {
    std::vector<TerrainSpot> spots;
    std::uint32_t variant = 0;
    int width = 0, height = 0;
    std::vector<std::uint16_t> heights;
    std::vector<std::uint8_t> tiles;
    std::vector<std::array<std::uint8_t, 4>> average;
    std::vector<TerrainHole> holes;
};

// Read the terrain owned by the active mission. Accept named slots and raw restart snapshots.
bool readSavedTerrain(const std::uint8_t* file, std::size_t length, SavedTerrain& output,
                      SavedWorldIndex* worldIndex = nullptr);
}
