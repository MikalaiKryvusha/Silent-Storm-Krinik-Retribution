#include "static-geometry.h"
#include "../geometry-record/native-geometry.h"

namespace kr {
bool decodeStaticPart(const std::uint8_t* bytes, std::size_t size, StaticMesh& output)
{
    std::vector<kr_actor::SLoadVertex> vertices;
    kr_actor::SPolygonIndices polygons;
    if (!kr_geometry::read(bytes, size, vertices, polygons, nullptr)) return false;
    StaticMesh result;
    result.vertices.resize(vertices.size());
    for (std::size_t i = 0; i < vertices.size(); ++i)
        if (!kr_geometry::attributes(vertices[i], result.vertices[i])) return false;
    kr_geometry::triangles(polygons, result.indices);
    output = std::move(result);
    return true;
}
}
