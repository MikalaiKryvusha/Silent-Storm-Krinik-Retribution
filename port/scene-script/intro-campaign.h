#pragma once

#include <memory>
#include <string>
#include <vector>

namespace kr {
struct CampaignLaunch {
    int side, difficulty, hero, nationality;
    int globalMap, scenario, zone, mission, variant, script;

    bool complete() const {
        return side > 0 && difficulty > 0 && hero > 0 && nationality > 0 && globalMap > 0 && scenario > 0 &&
               zone > 0 && mission > 0 && variant > 0 && script > 0;
    }
};

struct IntroScenarioState;
struct IntroCampaign {
    CampaignLaunch launch;
    std::shared_ptr<IntroScenarioState> world;
};
struct CampaignCheckpoint {
    int map, scenario, difficulty, zone, mission;
    bool zonePassed;
};

// Create the scenario zones from the database, then open the selected map's own StartZone.
std::shared_ptr<IntroCampaign> beginIntroCampaign(const CampaignLaunch& launch, std::string& error);
CampaignCheckpoint campaignCheckpoint(const IntroCampaign& campaign);
struct IntroGoalTask {
    int record, description, state;
    bool visible;
};
struct IntroGoal {
    int record, name, state;
    std::vector<IntroGoalTask> tasks;
};
bool addIntroGoal(IntroCampaign& campaign, int record);
std::vector<IntroGoal> currentIntroGoals(const IntroCampaign& campaign);
}
