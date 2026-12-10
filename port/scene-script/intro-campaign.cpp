#include "intro-campaign.h"
#include "lua-compat.h"

#include <fstream>
#include <unordered_map>
#include <unordered_set>

namespace kr {
namespace scenario {
using std::vector;
namespace NDb {
#include "intro-task-tags.inc"
class CScenarioTask final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(CScenarioTask)
public:
    int record = 0, description = 0;
    ETaskTag eTag = TT_FIND_ITEM;
    void importTag(const std::string& szTag) {
#include "intro-import-tag.inc"
    }
};
class CScenarioGoal final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(CScenarioGoal)
public:
    int record = 0, name = 0;
    vector<CPtr<CScenarioTask>> tasks;
};
class CDBScenarioZone final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(CDBScenarioZone)
public:
    int record = 0;
    vector<int> templatesIDs;
};
}

#include "intro-goal-states.inc"
class CScenarioClue;
class CScenarioTask final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(CScenarioTask)
public:
    CScenarioTask() = default;
    CObj<NDb::CScenarioTask> pDBTask;
    CScenarioClue* pParentClue = nullptr; // Script-created tasks have no parent clue.
    ETaskState eState = TS_UNKNOWN;
    bool bDetected = false, bVisible = true;
#include "intro-task-native.inc"
    void SetVisible(bool value) { bVisible = value; }
};
class CScenarioGoal final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(CScenarioGoal)
public:
    CScenarioGoal() = default;
    CObj<NDb::CScenarioGoal> pGoal;
    ETaskState eState = TS_UNKNOWN;
    vector<CObj<CScenarioTask>> tasks;
    CScenarioGoal(NDb::CScenarioGoal*, CScenarioClue* = nullptr);
};
#include "intro-goal-native.inc"

class CScenarioZone final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(CScenarioZone)
public:
    CObj<NDb::CDBScenarioZone> pDBZone;
    bool bPassed = false;
    vector<CObj<CScenarioGoal>> scriptGoals;
    NDb::CDBScenarioZone* GetDBZone() const { return pDBZone.GetPtr(); }
    int GetDefaultTemplateID();
    void SetPassed(bool value = true) { bPassed = value; }
};
struct CScenarioFlowChartBase {
    vector<CObj<CScenarioZone>> zones;
    CScenarioZone* GetZoneByDBZone(NDb::CDBScenarioZone*);
};
struct CScenarioTracker {
    bool bScenarioAvailable = false;
    CScenarioFlowChartBase chart;
    CScenarioFlowChartBase* pScenarioFlowChart = &chart;
    CScenarioZone* GetZoneByDBZone(NDb::CDBScenarioZone*) const;
};

#include "intro-zone-native.inc"
}

struct IntroScenarioState {
    int nGlobalMapID = 0, scenarioID = 0, difficultyID = 0;
    int nCurrentTemplateID = -1;
    std::unordered_map<int, CObj<scenario::NDb::CScenarioTask>> tasks;
    std::unordered_map<int, CObj<scenario::NDb::CScenarioGoal>> goals;
    scenario::CScenarioTracker tracker;
    CObj<scenario::CScenarioZone> pCurrentZone;
};

namespace {
bool loadGoals(IntroScenarioState& db) {
    std::ifstream tasks("/campaign-intro/tasks.txt"), goals("/campaign-intro/goals.txt");
    if (!tasks || !goals) return false;
    int id, description;
    std::string tag;
    for (;;) {
        tasks >> std::ws;
        if (tasks.eof()) break;
        if (!(tasks >> id >> description) || !std::getline(tasks, tag)) return false;
        if (!tag.empty() && tag.back() == '\r') tag.pop_back();
        CObj<scenario::NDb::CScenarioTask> task(new scenario::NDb::CScenarioTask);
        task->record = id;
        task->description = description;
        task->importTag(tag.empty() ? tag : tag.substr(1));
        if (id <= 0 || !db.tasks.emplace(id, task).second) return false;
    }
    for (;;) {
        goals >> std::ws;
        if (goals.eof()) break;
        if (!(goals >> id)) return false;
        CObj<scenario::NDb::CScenarioGoal> goal(new scenario::NDb::CScenarioGoal);
        goal->record = id;
        if (!(goals >> goal->name)) return false;
        for (int i = 0; i < 6; ++i) {
            int ref;
            if (!(goals >> ref)) return false;
            const auto found = db.tasks.find(ref);
            if (found != db.tasks.end()) goal->tasks.emplace_back(found->second.GetPtr());
        }
        if (id <= 0 || !db.goals.emplace(id, goal).second) return false;
    }
    return true;
}
}

std::shared_ptr<IntroCampaign> beginIntroCampaign(const CampaignLaunch& launch, std::string& error) {
    error.clear();
    auto reject = [&](const char* message) -> std::shared_ptr<IntroCampaign> { error = message; return {}; };
    if (!launch.complete()) return reject("Incomplete campaign launch");
    // This export belongs to the world variant. The menu's route can be rejected independently.
    std::ifstream records("/campaign-intro/" + std::to_string(launch.variant) + "/scenario.txt");
    int side, map, scenarioID, startZone, templateID, variant, script;
    if (!(records >> side >> map >> scenarioID >> startZone >> templateID >> variant >> script))
        return reject("Cannot read campaign map");
    if (side != launch.side || map != launch.globalMap || scenarioID != launch.scenario ||
        startZone != launch.zone || templateID != launch.mission || variant != launch.variant || script != launch.script)
        return reject("Campaign selection does not match the database map");

    auto game = std::make_shared<IntroScenarioState>();
    if (!loadGoals(*game)) return reject("Invalid scenario goals database");
    game->nGlobalMapID = map;
    game->scenarioID = scenarioID;
    game->difficultyID = launch.difficulty;
    scenario::NDb::CDBScenarioZone* start = nullptr;
    std::unordered_set<int> ids;
    for (;;) {
        records >> std::ws;
        if (records.eof()) break;
        int id, owner, first, second, third;
        if (!(records >> id >> owner >> first >> second >> third) || id <= 0 || owner != scenarioID || !ids.insert(id).second)
            return reject("Invalid zone in scenario database");
        CObj<scenario::CScenarioZone> zone(new scenario::CScenarioZone);
        zone->pDBZone = new scenario::NDb::CDBScenarioZone;
        zone->pDBZone->record = id;
        zone->pDBZone->templatesIDs = {first, second, third};
        if (id == startZone) start = zone->GetDBZone();
        game->tracker.chart.zones.push_back(zone);
    }
    if (!start) return reject("Start zone is absent from the scenario");
    game->tracker.bScenarioAvailable = true;
    auto* zone = game->tracker.GetZoneByDBZone(start);
    if (!zone || zone->GetDefaultTemplateID() != launch.mission)
        return reject("Start zone has a different default mission");
    // CICBeginMission::Exec sets these before passing the global game to the mission.
    zone->SetPassed();
    game->pCurrentZone = zone;
    game->nCurrentTemplateID = zone->GetDefaultTemplateID();
    return std::make_shared<IntroCampaign>(IntroCampaign{launch, std::move(game)});
}

CampaignCheckpoint campaignCheckpoint(const IntroCampaign& campaign) {
    const auto& game = *campaign.world;
    return {game.nGlobalMapID, game.scenarioID, game.difficultyID, game.pCurrentZone->GetDBZone()->record,
            game.nCurrentTemplateID, game.pCurrentZone->bPassed};
}
bool addIntroGoal(IntroCampaign& campaign, int record) {
    auto& game = *campaign.world;
    const auto found = game.goals.find(record);
    if (!game.pCurrentZone || found == game.goals.end()) return false;
    game.pCurrentZone->scriptGoals.emplace_back(new scenario::CScenarioGoal(found->second.GetPtr()));
    return true;
}

std::vector<IntroGoal> currentIntroGoals(const IntroCampaign& campaign) {
    std::vector<IntroGoal> result;
    for (const auto& entry : campaign.world->pCurrentZone->scriptGoals) {
        IntroGoal goal{entry->pGoal->record, entry->pGoal->name, entry->eState, {}};
        for (const auto& task : entry->tasks)
            goal.tasks.push_back({task->pDBTask->record, task->pDBTask->description, task->eState, task->bVisible});
        result.push_back(std::move(goal));
    }
    return result;
}
}
