#pragma once

#include <array>

namespace kr {
struct MissionCamera {
    std::array<float, 3> anchor;
    float rod, pitch, yaw, roll, fov, nearClip, farClip;
    std::array<float, 4> screenRect; // normalized left, top, right, bottom
    std::array<float, 3> shake;
};

struct CameraLimits {
    float minRod = 7, maxRod = 55, minPitch = -1.5F, maxPitch = -0.1F;
    float softMinRod = 10, softMaxRod = 50, softMinPitch = -1.5F, softMaxPitch = -0.1F;
    float scrollAcceleration = 1.2F, scrollSpeed = 1, zoomAcceleration = 5, zoomSpeed = 0.1F;
    float yawSpeed = 1, yawAcceleration = 1, pitchSpeed = 1;
    std::array<float, 4> zone{};
};

struct CameraMotion {
    float strafe = 0, forward = 0, yaw = 0, pitch = 0, zoom = 0;
};

void moveMissionCamera(MissionCamera& camera, const CameraLimits& limits, CameraMotion motion, float elapsedMs);

// Original tactical camera projection for the full render target; Z clip range [0,w].
// The returned matrix is packed by columns for WGSL mat4x4f * vec4f(world,1).
bool missionViewProjection(const MissionCamera& camera, unsigned width, unsigned height,
                           std::array<float, 16>& columnMajor);
}
