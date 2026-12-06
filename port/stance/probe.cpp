#include "stance.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>

namespace {
using kr::Stance;
using kr::StanceState;
using kr::StanceStatus;

bool controls()
{
    StanceState s{Stance::stand, 3, 5, false, false, 0, true, 1.5f, true, 4};
    auto action = changeStance(s, Stance::crouch);
    if (action.status != StanceStatus::changed || action.requiredAP != 2 || s.currentAP != 1) return false;
    action = changeStance(s, Stance::stand);
    if (action.status != StanceStatus::insufficientAP || s.pose != Stance::crouch || s.currentAP != 1) return false;
    for (unsigned cheat : {8u, 16u}) {
        auto free = s;
        free.cheatFlags = cheat;
        auto result = changeStance(free, Stance::stand);
        if (result.status != StanceStatus::changed || free.currentAP != 1) return false;
    }
    s.frozenToMax = true;
    action = changeStance(s, Stance::stand);
    if (action.status != StanceStatus::changed || s.currentAP != -1 || action.displayedAP != 5) return false;
    action = changeStance(s, Stance::stand);
    if (action.status != StanceStatus::unchanged || action.requiredAP != 0 || s.currentAP != -1) return false;
    s.realTime = true;
    s.frozenToMax = false;
    s.currentAP = 0;
    s.baseCostPresent = false;
    action = changeStance(s, Stance::crouch);
    if (action.status != StanceStatus::changed || action.requiredAP != 1 || s.currentAP != 0) return false;
    s.cheapPoseParameter = std::numeric_limits<float>::quiet_NaN();
    return changeStance(s, Stance::stand).status == StanceStatus::invalid;
}
}

int main(int argc, char** argv)
{
    if (!controls()) return 1;
    if (argc == 1) {
        std::puts("stance controls passed");
        return 0;
    }
    if (argc != 12) return 2;
    StanceState state{static_cast<Stance>(std::atoi(argv[1])), std::atoi(argv[2]), std::atoi(argv[3]),
                      std::atoi(argv[4]) != 0, std::atoi(argv[5]) != 0,
                      static_cast<std::uint32_t>(std::strtoul(argv[6], nullptr, 10)), std::atoi(argv[7]) != 0,
                      std::strtof(argv[8], nullptr), std::atoi(argv[9]) != 0, std::atoi(argv[10])};
    const auto action = changeStance(state, static_cast<Stance>(std::atoi(argv[11])));
    std::printf("status=%d cost=%d pose=%d raw=%d displayed=%d\n", static_cast<int>(action.status),
                action.requiredAP, static_cast<int>(state.pose), state.currentAP, action.displayedAP);
    return 0;
}
