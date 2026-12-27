// from matohero src/nu2api/nu3d/pc/nucamera.c
#include "nu2api/nu3d/nucamera.h"

#include <string.h>

#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nutrig.h"

void *__stdcall D3DXMatrixLookAtLH(void *out, NUVEC *eye, NUVEC *at, NUVEC *up);

void NuCameraLookAt(NUMTX *camera, NUVEC *target) {
    NUVEC up = {0.0f, 1.0f, 0.0f};

    if (camera != NULL) {
        NUVEC position;
        NUMTX positioned;
        NUVEC at;
        NUVEC eye;
        NUMTX view;
        NUMTX result;

        NuMtxGetTranslation(camera, &position);
        NuMtxSetTranslation(&positioned, &position);
        at.x = target->x;
        at.y = target->y;
        at.z = target->z;
        eye.x = position.x;
        eye.y = position.y;
        eye.z = position.z;
        D3DXMatrixLookAtLH(&view, &eye, &at, &up);
        memcpy(&result, &view, sizeof(result));
        NuMtxInv(&result, &result);
        *camera = result;
    }
}

void NuCameraSet(NUCAMERA *camera) {
    NuCameraSetEx(camera, 0);
    NuVpGetClippingMtx(&cmtx);
    NuMtxMulH(&vpc_vport_mtx, &vpmtx, &cmtx);
    vpc_sci_mtx = vpc_vport_mtx;
    d3dSetTransform(2, &vmtx); /* D3DTS_VIEW */
    d3dSetTransform(3, &pmtx); /* D3DTS_PROJECTION */
}

void NuCameraSet2(NUMTX *mtx, float fov, float aspect, float nearclip, float farclip, float portalnearclip) {
    NUCAMERA camera;

    camera.mtx = *mtx;
    camera.fov = fov;
    camera.aspect = aspect;
    camera.nearclip = nearclip;
    camera.farclip = farclip;
    camera.portalnearclip = portalnearclip;
    NuCameraSetEx(&camera, 0);
    NuVpGetClippingMtx(&cmtx);
    NuMtxMulH(&vpc_vport_mtx, &vpmtx, &cmtx);
    vpc_sci_mtx = vpc_vport_mtx;
    d3dSetTransform(2, &vmtx); /* D3DTS_VIEW */
    d3dSetTransform(3, &pmtx); /* D3DTS_PROJECTION */
}

void NuCameraGet2(NUMTX *mtx, float *fov, float *aspect, float *nearclip, float *farclip, float *portalnearclip) {
    *mtx = global_camera.mtx;
    *fov = global_camera.fov;
    *aspect = global_camera.aspect;
    *nearclip = global_camera.nearclip;
    *farclip = global_camera.farclip;
    *portalnearclip = global_camera.portalnearclip;
}

/* The cameras that NuCameraPush keeps. */
typedef struct nucamstack_s {
    NUCAMERA camera;
    int camera_id;
} NUCAMSTACK;

NUCAMSTACK NuCameraStack[64];

NUCAMSTACK *NuCameraStackTop = NuCameraStack;

void NuCameraInitPushPopStack(void) {
    NuCameraStackTop = NuCameraStack;
}

void NuCameraPush(void) {
    if (NuCameraStackTop != NuCameraStack + 64) {
        NuCameraStackTop->camera = global_camera;
        NuCameraStackTop->camera_id = render_state.state.camera_id;
        NuCameraStackTop++;
    }
}

void NuCameraPop(void) {
    if (NuCameraStackTop != NuCameraStack) {
        NuCameraStackTop--;
        if (NuCameraStackTop->camera_id != render_state.state.camera_id) {
            NuCameraSetEx(&NuCameraStackTop->camera, 0);
            render_state.state.camera_id = NuCameraStackTop->camera_id;
        }
    }
}

NUMTX *NuCameraGetCamMtx(NUMTX *mtx) {
    *mtx = vmtx;
    return mtx;
}

NUMTX *NuCameraGetProjMtx(NUMTX *mtx) {
    *mtx = pmtx;
    return mtx;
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
