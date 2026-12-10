#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace kr {
struct SavedWorldIndex;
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

struct IntroUiCommand {
    enum Kind { floor, leaveZone } kind;
    int value;
    int reason = -1;
};

struct IntroPrelude {
    int memberCount = 0;
    int playerUnitCount = 0;
    std::vector<IntroUiCommand> commands;
};

// Run the authored intro until the delayed cinematic startup boundary.
bool runIntroPrelude(const SavedWorldIndex& world, int variant, int scriptId, IntroPrelude& result);
}
