#pragma once

#include <cstdint>

namespace kr {
enum class Stance : int { crouch = 1,
                          stand = 2 };

struct StanceState {
    Stance pose;
    int currentAP;
    int maxAP;
    bool frozenToMax;
    bool realTime;
    std::uint32_t cheatFlags;
    bool hasCheapPose;
    float cheapPoseParameter;
    bool baseCostPresent;
    int baseCostAP;
};

enum class StanceStatus { invalid,
                          unchanged,
                          insufficientAP,
                          changed };
struct StanceResult {
    StanceStatus status;
    int requiredAP;
    int displayedAP;
};

// Evaluate the stationary stance action against the RPG cost and unit-world
// affordability rules. Only a successful change writes the caller's state.
StanceResult changeStance(StanceState& state, Stance target);
// Shared by stationary tactical actions; "changed" means the cost was accepted.
// Real time and active cheats can accept a cost without changing the raw AP cell.
StanceResult spendActionAP(StanceState& state, int cost);
}
