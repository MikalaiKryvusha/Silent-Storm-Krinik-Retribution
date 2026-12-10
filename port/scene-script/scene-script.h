#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace kr {
struct SceneScriptObject {
    std::string name;
    std::uint32_t classId;
    int stage, maxStage, hp, maxHp;
};
struct EntranceScriptState {
    std::vector<SceneScriptObject> objects;
    std::unordered_map<std::string, std::string> variables;
    int stageCalls = 0;
};

// Execute the trusted Entrance script exported from the pinned database. Commit
// the resulting data only after both top-level execution and OnEnterZone finish.
bool runEntranceStartup(const std::string& code, EntranceScriptState& state, std::string& error);

// Parse the stock intro chunk before the world and its Lua bindings are ready.
bool parseCampaignIntro(int scriptId, std::string& error);
}
