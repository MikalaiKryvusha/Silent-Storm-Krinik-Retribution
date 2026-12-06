#include "saved-scene.h"

#include <cstdio>
#include <fstream>
#include <iterator>

namespace {
void hex(const void* ptr, std::size_t count) {
    const auto* bytes = static_cast<const std::uint8_t*>(ptr);
    for (std::size_t i = 0; i < count; ++i) std::printf("%02x", bytes[i]);
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::ifstream slot(argv[1], std::ios::binary);
    if (!slot) return 2;
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(slot)), {});
    kr::SavedTerrain scene;
    if (!kr::readSavedTerrain(bytes.data(), bytes.size(), scene)) return 3;
    std::printf("%u %d %d %zu\n", scene.variant, scene.width, scene.height, scene.holes.size());
    hex(scene.heights.data(), scene.heights.size() * sizeof(scene.heights[0]));
    hex(scene.tiles.data(), scene.tiles.size());
    hex(scene.average.data(), scene.average.size() * sizeof(scene.average[0]));
    for (const auto& hole : scene.holes) {
        hex(&hole.height, 4);
        const std::uint8_t visible = hole.visible;
        hex(&visible, 1);
        const auto count = static_cast<std::uint32_t>(hole.polygon.size());
        hex(&count, 4);
        for (const auto point : hole.polygon) {
            hex(&point.x, 4);
            hex(&point.y, 4);
        }
    }
    std::putchar('\n');
}
