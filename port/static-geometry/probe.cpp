#include "static-geometry.h"
#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) return 2;
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    kr::StaticMesh mesh;
    mesh.indices = {19};
    if (!kr::decodeStaticPart(bytes.data(), bytes.size(), mesh))
        return mesh.vertices.empty() && mesh.indices == std::vector<std::uint16_t>{19} ? 3 : 4;
    std::printf("%u %u\n", static_cast<unsigned>(mesh.vertices.size()), static_cast<unsigned>(mesh.indices.size()));
    const auto print = [](const void* input, std::size_t n) {
        const auto* p = static_cast<const std::uint8_t*>(input);
        for (std::size_t i = 0; i < n; ++i) std::printf("%02x", static_cast<unsigned>(p[i]));
    };
    for (const auto& v : mesh.vertices) {
        print(v.position.data(), 3 * sizeof(float));
        print(v.normal.data(), 3 * sizeof(float));
        print(v.uv.data(), 2 * sizeof(float));
    }
    print(mesh.indices.data(), mesh.indices.size() * sizeof(std::uint16_t));
    std::puts("");
}
