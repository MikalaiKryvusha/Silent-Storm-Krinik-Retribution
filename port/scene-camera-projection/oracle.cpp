// Win32 oracle uses the full original transform stack and native matrix implementation.
#include "Main/StdAfx.h"
#include "Main/Transform.h"
#include <cstdio>

int main(int argc, char** argv)
{
    if (argc != 20) return 1;
    float p[17];
    for (int i = 0; i < 17; ++i) p[i] = static_cast<float>(std::atof(argv[i + 1]));
    CVec3 forward;
    (CQuat(p[5], V3_AXIS_Z) * CQuat(p[4], V3_AXIS_X)).GetYAxis(&forward);
    const CVec3 eye = CVec3(p[0], p[1], p[2]) - forward * p[3] + CVec3(p[14], p[15], p[16]);
    SHMatrix position;
    MakeMatrix(&position, p[4], p[5], p[6], eye);
    CTransformStack stack;
    stack.MakeProjective(CVec2(static_cast<float>(std::atoi(argv[18])), static_cast<float>(std::atoi(argv[19]))),
                         p[7], p[8], p[9], CVec2(p[10] + p[12] - 1, 1 - (p[11] + p[13])));
    stack.SetCamera(position);
    float rows[16];
    std::memcpy(rows, &stack.Get().forward, sizeof(rows));
    for (unsigned col = 0; col < 4; ++col)
        for (unsigned row = 0; row < 4; ++row)
            std::printf("%.9g ", static_cast<double>(rows[4 * row + col]));
    std::puts("");
}
