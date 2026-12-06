#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
struct ActorVertex {
    std::array<float, 3> position, normal;
    std::array<float, 2> uv;
    std::array<float, 4> weights;
    std::array<std::uint8_t, 4> bones;
};

struct ActorPart {
    std::vector<ActorVertex> vertices;
    std::vector<std::uint16_t> indices;
};

// Decode one uncompressed, skinned Jan03 Geometries record, up to 16 MiB.
// Positions are in model-local bind space. Indices address the supplied part.
// boneCount is the number of inverse bind poses. Invalid input leaves output intact.
bool decodeActorPart(const std::uint8_t* bytes, std::size_t size, unsigned boneCount, ActorPart& output);
}
