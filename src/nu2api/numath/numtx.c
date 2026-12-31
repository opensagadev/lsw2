// from matohero src/nu2api/numath/numtx.c
#include "nu2api/numath/numtx.h"

#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"

NUMTX numtx_identity = {
    1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
};

void NuMtxSetZero(NUMTX *m) {
    *m = numtx_zero;
}

void NuMtxSetIdentity(NUMTX *m) {
    *m = numtx_identity;
}

void NuMtxSetTranslation(NUMTX *m, NUVEC *t) {
    m->_30 = t->x;
    m->_31 = t->y;
    m->_32 = t->z;
    m->_01 = m->_02 = m->_03 = m->_10 = m->_12 = m->_13 = m->_20 = m->_21 = m->_23 = 0.0f;
    m->_00 = m->_11 = m->_22 = m->_33 = 1.0f;
}

void NuMtxSetScale(NUMTX *m, NUVEC *s) {
    m->_00 = s->x;
    m->_11 = s->y;
    m->_22 = s->z;
    m->_01 = m->_02 = m->_03 = m->_10 = m->_12 = m->_13 = m->_20 = m->_21 = m->_23 = m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

void NuMtxSetRotationX(NUMTX *m, NUANG a) {
    m->_11 = m->_22 = NU_COS_LUT(a);
    m->_12 = NU_SIN_LUT(a);
    m->_21 = -m->_12;
    m->_00 = 1.0f;
    m->_01 = m->_02 = m->_03 = m->_23 = m->_10 = m->_20 = m->_13 = m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

void NuMtxSetRotationY(NUMTX *m, NUANG a) {
    m->_00 = m->_22 = NU_COS_LUT(a);
    m->_20 = NU_SIN_LUT(a);
    m->_02 = -m->_20;
    m->_11 = 1.0f;
    m->_01 = m->_10 = m->_03 = m->_23 = m->_12 = m->_21 = m->_13 = m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

void NuMtxSetRotationZ(NUMTX *m, NUANG a) {
    m->_00 = m->_11 = NU_COS_LUT(a);
    m->_01 = NU_SIN_LUT(a);
    m->_10 = -m->_01;
    m->_22 = 1.0;
    m->_02 = m->_12 = m->_03 = m->_23 = m->_20 = m->_21 = m->_13 = m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0;
}

void NuMtxSetRotationAxis(NUMTX *m, NUANG angle, NUVEC *axis) {
    NUANG half_angle = angle >> 1;
    float sine = NuTrigTable[(half_angle >> 1) & 0x7fff];
    float cosine = NuTrigTable[((half_angle + 0x4000) >> 1) & 0x7fff];
    float a = axis->x * sine;
    float two_a = a + a;
    float b = axis->y * sine;
    float two_b = b + b;
    float c = axis->z * sine;
    float two_c = c + c;
    float two_sa = cosine * two_a;
    float two_aa = a * two_a;
    float two_sb = cosine * two_b;
    float two_ab = a * two_b;
    float two_bb = b * two_b;
    float two_sc = cosine * two_c;
    float two_ac = a * two_c;
    float two_bc = b * two_c;
    float two_cc = c * two_c;

    m->_00 = 1.0f - (two_bb + two_cc);
    m->_11 = 1.0f - (two_aa + two_cc);
    m->_22 = 1.0f - (two_aa + two_bb);
    m->_33 = 1.0f;
    m->_01 = two_ab + two_sc;
    m->_02 = two_ac - two_sb;
    m->_03 = 0.0f;
    m->_10 = two_ab - two_sc;
    m->_12 = two_bc + two_sa;
    m->_13 = 0.0f;
    m->_20 = two_ac + two_sb;
    m->_21 = two_bc - two_sa;
    m->_23 = 0.0f;
    m->_30 = m->_31 = m->_32 = 0.0f;
}

void NuMtxTranslate(NUMTX *m, NUVEC *t) {
    m->_30 += t->x;
    m->_31 += t->y;
    m->_32 += t->z;
}

void NuMtxPreTranslate(NUMTX *m, NUVEC *t) {
    m->_30 += t->x * m->_00 + (t->y * m->_10 + t->z * m->_20);
    m->_31 += t->x * m->_01 + (t->y * m->_11 + t->z * m->_21);
    m->_32 += t->x * m->_02 + (t->y * m->_12 + t->z * m->_22);
}

void NuMtxScale(NUMTX *m, NUVEC *s) {
    m->_00 *= s->x;
    m->_01 *= s->y;
    m->_02 *= s->z;
    m->_10 *= s->x;
    m->_11 *= s->y;
    m->_12 *= s->z;
    m->_20 *= s->x;
    m->_21 *= s->y;
    m->_22 *= s->z;
    m->_30 *= s->x;
    m->_31 *= s->y;
    m->_32 *= s->z;
}

void NuMtxScaleU(NUMTX *m, float s) {
    m->_00 *= s;
    m->_01 *= s;
    m->_02 *= s;
    m->_10 *= s;
    m->_11 *= s;
    m->_12 *= s;
    m->_20 *= s;
    m->_21 *= s;
    m->_22 *= s;
    m->_30 *= s;
    m->_31 *= s;
    m->_32 *= s;
}

NUVEC NuMtxGetScale(NUMTX *m) {
    NUVEC scale;

    scale.x = NuFsqrt(m->_00 * m->_00 + m->_01 * m->_01 + m->_02 * m->_02);
    scale.y = NuFsqrt(m->_10 * m->_10 + m->_11 * m->_11 + m->_12 * m->_12);
    scale.z = NuFsqrt(m->_20 * m->_20 + m->_21 * m->_21 + m->_22 * m->_22);

    return scale;
}

void NuMtxPreScale(NUMTX *m, NUVEC *s) {
    m->_00 *= s->x;
    m->_01 *= s->x;
    m->_02 *= s->x;
    m->_10 *= s->y;
    m->_11 *= s->y;
    m->_12 *= s->y;
    m->_20 *= s->z;
    m->_21 *= s->z;
    m->_22 *= s->z;
}

void NuMtxRotateX(NUMTX *m, NUANG angle) {
    float cos_x = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sin_x = NuTrigTable[(angle >> 1) & 0x7fff];
    float m01 = m->_01;
    float m11 = m->_11;
    float m21 = m->_21;
    float m31 = m->_31;

    m->_01 = (m01 * cos_x) - (m->_02 * sin_x);
    m->_02 = (m01 * sin_x) + (m->_02 * cos_x);
    m->_11 = (m11 * cos_x) - (m->_12 * sin_x);
    m->_12 = (m11 * sin_x) + (m->_12 * cos_x);
    m->_21 = (m21 * cos_x) - (m->_22 * sin_x);
    m->_22 = (m21 * sin_x) + (m->_22 * cos_x);
    m->_31 = (m31 * cos_x) - (m->_32 * sin_x);
    m->_32 = (m31 * sin_x) + (m->_32 * cos_x);
}

void NuMtxPreRotateX(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);
    float _10 = m->_10;
    float _11 = m->_11;
    float _12 = m->_12;

    m->_10 = (cosx * _10 + m->_20 * sinx);
    m->_11 = cosx * _11 + m->_21 * sinx;
    m->_12 = cosx * _12 + m->_22 * sinx;
    m->_20 = m->_20 * cosx - sinx * _10;
    m->_21 = m->_21 * cosx - sinx * _11;
    m->_22 = m->_22 * cosx - sinx * _12;
}

void NuMtxRotateY(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);
    float m00 = m->_00;
    float m10 = m->_10;
    float m20 = m->_20;
    float m30 = m->_30;

    m->_00 = (m00 * cosx) + (m->_02 * sinx);
    m->_02 = (m->_02 * cosx) - (m00 * sinx);
    m->_10 = (m10 * cosx) + (m->_12 * sinx);
    m->_12 = (m->_12 * cosx) - (m10 * sinx);
    m->_20 = (m20 * cosx) + (m->_22 * sinx);
    m->_22 = (m->_22 * cosx) - (m20 * sinx);
    m->_30 = (m30 * cosx) + (m->_32 * sinx);
    m->_32 = (m->_32 * cosx) - (m30 * sinx);
}

void NuMtxPreRotateY(NUMTX *m, NUANG angle) {
    float cos_y = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sin_y = NuTrigTable[(angle >> 1) & 0x7fff];
    float m00 = m->_00;
    float m01 = m->_01;
    float m02 = m->_02;

    m->_00 = (cos_y * m00) - (m->_20 * sin_y);
    m->_01 = (cos_y * m01) - (m->_21 * sin_y);
    m->_02 = (cos_y * m02) - (m->_22 * sin_y);
    m->_20 = sin_y * m00 + m->_20 * cos_y;
    m->_21 = sin_y * m01 + m->_21 * cos_y;
    m->_22 = sin_y * m02 + m->_22 * cos_y;
}

void NuMtxRotateZ(NUMTX *m, NUANG angle) {
    float cos_z = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sin_z = NuTrigTable[(angle >> 1) & 0x7fff];
    float m00 = m->_00;
    float m10 = m->_10;
    float m20 = m->_20;
    float m30 = m->_30;

    m->_00 = (m00 * cos_z) - (m->_01 * sin_z);
    m->_01 = (m00 * sin_z) + (m->_01 * cos_z);
    m->_10 = (m10 * cos_z) - (m->_11 * sin_z);
    m->_11 = (m10 * sin_z) + (m->_11 * cos_z);
    m->_20 = (m20 * cos_z) - (m->_21 * sin_z);
    m->_21 = (m20 * sin_z) + (m->_21 * cos_z);
    m->_30 = (m30 * cos_z) - (m->_31 * sin_z);
    m->_31 = (m30 * sin_z) + (m->_31 * cos_z);
}

void NuMtxPreRotateZ(NUMTX *m, NUANG a) {
    float cosx = NU_COS_LUT(a);
    float sinx = NU_SIN_LUT(a);
    float m00 = m->_00;
    float m01 = m->_01;
    float m02 = m->_02;

    m->_00 = cosx * m00 + m->_10 * sinx;
    m->_01 = cosx * m01 + m->_11 * sinx;
    m->_02 = cosx * m02 + m->_12 * sinx;
    m->_10 = m->_10 * cosx - sinx * m00;
    m->_11 = m->_11 * cosx - sinx * m01;
    m->_12 = m->_12 * cosx - sinx * m02;
}

void NuMtxSetRotateXYZ(NUMTX *m, NUANGVEC *a) {
    float cosx = NU_COS_LUT(a->x);
    float sinx = NU_SIN_LUT(a->x);
    float cosy = NU_COS_LUT(a->y);
    float siny = NU_SIN_LUT(a->y);
    float cosz = NU_COS_LUT(a->z);
    float sinz = NU_SIN_LUT(a->z);

    m->_00 = cosy * cosz;
    m->_01 = cosy * sinz;
    m->_02 = -siny;
    m->_03 = 0.0f;
    m->_10 = (sinx * siny * cosz) - (cosx * sinz);
    m->_11 = (sinx * siny * sinz) + (cosx * cosz);
    m->_12 = sinx * cosy;
    m->_13 = 0.0f;
    m->_20 = (cosx * siny * cosz) + (sinx * sinz);
    m->_21 = (cosx * siny * sinz) - (sinx * cosz);
    m->_22 = cosx * cosy;
    m->_23 = 0.0f;
    m->_30 = 0.0f;
    m->_31 = 0.0f;
    m->_32 = 0.0f;
    m->_33 = 1.0f;
}

void NuMtxMul(NUMTX *m, NUMTX *m0, NUMTX *m1) {
    NUMTX gm;
    gm._00 = (m0->_00 * m1->_00) + (m0->_01 * m1->_10) + (m0->_02 * m1->_20);
    gm._01 = (m0->_00 * m1->_01) + (m0->_01 * m1->_11) + (m0->_02 * m1->_21);
    gm._02 = (m0->_00 * m1->_02) + (m0->_01 * m1->_12) + (m0->_02 * m1->_22);
    gm._03 = 0.0f;
    gm._10 = (m0->_10 * m1->_00) + (m0->_11 * m1->_10) + (m0->_12 * m1->_20);
    gm._11 = (m0->_10 * m1->_01) + (m0->_11 * m1->_11) + (m0->_12 * m1->_21);
    gm._12 = (m0->_10 * m1->_02) + (m0->_11 * m1->_12) + (m0->_12 * m1->_22);
    gm._13 = 0.0f;
    gm._20 = (m0->_20 * m1->_00) + (m0->_21 * m1->_10) + (m0->_22 * m1->_20);
    gm._21 = (m0->_20 * m1->_01) + (m0->_21 * m1->_11) + (m0->_22 * m1->_21);
    gm._22 = (m0->_20 * m1->_02) + (m0->_21 * m1->_12) + (m0->_22 * m1->_22);
    gm._23 = 0.0f;
    gm._30 = (m0->_30 * m1->_00) + (m0->_31 * m1->_10) + (m0->_32 * m1->_20) + m1->_30;
    gm._31 = (m0->_30 * m1->_01) + (m0->_31 * m1->_11) + (m0->_32 * m1->_21) + m1->_31;
    gm._32 = (m0->_30 * m1->_02) + (m0->_31 * m1->_12) + (m0->_32 * m1->_22) + m1->_32;
    gm._33 = 1.0f;
    *m = gm;
}

void NuMtxMulH(NUMTX *m, NUMTX *m0, NUMTX *m1) {
    NUMTX gm;

    gm._00 = (m0->_00 * m1->_00) + (m0->_01 * m1->_10) + (m0->_02 * m1->_20) + (m0->_03 * m1->_30);
    gm._01 = (m0->_00 * m1->_01) + (m0->_01 * m1->_11) + (m0->_02 * m1->_21) + (m0->_03 * m1->_31);
    gm._02 = (m0->_00 * m1->_02) + (m0->_01 * m1->_12) + (m0->_02 * m1->_22) + (m0->_03 * m1->_32);
    gm._03 = (m0->_00 * m1->_03) + (m0->_01 * m1->_13) + (m0->_02 * m1->_23) + (m0->_03 * m1->_33);
    gm._10 = (m0->_10 * m1->_00) + (m0->_11 * m1->_10) + (m0->_12 * m1->_20) + (m0->_13 * m1->_30);
    gm._11 = (m0->_10 * m1->_01) + (m0->_11 * m1->_11) + (m0->_12 * m1->_21) + (m0->_13 * m1->_31);
    gm._12 = (m0->_10 * m1->_02) + (m0->_11 * m1->_12) + (m0->_12 * m1->_22) + (m0->_13 * m1->_32);
    gm._13 = (m0->_10 * m1->_03) + (m0->_11 * m1->_13) + (m0->_12 * m1->_23) + (m0->_13 * m1->_33);
    gm._20 = (m0->_20 * m1->_00) + (m0->_21 * m1->_10) + (m0->_22 * m1->_20) + (m0->_23 * m1->_30);
    gm._21 = (m0->_20 * m1->_01) + (m0->_21 * m1->_11) + (m0->_22 * m1->_21) + (m0->_23 * m1->_31);
    gm._22 = (m0->_20 * m1->_02) + (m0->_21 * m1->_12) + (m0->_22 * m1->_22) + (m0->_23 * m1->_32);
    gm._23 = (m0->_20 * m1->_03) + (m0->_21 * m1->_13) + (m0->_22 * m1->_23) + (m0->_23 * m1->_33);
    gm._30 = (m0->_30 * m1->_00) + (m0->_31 * m1->_10) + (m0->_32 * m1->_20) + (m0->_33 * m1->_30);
    gm._31 = (m0->_30 * m1->_01) + (m0->_31 * m1->_11) + (m0->_32 * m1->_21) + (m0->_33 * m1->_31);
    gm._32 = (m0->_30 * m1->_02) + (m0->_31 * m1->_12) + (m0->_32 * m1->_22) + (m0->_33 * m1->_32);
    gm._33 = (m0->_30 * m1->_03) + (m0->_31 * m1->_13) + (m0->_32 * m1->_23) + (m0->_33 * m1->_33);
    *m = gm;
}

void NuMtxMulR(NUMTX *m, NUMTX *m0, NUMTX *m1) {
    NUMTX gm;

    gm._00 = (m0->_00 * m1->_00) + (m0->_01 * m1->_10) + (m0->_02 * m1->_20);
    gm._01 = (m0->_00 * m1->_01) + (m0->_01 * m1->_11) + (m0->_02 * m1->_21);
    gm._02 = (m0->_00 * m1->_02) + (m0->_01 * m1->_12) + (m0->_02 * m1->_22);
    gm._03 = 0.0;
    gm._10 = (m0->_10 * m1->_00) + (m0->_11 * m1->_10) + (m0->_12 * m1->_20);
    gm._11 = (m0->_10 * m1->_01) + (m0->_11 * m1->_11) + (m0->_12 * m1->_21);
    gm._12 = (m0->_10 * m1->_02) + (m0->_11 * m1->_12) + (m0->_12 * m1->_22);
    gm._13 = 0.0;
    gm._20 = (m0->_20 * m1->_00) + (m0->_21 * m1->_10) + (m0->_22 * m1->_20);
    gm._21 = (m0->_20 * m1->_01) + (m0->_21 * m1->_11) + (m0->_22 * m1->_21);
    gm._22 = (m0->_20 * m1->_02) + (m0->_21 * m1->_12) + (m0->_22 * m1->_22);
    gm._23 = 0.0;
    gm._30 = gm._31 = gm._32 = 0.0f;
    gm._33 = 1.0;
    *m = gm;
}

void NuMtxTransposeR(NUMTX *m, NUMTX *m0) {
    float t;

    t = m0->_01;
    m->_01 = m0->_10;
    m->_10 = t;
    t = m0->_02;
    m->_02 = m0->_20;
    m->_20 = t;
    t = m0->_12;
    m->_12 = m0->_21;
    m->_21 = t;
    m->_00 = m0->_00;
    m->_11 = m0->_11;
    m->_22 = m0->_22;
    m->_30 = m0->_30;
    m->_31 = m0->_31;
    m->_32 = m0->_32;
    m->_33 = m0->_33;
}

void NuMtxTranspose(NUMTX *m, NUMTX *m0) {
    float t;

    t = m0->_01;
    m->_01 = m0->_10;
    m->_10 = t;
    t = m0->_02;
    m->_02 = m0->_20;
    m->_20 = t;
    t = m0->_03;
    m->_03 = m0->_30;
    m->_30 = t;
    t = m0->_12;
    m->_12 = m0->_21;
    m->_21 = t;
    t = m0->_13;
    m->_13 = m0->_31;
    m->_31 = t;
    t = m0->_23;
    m->_23 = m0->_32;
    m->_32 = t;
    m->_00 = m0->_00;
    m->_11 = m0->_11;
    m->_22 = m0->_22;
    m->_33 = m0->_33;
}

void NuMtxInv(NUMTX *m, NUMTX *m0) {
    float t;

    float tx = -m0->_30;
    float ty = -m0->_31;
    float tz = -m0->_32;

    t = m0->_01;
    m->_01 = m0->_10;
    m->_10 = t;
    t = m0->_02;
    m->_02 = m0->_20;
    m->_20 = t;
    t = m0->_12;
    m->_12 = m0->_21;
    m->_21 = t;
    m->_00 = m0->_00;
    m->_11 = m0->_11;
    m->_22 = m0->_22;
    m->_30 = (m->_00 * tx) + (m->_10 * ty) + (m->_20 * tz);
    m->_31 = (m->_01 * tx) + (m->_11 * ty) + (m->_21 * tz);
    m->_32 = (m->_02 * tx) + (m->_12 * ty) + (m->_22 * tz);
    m->_03 = m->_13 = m->_23 = 0.0f;
    m->_33 = 1.0f;
}

void NuMtxInvR(NUMTX *m, NUMTX *m0) {
    float t;

    t = m0->_01;
    m->_01 = m0->_10;
    m->_10 = t;
    t = m0->_02;
    m->_02 = m0->_20;
    m->_20 = t;
    t = m0->_12;
    m->_12 = m0->_21;
    m->_21 = t;
    m->_00 = m0->_00;
    m->_11 = m0->_11;
    m->_22 = m0->_22;
    m->_23 = 0.0f;
    m->_13 = m->_23;
    m->_03 = m->_13;
    m->_32 = 0.0f;
    m->_31 = m->_32;
    m->_30 = m->_31;
    m->_33 = 1.0f;
}

static __inline float InvHFabs(float f) {
    float result;

    *(int *)&result = *(int *)&f & 0x7fffffff;
    return result;
}

void NuMtxInvRSS(NUMTX *inv, NUMTX *T) {
    float det;
    float invdet;
    NUMTX gm;

    det = (T->_00 * (T->_11 * T->_22 - T->_12 * T->_21)) - (T->_01 * (T->_10 * T->_22 - T->_12 * T->_20)) +
          (T->_02 * (T->_10 * T->_21 - T->_11 * T->_20));
    invdet = 1.0f / det;
    gm._00 = (T->_11 * T->_22 - T->_12 * T->_21) * invdet;
    gm._10 = (T->_10 * T->_22 - T->_12 * T->_20) * -invdet;
    gm._20 = (T->_10 * T->_21 - T->_11 * T->_20) * invdet;
    gm._01 = (T->_01 * T->_22 - T->_02 * T->_21) * -invdet;
    gm._11 = (T->_00 * T->_22 - T->_02 * T->_20) * invdet;
    gm._21 = -((T->_00 * T->_21 - T->_01 * T->_20) * invdet);
    gm._02 = (T->_01 * T->_12 - T->_02 * T->_11) * invdet;
    gm._12 = (T->_00 * T->_12 - T->_02 * T->_10) * -invdet;
    gm._22 = (T->_00 * T->_11 - T->_01 * T->_10) * invdet;
    gm._03 = 0.0f;
    gm._13 = 0.0f;
    gm._23 = 0.0f;
    gm._33 = 1.0f;
    gm._30 = 0.0f;
    gm._31 = 0.0f;
    gm._32 = 0.0f;
    *inv = gm;
}

void NuMtxInvH(NUMTX *mi, NUMTX *m0) {
    // there's some weird stack alignment stuff going on here...
    // also not sure if this semantically matches the original implementation
    int p[4];
    int j;
    int k;
    int i;
    float a[4][4];
    int n;
    float local_1c;
    float localm20;
    float localm28;
    float localm30;

    n = 4;

    a[0][0] = m0->_00;
    a[0][1] = m0->_01;
    a[0][2] = m0->_02;
    a[0][3] = m0->_03;
    a[1][0] = m0->_10;
    a[1][1] = m0->_11;
    a[1][2] = m0->_12;
    a[1][3] = m0->_13;
    a[2][0] = m0->_20;
    a[2][1] = m0->_21;
    a[2][2] = m0->_22;
    a[2][3] = m0->_23;
    a[3][0] = m0->_30;
    a[3][1] = m0->_31;
    a[3][2] = m0->_32;
    a[3][3] = m0->_33;

    for (i = 0; i < n; i++) {
        localm20 = 0.0f;
        p[i] = 0;

        for (j = i; j < n; j++) {
            local_1c = 0.0f;

            for (k = i; k < n; k++) {
                local_1c += InvHFabs(a[j][k]);
            }

            localm28 = NuFdiv(InvHFabs(a[j][i]), local_1c);

            if (localm20 < localm28) {
                localm20 = localm28;
                p[i] = j;
            }
        }

        if (localm20 == 0.0f) {
            return;
        }

        if (p[i] != i) {
            for (k = 0; k < n; k++) {
                float f;

                f = a[i][k];
                a[i][k] = a[p[i]][k];
                a[p[i]][k] = f;
            }
        }

        localm30 = a[i][i];

        for (k = 0; k < n; k++) {
            if (k != i) {
                a[i][k] = -a[i][k] / localm30;
                for (j = 0; j < n; j++) {
                    if (j != i) {
                        a[j][k] += a[j][i] * a[i][k];
                    }
                }
            }
        }

        for (j = 0; j < n; j++) {
            a[j][i] = a[j][i] / localm30;
        }

        a[i][i] = 1.0f / localm30;
    }

    for (i = n - 1; i >= 0; i--) {
        if (p[i] != i) {
            for (j = 0; j < n; j++) {
                float f;

                f = a[j][i];
                a[j][i] = a[j][p[i]];
                a[j][p[i]] = f;
            }
        }
    }

    mi->_00 = a[0][0];
    mi->_01 = a[0][1];
    mi->_02 = a[0][2];
    mi->_03 = a[0][3];
    mi->_10 = a[1][0];
    mi->_11 = a[1][1];
    mi->_12 = a[1][2];
    mi->_13 = a[1][3];
    mi->_20 = a[2][0];
    mi->_21 = a[2][1];
    mi->_22 = a[2][2];
    mi->_23 = a[2][3];
    mi->_30 = a[3][0];
    mi->_31 = a[3][1];
    mi->_32 = a[3][2];
    mi->_33 = a[3][3];
}

void NuMtxAlignY(NUMTX *m, NUVEC *v) {
    float s;

    m->_10 = v->x;
    m->_11 = v->y;
    m->_12 = v->z;
    m->_00 = ((m->_11 * m->_22) - m->_12 * m->_21);
    m->_01 = m->_20 * m->_12 - m->_10 * m->_22;
    m->_02 = m->_10 * m->_21 - m->_20 * m->_11;

    s = NuFsqrt(m->_00 * m->_00 + m->_01 * m->_01 + m->_02 * m->_02);
    s = NuFdiv(1.0f, s);

    m->_00 = m->_00 * s;
    m->_01 = m->_01 * s;
    m->_02 = m->_02 * s;
    m->_20 = m->_01 * m->_12 - m->_02 * m->_11;
    m->_21 = m->_10 * m->_02 - m->_00 * m->_12;
    m->_22 = m->_00 * m->_11 - m->_01 * m->_10;
}

void NuMtxAlignZ(NUMTX *m, NUVEC *v) {
    float dot;
    float absdot;
    float xLenSq = m->_00 * m->_00 + m->_01 * m->_01 + m->_02 * m->_02;
    float yLenSq = m->_10 * m->_10 + m->_11 * m->_11 + m->_12 * m->_12;
    float zLenSq = m->_20 * m->_20 + m->_21 * m->_21 + m->_22 * m->_22;

    float len = NuFsqrt(NuFdiv(zLenSq, v->x * v->x + v->y * v->y + v->z * v->z));
    m->_20 = v->x * len;
    m->_21 = v->y * len;
    m->_22 = v->z * len;

    dot = NuVecDot((NUVEC *)&m->_10, (NUVEC *)&m->_20);
    *(int *)&absdot = *(int *)&dot & 0x7fffffff;
    if (absdot > 0.86602540378f /* cos(30 deg) */) {
        NuVecCross((NUVEC *)&m->_10, (NUVEC *)&m->_20, (NUVEC *)&m->_00);
        len = NuFsqrt(NuFdiv(yLenSq, m->_10 * m->_10 + m->_11 * m->_11 + m->_12 * m->_12));
        m->_10 = m->_10 * len;
        m->_11 = m->_11 * len;
        m->_12 = m->_12 * len;
        NuVecCross((NUVEC *)&m->_00, (NUVEC *)&m->_10, (NUVEC *)&m->_20);
        len = NuFsqrt(NuFdiv(xLenSq, m->_00 * m->_00 + m->_01 * m->_01 + m->_02 * m->_02));
        m->_00 = m->_00 * len;
        m->_01 = m->_01 * len;
        m->_02 = m->_02 * len;
    } else {
        NuVecCross((NUVEC *)&m->_00, (NUVEC *)&m->_10, (NUVEC *)&m->_20);
        len = NuFsqrt(NuFdiv(xLenSq, m->_00 * m->_00 + m->_01 * m->_01 + m->_02 * m->_02));
        m->_00 = m->_00 * len;
        m->_01 = m->_01 * len;
        m->_02 = m->_02 * len;
        NuVecCross((NUVEC *)&m->_10, (NUVEC *)&m->_20, (NUVEC *)&m->_00);
        len = NuFsqrt(NuFdiv(yLenSq, m->_10 * m->_10 + m->_11 * m->_11 + m->_12 * m->_12));
        m->_10 = m->_10 * len;
        m->_11 = m->_11 * len;
        m->_12 = m->_12 * len;
    }
}

void NuMtxLookAtY(NUMTX *m, NUVEC *pnt) {
    NUVEC v;

    v.x = pnt->x - m->_30;
    v.y = pnt->y - m->_31;
    v.z = pnt->z - m->_32;

    NuVecNorm(&v, &v);
    NuMtxAlignY(m, &v);
}

void NuMtxLookAtZ(NUMTX *m, NUVEC *pnt) {
    NUVEC v;

    v.x = pnt->x - m->_30;
    v.y = pnt->y - m->_31;
    v.z = pnt->z - m->_32;

    NuVecNorm(&v, &v);
    NuMtxAlignZ(m, &v);
}

void NuMtxGetXAxis(NUMTX *m, NUVEC *x) {
    x->x = m->_00;
    x->y = m->_01;
    x->z = m->_02;
}

void NuMtxGetYAxis(NUMTX *m, NUVEC *y) {
    y->x = m->_10;
    y->y = m->_11;
    y->z = m->_12;
}

void NuMtxGetZAxis(NUMTX *m, NUVEC *z) {
    z->x = m->_20;
    z->y = m->_21;
    z->z = m->_22;
}

void NuMtxGetTranslation(NUMTX *m, NUVEC *t) {
    t->x = m->_30;
    t->y = m->_31;
    t->z = m->_32;
}

static __inline void NuMtxRotateAng(NUANG angle, float x, float z, float *rx, float *rz) {
    float sine = NU_SIN_LUT(angle);
    float cosine = NU_COS_LUT(angle);

    *rx = x * cosine - z * sine;
    *rz = x * sine + z * cosine;
}

void NuMtxVecToEulerXYZ(NUVEC *XVec, NUVEC *ZVec, NUANG *x, NUANG *y, NUANG *z) {
    NUVEC XVec2;
    NUVEC ZVec2;

    *z = NuAtan2D(XVec->y, XVec->x);
    NuMtxRotateAng(-*z, XVec->x, XVec->y, &XVec2.x, &XVec2.y);
    XVec2.z = XVec->z;
    NuMtxRotateAng(-*z, ZVec->x, ZVec->y, &ZVec2.x, &ZVec2.y);
    ZVec2.z = ZVec->z;
    *y = -NuAtan2D(XVec2.z, XVec2.x);
    NuMtxRotateAng(*y, ZVec2.x, ZVec2.z, &ZVec2.x, &ZVec2.z);
    *x = -NuAtan2D(ZVec2.y, ZVec2.z);
}

void NuMtxGetEulerXYZ(NUMTX *matrix, NUANG *x, NUANG *y, NUANG *z) {
    NUVEC x_vector;
    NUVEC z_vector;
    x_vector.x = matrix->_00;
    x_vector.y = matrix->_01;
    x_vector.z = matrix->_02;
    z_vector.x = matrix->_20;
    z_vector.y = matrix->_21;
    z_vector.z = matrix->_22;
    NuMtxVecToEulerXYZ(&x_vector, &z_vector, x, y, z);
}

float NuMtxDet3(NUMTX *m) {
    return m->_00 * (m->_11 * m->_22 - m->_12 * m->_21) - m->_01 * (m->_10 * m->_22 - m->_12 * m->_20) +
           m->_02 * (m->_10 * m->_21 - m->_11 * m->_20);
}
