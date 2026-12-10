#pragma once

#include "terrain-holes.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace kr {
struct SavedTerrain {
    std::uint32_t variant = 0;
    int width = 0, height = 0;
    std::vector<std::uint16_t> heights;
    std::vector<std::uint8_t> tiles;
    std::vector<std::array<std::uint8_t, 4>> average;
    std::vector<TerrainHole> holes;
};

struct SavedWorldIndex {
    std::unordered_map<std::string, std::uint32_t> namedUnits;
    std::unordered_map<int, std::vector<std::uint32_t>> unitGroups;

    std::uint32_t unit(std::string_view name) const;
};

// Read the terrain owned by the active mission. Accept named slots and raw restart snapshots.
bool readSavedTerrain(const std::uint8_t* file, std::size_t length, SavedTerrain& output,
                      SavedWorldIndex* worldIndex = nullptr);
}
