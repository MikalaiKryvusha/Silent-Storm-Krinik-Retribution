#include "terrain-spots.h"
#include "Main/Render.h"

#include <algorithm>
#include <cmath>

namespace kr {
namespace {
using namespace kr_layout;
constexpr int side = 256;
constexpr float groupWorldSize = 8 * 0.625F;

class SpotRaster final : public CRasterizer<SpotRaster> {
public:
    explicit SpotRaster(std::vector<std::uint8_t>& destination) : output(destination) {}

    void draw(const SpotTexture& texture, const CVec3 (&v)[4]) {
        SGradientMatrix gradient;
        PrepareGradientMatrix(&gradient, v[0], v[1], v[2]);
        CVec4 u{}, w{};
        CalcGradient(gradient, &u, 0, 0, static_cast<float>(texture.front().width));
        CalcGradient(gradient, &w, 0, static_cast<float>(texture.front().height), static_cast<float>(texture.front().height));
        mapping.SetGradient(u, w);
        // STextureIterator::Init selects the mip from the horizontal span derivatives.
        level = 0;
        float du = mapping.ptDU.x, dv = mapping.ptDV.x;
        while ((std::abs(du) > 1.9F || std::abs(dv) > 1.9F) && level + 1 < texture.size()) {
            du *= 0.5F;
            dv *= 0.5F;
            ++level;
        }
        source = &texture[level];
        RasterNoClip(v[0], v[1], v[2]);
        RasterNoClip(v[0], v[2], v[3]);
    }

    bool DoRenderBackface() const { return true; }
    void ClipVertical(int* first, int* middle, int* end) const {
        *first = std::max(*first, 0);
        *middle = std::min(*middle, side);
        *end = std::min(*end, side);
    }
    void ClipHorizontal(int* first, int* end) const {
        *first = std::max(*first, 0);
        *end = std::min(*end, side);
    }
    void RasterSpan(int y, int left, int right, float, float, int) {
        const float scale = std::ldexp(65536.0F, -static_cast<int>(level));
        const auto& u = mapping.ptDU;
        const auto& v = mapping.ptDV;
        std::uint32_t x16 = Float2Int((u.w + left * u.x + y * u.y) * scale);
        std::uint32_t y16 = Float2Int((v.w + left * v.x + y * v.y) * scale);
        const std::uint32_t dx = Float2Int(u.x * scale), dy = Float2Int(v.x * scale);
        for (int x = left; x < right; ++x, x16 += dx, y16 += dy) {
            const auto sx = (x16 >> 16) & (source->width - 1);
            const auto sy = (y16 >> 16) & (source->height - 1);
            const auto* src = source->rgba.data() + 4 * (sy * source->width + sx);
            auto* dst = output.data() + 4 * (y * side + x);
            // Scalar equivalent of CTrueColorRender's MMX premultiplied-alpha span.
            const int alpha = (src[3] * 257) >> 1;
            for (int channel = 0; channel < 4; ++channel) {
                const int old = dst[channel];
                dst[channel] = static_cast<std::uint8_t>(std::min(255, src[channel] + old - ((old * 2 * alpha) >> 16)));
            }
        }
    }
private:
    std::vector<std::uint8_t>& output;
    STextureMapping mapping{};
    const TerrainTexture* source = nullptr;
    std::size_t level = 0;
};
}

bool bakeTerrainSpots(int groupX, int groupY, const std::vector<TerrainSpot>& spots,
                      const std::map<int, int>& materials, const std::map<int, SpotTexture>& textures,
                      std::vector<std::uint8_t>& rgba) {
    if (rgba.size() != side * side * 4) return false;
    for (const auto& entry : textures) {
        if (entry.second.empty()) return false;
        int width = entry.second.front().width, height = entry.second.front().height;
        for (const auto& mip : entry.second) {
            if (width < 1 || height < 1 || width > 4096 || height > 4096 || (width & (width - 1)) ||
                (height & (height - 1)) || mip.width != width || mip.height != height ||
                mip.rgba.size() != static_cast<std::size_t>(width) * height * 4) return false;
            width /= 2;
            height /= 2;
        }
    }
    SpotRaster raster(rgba);
    constexpr float scale = side / groupWorldSize;
    for (const auto& spot : spots) {
        if (spot.material <= 0 || !spot.width || !spot.height) continue;
        const auto material = materials.find(spot.material);
        if (material == materials.end()) return false;
        if (material->second == 0) continue; // GetSpotTextures: material has no diffuse texture.
        const auto texture = textures.find(material->second);
        if (texture == textures.end() || texture->second.empty()) return false;
        CVec3 v[4];
        spotQuad(v, {(spot.x - groupX * groupWorldSize) * scale, (spot.y - groupY * groupWorldSize) * scale},
                 {spot.width * scale, spot.height * scale}, spot.angle);
        const auto outside = [&](auto test) { return std::all_of(v, v + 4, test); };
        if (outside([](CVec3 p) { return p.x <= 0; }) || outside([](CVec3 p) { return p.x >= side; }) ||
            outside([](CVec3 p) { return p.y <= 0; }) || outside([](CVec3 p) { return p.y >= side; })) continue;
        for (const auto p : v) {
            // The retained 16.16 edge walker uses signed 32-bit coordinates.
            if (!(std::abs(p.x) < 32767 && std::abs(p.y) < 32767)) return false;
        }
        raster.draw(texture->second, v);
    }
    return true;
}
}
