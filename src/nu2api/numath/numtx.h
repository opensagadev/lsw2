#ifndef NUMTX_H
#define NUMTX_H

#include "nu2api/numath/numath.h"

typedef struct nuangvec_s {
    NUANG x;
    NUANG y;
    NUANG z;
} NUANGVEC;

/* Row r of a matrix as a vector (its first three elements). */
extern NUMTX numtx_identity;

void NuMtxSetScale(NUMTX *m, NUVEC *s);
extern NUMTX numtx_zero;

void NuMtxSetZero(NUMTX *m);
void NuMtxSetIdentity(NUMTX *m);
void NuMtxSetTranslation(NUMTX *m, NUVEC *t);
void NuMtxSetRotationX(NUMTX *m, NUANG a);
void NuMtxSetRotationY(NUMTX *m, NUANG a);
void NuMtxSetRotationZ(NUMTX *m, NUANG a);
void NuMtxTranslate(NUMTX *m, NUVEC *t);
void NuMtxPreTranslate(NUMTX *m, NUVEC *t);
void NuMtxScale(NUMTX *m, NUVEC *s);
void NuMtxScaleU(NUMTX *m, float s);
NUVEC NuMtxGetScale(NUMTX *m);
void NuMtxPreScale(NUMTX *m, NUVEC *s);
void NuMtxRotateX(NUMTX *m, NUANG a);
void NuMtxPreRotateX(NUMTX *m, NUANG a);
void NuMtxRotateY(NUMTX *m, NUANG a);
void NuMtxPreRotateY(NUMTX *m, NUANG a);
void NuMtxPreRotateY180(NUMTX *m);
void NuMtxRotateZ(NUMTX *m, NUANG a);
void NuMtxPreRotateZ(NUMTX *m, NUANG a);
void NuMtxSetRotateXYZ(NUMTX *m, NUANGVEC *a);
void NuMtxMul(NUMTX *m, NUMTX *m0, NUMTX *m1);
void NuMtxMulH(NUMTX *m, NUMTX *m0, NUMTX *m1);
void NuMtxMulR(NUMTX *m, NUMTX *m0, NUMTX *m1);
void NuMtxTransposeR(NUMTX *m, NUMTX *m0);
void NuMtxTranspose(NUMTX *m, NUMTX *m0);
void NuMtxInv(NUMTX *m, NUMTX *m0);
void NuMtxInvR(NUMTX *m, NUMTX *m0);
void NuMtxInvRSS(NUMTX *inv, NUMTX *T);
void NuMtxInvH(NUMTX *mi, NUMTX *m0);
void NuMtxAlignY(NUMTX *m, NUVEC *v);
void NuMtxAlignZ(NUMTX *m, NUVEC *v);
void NuMtxLookAtY(NUMTX *m, NUVEC *pnt);
void NuMtxLookAtZ(NUMTX *m, NUVEC *pnt);
void NuMtxGetTranslation(NUMTX *m, NUVEC *t);
float NuMtxDet3(NUMTX *m);
void NuMtxGetPerspectiveD3D(NUMTX *mtx, float *fovy, float *aspect, float *zNear, float *zFar);

static void NuMtxCopy(NUMTX *dst, NUMTX *src) {
    dst->_00 = src->_00;
    dst->_01 = src->_01;
    dst->_02 = src->_02;
    dst->_03 = src->_03;
    dst->_10 = src->_10;
    dst->_11 = src->_11;
    dst->_12 = src->_12;
    dst->_13 = src->_13;
    dst->_20 = src->_20;
    dst->_21 = src->_21;
    dst->_22 = src->_22;
    dst->_23 = src->_23;
    dst->_30 = src->_30;
    dst->_31 = src->_31;
    dst->_32 = src->_32;
    dst->_33 = src->_33;
}

#endif
