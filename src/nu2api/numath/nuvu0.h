#ifndef NUVU0_H
#define NUVU0_H

#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"

typedef __declspec(align(16)) union {
    float f[4];
    NUVEC4 v4;
    NUVEC v;

    struct {
        float x;
        float y;
        float z;
        float w;
    };
} _VUVEC;

typedef __declspec(align(16)) union {
    float f[4][4];
    _VUVEC v[4];
    NUMTX m;
} _VUMTX;

float NuFsqrt(float f);
void NuMtxSetRotationXYVU0(NUMTX *m, NUANGVEC *a);
void NuMtxSetRotateXYZVU0(NUMTX *m, NUANGVEC *a);
void NuMtxScaleVU0(NUMTX *m, NUVEC *s);
void NuMtxMulRVU0(NUMTX *m, NUMTX *m0, NUMTX *m1);
void NuVec4ScaleXYZVU0(NUVEC4 *v, NUVEC4 *v0, float k);
void NuMtxPreScaleVU0(NUMTX *m, NUVEC *s);
void NuVec4MtxRotateVU0(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0);
void NuMtxMulVU0(NUMTX *m, NUMTX *m0, NUMTX *m1);
void NuMtxPreScaleUVU0(NUMTX *m, float s);
void NuVecMtxTransform(NUVEC *v, NUVEC *v0, NUMTX *m0);

void NuMtxInvVU0(NUMTX *m, NUMTX *m0);

void NuVec4MtxTransformHVU0(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0);
int NuVecClipTestPointVU0(NUVEC *v, NUMTX *m);

#endif
