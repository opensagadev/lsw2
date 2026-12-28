#ifndef NU2API_NUMATH_VUMTX_H
#define NU2API_NUMATH_VUMTX_H

#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"

extern "C" void NuMtxSetRotationAxis(NUMTX *m, NUANG angle, NUVEC *axis);

/* The matrix rotations that the C++ files take inline. Each object that uses one keeps a copy and
 * the linker folds them into one, so the copy that is left lies in the first file that uses it. */

static __inline void VuVecCopy(NUVEC4 *v, NUVEC4 *v0) {
    v->x = v0->x;
    v->y = v0->y;
    v->z = v0->z;
    v->w = v0->w;
}

static __inline void VuMtxCopy(NUMTX *m, NUMTX *m0) {
    VuVecCopy((NUVEC4 *)&m->_00, (NUVEC4 *)&m0->_00);
    VuVecCopy((NUVEC4 *)&m->_10, (NUVEC4 *)&m0->_10);
    VuVecCopy((NUVEC4 *)&m->_20, (NUVEC4 *)&m0->_20);
    VuVecCopy((NUVEC4 *)&m->_30, (NUVEC4 *)&m0->_30);
}

static __inline void VuMtxSetIdentity(NUMTX *m) {
    VuMtxCopy(m, &numtx_identity);
}

static __inline void VuMtxSetRotationZ(NUMTX *m, NUANG a) {
    float cosz = NU_COS_LUT(a);
    float sinz = NU_SIN_LUT(a);

    m->_00 = cosz;
    m->_01 = sinz;
    m->_02 = 0.0f;
    m->_03 = 0.0f;
    m->_10 = -sinz;
    m->_11 = cosz;
    m->_12 = 0.0f;
    m->_13 = 0.0f;
    m->_20 = numtx_identity._20;
    m->_21 = numtx_identity._21;
    m->_22 = numtx_identity._22;
    m->_23 = numtx_identity._23;
    m->_30 = numtx_identity._30;
    m->_31 = numtx_identity._31;
    m->_32 = numtx_identity._32;
    m->_33 = numtx_identity._33;
}

static __inline void VuMtxSetRotationX(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);

    m->_00 = numtx_identity._00;
    m->_01 = numtx_identity._01;
    m->_02 = numtx_identity._02;
    m->_03 = numtx_identity._03;
    m->_10 = 0.0f;
    m->_11 = cosx;
    m->_12 = sinx;
    m->_13 = 0.0f;
    m->_20 = 0.0f;
    m->_21 = -sinx;
    m->_22 = cosx;
    m->_23 = 0.0f;
    m->_30 = numtx_identity._30;
    m->_31 = numtx_identity._31;
    m->_32 = numtx_identity._32;
    m->_33 = numtx_identity._33;
}

static __inline void VuMtxSetRotationY(NUMTX *m, NUANG a) {
    float cosy = NU_COS_LUT(a);
    float siny = NU_SIN_LUT(a);

    m->_00 = cosy;
    m->_01 = 0.0f;
    m->_02 = -siny;
    m->_03 = 0.0f;
    m->_10 = numtx_identity._10;
    m->_11 = numtx_identity._11;
    m->_12 = numtx_identity._12;
    m->_13 = numtx_identity._13;
    m->_20 = siny;
    m->_21 = 0.0f;
    m->_22 = cosy;
    m->_23 = 0.0f;
    m->_30 = numtx_identity._30;
    m->_31 = numtx_identity._31;
    m->_32 = numtx_identity._32;
    m->_33 = numtx_identity._33;
}

static __inline void VuMtxRotateX(NUMTX *m, NUANG a) {
    float cosx;
    float sinx;
    float m01;
    float m11;
    float m21;
    float m31;

    cosx = NU_COS_LUT(a);
    sinx = NU_SIN_LUT(a);
    m01 = m->_01;
    m11 = m->_11;
    m21 = m->_21;
    m31 = m->_31;

    m->_01 = (m01 * cosx) - (m->_02 * sinx);
    m->_02 = (m->_02 * cosx) + (m01 * sinx);
    m->_11 = (m11 * cosx) - (m->_12 * sinx);
    m->_12 = (m->_12 * cosx) + (m11 * sinx);
    m->_21 = (m21 * cosx) - (m->_22 * sinx);
    m->_22 = (m21 * sinx) + (m->_22 * cosx);
    m->_31 = (m31 * cosx) - (m->_32 * sinx);
    m->_32 = (m31 * sinx) + (m->_32 * cosx);
}

static __inline void VuMtxRotateY(NUMTX *m, NUANG a) {
    float cosx;
    float sinx;
    float m00;
    float m10;
    float m20;
    float m30;

    cosx = NU_COS_LUT(a);
    sinx = NU_SIN_LUT(a);
    m00 = m->_00;
    m10 = m->_10;
    m20 = m->_20;
    m30 = m->_30;

    m->_00 = m00 * cosx + m->_02 * sinx;
    m->_02 = m->_02 * cosx - m00 * sinx;
    m->_10 = m10 * cosx + m->_12 * sinx;
    m->_12 = m->_12 * cosx - m10 * sinx;
    m->_20 = m20 * cosx + m->_22 * sinx;
    m->_22 = m->_22 * cosx - m20 * sinx;
    m->_30 = m30 * cosx + m->_32 * sinx;
    m->_32 = m->_32 * cosx - m30 * sinx;
}

static __inline void VuMtxRotateZ(NUMTX *m, NUANG a) {
    float cosx;
    float sinx;
    float m00;
    float m10;
    float m20;
    float m30;

    cosx = NU_COS_LUT(a);
    sinx = NU_SIN_LUT(a);
    m00 = m->_00;
    m10 = m->_10;
    m20 = m->_20;
    m30 = m->_30;

    m->_00 = (m00 * cosx) - (m->_01 * sinx);
    m->_01 = (m00 * sinx) + (m->_01 * cosx);
    m->_10 = (m10 * cosx) - (m->_11 * sinx);
    m->_11 = (m10 * sinx) + (m->_11 * cosx);
    m->_20 = (m20 * cosx) - (m->_21 * sinx);
    m->_21 = (m20 * sinx) + (m->_21 * cosx);
    m->_30 = (m30 * cosx) - (m->_31 * sinx);
    m->_31 = (m30 * sinx) + (m->_31 * cosx);
}

#endif
