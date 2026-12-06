#pragma once

#include "Main/SWRectLayout.h"
#include <cstdint>
#include <utility>

namespace kr_layout {
using DWORD = std::uint32_t;
using std::vector;
struct SRand {
    struct {
        std::uint32_t nSeed;
    } seed; // 32-bit wrap in the retained Win32 recurrence.
    explicit SRand(std::uint32_t initial) : seed{initial} {}
    int Get(int nMax);
};
namespace NDb {
struct CTerrainTile {
    int id, texture, mask, nPriority, nTextureVariants, nMaskVariants;
    int GetRecordID() const { return id; }
};
}
struct TypeMap {
    struct Rows {
        const std::uint8_t* data;
        std::size_t stride;
        const std::uint8_t* operator[](int y) const { return data + y * stride; }
    } typeMap;
};
struct Layer {
    int texture, mask;
    vector<CSWRectLayout::Rect> baseRects, maskedRects;
};
void planGroup(vector<NDb::CTerrainTile*>& tiles, const TypeMap* info, const CTRect<int>& region,
               std::uint32_t seed, vector<Layer>& result);
}
