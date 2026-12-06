#include "terrain-texture.h"

#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) return 2;
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    kr::TerrainTexture image{1, 1, 1, {17, 34, 51, 255}};
    if (!kr::decodeTerrainTexture(bytes.data(), bytes.size(), image)) {
        if (image.width != 1 || image.height != 1 || image.mipLevels != 1 ||
            image.rgba != std::vector<std::uint8_t>{17, 34, 51, 255}) return 4;
        std::fputs("invalid terrain MMP\n", stderr);
        return 3;
    }
    std::printf("%d %d %d\n", image.width, image.height, image.mipLevels);
    for (const auto byte : image.rgba) std::printf("%02x", static_cast<unsigned>(byte));
    std::putchar('\n');
}
