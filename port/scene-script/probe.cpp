#include "scene-script.h"

#include <fstream>
#include <iostream>
#include <iterator>

namespace {
bool equal(const kr::EntranceScriptState& a, const kr::EntranceScriptState& b)
{
    if (a.variables != b.variables || a.stageCalls != b.stageCalls || a.objects.size() != b.objects.size()) return false;
    for (std::size_t i = 0; i < a.objects.size(); ++i) {
        const auto& p = a.objects[i];
        const auto& q = b.objects[i];
        if (p.name != q.name || p.classId != q.classId || p.stage != q.stage || p.maxStage != q.maxStage ||
            p.hp != q.hp || p.maxHp != q.maxHp) return false;
    }
    return true;
}
}
int main(int argc, char** argv)
{
    if (argc != 4) return 1;
    std::ifstream source(argv[1], std::ios::binary), input(argv[2]);
    if (!source || !input) return 1;
    std::string script{std::istreambuf_iterator<char>(source), {}};
    kr::EntranceScriptState state;
    for (int i = 0; i < 2; ++i) {
        kr::SceneScriptObject object;
        if (!(input >> object.name >> object.classId >> object.stage >> object.maxStage >> object.hp >> object.maxHp)) return 1;
        state.objects.push_back(std::move(object));
    }
    const std::string mode(argv[3]);
    if (mode == "audio")
        state.variables["FromBunkerWithLift"] = "1";
    else if (mode == "retry") {
        state.variables["FromBunkerWithLift"] = "1";
        const auto initial = state;
        std::string firstError;
        if (kr::runEntranceStartup(script, state, firstError) || !equal(state, initial) ||
            firstError != "PlaySound requires native audio") return 3;
        state.variables.erase("FromBunkerWithLift");
    } else if (mode == "refresh-hp") {
        state.objects[0].hp = 1;
        state.objects[1].hp = 3;
    } else if (mode == "stage")
        state.objects.front().stage = 1;
    else if (mode == "wrong-class")
        state.objects.back().classId = 0;
    else if (mode == "reset") {
        state.variables["PlatformPlace"] = "1";
        state.variables["Unrelated"] = "keep";
    } else if (mode != "startup")
        return 1;
    state.stageCalls = 99;
    kr::EntranceScriptState before = state;
    std::string error;
    if (!kr::runEntranceStartup(script, state, error)) {
        if (!equal(state, before)) return 3;
        std::cerr << error << '\n';
        return 2;
    }
    std::cout << "stages=" << state.stageCalls << " variables=" << state.variables.size() << "\n";
    for (auto key : {"PlatformPlace", "ETStoreState", "Unrelated"}) {
        auto it = state.variables.find(key);
        if (it != state.variables.end()) std::cout << key << "=" << it->second << "\n";
    }
    for (const auto& obj : state.objects)
        std::cout << obj.name << " stage=" << obj.stage << "/" << obj.maxStage << " hp=" << obj.hp << "/" << obj.maxHp << "\n";
}
