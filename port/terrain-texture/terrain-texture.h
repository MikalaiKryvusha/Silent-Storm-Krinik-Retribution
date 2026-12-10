#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
struct TerrainTexture {
    int width = 0;
    int height = 0;
    int mipLevels = 0;
    std::vector<std::uint8_t> rgba;
};

// Decode an exact A8R8G8B8 MMP (up to 16 MiB including the header, 4096 per side).
// Every declared mip must be present, with no trailing bytes. On failure keep the prior image.
bool decodeTerrainTexture(const std::uint8_t* bytes, std::size_t size, TerrainTexture& image);
// Return the selected level's dimensions and RGBA pixels, retaining the file's total mip count.
bool decodeTerrainTextureMip(const std::uint8_t* bytes, std::size_t size, int mip, TerrainTexture& image);
bool decodeTerrainTextureMips(const std::uint8_t* bytes, std::size_t size, std::vector<TerrainTexture>& levels);
}
