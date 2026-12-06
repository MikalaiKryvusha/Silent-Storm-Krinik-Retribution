#pragma once

#include "FileIO/StdAfx.h"
#include "FileIO/Streams.h"
#include "Main/GPixelFormat.h"
#include "Main/mmpFormat.h"
#include "Misc/2Darray.h"

inline int Max(int a, int b) { return std::max(a, b); }

namespace KrTerrainStage {
// The retained loader uses only the mip storage of the original CSWTextureData.
struct CSWTextureData {
    std::vector<CArray2D<NGfx::SPixel8888>> mips;
};
template <class TPixel>
void LoadTextureData(CSWTextureData*, int, int, int, CDataStream*);
}
