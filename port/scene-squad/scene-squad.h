#pragma once

#include <array>
#include <istream>
#include <string>
#include <vector>

namespace kr {
struct SquadPart {
    std::string path;
    int diffuse;
    bool rigid;
};
struct SquadActor {
    std::string name;
    int persona, slot;
    bool selected;
    int skeleton, bind, clip;
    float progress;
    std::array<float,3> position;
    float yaw;
    std::vector<SquadPart> parts;
};
bool readSquad(std::istream& input, std::vector<SquadActor>& members);
}
