#pragma once

#include "terrain-holes.h"
#include "Misc/Geom.h"
#include "Misc/Ring.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <list>
#include <unordered_map>

namespace kr_holes {
using kr_mesh::CTRect;
using kr_mesh::STriangle;
using kr_mesh::WORD;
using std::list;
using std::swap;
using std::unordered_map;
using std::vector;
template <class T>
T Min(T a, T b) { return std::min(a, b); }
template <class T>
T Max(T a, T b) { return std::max(a, b); }
constexpr float FP_EPS = 1e-5f, FP_2PI = 6.28318531f;
inline int Float2Int(float x) { return static_cast<int>(std::nearbyint(x)); }
#define ASSERT(x) assert(x)
inline void DebugTrace(const char*, ...) {}

struct CVec2 {
    float x{}, y{};
    CVec2() = default;
    CVec2(float x, float y) : x(x), y(y) {}
    bool operator==(const CVec2& b) const { return x == b.x && y == b.y; }
    CVec2 operator+(const CVec2& b) const { return {x + b.x, y + b.y}; }
    CVec2 operator-(const CVec2& b) const { return {x - b.x, y - b.y}; }
    CVec2 operator-() const { return {-x, -y}; }
};
inline CVec2 operator*(float f, CVec2 p) { return {f * p.x, f * p.y}; }
struct CVec3 {
    float x{}, y{}, z{};
    CVec3() = default;
    CVec3(float x, float y, float z) : x(x), y(y), z(z) {}
    CVec3 operator-(const CVec3& b) const { return {x - b.x, y - b.y, z - b.z}; }
    CVec3 operator^(const CVec3& b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    bool operator==(const CVec3& b) const { return x == b.x && y == b.y && z == b.z; }
};
struct SVec3Hash {
    int operator()(const CVec3& p) const
    {
        static_assert(sizeof(CVec3) == 12, "three packed coordinates");
        std::uint32_t words[3];
        std::memcpy(words, &p, sizeof(words));
        return static_cast<int>(words[0] ^ words[1] ^ words[2]);
    }
};
#include "Main/PolyUtils.h"
struct STessPoint {
    float fNormal;
    CVec3 vPoint;
    int nIndex;
    STessPoint(float normal, CVec3 pos, int index) : fNormal(normal), vPoint(pos), nIndex(index) {}
};
struct STerrainInfo {
    int nWidth, nHeight;
    struct Rows {
        const std::uint16_t* samples;
        int width, height;
        int GetXSize() const { return width; }
        int GetYSize() const { return height; }
        const std::uint16_t* operator[](int y) const { return samples + std::size_t(y) * width; }
    } heightMap;
};
struct CTerrainPart {
    vector<CVec3> verts;
    vector<STriangle> faces;
};
void MergePositions(vector<WORD>*, vector<CVec3>*);
void FilterTrinagles(vector<STriangle>*, const vector<WORD>&);
inline void MergePoints(CTerrainPart* part)
{
    vector<WORD> indices;
    MergePositions(&indices, &part->verts);
    FilterTrinagles(&part->faces, indices);
}
inline bool indicesFit(const TPolygonsList& polygons)
{
    std::size_t remaining = 65536; // STriangle addresses up to 65535 before the weld pass.
    for (const auto& polygon : polygons) {
        if (polygon.size() > remaining) return false;
        remaining -= polygon.size();
    }
    return true;
}
bool makeTop(const CTRect<int>& region, const STerrainInfo& info, const TPolygonsList& loops, CTerrainPart* part);
TPolygonsList groundLoops(const CTRect<int>& region, const kr::TerrainHole* holes, std::size_t count);
}
