// Types required by the staged generic NGfx definitions for the solid-quad probe.
// [TESTED: 2026-12-06 · staged NGfx definitions linked and exercised in Chromium · testcases/reports/2026-12-06_ngfx_wasm.md]
#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

using std::vector;
using WORD = std::uint16_t;
#define ASSERT(expression) assert(expression)

template<class T> T Min(T lhs, T rhs) { return std::min(lhs, rhs); }

struct CVec2 {
    float x, y;
    CVec2(float width, float height) : x(width), y(height) {}
};

struct CVec4 { float x, y, z, w; };
template<class T> struct CTRect { T x1, y1, x2, y2; };

struct STriangle {
    WORD a, b, c;
    STriangle() = default;
    STriangle(WORD first, WORD second, WORD third) : a(first), b(second), c(third) {}
};
static_assert(sizeof(STriangle) == 6);

namespace NGfx {

struct STriangleList {
    const STriangle* triangles = nullptr;
    int count = 0;
    int base = 0;

    STriangleList() = default;
    STriangleList(const STriangle* data, int length, int offset) : triangles(data), count(length), base(offset) {}
};

enum Combine { COMBINE_NONE, COMBINE_MUL };
inline constexpr int QRM_SOLID = 4;
struct SPixel8888 { std::uint32_t color; };

struct CRenderContext {
    int registerId = -1;
    Combine blend = COMBINE_NONE;
    void SetRegister(int id) { registerId = id; }
    void SetAlphaCombine(Combine combine) { blend = combine; }
};

class C2DQuadsRenderer {
public:
    C2DQuadsRenderer(const CRenderContext& context, const CVec2& screen, int mode);
    ~C2DQuadsRenderer();
    void AddRect(const CTRect<float>& rect, const void* texture, const CTRect<float>& source, SPixel8888 color);

private:
    CRenderContext context_;
    CVec2 screen_;
    int mode_;
    bool pending_ = false;
    CTRect<float> rect_{};
    SPixel8888 color_{};
};

void GetRegisterSize(CTRect<float>* rect);
std::uint32_t GetDWORDColor(const CVec4& color);
void MakeQuadTriList(int rectangles, STriangleList* result);
void ModulateRegister(CRenderContext* context, int destination, const CVec4& color);

} // namespace NGfx
