#include "mission-projection.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv)
{
    if (argc != 20) return 1;
    float v[17];
    for (int i = 0; i < 17; ++i) {
        char* end = nullptr;
        v[i] = std::strtof(argv[i + 1], &end);
        if (!end || end == argv[i + 1] || *end) return 1;
    }
    kr::MissionCamera c{{v[0], v[1], v[2]}, v[3], v[4], v[5], v[6], v[7], v[8], v[9], {v[10], v[11], v[12], v[13]}, {v[14], v[15], v[16]}};
    std::array<float, 16> matrix{};
    if (!kr::missionViewProjection(c, std::atoi(argv[18]), std::atoi(argv[19]), matrix)) return 2;
    for (float val : matrix) std::printf("%.9g ", static_cast<double>(val));
    std::puts("");
}
