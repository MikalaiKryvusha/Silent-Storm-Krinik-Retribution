#include "stance.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>

namespace kr {
namespace {
// Narrow bindings for the pinned game methods. DB and world values are supplied
// by the caller's saved unit, never OS globals or synthetic fallback records.
namespace NDb {
enum { ST_AP = 10 };
struct CRPGAP {
    int nAP;
};
}
using std::abs;
#define Max std::max
#define ASSERT assert
#include "stance-native-declarations.inl"

struct CDynamicSkill {
    int nValue, nMaxValue;
    bool bFreezedToMax;
#include "stance-native-skill.inl"
};
struct RPGUnit {
    CDynamicSkill cell;
    std::uint32_t nCheats;
    bool IsCheatEnabled(int nCheat) const;
    CDynamicSkill& Skills(int skill)
    {
        assert(skill == NDb::ST_AP);
        return cell;
    }
};
struct CUnitMission {
    RPGUnit* pRPGUnit;
    const StanceState& state;
    RPGUnit* GetRPGUnit() const { return pRPGUnit; }
    bool HasPerk(int id, float* value) const
    {
        assert(id == N_PERK_CHEAP_CHANGE_POSE);
        if (state.hasCheapPose) *value = state.cheapPoseParameter;
        return state.hasCheapPose;
    }
    int GetBaseActionAP(int id) const
    {
        assert(id == 21);
        const NDb::CRPGAP observed{state.baseCostAP};
        const auto* pAP = state.baseCostPresent ? &observed : nullptr;
#include "stance-native-record.inl"
    }
    bool CanSpendAP(int nAP) const;
    void SpendAP(int nAP);
    int GetActionAP(NAI::EPose curPose, EAction action) const;
};
struct WorldMode {
    bool realTime;
    bool IsRealTime() const { return realTime; }
};
struct CDumbUnitServer {
    WorldMode* pWorld;
    CUnitMission* pRPG;
    bool CanSpendAP(int nAP) const;
    void SpendAP(int nAP);
};
#include "stance-native-methods.inl"
#undef ASSERT
#undef Max

bool supported(Stance pose) { return pose == Stance::stand || pose == Stance::crouch; }
}

StanceResult changeStance(StanceState& state, Stance target)
{
    RPGUnit unit{{state.currentAP, state.maxAP, state.frozenToMax}, state.cheatFlags};
    CUnitMission mission{&unit, state};
    const int available = unit.cell;
    if (!supported(state.pose) || !supported(target) || state.maxAP < 0)
        return {StanceStatus::invalid, 0, available};
    if (state.hasCheapPose) {
        // The native compound subtraction converts its float result to int.
        // Check the conversion domain before allowing arbitrary caller data.
        const float reduced = static_cast<float>(state.baseCostPresent ? state.baseCostAP : 0) - state.cheapPoseParameter;
        if (!std::isfinite(reduced) || static_cast<double>(reduced) > std::numeric_limits<int>::max() ||
            static_cast<double>(reduced) < std::numeric_limits<int>::min())
            return {StanceStatus::invalid, 0, available};
    }
    const auto action = target == Stance::stand ? AC_POSE_WALK : AC_POSE_CROUCH;
    const int cost = mission.GetActionAP(static_cast<NAI::EPose>(state.pose), action);
    if (target == state.pose) return {StanceStatus::unchanged, cost, available};
    const auto result = spendActionAP(state, cost);
    if (result.status == StanceStatus::changed) state.pose = target;
    return result;
}

StanceResult spendActionAP(StanceState& state, int cost)
{
    RPGUnit unit{{state.currentAP, state.maxAP, state.frozenToMax}, state.cheatFlags};
    CUnitMission mission{&unit, state};
    WorldMode world{state.realTime};
    CDumbUnitServer server{&world, &mission};
    const int available = unit.cell;
    if (cost < 0 || state.maxAP < 0) return {StanceStatus::invalid, cost, available};
    if (!server.CanSpendAP(cost)) return {StanceStatus::insufficientAP, cost, available};
    if (!world.realTime && !unit.IsCheatEnabled(CHEAT_AP | CHEAT_SCRIPTSEQUENCE) &&
        state.currentAP < std::numeric_limits<int>::min() + cost)
        return {StanceStatus::invalid, cost, available};
    server.SpendAP(cost);
    state.currentAP = unit.cell.nValue;
    return {StanceStatus::changed, cost, unit.cell};
}
}
