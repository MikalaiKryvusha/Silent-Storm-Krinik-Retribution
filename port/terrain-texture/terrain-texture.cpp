#include "terrain-texture.h"

#include "terrain-storage.h"

namespace kr {
bool decodeTerrainTexture(const std::uint8_t* bytes, std::size_t size, TerrainTexture& image)
{
    return decodeTerrainTextureMip(bytes, size, 0, image);
}

namespace {
bool readTexture(const std::uint8_t* bytes, std::size_t size, KrTerrainStage::CSWTextureData& texture)
{
    // Keep malformed dimensions out of the legacy row allocator. This bounds all mip data
    // plus the RGBA copy used by the browser for the selected terrain texture.
    constexpr std::size_t maxBytes = 16 * 1024 * 1024;
    static_assert(sizeof(SMMPFileHeader) == 24 && sizeof(NGfx::SPixel8888) == 4, "MMP ABI mismatch");
    if (!bytes || size < sizeof(SMMPFileHeader) || size > maxBytes) return false;
    std::uint32_t format;
    std::memcpy(&format, bytes + offsetof(SMMPFileHeader, format), sizeof(format));
    if (format != NGfx::CF_A8R8G8B8) return false;

    CFixedMemStream stream(bytes, static_cast<int>(size));
    SMMPFileHeader header;
    stream.Read(&header, sizeof(header));
    if (header.dwSignature != MMP_SIGNATURE || header.nNumMipLevels <= 0) return false;
    std::size_t remaining = size - sizeof(header);
    int width = header.nSizeX;
    int height = header.nSizeY;
    for (int level = 0; level < header.nNumMipLevels; ++level) {
        if (width <= 0 || height <= 0 || width > 4096 || height > 4096) return false;
        const auto levelBytes = std::size_t(width) * height * sizeof(NGfx::SPixel8888);
        if (levelBytes > remaining) return false;
        remaining -= levelBytes;
        width >>= 1;
        height >>= 1;
    }
    if (remaining != 0) return false;

    KrTerrainStage::LoadTextureData<NGfx::SPixel8888>(&texture, header.nNumMipLevels, header.nSizeX, header.nSizeY, &stream);
    return true;
}

TerrainTexture copyMip(const KrTerrainStage::CSWTextureData& texture, int level)
{
    TerrainTexture decoded;
    const auto& pixels = texture.mips[level];
    decoded.width = pixels.GetXSize();
    decoded.height = pixels.GetYSize();
    decoded.mipLevels = static_cast<int>(texture.mips.size());
    decoded.rgba.reserve(std::size_t(decoded.width) * decoded.height * 4);
    for (int y = 0; y < decoded.height; ++y) {
        for (int x = 0; x < decoded.width; ++x) {
            const auto pixel = pixels[y][x];
            decoded.rgba.push_back(static_cast<std::uint8_t>(pixel.r));
            decoded.rgba.push_back(static_cast<std::uint8_t>(pixel.g));
            decoded.rgba.push_back(static_cast<std::uint8_t>(pixel.b));
            decoded.rgba.push_back(static_cast<std::uint8_t>(pixel.a));
        }
    }
    return decoded;
}
}

bool decodeTerrainTextureMip(const std::uint8_t* bytes, std::size_t size, int mip, TerrainTexture& image)
{
    KrTerrainStage::CSWTextureData texture;
    if (mip < 0 || !readTexture(bytes, size, texture) || static_cast<std::size_t>(mip) >= texture.mips.size()) return false;
    image = copyMip(texture, mip);
    return true;
}

bool decodeTerrainTextureMips(const std::uint8_t* bytes, std::size_t size, std::vector<TerrainTexture>& levels)
{
    KrTerrainStage::CSWTextureData texture;
    if (!readTexture(bytes, size, texture)) return false;
    std::vector<TerrainTexture> result;
    for (std::size_t i = 0; i < texture.mips.size(); ++i) result.push_back(copyMip(texture, static_cast<int>(i)));
    levels = std::move(result);
    return true;
}
}
