#include "mission-projection.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace kr {
namespace {
struct CVec2 {
    float x, y;
    CVec2(float x, float y) : x(x), y(y) {}
};
struct CVec3 {
    float x, y, z;
    CVec3() = default;
    CVec3(float x, float y, float z) : x(x), y(y), z(z) {}
};
CVec3 operator+(CVec3 a, CVec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
CVec3 operator-(CVec3 a, CVec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
CVec3 operator*(CVec3 a, float f) { return {a.x * f, a.y * f, a.z * f}; }
float fabs(CVec3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
const CVec3 V3_AXIS_Z{0, 0, 1}, V3_AXIS_X{1, 0, 0}, V3_AXIS_Y{0, 1, 0};
struct CVec4 {
    float a, b, c, d;
    void operator+=(CVec4 v)
    {
        a += v.a;
        b += v.b;
        c += v.c;
        d += v.d;
    }
};
CVec4 operator*(float f, CVec4 v) { return {f * v.a, f * v.b, f * v.c, f * v.d}; }
struct SHMatrix {
    union {
        struct {
            float _11, _12, _13, _14, _21, _22, _23, _24, _31, _32, _33, _34, _41, _42, _43, _44;
        };
        struct {
            CVec4 x, y, z, w;
        };
    };
    bool HomogeneousInverse(const SHMatrix&);
};
void Identity(SHMatrix* m)
{
    *m = {};
    m->_11 = m->_22 = m->_33 = m->_44 = 1;
}
#define ZeroMemory(p, n) std::memset(p, 0, n)
struct CQuat {
    float x, y, z, w;
    CQuat() = default;
    CQuat(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
    CQuat(float, const CVec3&, bool = false);
    void FromAngleAxis(float, const CVec3&, bool = false);
    void DecompEulerMatrix(SHMatrix*) const;
    void GetYAxis(CVec3*) const;
    void GetXAxis(CVec3*) const;
};
void MultiplyF43(SHMatrix*, const SHMatrix&, const SHMatrix&);
struct CTransformStack {
    SHMatrix projection, current;
    void Init(const SHMatrix& m) { projection = current = m; }
    void SetToFirst() { current = projection; }
    void Push43(const SHMatrix& m)
    {
        SHMatrix next;
        MultiplyF43(&next, current, m);
        current = next;
    }
    // Native culling planes and inverse matrices are not part of the projection value.
    void PrepareClipPlanes() {}
    void SetCamera(const SHMatrix&);
    void MakeProjective(float, float, float, float, const CVec2&);
    void MakeProjective(const CVec2&, float, float, float, const CVec2&);
};
struct CBaseCamera {
    struct {
        float x1, y1, x2, y2;
    } sScreenRect;
    struct {
        CVec3 ptAnchor;
        float fPitch, fYaw, fRoll, fFOV, fRod;
    } sPlacement;
    CVec3 vEarthQuakeDelta;
    float fMinClipDistance, fMaxClipDistance;
    virtual SHMatrix GetPos() const = 0;
    void GetTransform(CTransformStack*, const CVec2&) const;
};
struct CCamera : CBaseCamera {
    struct { float fMinRod, fMaxRod; } sSoftLimits;
    CVec3 GetForwardDir() const;
    CVec3 GetStrafeDir() const;
    float GetAccelerationFactor(float) const;
    CVec3 GetCP() const;
    SHMatrix GetPos() const override;
};

using std::fabs;
float Max(float a, float b) { return std::max(a, b); }
float Min(float a, float b) { return std::min(a, b); }
#include "mission-projection-native.inl"
#undef ZeroMemory
}

void moveMissionCamera(MissionCamera& c, const CameraLimits& limits, CameraMotion motion, float elapsedMs) {
    CCamera cam;
    cam.sPlacement = {{c.anchor[0], c.anchor[1], c.anchor[2]}, c.pitch, c.yaw, c.roll, c.fov, c.rod};
    cam.sSoftLimits = {limits.softMinRod, limits.softMaxRod};
    if (motion.strafe || motion.forward) {
        const auto right = cam.GetStrafeDir(), forward = cam.GetForwardDir();
        const auto scale = cam.GetAccelerationFactor(limits.scrollAcceleration) * limits.scrollSpeed;
        const float side = motion.strafe * scale / std::max(0.00001F, std::hypot(right.x, right.y));
        const float ahead = motion.forward * scale / std::max(0.00001F, std::hypot(forward.x, forward.y));
        c.anchor[0] = std::clamp(c.anchor[0] + side * right.x + ahead * forward.x, limits.zone[0], limits.zone[2]);
        c.anchor[1] = std::clamp(c.anchor[1] + side * right.y + ahead * forward.y, limits.zone[1], limits.zone[3]);
    }
    if (std::abs(motion.yaw) > 10 * std::abs(motion.pitch)) motion.pitch = 0;
    if (std::abs(motion.pitch) > 10 * std::abs(motion.yaw)) motion.yaw = 0;
    c.yaw += motion.yaw * cam.GetAccelerationFactor(limits.yawAcceleration) * limits.yawSpeed;
    ApplySoftDelta(&c.pitch, limits.softMinPitch, limits.softMaxPitch, limits.minPitch, limits.maxPitch,
                   motion.pitch * limits.pitchSpeed, elapsedMs);
    const float zoom = std::clamp(motion.zoom, -5.0F, 5.0F) * limits.zoomSpeed * (std::abs(c.rod) * limits.zoomAcceleration + 1);
    ApplySoftDelta(&c.rod, limits.softMinRod, limits.softMaxRod, limits.minRod, limits.maxRod, zoom, elapsedMs);
}

bool missionViewProjection(const MissionCamera& c, unsigned width, unsigned height, std::array<float, 16>& result)
{
    if (!width || !height || !(c.nearClip > 0 && c.farClip > c.nearClip && c.fov > 0 && c.fov < 180)) return false;
    CCamera cam;
    cam.sPlacement = {{c.anchor[0], c.anchor[1], c.anchor[2]}, c.pitch, c.yaw, c.roll, c.fov, c.rod};
    cam.sScreenRect = {c.screenRect[0], c.screenRect[1], c.screenRect[2], c.screenRect[3]};
    cam.vEarthQuakeDelta = {c.shake[0], c.shake[1], c.shake[2]};
    cam.fMinClipDistance = c.nearClip;
    cam.fMaxClipDistance = c.farClip;
    CTransformStack stack;
    cam.GetTransform(&stack, {static_cast<float>(width), static_cast<float>(height)});
    std::array<float, 16> rows;
    static_assert(sizeof(rows) == sizeof(stack.current));
    std::memcpy(rows.data(), &stack.current, sizeof(rows));
    if (!std::all_of(rows.begin(), rows.end(), [](float v) { return std::isfinite(v); })) return false;
    for (unsigned row = 0; row < 4; ++row)
        for (unsigned col = 0; col < 4; ++col)
            result[4 * col + row] = rows[4 * row + col];
    return true;
}
}
