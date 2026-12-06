// Win32-only neutral face and rigid head attachment conversion.
#include "actor-native.h"
#include "actor-geometry.h"
#include "LifeStudioHeadAPIInit.h"
#include "LifeStudioHeadAPIMMTS.h"

#include <array>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace {
using namespace kr_actor;
constexpr int attachment = 46; // Browser palette entry after the 46 original skin matrices.
using Vertices = std::vector<SLoadVertex>;
struct CopyPair {
    int from, to;
};

void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

void writePart(const char* path, Vertices& vertices, SPolygonIndices& polygons)
{
    std::vector<SLoadVertexWeight> weights;
    for (std::size_t i = 0; i < vertices.size(); ++i)
        weights.push_back({1, static_cast<int>(i), attachment});

    CMemoryStream encoded;
    {
        CStructureSaver saver(encoded, CStructureSaver::WRITE);
        saver.Add(1, &vertices);
        saver.Add(2, &polygons.indices);
        saver.Add(3, &polygons.polys);
        saver.Add(5, &weights);
    }
    kr::ActorPart checked;
    require(kr::decodeActorPart(encoded.GetBuffer(), encoded.GetSize(), attachment + 1, checked), "generated part failed validation");
    CFileStream output;
    output.OpenWrite(path);
    output.Write(encoded.GetBuffer(), encoded.GetSize());
    std::printf("%s: %u vertices, %u triangles\n", path, static_cast<unsigned>(checked.vertices.size()),
                static_cast<unsigned>(checked.indices.size() / 3));
}

void bakeFace(const char* head, const char* treePath, const char* output)
{
    std::vector<CMemoryStream> segments;
    std::vector<int> counts, ends;
    std::vector<CopyPair> copies;
    std::vector<CVec2> uv;
    std::vector<WORD> indices;
    CFileStream src;
    src.OpenRead(head);
    {
        // Same typed fields as CHeadMeshLoader::Recalc.
        CStructureSaver read(src, CStructureSaver::READ);
        read.Add(1, &segments);
        read.Add(2, &counts);
        read.Add(3, &copies);
        read.Add(4, &uv);
        read.Add(5, &indices);
        read.Add(6, &ends);
    }
    require(segments.size() == 1 && counts.size() == 1 && counts[0] == 419 && uv.size() == 447,
            "unexpected single-segment neutral face layout");
    using namespace LifeStudioHeadAPI;
    Init();
    const auto releaseTree = [](IMMTree* t) { t->Destroy(); };
    const auto releaseAnimator = [](IAnimator* a) { a->Destroy(); };
    std::unique_ptr<IMMTree, decltype(releaseTree)> tree(IMMTree::Create(), releaseTree);
    std::unique_ptr<IAnimator, decltype(releaseAnimator)> anim(IAnimator::Create(), releaseAnimator);
    require(tree && anim, "cannot create native head objects");
    require(anim->Load(reinterpret_cast<const char*>(segments[0].GetBuffer()), segments[0].GetSize()), "cannot load head segment");
    require(tree->Load(treePath) && tree->RootMacroMuscle(), "cannot load tree.mma");
    anim->RegisterMacroMuscle(tree->RootMacroMuscle());
    require(anim->VerticesCount() == counts[0], "LifeStudio segment vertex count mismatch");
    std::vector<std::array<float, 3>> xyz(uv.size());
    anim->ClearAllMacroMuscles();
    anim->ComputePhysics();
    anim->FillUnused(true);
    require(anim->Process(xyz[0].data(), 3), "native head processing failed");
    for (const auto& pair : copies) {
        require(pair.from >= 0 && pair.from < counts[0] && pair.to >= counts[0] &&
                    static_cast<std::size_t>(pair.to) < xyz.size(),
                "invalid head seam");
        xyz[pair.to] = xyz[pair.from];
    }
    Vertices vertices(uv.size());
    for (std::size_t i = 0; i < uv.size(); ++i) {
        const auto& p = xyz[i];
        // LSHead.cpp:466 and GView.cpp:853. Euler argument two is rotation about Z
        // in Main/Transform.cpp. Glasses bypass this face-only conversion.
        vertices[i].pos = {p[1] * 0.014f, -p[0] * 0.014f - 0.035f, p[2] * 0.014f};
        vertices[i].tex = uv[i];
    }
    SPolygonIndices polygons;
    polygons.Clear();
    int start = 0;
    for (int end : ends) {
        require(end >= start + 3 && static_cast<std::size_t>(end) <= indices.size(), "invalid head polygon range");
        for (int j = start; j < end; ++j) require(indices[j] < vertices.size(), "invalid head index");
        polygons.indices.insert(polygons.indices.end(), indices.begin() + start, indices.begin() + start + 3);
        polygons.polys.push_back(static_cast<WORD>(polygons.indices.size()));
        // Native smoothing uses the first face and all seam indices in its range.
        const auto a = vertices[indices[start]].pos, b = vertices[indices[start + 1]].pos, c = vertices[indices[start + 2]].pos;
        const CVec3 u{b.x - a.x, b.y - a.y, b.z - a.z}, v{c.x - a.x, c.y - a.y, c.z - a.z};
        const CVec3 cross{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        const float length = std::hypot(cross.x, cross.y, cross.z);
        if (length > 0) {
            for (int j = start; j < end; ++j) {
                auto& n = vertices[indices[j]].normal;
                n.x += cross.x / length;
                n.y += cross.y / length;
                n.z += cross.z / length;
            }
        }
        start = end;
    }
    require(static_cast<std::size_t>(start) == indices.size(), "unused head indices");
    for (auto& vertex : vertices) {
        auto& n = vertex.normal;
        const float length = std::hypot(n.x, n.y, n.z);
        if (length > 0) {
            n.x /= length;
            n.y /= length;
            n.z /= length;
        }
    }
    writePart(output, vertices, polygons);
}

void bakeGlasses(const char* path, const char* output)
{
    CFileStream src;
    src.OpenRead(path);
    Vertices vertices;
    SPolygonIndices polygons;
    CStructureSaver saver(src, CStructureSaver::READ);
    saver.Add(1, &vertices);
    saver.Add(2, &polygons.indices);
    saver.Add(3, &polygons.polys);
    writePart(output, vertices, polygons);
}
}

int main(int argc, char** argv)
{
    try {
        if (argc == 5 && std::string(argv[1]) == "face") {
            bakeFace(argv[2], argv[3], argv[4]);
            return 0;
        }
        if (argc == 4 && std::string(argv[1]) == "rigid") {
            bakeGlasses(argv[2], argv[3]);
            return 0;
        }
        if (argc != 8) return 2;
        bakeFace(argv[1], argv[2], argv[5]);
        bakeGlasses(argv[3], argv[6]);
        bakeGlasses(argv[4], argv[7]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    } catch (const SFileIOError&) {
        std::fputs("native head input/output error\n", stderr);
        return 1;
    }
}
