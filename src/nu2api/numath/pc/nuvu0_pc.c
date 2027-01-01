// from matohero src/nu2api/numath/pc/nuvu0_pc.c
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"

void NuMtxSetRotateXYZVU0(NUMTX *m, NUANGVEC *a) {
    NuMtxSetRotateXYZ(m, a);
}

void NuVec4MtxTransformHVU0(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0) {
    NuVec4MtxTransform(v, (NUVEC *)v0, m0);
}

void NuMtxScaleVU0(NUMTX *m, NUVEC *s) {
    NuMtxScale(m, s);
}

void NuMtxMulRVU0(NUMTX *m, NUMTX *m0, NUMTX *m1) {
    NuMtxMulR(m, m0, m1);
}

void NuVec4ScaleXYZVU0(NUVEC4 *v, NUVEC4 *v0, float k) {
    NuVec4Scale(v, v0, k);
}

void NuMtxPreScaleVU0(NUMTX *m, NUVEC *s) {
    NuMtxPreScale(m, s);
}

void NuVec4MtxTransformH(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0) {
    float y;
    float z;
    float w;

    y = m0->_01 * v0->x + m0->_11 * v0->y + (m0->_21 * v0->z + m0->_31 * v0->w);
    z = m0->_02 * v0->x + m0->_12 * v0->y + (m0->_22 * v0->z + m0->_32 * v0->w);
    w = m0->_03 * v0->x + m0->_13 * v0->y + (m0->_23 * v0->z + m0->_33 * v0->w);
    v->x = m0->_00 * v0->x + m0->_10 * v0->y + (m0->_20 * v0->z + m0->_30 * v0->w);
    v->y = y;
    v->z = z;
    v->w = w;
}

void NuVec4MtxRotateVU0(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z;
    v->y = y;
    v->z = z;
    v->w = v0->w;
}

void NuMtxMulVU0(NUMTX *m, NUMTX *m0, NUMTX *m1) {
    NuMtxMulH(m, m0, m1);
}

void NuVec4MtxTransformVU0x3(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0) {
    int i;

    for (i = 0; i != 3; i++) {
        float y = ((v0->y * m0->_11) + v0->x * m0->_01) + (v0->w * m0->_31) + v0->z * m0->_21;
        float z = (v0->y * m0->_12 + v0->x * m0->_02) + v0->z * m0->_22 + v0->w * m0->_32;
        float w = (v0->y * m0->_13 + v0->x * m0->_03) + v0->z * m0->_23 + v0->w * m0->_33;
        float x = (v0->y * m0->_10);

        x += (v0->w * m0->_30);
        x += (v0->x * m0->_00);
        x += (v0->z * m0->_20);
        v->x = x;
        v->y = y;
        v->z = z;
        v->w = w;
        v++;
        v0++;
    }
}

void NuMtxSetRotationXYVU0(NUMTX *m, NUANGVEC *a) {
    float cx = NU_COS_LUT(a->x);
    float sx = NU_SIN_LUT(a->x);
    float cy = NU_COS_LUT(a->y);
    float sy = NU_SIN_LUT(a->y);
    float cz = NU_COS_LUT(0);
    float sz = NU_SIN_LUT(0);

    m->_00 = cy * cz;
    m->_01 = cy * sz;
    m->_02 = -sy;
    m->_03 = 0.0f;
    m->_10 = (sx * sy * cz) - (cx * sz);
    m->_11 = (sx * sy * sz) + (cx * cz);
    m->_12 = sx * cy;
    m->_13 = 0.0f;
    m->_20 = (cx * sy * cz) + (sx * sz);
    m->_21 = (cx * sy * sz) - (sx * cz);
    m->_22 = cx * cy;
    m->_23 = 0.0f;
    m->_30 = 0.0f;
    m->_31 = 0.0f;
    m->_32 = 0.0f;
    m->_33 = 1.0f;
}

unsigned int NuVecToRGBA(NUVEC *v, float alpha) {
    unsigned int red = (v->x + 1.0f) * 127.5f;
    unsigned int green = (v->y + 1.0f) * 127.5f;
    unsigned int blue = (v->z + 1.0f) * 127.5f;
    unsigned int opacity = alpha * 255.0f;
    return (opacity << 24) + (red << 16) + (green << 8) + blue;
}

void NuVecMtxTransform(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z + m0->_31;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z + m0->_32;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z + m0->_30;
    v->y = y;
    v->z = z;
}
