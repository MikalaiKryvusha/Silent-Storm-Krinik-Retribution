#include "actor-pose.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace {
using Matrices = std::vector<kr::ActorMatrix>;

std::vector<std::uint8_t> read(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

bool near(float actual, float expected) { return std::abs(actual - expected) < 0.00005f; }

bool synthetic()
{
    const kr::ActorMatrix identity = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    kr::ActorRig rig{{{-1, {0, 0, 0}, {0, 0, 0, 1}, {2, 1, 1}},
                      {0, {1, 0, 0}, {0, 0, 0, 1}, {1, 1, 1}}},
                     {identity, identity}};
    rig.inverseBinds[0][3] = -1;
    kr::ActorClip clip{{0, -1}, {{{0, 0, 0}, {0, 0, 0, 1}}, {{0, 2, 0}, {0, 0, 1, 0}}}, {}, 1, 0, 1, 30};
    Matrices result;
    if (!kr::sampleActorPalette(rig, clip, 0.5f, result) || result.size() != 2) return false;
    // At halfway: a 90 degree turn, translated +1 along Y. Nonuniform
    // scale precedes inverse bind on the root and must not propagate to its child.
    if (!near(result[0][4], 2) || !near(result[0][7], -1) ||
        !near(result[1][3], 0) || !near(result[1][7], 2)) return false;
    clip.length = 0.5f;
    if (!kr::sampleActorPalette(rig, clip, 1, result) || !near(result[0][0], -2)) return false;
    const auto previous = result;
    return !kr::sampleActorPalette(rig, clip, 1.01f, result) && result == previous;
}

void printPalette(const Matrices& palette)
{
    std::printf("[");
    for (std::size_t i = 0; i < palette.size(); ++i) {
        std::printf("%s[", i ? "," : "");
        for (std::size_t j = 0; j < 16; ++j) std::printf("%s%.8g", j ? "," : "", palette[i][j]);
        std::printf("]");
    }
    std::puts("]");
}
}

int main(int argc, char** argv)
{
    if (!synthetic()) return 1;
    std::puts("two-bone SLERP, nonuniform inverse bind and fractional last key verified");
    if (argc == 1) return 0;
    if (argc != 5) return 2;
    const auto skeleton = read(argv[1]), binds = read(argv[2]);
    kr::ActorRig rig;
    if (!kr::decodeActorRig({skeleton.data(), skeleton.size()}, {binds.data(), binds.size()}, rig) ||
        rig.bones.size() != 63 || rig.inverseBinds.size() != 46) return 3;
    if (kr::decodeActorRig({skeleton.data(), skeleton.size() - 3}, {binds.data(), binds.size()}, rig) ||
        kr::decodeActorRig({skeleton.data(), skeleton.size()}, {binds.data(), binds.size() - 3}, rig)) return 9;
    for (int i = 3; i <= 4; ++i) {
        const auto bytes = read(argv[i]);
        kr::ActorClip clip;
        if (!kr::decodeActorClip({bytes.data(), bytes.size()}, rig, clip) ||
            clip.length != (i == 3 ? 0 : 35) || clip.framesPerSecond != 30) return 4;
        Matrices first, middle, last;
        kr::ActorMatrix head;
        if (!kr::sampleActorPalette(rig, clip, 0, first) ||
            !kr::sampleActorPalette(rig, clip, 0.5f, middle) ||
            !kr::sampleActorPalette(rig, clip, 1, last, &head)) return 5;
        if ((i == 3 && (first != middle || middle != last)) ||
            (i == 4 && (first == middle || middle == last))) return 6;
        // Independent expected values from the body clip and archived native pose
        // comparison. Matrix row 0, column 3 is the left-hand skin transform's translation X.
        const float expected = i == 3 ? -0.7506225f : -1.1829163f;
        if (!near(last[26][3], expected)) return 7;
        if (kr::decodeActorClip({bytes.data(), bytes.size() - 3}, rig, clip)) return 8;
        printPalette(last);
        // CAPoseMemorizer's bone 12 with the slot's actor placement removed.
        if (!near(head[3], i == 3 ? -0.0698649f : 0.0975697f) ||
            !near(head[11], i == 3 ? 1.6199666f : 0.9333538f)) return 10;
        printPalette({head});
    }
    return 0;
}
