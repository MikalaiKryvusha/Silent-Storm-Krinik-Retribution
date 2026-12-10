#include "scene-script.h"
#include "../saved-scene/saved-world-index.h"

#include "lua-compat.h"
#include "Script/lua.h"
#include "Script/lstate.h"
#include <cmath>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>

namespace kr {
namespace {
struct Campaign {
    std::unordered_map<std::string, std::string> globalVars;
#include "global-vars.inc"
};
struct CObject {
    int nStage, nDestroyStages, nVP, nMaxVP;
    void SetDestroyStage(int);
};
int Clamp(int value, int lo, int hi) { return std::min(std::max(value, lo), hi); }
int Float2Int(float value) { return static_cast<int>(std::nearbyint(value)); }
#include "rpg-stage.inc"

class Handle final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(Handle)
public:
    std::size_t index = 0;
};
struct Context {
    EntranceScriptState working;
    Campaign campaign;
    std::vector<CObj<Handle>> handles;
    std::string failure;
};
// This Lua revision shares its error state and C-function registry. Serialize
// scene entry and keep references alive until lua_close releases its userdata.
std::mutex entryMutex;
Context* context = nullptr;
struct BindingScope {
    explicit BindingScope(Context& ctx) { context = &ctx; }
    ~BindingScope() { context = nullptr; }
};
int fail(lua_State* lua, const char* why)
{
    context->failure = why;
    lua_error(lua, why);
    return 0;
}
int getObject(lua_State* lua)
{
    if (lua_gettop(lua) != 1 || lua_type(lua, 1) != LUA_TSTRING) return fail(lua, "GetObject requires a name");
    std::string key(lua_tostring(lua, 1));
    auto first = key.find_first_not_of(" \t\r\n");
    if (first != std::string::npos) key = key.substr(first, key.find_last_not_of(" \t\r\n") - first + 1);
    for (char& ch : key)
        if (ch >= 'a' && ch <= 'z') ch = char(ch - 'a' + 'A');
    for (const auto& ptr : context->handles) {
        if (context->working.objects[ptr->index].name == key) {
            lua_pushusertag(lua, ptr.GetPtr(), tagLuaCPtr);
            return 1;
        }
    }
    return fail(lua, "named object missing from Entrance snapshot");
}
int setVariable(lua_State* lua)
{
    if (lua_gettop(lua) != 2 || lua_type(lua, 1) != LUA_TSTRING || lua_type(lua, 2) != LUA_TSTRING)
        return fail(lua, "SetGlobalGameVar requires name and value");
    context->campaign.SetGlobalVar(lua_tostring(lua, 1), lua_tostring(lua, 2));
    return 0;
}
int getVariable(lua_State* lua)
{
    const int count = lua_gettop(lua);
    if ((count != 1 && count != 2) || lua_type(lua, 1) != LUA_TSTRING || (count == 2 && lua_type(lua, 2) != LUA_TSTRING))
        return fail(lua, "GetGlobalGameVar requires a name and optional default");
    const auto value = context->campaign.GetGlobalVar(lua_tostring(lua, 1), count == 2 ? lua_tostring(lua, 2) : "");
    lua_pushstring(lua, value.c_str());
    return 1;
}
int setStage(lua_State* lua)
{
    if (lua_gettop(lua) != 2 || lua_tag(lua, 1) != tagLuaCPtr || lua_type(lua, 2) != LUA_TNUMBER)
        return fail(lua, "ObjectSetDestroyStage requires an object and stage");
    auto* handle = dynamic_cast<Handle*>(lua_touserdata(lua, 1));
    if (!handle || handle->index >= context->working.objects.size()) return fail(lua, "invalid Entrance object handle");
    auto& object = context->working.objects[handle->index];
    const double requested = lua_tonumber(lua, 2);
    if (requested != object.stage) return fail(lua, "stage change requires native world effects");
    CObject rpg{object.stage, object.maxStage, object.hp, object.maxHp};
    rpg.SetDestroyStage(object.stage);
    object.hp = rpg.nVP;
    object.stage = rpg.nStage;
    ++context->working.stageCalls;
    return 0;
}
int sound(lua_State* lua) { return fail(lua, "PlaySound requires native audio"); }
int fade(lua_State* lua) { return fail(lua, "FadeIn requires the mission interface"); }
int deploy(lua_State* lua) { return fail(lua, "DividedDeploy requires the native world"); }

class IntroUnit final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(IntroUnit)
public:
    int personage = 0;
    std::string name;
};

class IntroGroup final : public CObjectBase {
    OBJECT_NOCOPY_METHODS(IntroGroup)
public:
    std::vector<CObj<IntroUnit>> members;
};

struct IntroLookups {
    const SavedWorldIndex& world;
    std::shared_ptr<IntroCampaign> campaign;
    std::unordered_map<std::uint32_t, CObj<IntroUnit>> units;
    std::unordered_map<int, CObj<IntroGroup>> groups;
    std::vector<CObj<IntroUnit>> party;
    IntroPrelude result;

    IntroUnit* savedUnit(std::uint32_t reference) {
        auto& handle = units[reference];
        if (!handle) handle = new IntroUnit;
        return handle.GetPtr();
    }
};
IntroLookups* introLookups = nullptr;

struct IntroLookupScope {
    explicit IntroLookupScope(IntroLookups& value) { introLookups = &value; }
    ~IntroLookupScope() { introLookups = nullptr; }
};

int getIntroUnit(lua_State* lua) {
    const auto name = lua_type(lua, 1) == LUA_TSTRING ? SavedWorldIndex::unitKey(lua_tostring(lua, 1)) : "";
    const auto& hero = introLookups->party.front();
    if (name == hero->name) {
        lua_pushusertag(lua, hero.GetPtr(), tagLuaCPtr);
        return 1;
    }
    const auto found = introLookups->world.namedUnits.find(name);
    const auto reference = found == introLookups->world.namedUnits.end() ? 0 : found->second;
    if (!reference) {
        lua_pushnil(lua);
        return 1;
    }
    lua_pushusertag(lua, introLookups->savedUnit(reference), tagLuaCPtr);
    return 1;
}

int getIntroGroup(lua_State* lua) {
    const double requested = lua_tonumber(lua, 1);
    if (lua_type(lua, 1) != LUA_TNUMBER || !(requested >= 0 && requested <= std::numeric_limits<int>::max())) {
        lua_pushnil(lua);
        return 1;
    }
    const auto found = introLookups->world.unitGroups.find(static_cast<int>(requested));
    if (found == introLookups->world.unitGroups.end()) {
        lua_pushnil(lua);
        return 1;
    }
    auto& group = introLookups->groups[found->first];
    if (!group) {
        group = new IntroGroup;
        for (auto reference : found->second) group->members.emplace_back(introLookups->savedUnit(reference));
    }
    lua_pushusertag(lua, group.GetPtr(), tagLuaCPtr);
    return 1;
}

int getIntroGroupSize(lua_State* lua) {
    auto* group = dynamic_cast<IntroGroup*>(lua_touserdata(lua, 1));
    lua_pushnumber(lua, group ? group->members.size() : 0);
    return 1;
}

int getIntroPlayerUnits(lua_State* lua) {
    CObj<IntroGroup> group(new IntroGroup);
    const double requested = lua_tonumber(lua, 1);
    if (lua_type(lua, 1) == LUA_TNUMBER && requested >= 0 && requested <= std::numeric_limits<int>::max()) {
        if (requested == 0) {
            // CFaceGenMenuInterface starts the local player's mercs with the confirmed preset.
            group->members = introLookups->party;
        } else {
            const auto player = introLookups->world.playerUnits.find(static_cast<int>(requested));
            if (player != introLookups->world.playerUnits.end()) {
                for (auto reference : player->second) group->members.emplace_back(introLookups->savedUnit(reference));
            }
        }
    }
    lua_pushusertag(lua, group.GetPtr(), tagLuaCObj);
    return 1;
}

int getIntroHero(lua_State* lua) {
    lua_pushusertag(lua, introLookups->party.front().GetPtr(), tagLuaCPtr);
    return 1;
}

int getIntroGroupUnit(lua_State* lua) {
    auto* group = dynamic_cast<IntroGroup*>(lua_touserdata(lua, 1));
    const auto index = lua_tonumber(lua, 2);
    if (group && lua_type(lua, 2) == LUA_TNUMBER && index >= 0 && index < group->members.size()) {
        lua_pushusertag(lua, group->members[static_cast<std::size_t>(index)].GetPtr(), tagLuaCPtr);
    } else {
        lua_pushnil(lua);
    }
    return 1;
}

int introFloor(lua_State* lua) {
    introLookups->result.commands.push_back({IntroUiCommand::floor, static_cast<int>(lua_tonumber(lua, 1))});
    return 0;
}

int introScenarioAddGoal(lua_State* lua) {
    const double id = lua_tonumber(lua, 1);
    if (lua_type(lua, 1) == LUA_TNUMBER && id > 0 && id <= std::numeric_limits<int>::max())
        addIntroGoal(*introLookups->campaign, static_cast<int>(id));
    return 0;
}

int introLeaveZone(lua_State* lua) {
    const auto allowed = lua_tonumber(lua, 1) != 0;
    const auto reason = lua_isnumber(lua, 2) ? static_cast<int>(lua_tonumber(lua, 2)) : -1;
    introLookups->result.commands.push_back({IntroUiCommand::leaveZone, allowed, reason});
    return 0;
}

int introOutput(lua_State* lua) {
    std::printf("[KR] Intro Lua out: %d values\n", lua_gettop(lua));
    return 0;
}

int freezeIntroStart(lua_State*) {
    introLookups->result.startFrozen = true;
    return 0;
}

int beginIntroSequence(lua_State* lua) {
    auto& result = introLookups->result;
    result.sequenceRequest = 1; // The first pending interface command in this startup phase.
    result.sequenceSkipsFadeOut = lua_tonumber(lua, 1) != 0;
    lua_pushnumber(lua, result.sequenceRequest);
    return 1;
}

int introUiActionPresent(lua_State* lua) {
    const auto request = introLookups->result.sequenceRequest;
    if (request && lua_tonumber(lua, 1) == request) lua_pushnumber(lua, 1);
    else lua_pushnil(lua);
    return 1;
}

int introGroupSize(lua_State* lua, const char* name) {
    lua_getglobal(lua, name);
    auto* group = dynamic_cast<IntroGroup*>(lua_touserdata(lua, -1));
    const auto count = group ? static_cast<int>(group->members.size()) : -1;
    lua_pop(lua, 1);
    return count;
}

bool readIntroScript(const std::string& path, std::string& source, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "First mission script is missing";
        return false;
    }
    source.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    if (source.empty() || file.bad()) {
        error = "Cannot read the first mission script";
        return false;
    }
    return true;
}
}

struct IntroScriptSession {
    IntroScriptSession(SavedWorldIndex index, std::shared_ptr<IntroCampaign> game)
        : world(std::move(index)), bindings{world, std::move(game), {}, {}, {}, {}} {}

    ~IntroScriptSession() {
        const std::lock_guard<std::mutex> lock(entryMutex);
        IntroLookupScope scope(bindings);
        vm.reset();
    }

    SavedWorldIndex world;
    IntroLookups bindings;
    std::unique_ptr<lua_State, decltype(&lua_close)> vm{nullptr, lua_close};
    int queuedInterfaceEvent = 0;
};

bool runEntranceStartup(const std::string& code, EntranceScriptState& state, std::string& error)
{
    const std::lock_guard<std::mutex> lock(entryMutex);
    error.clear();
    if (code.empty() || code.find('\0') != std::string::npos || state.objects.size() != 2) {
        error = "incomplete Entrance script input";
        return false;
    }
    Context ctx;
    ctx.working = state;
    ctx.working.stageCalls = 0;
    ctx.campaign.globalVars = state.variables;
    bool platform = false, button = false;
    for (const auto& obj : state.objects) {
        if (obj.name == "PLATFORM" && obj.classId == 0x11291180)
            platform = true;
        else if (obj.name == "SW" && obj.classId == 0x12512140)
            button = true;
        if (obj.stage < 0 || obj.maxStage < obj.stage || obj.hp < 0 || obj.hp > obj.maxHp ||
            std::int64_t(obj.maxStage) * obj.maxHp >= std::numeric_limits<int>::max()) {
            error = "invalid Entrance object state";
            return false;
        }
        CObj<Handle> handle(new Handle);
        handle->index = ctx.handles.size();
        ctx.handles.push_back(handle);
    }
    if (!platform || !button) {
        error = "Entrance object name or class mismatch";
        return false;
    }
    BindingScope bindings(ctx);
    std::unique_ptr<lua_State, decltype(&lua_close)> vm(lua_open(0), lua_close);
    if (!vm || lua_newtag(vm.get()) != tagLuaCPtr) {
        error = "Lua object tag initialization failed";
        return false;
    }
    auto* lua = vm.get();
    lua_register(lua, "GetObject", getObject);
    lua_register(lua, "SetGlobalGameVar", setVariable);
    lua_register(lua, "GetGlobalGameVar", getVariable);
    lua_register(lua, "ObjectSetDestroyStage", setStage);
    lua_register(lua, "PlaySound", sound);
    lua_register(lua, "FadeIn", fade);
    lua_register(lua, "DividedDeploy", deploy);
    NScript::luaLastError.szError.clear();
    if (lua_dobuffer(lua, code.data(), code.size(), "Entrance") != 0) {
        error = NScript::luaLastError.szError;
        return false;
    }
    lua_executeThreads(lua);
    if (ctx.failure.empty() && NScript::luaLastError.szError.empty()) {
        lua_getglobal(lua, "OnEnterZone");
        if (!lua_isfunction(lua, -1)) {
            error = "OnEnterZone missing";
            return false;
        }
        lua_startThread(lua, 0);
        lua_executeThreads(lua);
    }
    if (!ctx.failure.empty() || !NScript::luaLastError.szError.empty()) {
        error = ctx.failure.empty() ? NScript::luaLastError.szError : ctx.failure;
        return false;
    }
    ctx.working.variables = std::move(ctx.campaign.globalVars);
    state = std::move(ctx.working);
    return true;
}

bool parseCampaignIntro(int scriptId, std::string& error) {
    // [TESTED: 2026-12-10 · both original intro scripts and syntax failure through the browser menu · testcases/reports/2026-12-10_browser_main_menu.md]
    const std::lock_guard<std::mutex> lock(entryMutex);
    const std::string path = "/campaign-intro/" + std::to_string(scriptId) + ".lua";
    std::string source;
    if (!readIntroScript(path, source, error)) return false;

    std::unique_ptr<lua_State, decltype(&lua_close)> vm(lua_open(0), lua_close);
    if (!vm) {
        error = "Cannot initialize the campaign Lua VM";
        return false;
    }
    NScript::luaLastError.szError.clear();
    if (lua_parsebuffer(vm.get(), source.data(), source.size(), path.c_str()) != 0) {
        error = NScript::luaLastError.szError;
        if (error.empty()) error = "Cannot parse the first mission script";
        return false;
    }
    return true;
}

std::shared_ptr<IntroScriptSession> startIntroScript(SavedWorldIndex world, std::shared_ptr<IntroCampaign> campaign,
                                                    IntroPrelude& result) {
    // [TESTED: 2026-12-10 · the authored Lua intro waits for its first interface command in both browser worlds · testcases/reports/2026-12-10_browser_main_menu.md]
    if (!campaign) return {};
    const auto& launch = campaign->launch;
    const int variant = launch.variant, scriptId = launch.script, selectedPersonage = launch.hero;
    auto session = std::make_shared<IntroScriptSession>(std::move(world), std::move(campaign));
    const std::lock_guard<std::mutex> lock(entryMutex);
    if ((variant != 6102 && variant != 6213) || selectedPersonage <= 0 || !session->world.heroDeployPlace) return {};
    const auto path = "/campaign-intro/" + std::to_string(scriptId) + ".lua";
    std::string source, error;
    if (!readIntroScript(path, source, error)) return {};
    if (source.find("\nDelayGameStart()") == std::string::npos) return {};
    std::string common;
    if (!readIntroScript("/campaign-intro/start-common.lua", common, error)) return {};
    common += source;

    auto& bindings = session->bindings;
    CObj<IntroUnit> hero(new IntroUnit);
    hero->personage = selectedPersonage;
    std::ifstream presets("/campaign-intro/" + std::to_string(variant) + "/heroes.txt");
    int record;
    std::string name;
    while (presets >> record && std::getline(presets, name)) {
        if (record == selectedPersonage) {
            hero->name = SavedWorldIndex::unitKey(name);
            break;
        }
    }
    if (hero->name.empty()) return {};
    // Console-map references include an already-deployed default squad. Remove its
    // memberships before the new hero is registered, including lookups by script name.
    auto& saved = session->world;
    const auto player = saved.playerUnits.find(0);
    if (player != saved.playerUnits.end()) {
        const auto stale = std::move(player->second);
        saved.playerUnits.erase(player);
        const auto fromOldParty = [&](std::uint32_t ref) {
            return std::find(stale.begin(), stale.end(), ref) != stale.end();
        };
        for (auto it = saved.namedUnits.begin(); it != saved.namedUnits.end();) {
            if (fromOldParty(it->second)) it = saved.namedUnits.erase(it);
            else ++it;
        }
        for (auto& entry : saved.unitGroups) {
            auto& members = entry.second;
            members.erase(std::remove_if(members.begin(), members.end(), fromOldParty), members.end());
        }
    }
    bindings.party.push_back(hero);
    IntroLookupScope scope(bindings);
    auto& vm = session->vm;
    vm.reset(lua_open(0));
    if (!vm || lua_newtag(vm.get()) != tagLuaCPtr || lua_newtag(vm.get()) != tagLuaCObj) return {};
    lua_register(vm.get(), "GetUnit", getIntroUnit);
    lua_register(vm.get(), "GetGroup", getIntroGroup);
    lua_register(vm.get(), "GroupGetSize", getIntroGroupSize);
    lua_register(vm.get(), "PlayerGetUnits", getIntroPlayerUnits);
    lua_register(vm.get(), "GetHero", getIntroHero);
    lua_register(vm.get(), "GroupGetUnit", getIntroGroupUnit);
    lua_register(vm.get(), "Floor", introFloor);
    lua_register(vm.get(), "ScenarioAddGoal", introScenarioAddGoal);
    lua_register(vm.get(), "SetLeaveZoneMode", introLeaveZone);
    lua_register(vm.get(), "out", introOutput);
    lua_register(vm.get(), "DelayGameStartEx", freezeIntroStart);
    lua_register(vm.get(), "c_BeginSequence", beginIntroSequence);
    lua_register(vm.get(), "IsUIActionIDPresent", introUiActionPresent);
    lua_register(vm.get(), "Sleep", LuaCFuncSleep);
    NScript::luaLastError.szError.clear();
    if (lua_dobuffer(vm.get(), common.data(), common.size(), path.c_str()) != 0) return {};
    lua_executeThreads(vm.get());
    if (!NScript::luaLastError.szError.empty()) return {};
    bindings.result.waitingForSequence = std::any_of(vm->threads.begin(), vm->threads.end(), [](const auto& thread) {
        return thread && thread->thisThreadIsSleeping > 0;
    });
    bindings.result.memberCount = introGroupSize(vm.get(), variant == 6102 ? "enemy" : "gangmembers");
    if (variant == 6213) {
        bindings.result.playerUnitCount = introGroupSize(vm.get(), "robbers");
    }
    result = bindings.result;
    result.partySize = static_cast<int>(bindings.party.size());
    result.heroPersonage = bindings.party.front()->personage;
    result.heroDeployPlace = *session->world.heroDeployPlace;
    return session;
}

bool introSequencePending(const IntroScriptSession& session) {
    const auto& state = session.bindings.result;
    return state.startFrozen && state.sequenceRequest != 0 && state.waitingForSequence;
}
const SavedWorldIndex& introWorld(const IntroScriptSession& session) { return session.world; }

int introSequenceRequest(const IntroScriptSession& session) {
    return introSequencePending(session) ? session.bindings.result.sequenceRequest : 0;
}

bool queueIntroInterfaceEvent(IntroScriptSession& session, int request) {
    // [TESTED: 2026-12-10 · matching, unrelated and duplicate events in both browser intros · testcases/reports/2026-12-10_browser_main_menu.md]
    if (request <= 0 || request != introSequenceRequest(session) || session.queuedInterfaceEvent) return false;
    session.queuedInterfaceEvent = request;
    return true;
}
}
