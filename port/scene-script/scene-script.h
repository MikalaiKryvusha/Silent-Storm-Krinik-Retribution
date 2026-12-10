#pragma once
#include "intro-campaign.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace kr {
struct SavedWorldIndex;
struct IntroScriptSession;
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
    int partySize = 0;
    int heroPersonage = 0;
    std::uint32_t heroDeployPlace = 0;
    bool startFrozen = false;
    int sequenceRequest = 0;
    bool sequenceSkipsFadeOut = false;
    bool waitingForSequence = false;
    std::vector<IntroUiCommand> commands;
};

// Start the authored intro and retain its Lua thread at the cinematic wait.
std::shared_ptr<IntroScriptSession> startIntroScript(SavedWorldIndex world, std::shared_ptr<IntroCampaign> campaign,
                                                    IntroPrelude& result);
bool introSequencePending(const IntroScriptSession& session);
int introSequenceRequest(const IntroScriptSession& session);
bool queueIntroInterfaceEvent(IntroScriptSession& session, int request);
const SavedWorldIndex& introWorld(const IntroScriptSession& session);
}
