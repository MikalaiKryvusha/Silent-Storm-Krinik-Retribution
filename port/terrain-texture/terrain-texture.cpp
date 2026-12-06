#include "terrain-texture.h"

#include "terrain-storage.h"

namespace kr {
bool decodeTerrainTexture(const std::uint8_t* bytes, std::size_t size, TerrainTexture& image)
{
    return decodeTerrainTextureMip(bytes, size, 0, image);
}

bool decodeTerrainTextureMip(const std::uint8_t* bytes, std::size_t size, int mip, TerrainTexture& image)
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
    if (header.dwSignature != MMP_SIGNATURE || mip < 0 || mip >= header.nNumMipLevels) return false;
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

    KrTerrainStage::CSWTextureData texture;
    KrTerrainStage::LoadTextureData<NGfx::SPixel8888>(&texture, header.nNumMipLevels, header.nSizeX, header.nSizeY, &stream);
    TerrainTexture decoded;
    const auto& pixels = texture.mips[mip];
    decoded.width = pixels.GetXSize();
    decoded.height = pixels.GetYSize();
    decoded.mipLevels = header.nNumMipLevels;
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
    image = std::move(decoded);
    return true;
}
}
