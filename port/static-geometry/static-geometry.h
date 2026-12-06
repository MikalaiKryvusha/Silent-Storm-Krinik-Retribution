#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
struct StaticVertex {
    std::array<float, 3> position, normal;
    std::array<float, 2> uv;
};
struct StaticMesh {
    std::vector<StaticVertex> vertices;
    std::vector<std::uint16_t> indices;
};
// Read one uncompressed, unskinned Jan03 Geometries material part (up to 16 MiB).
// The vertices are model local. Apply the saved CSimplePart world transform once.
bool decodeStaticPart(const std::uint8_t* bytes, std::size_t size, StaticMesh& output);
}
