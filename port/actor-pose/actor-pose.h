#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace kr {
struct PoseBytes {
    const std::uint8_t* data;
    std::size_t size;
};

using ActorMatrix = std::array<float, 16>; // row-major SHMatrix; translation in elements 3, 7, 11

struct ActorBone {
    std::int32_t parent;
    std::array<float, 3> position;
    std::array<float, 4> rotation;
    std::array<float, 3> scale;
};

struct ActorRig {
    std::vector<ActorBone> bones;
    std::vector<ActorMatrix> inverseBinds;
};

struct ActorRootKey {
    std::array<float, 3> position;
    std::array<float, 4> rotation;
};

// Non-MSR character clips, model-space bones only. Extra attachment keys are
// validated at load but are outside the bound mesh's palette.
struct ActorClip {
    std::vector<int> channels;
    std::vector<ActorRootKey> roots;
    std::vector<std::array<float, 4>> rotations;
    int rootCount, rotationCount;
    float length, framesPerSecond;
};

bool decodeActorRig(PoseBytes skeleton, PoseBytes binds, ActorRig& rig);
bool decodeActorClip(PoseBytes animation, const ActorRig& rig, ActorClip& clip);

// Normalized timeline position [0,1] after engine playback rules (speed, reverse,
// cycle). Output is actor-local, without terrain, aiming or world placement.
// headPlacement receives unscaled global bone 12 for RWGame's head attachment.
bool sampleActorPalette(const ActorRig& rig, const ActorClip& clip, float progress,
                        std::vector<ActorMatrix>& palette, ActorMatrix* headPlacement = nullptr);
}
