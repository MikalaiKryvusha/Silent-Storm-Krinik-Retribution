#include "terrain-layout.h"
#include "terrain-texture.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace {
std::vector<std::uint8_t> read(const char* path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}
}

int main(int argc, char** argv)
{
    // Two diffuse MMPs, transition mask MMP, type map, dimensions, and group index.
    if (argc != 9) return 1;
    constexpr int ids[] = {1913, 1971, 1716};
    std::array<kr::TerrainTexture, 3> textures;
    std::vector<kr::TerrainAtlasView> atlases;
    for (int i = 0; i < 3; ++i) {
        const auto bytes = read(argv[i + 1]);
        if (bytes.empty()) continue; // Exercise the baker's missing-resource path.
        auto& texture = textures[i];
        if (!kr::decodeTerrainTextureMip(bytes.data(), bytes.size(), i == 2 ? 1 : 0, texture)) return 2;
        atlases.push_back({ids[i], texture.width, texture.height, texture.rgba.data(), texture.rgba.size()});
    }
    const auto tiles = read(argv[4]);
    std::vector<std::uint8_t> rgba{17, 42};
    if (!kr::bakeTerrainGroup(tiles.data(), tiles.size(), std::atoi(argv[5]), std::atoi(argv[6]),
                              std::atoi(argv[7]), std::atoi(argv[8]), atlases.data(), atlases.size(), rgba)) {
        if (rgba != std::vector<std::uint8_t>{17, 42}) return 4;
        std::fputs("invalid terrain layout\n", stderr);
        return 3;
    }
    if (rgba.size() != 256 * 256 * 4) return 5;
    for (auto byte : rgba) std::printf("%02x", static_cast<unsigned>(byte));
    std::putchar('\n');
}
