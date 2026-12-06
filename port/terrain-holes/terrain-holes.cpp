#include "holes-native.h"
#include "terrain-native.h"

namespace kr_holes {
TPolygonsList groundLoops(const CTRect<int>& region, const kr::TerrainHole* holes, std::size_t count)
{
    TPolygonsList ground{{{float(region.x1), float(region.y1)}, {float(region.x2), float(region.y1)}, {float(region.x2), float(region.y2)}, {float(region.x1), float(region.y2)}}};
    for (std::size_t i = 0; i < count && !ground.empty(); ++i) {
        vector<CVec2> contour;
        contour.reserve(holes[i].polygon.size());
        for (const auto& point : holes[i].polygon) contour.emplace_back(point.x, point.y);
        if (IsPolygonInverse(contour)) std::reverse(contour.begin(), contour.end());
        TPolygonsList difference;
        ClipPolygon(ground, {std::move(contour)}, nullptr, &difference);
        ground.swap(difference);
    }
    return ground;
}
}

namespace kr {
namespace {
struct Bounds {
    int x1, y1, x2, y2;
};
// The two observed Entrance holes are disjoint rectangles with subdivided edges.
// Check after native 1/4096-cell snapping, including winding and absence of backtracking.
bool rectangleBounds(const TerrainHole& hole, int cellsX, int cellsY, Bounds& bounds)
{
    if (hole.visible || hole.polygon.size() < 4 || hole.polygon.size() > 4096) return false;
    constexpr int grid = 4096;
    bounds = {cellsX * grid, cellsY * grid, 0, 0};
    for (const auto& p : hole.polygon) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || p.x < 0 || p.y < 0 || p.x > cellsX || p.y > cellsY) return false;
        const int x = kr_holes::Float2Int(p.x * grid), y = kr_holes::Float2Int(p.y * grid);
        bounds.x1 = std::min(bounds.x1, x);
        bounds.x2 = std::max(bounds.x2, x);
        bounds.y1 = std::min(bounds.y1, y);
        bounds.y2 = std::max(bounds.y2, y);
    }
    if (bounds.x1 == bounds.x2 || bounds.y1 == bounds.y2) return false;
    auto prev = hole.polygon.back();
    int direction = 0;
    std::int64_t length = 0;
    for (const auto& next : hole.polygon) {
        const int x = kr_holes::Float2Int(prev.x * grid), y = kr_holes::Float2Int(prev.y * grid);
        const int nx = kr_holes::Float2Int(next.x * grid), ny = kr_holes::Float2Int(next.y * grid);
        int step;
        if (y == ny && (y == bounds.y1 || y == bounds.y2))
            step = (nx - x) * (y == bounds.y1 ? 1 : -1);
        else if (x == nx && (x == bounds.x1 || x == bounds.x2))
            step = (ny - y) * (x == bounds.x2 ? 1 : -1);
        else
            return false;
        if (step == 0 || (direction != 0 && (step > 0) != (direction > 0))) return false;
        direction = step;
        length += std::abs(step);
        prev = next;
    }
    return length == 2LL * ((bounds.x2 - bounds.x1) + (bounds.y2 - bounds.y1));
}
}

bool buildTerrainTopGroup(const std::uint16_t* heights, std::size_t sampleCount, int cellsX, int cellsY,
                          int groupX, int groupY, const TerrainHole* holes, std::size_t holeCount, TerrainMesh& mesh)
{
    if (!holeCount) return buildTerrainGroup(heights, sampleCount, cellsX, cellsY, groupX, groupY, mesh);
    // Keep quantized polygon coordinates and intermediate integer differences in int range.
    if (!heights || !holes || holeCount > 256 || cellsX < 8 || cellsY < 8 || cellsX > 32767 || cellsY > 32767 ||
        (std::uint64_t(cellsX) + 1) * (std::uint64_t(cellsY) + 1) != sampleCount || groupX < 0 || groupY < 0 ||
        groupX > (cellsX - 8) / 8 || groupY > (cellsY - 8) / 8) return false;
    std::vector<Bounds> accepted;
    for (std::size_t i = 0; i < holeCount; ++i) {
        Bounds box;
        if (!rectangleBounds(holes[i], cellsX, cellsY, box)) return false;
        for (const auto& prior : accepted) {
            if (box.x1 <= prior.x2 && box.x2 >= prior.x1 && box.y1 <= prior.y2 && box.y2 >= prior.y1) return false;
        }
        accepted.push_back(box);
    }
    const int left = groupX * 8, top = groupY * 8;
    const kr_mesh::CTRect<int> region(left, top, left + 8, top + 8);
    const auto loops = kr_holes::groundLoops(region, holes, holeCount);
    kr_holes::CTerrainPart part;
    if (!loops.empty()) {
        const kr_holes::STerrainInfo info{cellsX, cellsY, {heights, cellsX + 1, cellsY + 1}};
        if (!kr_holes::makeTop(region, info, loops, &part)) return false;
    }
    TerrainMesh result;
    result.vertices.reserve(part.verts.size());
    result.indices.reserve(part.faces.size() * 3);
    for (const auto& v : part.verts) {
        kr_mesh::Projected projected;
        kr_mesh::projectVertex(&projected, {v.x, v.y, v.z}, region);
        result.vertices.push_back({projected.pos.x, projected.pos.y, projected.pos.z, projected.tex.u, projected.tex.v});
    }
    for (const auto& face : part.faces) {
        result.indices.push_back(face.i1);
        result.indices.push_back(face.i2);
        result.indices.push_back(face.i3);
    }
    mesh = std::move(result);
    return true;
}
}
