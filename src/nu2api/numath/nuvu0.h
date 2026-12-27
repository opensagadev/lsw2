#ifndef NUVU0_H
#define NUVU0_H

#include "nu2api/numath/nufloat.h"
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

/* Vector steps that the files of nu3d take inline. */

static void VuVecAbs(NUVEC4 *v, NUVEC4 *v0) {
    v->x = NuFabs(v0->x);
    v->y = NuFabs(v0->y);
    v->z = NuFabs(v0->z);
    v->w = NuFabs(v0->w);
}

static void VuVecSet(NUVEC4 *v, float x, float y, float z, float w) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

static void VuVecAdd(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    v->x = v0->x + v1->x;
    v->y = v0->y + v1->y;
    v->z = v0->z + v1->z;
}

static void VuVecSub(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    v->x = v0->x - v1->x;
    v->y = v0->y - v1->y;
    v->z = v0->z - v1->z;
}

static void VuVecScale(NUVEC *v, NUVEC *v0, float k) {
    v->x = v0->x * k;
    v->y = v0->y * k;
    v->z = v0->z * k;
}

static float VuVecDot(NUVEC *v0, NUVEC *v1) {
    return v0->x * v1->x + v0->y * v1->y + v0->z * v1->z;
}

static float VuVecMagSqr(NUVEC *v) {
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

static void VuVecMin(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    NuVecMin(v, v0, v1);
}

static void VuVecMax(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    NuVecMax(v, v0, v1);
}

static void VuVecMtxTransform(NUVEC *v, NUVEC *v0, NUMTX *m) {
    NuVecMtxTransform(v, v0, m);
}

static void VuVecMtxRotate(NUVEC *v, NUVEC *v0, NUMTX *m) {
    float x;
    float y;

    x = (v0->x * m->_00) + (v0->y * m->_10) + (v0->z * m->_20);
    y = (v0->x * m->_01) + (v0->y * m->_11) + (v0->z * m->_21);
    v->z = (v0->x * m->_02) + (v0->y * m->_12) + (v0->z * m->_22);
    v->x = x;
    v->y = y;
}

static void VuVec4MtxTransform(NUVEC4 *v, NUVEC *v0, NUMTX *m) {
    v->x = (v0->x * m->_00) + (v0->y * m->_10) + (v0->z * m->_20) + m->_30;
    v->y = (v0->x * m->_01) + (v0->y * m->_11) + (v0->z * m->_21) + m->_31;
    v->z = (v0->x * m->_02) + (v0->y * m->_12) + (v0->z * m->_22) + m->_32;
    v->w = (v0->x * m->_03) + (v0->y * m->_13) + (v0->z * m->_23) + m->_33;
}

#endif
