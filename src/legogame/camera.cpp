// from matohero src/game/camera.cpp
extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
}

extern "C" void SetEnvMapMtx(void) {
    NUMTX mtx;
    NUVEC scalevec;

    scalevec.x = 0.5f;
    scalevec.y = 0.5f;
    scalevec.z = 0.5f;
    NuMtxInvR(&mtx, &global_camera.mtx);
    NuMtxScale(&mtx, &scalevec);
    mtx._30 = 0.5f;
    mtx._31 = 0.5f;
    mtx._32 = 0.0f;
    mtx._33 = 1.0f;
    mtx._23 = 0.0f;
    mtx._13 = 0.0f;
    mtx._03 = 0.0f;
    NuRndrSetEnvMapMtx(&mtx);
}
