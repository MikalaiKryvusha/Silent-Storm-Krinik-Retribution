#include "terrain-layout.h"
#include "layout-native.h"
#include "Main/Render.h"

#include <algorithm>
#include <array>

namespace kr {
namespace {
using namespace kr_layout;
constexpr int groupCells = 8;
constexpr int cellPixels = 32;
constexpr int side = groupCells * cellPixels;
using Tile = NDb::CTerrainTile;

// Columnar TerrainTiles table 14 in Nival's ae92317 game.db, visited in its
// native hash iteration order. Even absent tile types advance the region RNG.
constexpr std::array<Tile, 11> terrainTiles{{
    // ID, diffuse, mask, priority, diffuse variants, mask variants
    {79, 1971, 1981, 1, 4, 3},
    {80, 2662, 1981, 1, 4, 3},
    {69, 663, 1716, 9, 4, 3},
    {70, 671, 1716, 9, 4, 3},
    {71, 672, 1716, 0, 4, 3},
    {72, 673, 1716, 0, 4, 3},
    {73, 674, 1716, 0, 4, 3},
    {74, 1913, 1716, 9, 4, 3},
    {75, 1970, 1716, 9, 4, 3},
    {76, 1971, 1716, 1, 4, 3},
    {11, 10, 1716, 0, 1, 1},
}};
const TerrainAtlasView* findAtlas(const TerrainAtlasView* atlases, std::size_t count, int id)
{
    for (std::size_t i = 0; i < count; ++i) {
        const auto& atlas = atlases[i];
        if (atlas.id != id) continue;
        if (!atlas.rgba || atlas.width < 1 || atlas.height < 1 || atlas.width > 4096 || atlas.height > 4096 ||
            atlas.size != std::size_t(atlas.width) * atlas.height * 4) return nullptr;
        return &atlas;
    }
    return nullptr;
}

struct Point {
    int x, y;
};
// Axis-aligned rectangles reduce the software rasterizer's texture gradients
// to exact integer steps. Retain its orientation and half-texel convention.
struct Sampler {
    const TerrainAtlasView& atlas;
    int startU, startV, ux, uy, vx, vy;
    Sampler(const TerrainAtlasView& a, const CSWRectLayout::STextureCoord& texture, int level) : atlas(a)
    {
        const auto& rect = texture.rcTexRect;
        Point corners[4];
        ApplyRectOrient(texture.eOrient, Point{rect.x1, rect.y1}, Point{rect.x2, rect.y2}, corners);
        const int scale = 1 << level;
        CVec4 u{float(corners[3].x - corners[0].x) / cellPixels, float(corners[1].x - corners[0].x) / cellPixels, 0, float(corners[0].x)};
        CVec4 v{float(corners[3].y - corners[0].y) / cellPixels, float(corners[1].y - corners[0].y) / cellPixels, 0, float(corners[0].y)};
        STextureMapping gradient;
        gradient.SetGradient(u, v);
        startU = static_cast<int>(gradient.ptDU.w / scale);
        startV = static_cast<int>(gradient.ptDV.w / scale);
        ux = static_cast<int>(u.x) / scale;
        uy = static_cast<int>(u.y) / scale;
        vx = static_cast<int>(v.x) / scale;
        vy = static_cast<int>(v.y) / scale;
    }
    const std::uint8_t* get(int x, int y) const
    {
        const int u = (startU + ux * x + uy * y) & (atlas.width - 1);
        const int v = (startV + vx * x + vy * y) & (atlas.height - 1);
        return atlas.rgba + 4 * (v * atlas.width + u);
    }
};
}

bool bakeTerrainGroup(const std::uint8_t* tiles, std::size_t tileCount, int cellsX, int cellsY,
                      int groupX, int groupY, const TerrainAtlasView* atlases, std::size_t atlasCount,
                      std::vector<std::uint8_t>& rgba)
{
    if (!tiles || !atlases || cellsX < groupCells || cellsY < groupCells || groupX < 0 || groupY < 0 ||
        groupX > (cellsX - groupCells) / groupCells || groupY > (cellsY - groupCells) / groupCells ||
        (std::uint64_t(cellsX) + 1) * (std::uint64_t(cellsY) + 1) != tileCount) return false;
    const int left = groupX * groupCells, top = groupY * groupCells;
    const TypeMap info{{tiles, static_cast<std::size_t>(cellsX) + 1}};
    for (int dy = 0; dy <= groupCells; ++dy) {
        for (int dx = 0; dx <= groupCells; ++dx) {
            const int id = info.typeMap[top + dy][left + dx];
            if (std::none_of(terrainTiles.begin(), terrainTiles.end(), [id](const Tile& t) { return t.id == id; })) return false;
        }
    }
    auto records = terrainTiles;
    std::vector<Tile*> sorted;
    for (auto& tile : records) sorted.push_back(&tile);
    std::vector<Layer> layers;
    planGroup(sorted, &info, {left, top, left + groupCells, top + groupCells}, std::uint32_t(top) * cellsX + left, layers);
    std::vector<std::uint8_t> result(side * side * 4);
    for (const Layer& layer : layers) {
        const auto* diffuse = findAtlas(atlases, atlasCount, layer.texture);
        if (!diffuse) return false;
        const bool checker = layer.texture == 10 && diffuse->width == 128 && diffuse->height == 128;
        if (!checker && (diffuse->width != 256 || diffuse->height != (layer.texture == 10 ? 256 : 64))) return false;
        for (const auto& rect : layer.baseRects) {
            const Sampler color(*diffuse, rect.diffuse, 0);
            for (int y = 0; y < cellPixels; ++y) {
                for (int x = 0; x < cellPixels; ++x) {
                    auto* dst = &result[((rect.y + y) * side + rect.x + x) * 4];
                    std::copy_n(color.get(x, y), 4, dst);
                }
            }
        }
        if (layer.maskedRects.empty()) continue;
        const auto* mask = findAtlas(atlases, atlasCount, layer.mask);
        if (!mask || mask->width != 128 || mask->height != 128) return false;
        for (const auto& rect : layer.maskedRects) {
            const Sampler color(*diffuse, rect.diffuse, 0), weights(*mask, rect.mask, 1);
            for (int y = 0; y < cellPixels; ++y) {
                for (int x = 0; x < cellPixels; ++x) {
                    auto* dst = &result[((rect.y + y) * side + rect.x + x) * 4];
                    const auto* src = color.get(x, y);
                    const auto* maskPixel = weights.get(x, y);
                    for (int c = 0; c < 3; ++c) dst[c] = (src[c] * maskPixel[c] + dst[c] * (256 - maskPixel[c])) >> 8;
                }
            }
        }
    }
    rgba = std::move(result);
    return true;
}
}
