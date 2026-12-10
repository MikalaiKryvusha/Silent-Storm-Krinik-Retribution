#include "scene-squad.h"

#include <fstream>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    std::ifstream input(argv[1]);
    std::vector<kr::SquadActor> members;
    if (!kr::readSquad(input, members)) return 3;
    std::cout << members.size() << '\n';
    for (const auto& member : members) {
        std::cout << member.slot << ' ' << member.name << ' ' << member.persona << ' ' << member.selected << ' '
                  << member.skeleton << ' ' << member.bind << ' ' << member.clip << ' ' << member.progress << ' '
                  << member.position[0] << ' ' << member.position[1] << ' ' << member.position[2] << ' '
                  << member.yaw << ' ' << member.parts.size() << '\n';
        for (const auto& part : member.parts) {
            std::cout << part.path << ' ' << part.diffuse << ' ' << part.rigid << '\n';
        }
    }
}
