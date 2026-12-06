#include "terrain-mesh.h"

#include <algorithm>
#include <cstdio>
#include <fstream>

namespace {
bool checkGroup(const kr::TerrainMesh& mesh, int gx, int gy, const std::uint16_t* heights = nullptr, int stride = 0)
{
    if (mesh.vertices.size() != 81 || mesh.indices.size() != 384) return false;
    for (int i = 0; i < 81; ++i) {
        const int col = i % 9;
        const int row = i / 9;
        const int x = gx * 8 + col;
        const int y = gy * 8 + row;
        const auto v = mesh.vertices[i];
        const float z = heights ? heights[y * stride + x] / 64.0f : 0;
        if (v.x != 5.0f * x / 8 || v.y != 5.0f * y / 8 || v.z != z ||
            v.u != col / 8.0f || v.v != row / 8.0f) return false;
    }
    for (int i = 0; i < 64; ++i) {
        const int topLeft = i + i / 8;
        const int offsets[] = {1, 9, 0, 1, 10, 9};
        for (int k = 0; k < 6; ++k)
            if (mesh.indices[6 * i + k] != topLeft + offsets[k]) return false;
    }
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc > 2) return 4;
    kr::TerrainMesh mesh;
    std::size_t vertexCount = 0, indexCount = 0;
    for (int gy = 0; gy < 16; ++gy) {
        for (int gx = 0; gx < 16; ++gx) {
            if (!kr::buildDefaultTerrainGroup(gx, gy, mesh) || !checkGroup(mesh, gx, gy)) return 1;
            vertexCount += mesh.vertices.size();
            indexCount += mesh.indices.size();
        }
    }
    const auto edge = mesh.vertices.back();
    std::printf("default vertices=%u triangles=%u farCorner=(%g,%g,%g)\n",
                static_cast<unsigned>(vertexCount), static_cast<unsigned>(indexCount / 3), edge.x, edge.y, edge.z);

    // This asymmetric authored input puts the sample inside a translated group on a rectangular map.
    constexpr int width = 56, height = 120;
    std::vector<std::uint16_t> heights((width + 1) * (height + 1));
    heights[115 * (width + 1) + 50] = 65;
    if (!kr::buildTerrainGroup(heights.data(), heights.size(), width, height, 6, 14, mesh) ||
        !checkGroup(mesh, 6, 14, heights.data(), width + 1)) return 2;
    const auto raised = mesh.vertices[3 * 9 + 2];
    std::printf("height control pos=(%g,%g,%g) uv=(%g,%g)\n", raised.x, raised.y, raised.z, raised.u, raised.v);

    if (kr::buildDefaultTerrainGroup(16, 0, mesh) || kr::buildDefaultTerrainGroup(0, -1, mesh) ||
        kr::buildTerrainGroup(heights.data(), heights.size() - 1, width, height, 0, 0, mesh) ||
        kr::buildTerrainGroup(nullptr, heights.size(), width, height, 0, 0, mesh) ||
        kr::buildTerrainGroup(heights.data(), heights.size(), width, height, 7, 0, mesh) ||
        !checkGroup(mesh, 6, 14, heights.data(), width + 1)) return 3;
    std::puts("invalid inputs rejected; previous mesh intact");

    if (argc == 2) {
        // A little-endian uint16 grid exported from the native map 3845 save. Both
        // chosen groups lie entirely outside the two terrain holes in that snapshot.
        std::ifstream file(argv[1], std::ios::binary);
        file.read(reinterpret_cast<char*>(heights.data()), heights.size() * sizeof(heights[0]));
        if (!file || file.peek() != std::char_traits<char>::eof()) return 5;
        const int groups[][2] = {{0, 0}, {6, 14}};
        for (const auto& group : groups) {
            if (!kr::buildTerrainGroup(heights.data(), heights.size(), width, height, group[0], group[1], mesh) ||
                !checkGroup(mesh, group[0], group[1], heights.data(), width + 1)) return 6;
            const auto extrema = std::minmax_element(mesh.vertices.begin(), mesh.vertices.end(),
                                                     [](const kr::TerrainVertex& a, const kr::TerrainVertex& b) { return a.z < b.z; });
            std::printf("map 3845 group=(%d,%d) heightTicks=%u..%u\n", group[0], group[1],
                        static_cast<unsigned>(extrema.first->z * 64), static_cast<unsigned>(extrema.second->z * 64));
        }
    }
}
