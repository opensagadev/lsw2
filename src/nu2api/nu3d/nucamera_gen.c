// from matohero src/nu2api/nu3d/nucamera_gen.c
#include "nu2api/nu3d/nucamera.h"

#include <string.h>

#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/nu3d/nuvport.h"
#include "nu2api/numath/nuvu0.h"

#define NUMTX_IDENTITY {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}

NUMTX vmtx = NUMTX_IDENTITY;

NUMTX pmtx = NUMTX_IDENTITY;

NUMTX cmtx = NUMTX_IDENTITY;

NUMTX smtx = NUMTX_IDENTITY;

NUMTX vpmtx = NUMTX_IDENTITY;

NUMTX vpc_sci_mtx = NUMTX_IDENTITY;

NUMTX vpc_vport_mtx = NUMTX_IDENTITY;

NUMTX pc_vport_mtx = NUMTX_IDENTITY;

NUMTX vpsmtx = NUMTX_IDENTITY;

NUMTX psmtx = NUMTX_IDENTITY;

NUMTX clip_planes = NUMTX_IDENTITY;

NUCAMFX camfx = NUCAMFX_NONE;

float nucamera_farclip_hack = 0.1f;

static int clip_scissor_to_viewport = 0;

static int current_clip_scissor_to_viewport = 0;

NUCAMERA global_camera;

NUREFLECT global_reflect;

float zx;

float zy;

float zxs;

float zys;

int NuRndrTriStrip3dQueue(NUVTX_TC1 *vtx, NUMTL *mtl, NUMTX *wm, int cnt);

int NuRndrTriStrip3dClip(NUVTX_TC1 *vtx, int cnt, NUMTX *wm, NUMTL *mtl) {
    return NuRndrTriStrip3dQueue(vtx, mtl, wm, cnt);
}

void NuCameraSetVPortClipMtx(NUMTX *vcmtx, NUMTX *vmtx, NUCAMERA *cam, int fast) {
    float fc;
    float nc;
    NUVIEWPORT *vp;
    float w;
    float h;
    float fFOV;
    float fAspect;
    float cotfov;
    int ang;

    if (!fast) {
        vp = NuVpGetCurrentViewport();
        fc = (cam->cfarclip == 0.0f ? cam->farclip : cam->cfarclip) - nucamera_farclip_hack;
        nc = cam->cnearclip == 0.0f ? cam->nearclip : cam->cnearclip;
        w = vp->clip_w;
        h = vp->clip_h;
        fFOV = cam->fov;
        fAspect = cam->aspect;
        ang = (int)((fFOV * 0.5f) * 10430.378f);
        cotfov = NU_COS_LUT(ang) / NU_SIN_LUT(ang);
        w = w * (fAspect * cotfov);
        h = h * cotfov;
        memset(&pc_vport_mtx, 0, sizeof(NUMTX));
        pc_vport_mtx._00 = w;
        pc_vport_mtx._11 = h;
        pc_vport_mtx._23 = 1.0f;
        pc_vport_mtx._33 = 0.0f;
        pc_vport_mtx._22 = (fc + nc) / (fc - nc);
        pc_vport_mtx._32 = -2.0f * nc * fc / (fc - nc);
    }
    NuMtxMulVU0(vcmtx, vmtx, &pc_vport_mtx);
}

void NuCameraSetScissorClipMtx(NUMTX *vcmtx, NUMTX *vmtx, NUCAMERA *cam, int fast) {
    static NUMTX cmtx;
    float fc;
    float nc;
    NUVIEWPORT *vp;
    float w;
    float h;
    float fFOV;
    float fAspect;
    float rtan;
    int ang;

    if (!fast) {
        vp = NuVpGetCurrentViewport();
        fc = (cam->cfarclip == 0.0f ? cam->farclip : cam->cfarclip) - nucamera_farclip_hack;
        nc = cam->cnearclip == 0.0f ? cam->nearclip : cam->cnearclip;
        w = vp->scis_w;
        h = vp->scis_h;
        fFOV = cam->fov;
        fAspect = cam->aspect;
        ang = (int)((fFOV * 0.5f) * 10430.378f);
        rtan = NU_COS_LUT(ang) / NU_SIN_LUT(ang);
        w = w * fAspect * rtan;
        h = rtan * h;
        memset(&cmtx, 0, sizeof(NUMTX));
        cmtx._00 = w;
        cmtx._11 = h;
        cmtx._23 = 1.0f;
        cmtx._22 = (fc + nc) / (fc - nc);
        cmtx._32 = -2.0f * nc * fc / (fc - nc);
    }
    NuMtxMulVU0(vcmtx, vmtx, &cmtx);
}

int NuCameraClipTestExtentsGeneric(NUVEC *min, NUVEC *max, NUMTX *wm, float farclip, int flags, float *min_z) {
    NUVEC src[8];
    NUVEC dest[8];
    unsigned char oc[8];
    unsigned int *erase_outcode;
    NUMTX mtx;
    int i;

    if (farclip == 0.0f) {
        farclip = global_camera.farclip;
    }
    if (wm != NULL && wm != &numtx_identity) {
        NuMtxMul(&mtx, wm, &vmtx);
    } else {
        mtx = vmtx;
    }

    src[0].x = min->x;
    src[0].y = min->y;
    src[0].z = min->z;
    src[1].x = max->x;
    src[1].y = max->y;
    src[1].z = max->z;
    src[2].x = min->x;
    src[2].y = min->y;
    src[2].z = max->z;
    src[3].x = max->x;
    src[3].y = max->y;
    src[3].z = min->z;
    src[4].x = min->x;
    src[4].y = max->y;
    src[4].z = min->z;
    src[5].x = min->x;
    src[5].y = max->y;
    src[5].z = max->z;
    src[6].x = max->x;
    src[6].y = min->y;
    src[6].z = min->z;
    src[7].x = max->x;
    src[7].y = min->y;
    src[7].z = max->z;
    NuVecMtxTransform(&dest[0], &src[0], &mtx);
    NuVecMtxTransform(&dest[1], &src[1], &mtx);
    NuVecMtxTransform(&dest[2], &src[2], &mtx);
    NuVecMtxTransform(&dest[3], &src[3], &mtx);
    NuVecMtxTransform(&dest[4], &src[4], &mtx);
    NuVecMtxTransform(&dest[5], &src[5], &mtx);
    NuVecMtxTransform(&dest[6], &src[6], &mtx);
    NuVecMtxTransform(&dest[7], &src[7], &mtx);

    erase_outcode = (unsigned int *)oc;
    erase_outcode[0] = 0;
    erase_outcode[1] = 0;
    *min_z = 3.402823466e+38f;
    for (i = 0; i < 8; i++) {
        if (dest[i].z < *min_z) {
            *min_z = dest[i].z;
        }
        if (dest[i].z < global_camera.nearclip && !(flags & 2)) {
            oc[i] |= NUCAMERA_OUT_NEAR;
        }
        if (dest[i].z > farclip) {
            oc[i] |= NUCAMERA_OUT_FAR;
        }
        if (dest[i].x < -(zx * dest[i].z)) {
            oc[i] |= NUCAMERA_OUT_LEFT;
        }
        if (dest[i].x > zx * dest[i].z) {
            oc[i] |= NUCAMERA_OUT_RIGHT;
        }
        if (dest[i].y < -(zy * dest[i].z)) {
            oc[i] |= NUCAMERA_OUT_TOP;
        }
        if (dest[i].y > zy * dest[i].z) {
            oc[i] |= NUCAMERA_OUT_BOTTOM;
        }
    }
    if (oc[0] & oc[1] & oc[2] & oc[3] & oc[4] & oc[5] & oc[6] & oc[7]) {
        return 0;
    }
    if (oc[0] | oc[1] | oc[2] | oc[3] | oc[4] | oc[5] | oc[6] | oc[7]) {
        if (flags & 1) {
            return 2;
        }

        /* Partly outside the frustum: test against the scissor region. */
        erase_outcode[0] = 0;
        erase_outcode[1] = 0;
        for (i = 0; i < 8; i++) {
            if (dest[i].z < global_camera.nearclip && !(flags & 2)) {
                oc[i] |= NUCAMERA_OUT_NEAR;
            }
            if (dest[i].z > farclip) {
                oc[i] |= NUCAMERA_OUT_FAR;
            }
            if (dest[i].x < -(dest[i].z * zxs)) {
                oc[i] |= NUCAMERA_OUT_LEFT;
            }
            if (dest[i].x > dest[i].z * zxs) {
                oc[i] |= NUCAMERA_OUT_RIGHT;
            }
            if (dest[i].y < -(dest[i].z * zys)) {
                oc[i] |= NUCAMERA_OUT_TOP;
            }
            if (dest[i].y > dest[i].z * zys) {
                oc[i] |= NUCAMERA_OUT_BOTTOM;
            }
        }
        if (!(oc[0] & oc[1] & oc[2] & oc[3] & oc[4] & oc[5] & oc[6] & oc[7]) &&
            (oc[0] | oc[1] | oc[2] | oc[3] | oc[4] | oc[5] | oc[6] | oc[7])) {
            return 2;
        }
    }
    return 1;
}

void NuCameraGet(NUCAMERA *camera) {
    *camera = global_camera;
}

void NuCameraSetAxes(NUVEC *axes) {
    cam_axes = *axes;
}

void NuCameraGetClipMtx(NUMTX *vport, NUMTX *sci) {
    if (vport != NULL) {
        *vport = vpc_vport_mtx;
    }
    if (sci != NULL) {
        *sci = vpc_sci_mtx;
    }
}

void NuCameraRayCast(NUVEC *p, float x, float y) {
    p->x = zx * x;
    p->y = zy * y;
    p->z = 1.0f;
    NuVecMtxRotate(p, p, &global_camera.mtx);
}

void NuCameraTransformView(NUVEC *view, NUVEC *world, int count, NUMTX *matrix) {
    NUMTX transform;
    NUVEC *end = world + count;
    if (matrix != NULL) {
        NuMtxMul(&transform, matrix, &vmtx);
    } else {
        transform = vmtx;
    }
    while (world < end) {
        NuVecMtxTransform(view++, world++, &transform);
    }
}

int NuCameraClipTestSphere(NUVEC *pnt, float radius, NUMTX *wm) {
    NUVEC v;
    NUVEC4 dot;

    NuVecMtxTransform(&v, pnt, wm);
    NuVecMtxTransform(&v, &v, &vmtx);
    if (v.z - global_camera.nearclip + radius < 0.0f) {
        return 1;
    }
    if (global_camera.farclip - v.z + radius < 0.0f) {
        return 1;
    }
    NuVec4MtxTransform(&dot, &v, &clip_planes);
    radius = -radius;
    if (dot.x < radius || dot.y < radius || dot.z < radius || dot.w < radius) {
        return 1;
    }
    return 0;
}

#include "nu2api/numath/numath.h"
#include "nu2api/numath/numath.h"
#define NUCAMERA_CLIP_NEAR 0x20
#define NUCAMERA_CLIP_FAR 0x10
#define NUCAMERA_CLIP_LEFT 0x1
#define NUCAMERA_CLIP_RIGHT 0x2
#define NUCAMERA_CLIP_BOTTOM 0x8
#define NUCAMERA_CLIP_TOP 0x4

int NuCameraClipTestPoints(NUVEC *points, int count, NUMTX *world_matrix) {
    NUMTX matrix;
    int common;
    int i;
    if (world_matrix != NULL) {
        NuMtxMulH(&matrix, world_matrix, &vmtx);
    } else {
        matrix = vmtx;
    }
    common = -1;
    for (i = 0; i < count; ++i) {
        NUVEC t;
        int flags;
        NuVecMtxTransform(&t, &points[i], &matrix);
        flags = 0;
        if (t.z < global_camera.nearclip) {
            flags |= NUCAMERA_CLIP_NEAR;
        }
        if (t.z > global_camera.farclip) {
            flags |= NUCAMERA_CLIP_FAR;
        }
        if (t.x < -t.z * zx) {
            flags |= NUCAMERA_CLIP_LEFT;
        }
        if (t.x > t.z * zx) {
            flags |= NUCAMERA_CLIP_RIGHT;
        }
        if (t.y < -t.z * zy) {
            flags |= NUCAMERA_CLIP_BOTTOM;
        }
        if (t.y > t.z * zy) {
            flags |= NUCAMERA_CLIP_TOP;
        }
        common &= flags;
    }
    return common;
}

void NuCameraGetClippingRatios(float *horizontal, float *vertical) {
    *horizontal = zx;
    *vertical = zy;
}

float NuCameraCalcAperture(float focal_length, float root_fstop) {
    float aperture;

    root_fstop = root_fstop * root_fstop;
    if (focal_length == 0.0f || root_fstop == 0.0f) {
        aperture = 0.0f;
    } else {
        aperture = focal_length / root_fstop;
    }
    return aperture;
}

float NuCameraCalcRootFStop(float focal_length, float aperture) {
    float ratio;

    if (focal_length == 0.0f || aperture == 0.0f) {
        ratio = 0.0f;
    } else {
        ratio = focal_length / aperture;
    }
    return NuFsqrt(ratio);
}

void NuCameraSetEx(NUCAMERA *camera, int fast) {
    NUMTX mci;
    NUMTX mri;
    NUMTX minv;
    int ang;
    float l;
    float la;

    global_camera = *camera;
    FaceYDirStream(NuAtan2D(-global_camera.mtx._20, -global_camera.mtx._22));
    if (!fast) {
        NuVpUpdate();
    }
    if (camfx == NUCAMFX_NONE) {
        NuMtxInvVU0(&vmtx, &global_camera.mtx);
        NuMtxScaleVU0(&vmtx, &global_camera.scale);
    } else {
        NuMtxCopy(&minv, &numtx_identity);
        minv._11 = -1.0f;
        NuMtxInv(&mci, &global_camera.mtx);
        NuMtxInv(&mri, &global_reflect.mtx);
        vmtx = mri;
        if (camfx == NUCAMFX_REFLECT) {
            NuMtxMul(&vmtx, &vmtx, &minv);
        }
        NuMtxMul(&vmtx, &vmtx, &global_reflect.mtx);
        NuMtxMul(&vmtx, &vmtx, &mci);
    }
    if (!fast) {
        NuCameraSetProjectionMtx(&pmtx, global_camera.fov, global_camera.aspect, global_camera.nearclip, global_camera.farclip);
        pmtx._00 *= vport_hrdump_xscale;
        pmtx._20 = vport_hrdump_xoffset;
        pmtx._21 = vport_hrdump_yoffset;
        pmtx._11 *= vport_hrdump_yscale;
    }
    NuCameraSetVPortClipMtx(&vpc_vport_mtx, &vmtx, &global_camera, fast);
    if (clip_scissor_to_viewport != current_clip_scissor_to_viewport) {
        fast = 0;
        current_clip_scissor_to_viewport = clip_scissor_to_viewport;
    }
    if (clip_scissor_to_viewport) {
        NuCameraSetVPortClipMtx(&vpc_sci_mtx, &vmtx, &global_camera, fast);
    } else {
        NuCameraSetScissorClipMtx(&vpc_sci_mtx, &vmtx, &global_camera, fast);
    }
    NuVpGetScalingMtx(&smtx);
    NuMtxMulH(&vpmtx, &vmtx, &pmtx);
    NuMtxMulH(&vpsmtx, &vpmtx, &smtx);
    NuMtxMulH(&psmtx, &pmtx, &smtx);
    if (!fast) {
        NuCameraBuildClipPlanes();
        ang = (int)((global_camera.fov * 0.5f) * 10430.378f);
        zy = NU_SIN_LUT(ang) / NU_COS_LUT(ang);
        zx = zy / global_camera.aspect;
        clip_planes._12 = NU_COS_LUT(ang);
        clip_planes._22 = NU_SIN_LUT(ang);
        clip_planes._02 = 0.0f;
        clip_planes._32 = 0.0f;
        clip_planes._03 = 0.0f;
        clip_planes._23 = clip_planes._22;
        clip_planes._33 = 0.0f;
        clip_planes._13 = -clip_planes._12;
        la = 1.0f / clip_planes._12 / camera->aspect * clip_planes._22;
        l = 1.0f / NuFsqrt(la * la + 1.0f);
        clip_planes._10 = 0.0f;
        clip_planes._30 = 0.0f;
        clip_planes._11 = 0.0f;
        clip_planes._31 = 0.0f;
        clip_planes._00 = -l;
        clip_planes._20 = la * l;
        clip_planes._01 = l;
        clip_planes._21 = la * l;
        zxs = PS2_SREZ_W * zx / nurndr_pixel_width;
        zys = PS2_SREZ_H * zy / nurndr_pixel_height;
    }
    NuRndrSetViewMtx(&vpsmtx, &vpc_vport_mtx, &vpc_sci_mtx);
    NuRndrSetSpecularLight(NULL, NULL);
    NuRndrStateUpdateCameraState();
}

void NuMtxCalcCheapFaceOn(NUMTX *mtx, NUVEC *pos) {
    NUMTX *viewmtx = &vmtx;

    mtx->_00 = -viewmtx->_00;
    mtx->_10 = viewmtx->_01;
    mtx->_20 = -viewmtx->_02;
    mtx->_01 = -viewmtx->_10;
    mtx->_11 = viewmtx->_11;
    mtx->_21 = -viewmtx->_12;
    mtx->_02 = -viewmtx->_20;
    mtx->_12 = viewmtx->_21;
    mtx->_22 = -viewmtx->_22;
    mtx->_23 = 0.0f;
    mtx->_13 = 0.0f;
    mtx->_03 = 0.0f;
    mtx->_33 = 1.0f;
    mtx->_30 = pos->x;
    mtx->_31 = pos->y;
    mtx->_32 = pos->z;
}

void NuMtxCalcDebrisFaceOn(NUMTX *mtx) {
    NUMTX *viewmtx = &vmtx;

    mtx->_00 = -viewmtx->_00;
    mtx->_10 = viewmtx->_01;
    mtx->_20 = -viewmtx->_02;
    mtx->_01 = -viewmtx->_10;
    mtx->_11 = viewmtx->_11;
    mtx->_21 = -viewmtx->_12;
    mtx->_02 = -viewmtx->_20;
    mtx->_12 = viewmtx->_21;
    mtx->_22 = -viewmtx->_22;
    mtx->_23 = 0.0f;
    mtx->_13 = 0.0f;
    mtx->_03 = 0.0f;
    mtx->_33 = 1.0f;
}
