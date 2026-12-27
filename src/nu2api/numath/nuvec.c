// from matohero src/nu2api/numath/nuvec.c
#include "nu2api/numath/nuvec.h"

#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nucore/nutypes.h"

NUVEC nuvec_zero;

NUVEC nuvec_one = {1.0f, 1.0f, 1.0f};

NUVEC nuvec_minus_one = {-1.0f, -1.0f, -1.0f};

NUVEC nuvec_x = {1.0f, 0.0f, 0.0f};

NUVEC nuvec_y = {0.0f, 1.0f, 0.0f};

float NuVecMtxTransformH(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float w = NuFdiv(1.0f, ((m0->_23 * v0->z + m0->_13 * v0->y) + m0->_03 * v0->x) + m0->_33);
    float y = (((m0->_21 * v0->z + m0->_11 * v0->y) + m0->_01 * v0->x) + m0->_31) * w;
    float z = (((m0->_22 * v0->z + m0->_12 * v0->y) + m0->_02 * v0->x) + m0->_32) * w;

    v->x = (m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z + m0->_30) * w;
    v->y = y;
    v->z = z;
    return w;
}

void NuVecMtxRotate(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z;
    v->y = y;
    v->z = z;
}

void NuVecInvMtxTransform(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float x = v0->x - m0->_30;
    float y = v0->y - m0->_31;
    float z = v0->z - m0->_32;

    v->x = x * m0->_00 + y * m0->_01 + z * m0->_02;
    v->y = x * m0->_10 + y * m0->_11 + z * m0->_12;
    v->z = x * m0->_20 + y * m0->_21 + z * m0->_22;
}

void NuVecInvMtxRotate(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_10 * v0->x + m0->_11 * v0->y + v0->z * m0->_12;
    float z = m0->_20 * v0->x + m0->_21 * v0->y + v0->z * m0->_22;

    v->x = m0->_00 * v0->x + m0->_01 * v0->y + v0->z * m0->_02;
    v->y = y;
    v->z = z;
}

void NuVecRotateX(NUVEC *v, NUVEC *v0, NUANG a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    float y = v0->y;
    float t;

    v->x = v0->x;
    v->y = y * c - v0->z * s;
    t = v0->z * c;
    v->z = y * s + t;
}

void NuVecRotateY(NUVEC *v, NUVEC *v0, NUANG a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    float x = v0->x;

    v->x = x * c + v0->z * s;
    v->y = v0->y;
    v->z = v0->z * c - x * s;
}

void NuVecRotateZ(NUVEC *v, NUVEC *v0, NUANG a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    float x = v0->x;
    float t;

    v->x = x * c - v0->y * s;
    t = v0->y * c;
    v->y = x * s + t;
    v->z = v0->z;
}

void NuVecRotateYValZ(NUVEC *out, float magnitude, NUANG angle) {
    float cosine = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sine = NuTrigTable[(angle >> 1) & 0x7fff];

    out->x = magnitude * sine;
    out->y = 0.0f;
    out->z = magnitude * cosine;
}

void NuVecNeg(NUVEC *out, NUVEC *vector) {
    out->x = -vector->x;
    out->y = -vector->y;
    out->z = -vector->z;
}

void NuVecAdd(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    v->x = v0->x + v1->x;
    v->y = v0->y + v1->y;
    v->z = v0->z + v1->z;
}

__inline void NuVecSub(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    v->x = v0->x - v1->x;
    v->y = v0->y - v1->y;
    v->z = v0->z - v1->z;
}

void NuVecScale(NUVEC *v, NUVEC *v0, float k) {
    v->x = v0->x * k;
    v->y = v0->y * k;
    v->z = v0->z * k;
}

void NuVecAddScale(NUVEC *v, NUVEC *v0, NUVEC *v1, float k) {
    v->x = v0->x + v1->x * k;
    v->y = v0->y + v1->y * k;
    v->z = v0->z + v1->z * k;
}

__inline void NuVecCross(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    float y = v0->z * v1->x - v0->x * v1->z;
    float z = v0->x * v1->y - v0->y * v1->x;

    v->x = v0->y * v1->z - v0->z * v1->y;
    v->y = y;
    v->z = z;
}

float NuVecDot(NUVEC *v0, NUVEC *v1) {
    return v0->x * v1->x + v0->y * v1->y + v0->z * v1->z;
}

void NuVecMax(NUVEC *v0, NUVEC *v1, NUVEC *v2) {
    if (v1->x > v2->x) {
        v0->x = v1->x;
    } else {
        v0->x = v2->x;
    }
    if (v1->y > v2->y) {
        v0->y = v1->y;
    } else {
        v0->y = v2->y;
    }
    if (v1->z > v2->z) {
        v0->z = v1->z;
    } else {
        v0->z = v2->z;
    }
}

void NuVecMin(NUVEC *v0, NUVEC *v1, NUVEC *v2) {
    if (v1->x < v2->x) {
        v0->x = v1->x;
    } else {
        v0->x = v2->x;
    }
    if (v1->y < v2->y) {
        v0->y = v1->y;
    } else {
        v0->y = v2->y;
    }
    if (v1->z < v2->z) {
        v0->z = v1->z;
    } else {
        v0->z = v2->z;
    }
}

__inline float NuVecMagSqr(NUVEC *v0) {
    return v0->x * v0->x + v0->y * v0->y + v0->z * v0->z;
}

float NuVecNorm(NUVEC *v, NUVEC *v0) {
    float len = NuFsqrt(NuVecMagSqr(v0));
    float leni;

    if (len > 0.0f) {
        leni = 1.0f / len;
    } else {
        leni = 0.0f;
    }

    v->x = leni * v0->x;
    v->y = leni * v0->y;
    v->z = leni * v0->z;
    return len;
}

float NuVecDistSqr(NUVEC *v0, NUVEC *v1, NUVEC *d) {
    NUVEC dist;

    if (d != NULL) {
        NuVecSub(d, v0, v1);
        return NuVecMagSqr(d);
    }
    NuVecSub(&dist, v0, v1);
    return NuVecMagSqr(&dist);
}

float NuVecXZDistSqr(NUVEC *v0, NUVEC *v1, NUVEC *d) {
    NUVEC dist;

    if (d != NULL) {
        d->x = v0->x - v1->x;
        d->y = 0.0f;
        d->z = v0->z - v1->z;
        return d->x * d->x + d->z * d->z;
    }
    dist.x = v0->x - v1->x;
    dist.z = v0->z - v1->z;
    return dist.x * dist.x + dist.z * dist.z;
}

void NuVecLerp(NUVEC *vt, NUVEC *v1, NUVEC *v0, float t) {
    float it = 1.0f - t;

    vt->x = t * v1->x + it * v0->x;
    vt->y = it * v0->y + t * v1->y;
    vt->z = it * v0->z + t * v1->z;
}

__inline float NuVecMag(NUVEC *v0) {
    return NuFsqrt(NuVecMagSqr(v0));
}
