#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace kr_layout {
using std::swap;
struct CVec2 { float x, y; };
struct CVec3 {
    float x, y, z;
    CVec3() = default;
    CVec3(float x, float y, float z) : x(x), y(y), z(z) {}
    CVec3(CVec2 xy, float z) : CVec3(xy.x, xy.y, z) {}
};
inline CVec3 operator+(CVec3 a, CVec3 b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
inline CVec3 operator-(CVec3 a, CVec3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline int Float2Int(float x) {
    // CVT/FIST returns the integer-indefinite value for out-of-range input.
    if (!(x >= -2147483648.0F && x < 2147483648.0F)) return std::numeric_limits<int>::min();
    return static_cast<int>(std::nearbyint(x));
}
void spotQuad(CVec3 (&vertices)[4], CVec2 origin, CVec2 size, float angle);
}
