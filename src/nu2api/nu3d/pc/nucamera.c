// from matohero src/nu2api/nu3d/pc/nucamera.c
#include "nu2api/nu3d/nucamera.h"

#include <string.h>

#include "nu2api/numath/nutrig.h"

void NuCameraSet(NUCAMERA *camera) {
    NuCameraSetEx(camera, 0);
    NuVpGetClippingMtx(&cmtx);
    NuMtxMulH(&vpc_vport_mtx, &vpmtx, &cmtx);
    vpc_sci_mtx = vpc_vport_mtx;
    d3dSetTransform(2, &vmtx); /* D3DTS_VIEW */
    d3dSetTransform(3, &pmtx); /* D3DTS_PROJECTION */
}

extern i32 g_unk006543d0;

void Unk_00555580(i32 value) {
    g_unk006543d0 = value;
}

void NuCameraSetProjectionMtx(NUMTX *mtx, float fFOV, float fAspect, float fNearPlane, float fFarPlane) {
    float w;
    float Q;
    float rtan;
    int ang = (int)((fFOV * 0.5f) * 10430.378f);

    rtan = NU_COS_LUT(ang) / NU_SIN_LUT(ang);
    memset(mtx, 0, sizeof(NUMTX));
    mtx->_23 = 1.0f;
    Q = fFarPlane / (fFarPlane - fNearPlane);
    w = rtan * fAspect;
    mtx->_00 = w;
    mtx->_11 = rtan;
    mtx->_22 = Q;
    mtx->_32 = -(Q * fNearPlane);
}
