#pragma once
#include <array>
#include <cmath>
#include <cstring>
#include "actor-native.h"

namespace kr_geometry {
using namespace kr_actor;
struct Bytes {
    const std::uint8_t* data = nullptr;
    std::size_t size = 0;
};

// Verify framing and declared counts before the pinned saver allocates its vectors.
template <std::size_t N>
bool fields(Bytes data, std::array<Bytes, N>& result)
{
    while (data.size != 0) {
        if (data.size < 2) return false;
        const auto tag = data.data[0];
        const unsigned width = (data.data[1] & 1) ? 4 : 1;
        if (tag >= N || result[tag].data || data.size < width + 1) return false;
        std::uint32_t encoded = 0;
        std::memcpy(&encoded, data.data + 1, width);
        const std::size_t length = encoded >> 1;
        const std::size_t header = width + 1;
        if (length > data.size - header) return false;
        result[tag] = {data.data + header, length};
        data.data += header + length;
        data.size -= header + length;
    }
    return true;
}

inline bool validVector(Bytes bytes, std::size_t stride, unsigned maxCount)
{
    std::array<Bytes, 3> children{};
    if (!fields(bytes, children) || children[0].data || children[1].size != 4) return false;
    std::uint32_t count;
    std::memcpy(&count, children[1].data, sizeof(count));
    return count > 0 && count <= maxCount && children[2].size == count * stride;
}

inline bool validLayout(Bytes bytes, bool skinned)
{
    std::array<Bytes, 5> top{};
    std::array<Bytes, 6> data{};
    if (!fields(bytes, top) || !top[0].data || top[0].size || !top[2].data || top[2].size ||
        top[3].data || !fields(top[1], data) || data[0].data) return false;
    if (top[4].data) {
        std::uint32_t version;
        if (top[4].size != sizeof(version)) return false;
        std::memcpy(&version, top[4].data, sizeof(version));
        if (version > 1) return false;
    }
    return validVector(data[1], sizeof(SLoadVertex), 65536) &&
           validVector(data[2], sizeof(WORD), 65535) &&
           validVector(data[3], sizeof(WORD), 65535) &&
           (skinned ? validVector(data[5], sizeof(SLoadVertexWeight), 65536 * 4) : !data[5].data);
}

inline bool validTopology(const SPolygonIndices& polygons, std::size_t count)
{
    if (polygons.polys.size() < 2 || polygons.polys.front() != 0 ||
        polygons.polys.back() != polygons.indices.size()) return false;
    for (std::size_t i = 1; i < polygons.polys.size(); ++i) {
        if (polygons.polys[i] - polygons.polys[i - 1] < 3) return false;
    }
    for (auto index : polygons.indices)
        if (index >= count) return false;
    return true;
}

inline bool read(const std::uint8_t* bytes, std::size_t size, std::vector<SLoadVertex>& vertices,
                 SPolygonIndices& polygons, std::vector<SLoadVertexWeight>* weights)
{
    static_assert(sizeof(SLoadVertex) == 60 && sizeof(SLoadVertexWeight) == 12, "Unexpected Jan03 vertex ABI");
    if (!bytes || size == 0 || size > 16 * 1024 * 1024 || !validLayout({bytes, size}, weights != nullptr)) return false;
    CFixedMemStream input(bytes, static_cast<int>(size));
    try {
        CStructureSaver saver(input, CStructureSaver::READ);
        saver.Add(1, &vertices);
        saver.Add(2, &polygons.indices);
        saver.Add(3, &polygons.polys);
        if (weights) saver.Add(5, weights);
    } catch (const SFileIOError&) {
        return false;
    }
    return validTopology(polygons, vertices.size());
}

template <class TVertex>
bool attributes(const SLoadVertex& source, TVertex& vertex)
{
    vertex.position = {source.pos.x, source.pos.y, source.pos.z};
    vertex.normal = {source.normal.x, source.normal.y, source.normal.z};
    vertex.uv = {source.tex.u, source.tex.v};
    for (float f : vertex.position)
        if (!std::isfinite(f)) return false;
    for (float f : vertex.normal)
        if (!std::isfinite(f)) return false;
    for (float f : vertex.uv)
        if (!std::isfinite(f)) return false;
    return true;
}

inline void triangles(const SPolygonIndices& polygons, std::vector<std::uint16_t>& indices)
{
    std::vector<STriangle> faces;
    polygons.GetTriangles(&faces);
    indices.reserve(faces.size() * 3);
    for (const auto& t : faces) indices.insert(indices.end(), {t.i1, t.i2, t.i3});
}
}
