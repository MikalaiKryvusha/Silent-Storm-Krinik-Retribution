#pragma once

#include <array>

namespace kr {
struct MissionCamera {
    std::array<float, 3> anchor;
    float rod, pitch, yaw, roll, fov, nearClip, farClip;
    std::array<float, 4> screenRect; // normalized left, top, right, bottom
    std::array<float, 3> shake;
};

// Original tactical camera projection for the full render target; Z clip range [0,w].
// The returned matrix is packed by columns for WGSL mat4x4f * vec4f(world,1).
bool missionViewProjection(const MissionCamera& camera, unsigned width, unsigned height,
                           std::array<float, 16>& columnMajor);
}
