#include "actor-pose.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

namespace kr {
namespace {
using Bytes = PoseBytes;
constexpr std::size_t maxAssetBytes = 16 * 1024 * 1024;
constexpr std::size_t maxBones = 256;
constexpr std::size_t maxKeys = 16384;

bool next(Bytes& stream, unsigned& tag, Bytes& data)
{
    if (stream.size < 2) return false;
    tag = stream.data[0];
    const auto lengthWidth = (stream.data[1] & 1u) ? 4u : 1u;
    const auto header = 1u + lengthWidth;
    if (stream.size < header) return false;
    std::uint32_t length = 0;
    std::memcpy(&length, stream.data + 1, lengthWidth);
    length >>= 1;
    if (length > stream.size - header) return false;
    data = {stream.data + header, length};
    stream = {data.data + length, stream.size - header - length};
    return true;
}

bool field(Bytes stream, unsigned wanted, Bytes& result)
{
    result = {};
    while (stream.size != 0) {
        unsigned tag;
        Bytes part;
        if (!next(stream, tag, part)) return false;
        if (tag == wanted) {
            if (result.data) return false;
            result = part;
        }
    }
    return result.data != nullptr;
}

bool payload(Bytes bytes, Bytes& result)
{
    if (!bytes.data || bytes.size > maxAssetBytes) return false;
    Bytes objectTable, objectData;
    return field(bytes, 1, result) && field(bytes, 0, objectTable) && objectTable.size == 0 &&
           field(bytes, 2, objectData) && objectData.size == 0;
}

template <typename T>
bool value(Bytes stream, unsigned tag, T& result)
{
    Bytes part;
    if (!field(stream, tag, part) || part.size != sizeof(T)) return false;
    std::memcpy(&result, part.data, sizeof(T));
    return true;
}

template <typename T>
bool array(Bytes stream, unsigned tag, std::size_t limit, std::vector<T>& output)
{
    Bytes chunk, data;
    std::uint32_t count;
    if (!field(stream, tag, chunk) || !value(chunk, 1, count) || count > limit) return false;
    if (count == 0) return !field(chunk, 2, data) || data.size == 0;
    if (!field(chunk, 2, data) || data.size != count * sizeof(T)) return false;
    output.resize(count);
    std::memcpy(output.data(), data.data, data.size);
    return true;
}

template <std::size_t N>
bool finite(const std::array<float, N>& numbers)
{
    return std::all_of(numbers.begin(), numbers.end(), [](float n) { return std::isfinite(n); });
}

// Float4 order and quaternion interpolation are those of Misc/Geom.h.
struct Quaternion {
    float x, y, z, w;
    void Negate(const Quaternion& q)
    {
        x = -q.x;
        y = -q.y;
        z = -q.z;
        w = -q.w;
    }
    void Slerp(float factor, const Quaternion& p, const Quaternion& q);
    struct Matrix;
    void DecompEulerMatrix(Matrix* matrix) const;
};
struct Quaternion::Matrix {
    float _11, _12, _13, _14, _21, _22, _23, _24, _31, _32, _33, _34, _41, _42, _43, _44;
};
using CQuat = Quaternion;
using SHMatrix = Quaternion::Matrix;
struct CVec3 {
    float x, y, z;
};
struct KeyPair {
    int first, second;
    float blend;
};
struct NativePose {
    int nParent;
    CVec3 pos;
    Quaternion rot;
};
static_assert(sizeof(SHMatrix) == sizeof(ActorMatrix));
static_assert(sizeof(ActorRootKey) == 7 * sizeof(float));

#include "actor-pose-native.inl"

Quaternion asQuaternion(const std::array<float, 4>& q) { return {q[0], q[1], q[2], q[3]}; }
}

bool decodeActorRig(PoseBytes skeleton, PoseBytes binds, ActorRig& rig)
{
    ActorRig result;
    Bytes main, bones, bindPayload;
    std::uint8_t scaled;
    if (!payload(skeleton, main) || !field(main, 1, bones) || !value(main, 2, scaled) || scaled ||
        !payload(binds, bindPayload) || !array(bindPayload, 4, maxBones, result.inverseBinds) ||
        result.inverseBinds.empty()) return false;
    for (const auto& matrix : result.inverseBinds)
        if (!finite(matrix)) return false;
    while (bones.size != 0) {
        unsigned tag;
        Bytes entry;
        ActorBone bone{};
        if (result.bones.size() >= maxBones || !next(bones, tag, entry) || tag != 1 ||
            !value(entry, 2, bone.parent) || bone.parent < -1 ||
            bone.parent >= static_cast<int>(result.bones.size()) || !value(entry, 3, bone.position) ||
            !value(entry, 4, bone.rotation) || !value(entry, 5, bone.scale) ||
            !finite(bone.position) || !finite(bone.rotation) || !finite(bone.scale)) return false;
        result.bones.push_back(bone);
    }
    if (result.bones.size() < result.inverseBinds.size()) return false;
    rig = std::move(result);
    return true;
}

bool decodeActorClip(PoseBytes animation, const ActorRig& rig, ActorClip& clip)
{
    ActorClip result{};
    Bytes main, hdr;
    std::vector<std::uint32_t> indices;
    std::int32_t additional;
    std::uint8_t scaled;
    if (rig.bones.empty() || !payload(animation, main) || !field(main, 1, hdr) ||
        !array(hdr, 1, maxBones, indices) || !value(hdr, 2, result.length) ||
        !value(hdr, 3, result.framesPerSecond) || !value(hdr, 4, result.rootCount) ||
        !value(hdr, 5, result.rotationCount) || !value(hdr, 6, additional) ||
        !value(hdr, 7, scaled) || scaled || result.rootCount < 0 || result.rotationCount < 0 ||
        additional < 0 || !std::isfinite(result.length) || result.length < 0 ||
        result.length >= maxKeys || !std::isfinite(result.framesPerSecond) || result.framesPerSecond <= 0 ||
        static_cast<std::int64_t>(result.rootCount) + result.rotationCount + additional !=
            static_cast<std::int64_t>(indices.size())) return false;

    const auto frames = static_cast<std::size_t>(std::ceil(result.length)) + 1;
    if (!array(main, 2, frames * result.rootCount, result.roots) ||
        result.roots.size() != frames * result.rootCount ||
        !array(main, 3, frames * result.rotationCount, result.rotations) ||
        result.rotations.size() != frames * result.rotationCount) return false;
    for (const auto& root : result.roots)
        if (!finite(root.position) || !finite(root.rotation)) return false;
    for (const auto& rot : result.rotations)
        if (!finite(rot)) return false;
    // The pinned format groups keys by frame. Additional keys have parent, XYZ
    // and XYZW. Their skeleton slots must not influence the geometry's binds.
    Bytes extras, extraData;
    std::uint32_t extraCount;
    if (!field(main, 4, extras) || !value(extras, 1, extraCount) || extraCount != frames * additional ||
        (extraCount && (!field(extras, 2, extraData) || extraData.size != extraCount * 32u))) return false;
    result.channels.assign(rig.bones.size(), -1);
    for (std::size_t i = 0; i < indices.size(); ++i) {
        const auto bone = indices[i];
        if (bone >= rig.bones.size() || result.channels[bone] != -1) return false;
        if (i >= static_cast<std::size_t>(result.rootCount + result.rotationCount) &&
            bone < rig.inverseBinds.size()) return false;
        result.channels[bone] = static_cast<int>(i);
    }
    clip = std::move(result);
    return true;
}

bool sampleActorPalette(const ActorRig& rig, const ActorClip& clip, float progress,
                        std::vector<ActorMatrix>& palette, ActorMatrix* headPlacement)
{
    if (headPlacement && rig.inverseBinds.size() <= 12) return false;
    if (!std::isfinite(progress) || progress < 0 || progress > 1 || rig.inverseBinds.empty() ||
        rig.bones.size() != clip.channels.size() || rig.inverseBinds.size() > rig.bones.size() ||
        !std::isfinite(clip.length) || clip.length < 0 || clip.length >= maxKeys ||
        clip.rootCount < 0 || clip.rotationCount < 0 ||
        static_cast<std::int64_t>(clip.rootCount) + clip.rotationCount > static_cast<int>(maxBones)) return false;
    const auto frames = static_cast<std::size_t>(std::ceil(clip.length)) + 1;
    if (clip.roots.size() != frames * clip.rootCount ||
        clip.rotations.size() != frames * clip.rotationCount) return false;
    std::vector<SHMatrix> inverseWithScale(rig.inverseBinds.size());
    std::vector<NativePose> pose(rig.inverseBinds.size());
    for (std::size_t i = 0; i < pose.size(); ++i) {
        const auto& bone = rig.bones[i];
        auto pos = bone.position;
        Quaternion rot = asQuaternion(bone.rotation);
        const int channel = clip.channels[i];
        if (bone.parent < -1 || bone.parent >= static_cast<int>(i) || channel < -1 ||
            channel >= clip.rootCount + clip.rotationCount) return false;
        if (channel >= 0) {
            if (channel < clip.rootCount) {
                const auto keys = sampleKeys(clip.length, progress, clip.rootCount, channel);
                const auto& first = clip.roots[keys.first];
                const auto& second = clip.roots[keys.second];
                for (int j = 0; j < 3; ++j)
                    pos[j] = (1 - keys.blend) * first.position[j] + keys.blend * second.position[j];
                rot.Slerp(keys.blend, asQuaternion(first.rotation), asQuaternion(second.rotation));
            } else {
                const auto keys = sampleKeys(clip.length, progress, clip.rotationCount, channel - clip.rootCount);
                rot.Slerp(keys.blend, asQuaternion(clip.rotations[keys.first]), asQuaternion(clip.rotations[keys.second]));
            }
        }
        pose[i] = {bone.parent, {pos[0], pos[1], pos[2]}, rot};
        // Per-bone scale applies immediately before the inverse bind.
        SHMatrix scale{};
        scale._11 = bone.scale[0];
        scale._22 = bone.scale[1];
        scale._33 = bone.scale[2];
        scale._44 = 1;
        SHMatrix inverse;
        std::memcpy(&inverse, rig.inverseBinds[i].data(), sizeof(inverse));
        Multiply(&inverseWithScale[i], scale, inverse);
    }
    std::vector<SHMatrix> skin(pose.size());
    SHMatrix head;
    bindPose(pose, inverseWithScale, skin, headPlacement ? &head : nullptr);
    std::vector<ActorMatrix> result(skin.size());
    for (std::size_t i = 0; i < skin.size(); ++i) {
        std::memcpy(result[i].data(), &skin[i], sizeof(skin[i]));
        if (!finite(result[i])) return false;
    }
    if (headPlacement) {
        ActorMatrix attachment;
        std::memcpy(attachment.data(), &head, sizeof(head));
        if (!finite(attachment)) return false;
        *headPlacement = attachment;
    }
    palette = std::move(result);
    return true;
}
}
