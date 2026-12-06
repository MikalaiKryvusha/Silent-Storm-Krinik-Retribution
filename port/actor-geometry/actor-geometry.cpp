#include "actor-geometry.h"

#include <cmath>
#include <cstring>
#include <utility>
#include "../geometry-record/native-geometry.h"

namespace kr {
namespace {
using namespace kr_actor;
bool validWeights(const std::vector<SLoadVertexWeight>& weights, int count, unsigned boneCount)
{
    // ConvertWeights advances exactly one vertex when the source ID changes.
    int last = -1;
    for (const auto& w : weights) {
        if (w.nVertex < 0 || w.nVertex >= count || w.nVertex < last || w.nVertex > last + 1 ||
            w.nBone < 0 || static_cast<unsigned>(w.nBone) >= boneCount ||
            !std::isfinite(w.fWeight) || w.fWeight < 0 || w.fWeight > 1) return false;
        last = w.nVertex;
    }
    return last == count - 1;
}
}

bool decodeActorPart(const std::uint8_t* bytes, std::size_t size, unsigned boneCount, ActorPart& output)
{
    using namespace kr_actor;
    if (!boneCount || boneCount > 256) return false;
    std::vector<SLoadVertex> vertices;
    SPolygonIndices polygons;
    std::vector<SLoadVertexWeight> rawWeights;
    if (!kr_geometry::read(bytes, size, vertices, polygons, &rawWeights)) return false;
    const int count = static_cast<int>(vertices.size());
    if (!validWeights(rawWeights, count, boneCount)) return false;
    std::vector<SVertexWeight> skin;
    ConvertWeights(&skin, rawWeights, count);

    ActorPart result;
    result.vertices.reserve(vertices.size());
    for (int i = 0; i < count; ++i) {
        ActorVertex vertex{};
        if (!kr_geometry::attributes(vertices[i], vertex)) return false;
        std::copy_n(skin[i].fWeights, 4, vertex.weights.begin());
        std::copy_n(skin[i].cBoneIndices, 4, vertex.bones.begin());
        result.vertices.push_back(vertex);
    }
    kr_geometry::triangles(polygons, result.indices);
    output = std::move(result);
    return true;
}
}
