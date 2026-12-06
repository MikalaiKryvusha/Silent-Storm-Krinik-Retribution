#include "terrain-native.h"

#include <array>
#include <utility>

namespace kr {
bool buildTerrainGroup(const std::uint16_t* heights, std::size_t sampleCount, int cellsX, int cellsY,
                       int groupX, int groupY, TerrainMesh& mesh)
{
    if (!heights || cellsX < terrainGroupCells || cellsY < terrainGroupCells) return false;
    const auto stride = static_cast<std::uint64_t>(cellsX) + 1;
    const auto rows = static_cast<std::uint64_t>(cellsY) + 1;
    if (stride * rows != sampleCount || groupX < 0 || groupY < 0 ||
        groupX > (cellsX - terrainGroupCells) / terrainGroupCells ||
        groupY > (cellsY - terrainGroupCells) / terrainGroupCells) return false;

    const int x = groupX * terrainGroupCells;
    const int y = groupY * terrainGroupCells;
    const kr_mesh::CTRect<int> region(x, y, x + terrainGroupCells, y + terrainGroupCells);
    kr_mesh::Part part;
    kr_mesh::buildPart(region, {{heights, static_cast<std::size_t>(stride)}}, &part);

    TerrainMesh result;
    result.vertices.reserve(part.verts.size());
    result.indices.reserve(part.faces.size() * 3);
    for (const auto& point : part.verts) {
        kr_mesh::Projected vertex;
        kr_mesh::projectVertex(&vertex, point, region);
        result.vertices.push_back({vertex.pos.x, vertex.pos.y, vertex.pos.z, vertex.tex.u, vertex.tex.v});
    }
    for (const auto& triangle : part.faces) {
        result.indices.push_back(triangle.i1);
        result.indices.push_back(triangle.i2);
        result.indices.push_back(triangle.i3);
    }
    mesh = std::move(result);
    return true;
}

bool buildDefaultTerrainGroup(int groupX, int groupY, TerrainMesh& mesh)
{
    constexpr int cells = terrainGroupsPerAxis * terrainGroupCells;
    // CWorld::CreateFakeTerrainInfo fills the 129 by 129 map with zero height samples.
    static constexpr std::array<std::uint16_t, (cells + 1) * (cells + 1)> flat{};
    return buildTerrainGroup(flat.data(), flat.size(), cells, cells, groupX, groupY, mesh);
}
}
