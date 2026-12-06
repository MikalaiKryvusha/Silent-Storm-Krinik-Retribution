#pragma once

#include "terrain-mesh.h"
#include "Misc/Geom.h"

// Inputs and outputs used by the retained no-hole branch of the original terrain builder.
namespace kr_mesh {
struct CVec3 {
    float x, y, z;
    CVec3(float x, float y, float z) : x(x), y(y), z(z) {}
};
struct HeightRows {
    const std::uint16_t* samples;
    std::size_t stride;
    const std::uint16_t* operator[](int y) const { return samples + y * stride; }
};
struct HeightInfo {
    HeightRows heightMap;
};
struct Part {
    std::vector<CVec3> verts;
    std::vector<STriangle> faces;
};
struct Projected {
    struct {
        float x, y, z;
    } pos;
    struct {
        float u, v;
    } tex;
};

void buildPart(const CTRect<int>& region, const HeightInfo& heights, Part* part);
void projectVertex(Projected* out, const CVec3& point, const CTRect<int>& region);
}
