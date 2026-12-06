#include "holes-native.h"
#include <cstdio>
#include <fstream>
#include <string>

namespace {
using kr::TerrainHole;
constexpr int cellsX = 56, cellsY = 120;
struct Point {
    std::int64_t x, y;
};
struct Box {
    Point min, max;
};
Point ticks(const kr::TerrainVertex& v)
{
    return {std::lround(v.x / 0.625 * 4096), std::lround(v.y / 0.625 * 4096)};
}
// Independent separating-axis check in native clip-grid ticks. Touching a hole
// edge is valid. Every positive-area output triangle must miss its open interior.
bool intrudes(const Point (&tri)[3], const Box& box)
{
    auto separated = [&](std::int64_t x, std::int64_t y) {
        std::int64_t projections[3];
        for (int i = 0; i < 3; ++i) projections[i] = x * tri[i].x + y * tri[i].y;
        const auto bounds = std::minmax_element(projections, projections + 3);
        const auto a = x * (x < 0 ? box.max.x : box.min.x) + y * (y < 0 ? box.max.y : box.min.y);
        const auto b = x * (x < 0 ? box.min.x : box.max.x) + y * (y < 0 ? box.min.y : box.max.y);
        return *bounds.second <= a || *bounds.first >= b;
    };
    if (separated(1, 0) || separated(0, 1)) return false;
    for (int i = 0; i < 3; ++i) {
        auto p = tri[i], q = tri[(i + 1) % 3];
        if (separated(q.y - p.y, p.x - q.x)) return false;
    }
    return true;
}
bool readInput(const char* path, std::vector<TerrainHole>& holes)
{
    std::ifstream in(path);
    int count;
    if (!(in >> count) || count < 0 || count > 256) return false;
    holes.resize(count);
    for (auto& h : holes) {
        int n;
        if (!(in >> h.height >> h.visible >> n) || n < 3 || n > 4096) return false;
        h.polygon.resize(n);
        for (auto& p : h.polygon)
            if (!(in >> p.x >> p.y)) return false;
    }
    in >> std::ws;
    return in.eof();
}
}

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    std::vector<std::uint16_t> heights((cellsX + 1) * (cellsY + 1));
    std::ifstream file(argv[1], std::ios::binary);
    file.read(reinterpret_cast<char*>(heights.data()), heights.size() * sizeof(heights[0]));
    std::vector<TerrainHole> holes;
    if (!file || file.peek() != std::char_traits<char>::eof() || !readInput(argv[2], holes)) return 2;
    std::vector<Box> boxes;
    for (const auto& hole : holes) {
        Box box{{56 * 4096, 120 * 4096}, {0, 0}};
        for (const auto& p : hole.polygon) {
            std::int64_t x = std::lround(p.x * 4096), y = std::lround(p.y * 4096);
            box.min.x = std::min(box.min.x, x);
            box.min.y = std::min(box.min.y, y);
            box.max.x = std::max(box.max.x, x);
            box.max.y = std::max(box.max.y, y);
        }
        boxes.push_back(box);
    }
    for (int gy = 0; gy < cellsY / 8; ++gy) {
        for (int gx = 0; gx < cellsX / 8; ++gx) {
            kr::TerrainMesh mesh;
            mesh.indices = {17};
            if (!kr::buildTerrainTopGroup(heights.data(), heights.size(), cellsX, cellsY, gx, gy, holes.data(), holes.size(), mesh)) {
                return mesh.indices == std::vector<std::uint16_t>{17} && mesh.vertices.empty() ? 3 : 7;
            }
            const auto loops = kr_holes::groundLoops({8 * gx, 8 * gy, 8 * gx + 8, 8 * gy + 8}, holes.data(), holes.size());
            std::printf("g %d %d\n", gx, gy);
            for (const auto& poly : loops) {
                std::printf("p");
                for (const auto& v : poly) std::printf(" %d %d", kr_holes::Float2Int(v.x * 4096), kr_holes::Float2Int(v.y * 4096));
                std::puts("");
            }
            double area = 0;
            for (std::size_t k = 0; k < mesh.indices.size(); k += 3) {
                const auto& a = mesh.vertices.at(mesh.indices[k]);
                const auto& b = mesh.vertices.at(mesh.indices[k + 1]);
                const auto& c = mesh.vertices.at(mesh.indices[k + 2]);
                const double cross = (double(b.x) - a.x) * (double(c.y) - a.y) - (double(b.y) - a.y) * (double(c.x) - a.x);
                if (cross < 0) return 4;
                const Point points[] = {ticks(a), ticks(b), ticks(c)};
                for (const auto& box : boxes)
                    if (cross > 0 && intrudes(points, box)) return 8;
                area += 0.5 * cross / (0.625 * 0.625);
            }
            for (const auto& v : mesh.vertices) {
                const float x = v.x / 0.625f, y = v.y / 0.625f;
                if (v.u != (x - 8 * gx) / 8 || v.v != (y - 8 * gy) / 8 || v.u < 0 || v.u > 1 || v.v < 0 || v.v > 1) return 5;
                const int ix = int(x), iy = int(y), ix1 = std::min(cellsX, ix + 1), iy1 = std::min(cellsY, iy + 1);
                const auto h = [&](int a, int b) { return heights[b * (cellsX + 1) + a]; };
                const double lx = x - ix, ly = y - iy;
                const double expected = (1 - ly) * ((1 - lx) * h(ix, iy) + lx * h(ix1, iy)) + ly * ((1 - lx) * h(ix, iy1) + lx * h(ix1, iy1));
                if (std::abs(v.z - expected / 64) > 0.0001) return 6;
            }
            std::printf("m %u %u %.9f\n", static_cast<unsigned>(mesh.vertices.size()), static_cast<unsigned>(mesh.indices.size() / 3), area);
        }
    }
}
