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

/* What NuCameraSaveState keeps. */
typedef struct nucamstate_s {
    NUCAMERA camera;
    NUMTX vmtx;
    NUMTX pmtx;
    NUMTX smtx;
    NUMTX vpmtx;
    NUMTX vpc_sci_mtx;
    NUMTX vpc_vport_mtx;
    NUMTX pc_vport_mtx;
    NUMTX vpsmtx;
    NUMTX psmtx;
    NUCAMFX camfx;
    float zx;
    float zy;
    float zxs;
    float zys;
    NUCLIPPLANES planes;
} NUCAMSTATE;

int g_unk008fcba4;

static NUCAMSTATE cam_states[16];

static int cam_state_count;

static float FUN_00552140(float f) {
    float rv;

    *(int *)&rv = *(int *)&f & 0x7fffffff;
    return rv;
}

static void VuVecFAbs(NUVEC4 *dest, NUVEC4 *src) {
    dest->x = FUN_00552140(src->x);
    dest->y = FUN_00552140(src->y);
    dest->z = FUN_00552140(src->z);
    dest->w = FUN_00552140(src->w);
}

static void FUN_005521f0(NUVEC4 *v, float x, float y, float z, float w) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

static float FUN_00552210(NUVEC4 *a, NUVEC4 *b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

NUCAMERA *NuCameraCreate(void) {
    NUCAMERA *camera = NuMemAllocFn(sizeof(NUCAMERA), ".\\nucamera_gen.c", 234);

    NuMtxSetIdentity(&camera->mtx);
    camera->fov = 0.75f;
    camera->aspect = 0.75f;
    camera->nearclip = 0.15f;
    camera->portalnearclip = 0.0f;
    camera->scale.x = camera->scale.y = camera->scale.z = 1.0f;
    camera->farclip = 10000.0f;
    camera->cfarclip = 0.0f;
    camera->cnearclip = 0.0f;
    return camera;
}

void NuCameraDestroy(NUCAMERA *camera) {
    if (camera != NULL) {
        NuMemFreeFn(camera, ".\\nucamera_gen.c", 259);
    }
}

void NuCameraCalcClipMtx(NUCAMCLIP *clip, NUCAMERA *camera, int fast) {
    static NUMTX inv_mtx;

    if (fast == 0 || (clip->flags & 1) == 0) {
        float farclip = clip->farclip;
        float nearclip = clip->nearclip;
        float half;
        int angle;
        float x;
        float y;

        clip->flags |= 1;
        half = camera->fov * 0.5f;
        angle = (int)(half * 10430.378f);
        y = NU_COS_LUT(angle) / NU_SIN_LUT(angle);
        x = clip->xscale * camera->aspect * y;
        y = y * clip->yscale;
        memset(&clip->proj, 0, sizeof(clip->proj));
        clip->proj._00 = x;
        clip->proj._11 = y;
        clip->proj._22 = 2.0f / (farclip - nearclip);
        clip->proj._23 = 1.0f;
        clip->proj._32 = -2.0f * nearclip / (farclip - nearclip);
    }
    NuMtxInv(&inv_mtx, &camera->mtx);
    NuMtxMulVU0(&clip->clip, &inv_mtx, &clip->proj);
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

void NuCameraBuildClipPlanes(void) {
    float near_dist;
    float near_dist_sq;
    float left_right;
    float top_bottom;
    float left_right_inv;
    float top_bottom_inv;
    _VUMTX frustum_planes;
    _VUMTX scissor_planes;
    float dot;

    near_dist = global_camera.nearclip;
    near_dist_sq = near_dist * near_dist;

    /* The frustum. */
    left_right = zx * near_dist;
    top_bottom = zy * near_dist;

    left_right_inv = 1.0f / NuFsqrt(left_right * left_right + near_dist_sq);
    top_bottom_inv = 1.0f / NuFsqrt(top_bottom * top_bottom + near_dist_sq);

    NuMtxSetZero(&frustum_planes.m);

    frustum_planes.m._00 = -near_dist * left_right_inv;
    frustum_planes.m._20 = left_right * left_right_inv;

    frustum_planes.m._01 = -frustum_planes.m._00;
    frustum_planes.m._21 = frustum_planes.m._20;

    frustum_planes.m._12 = -near_dist * top_bottom_inv;
    frustum_planes.m._22 = top_bottom * top_bottom_inv;

    frustum_planes.m._13 = -frustum_planes.m._12;
    frustum_planes.m._23 = frustum_planes.m._22;

    /* The scissor region. */
    left_right = zxs * near_dist;
    top_bottom = zys * near_dist;

    left_right_inv = 1.0f / NuFsqrt(left_right * left_right + near_dist_sq);
    top_bottom_inv = 1.0f / NuFsqrt(top_bottom * top_bottom + near_dist_sq);

    NuMtxSetZero(&scissor_planes.m);

    scissor_planes.m._00 = -(near_dist * left_right_inv);
    scissor_planes.m._20 = left_right * left_right_inv;

    scissor_planes.m._01 = -scissor_planes.m._00;
    scissor_planes.m._21 = scissor_planes.m._20;

    scissor_planes.m._12 = -near_dist * top_bottom_inv;
    scissor_planes.m._22 = top_bottom * top_bottom_inv;

    scissor_planes.m._13 = -scissor_planes.m._12;
    scissor_planes.m._23 = scissor_planes.m._22;

    NuMtxMulH(&ClipPlanes.FrustrumPlanes.m, &vmtx, &frustum_planes.m);
    NuMtxMulH(&ClipPlanes.ScissorPlanes.m, &vmtx, &scissor_planes.m);

    dot = FUN_00552210((NUVEC4 *)&global_camera.mtx._20, (NUVEC4 *)&global_camera.mtx._30);
    FUN_005521f0(&ClipPlanes.NearPlane.v4, global_camera.mtx._20, global_camera.mtx._21, global_camera.mtx._22,
                 -dot - global_camera.nearclip);

    ClipPlanes.NearFarPlanes.m._00 = -global_camera.mtx._20;
    ClipPlanes.NearFarPlanes.m._10 = -global_camera.mtx._21;
    ClipPlanes.NearFarPlanes.m._20 = -global_camera.mtx._22;
    ClipPlanes.NearFarPlanes.m._30 = dot + global_camera.farclip;

    ClipPlanes.NearFarPlanes.m._01 = ClipPlanes.NearPlane.v4.x;
    ClipPlanes.NearFarPlanes.m._11 = ClipPlanes.NearPlane.v4.y;
    ClipPlanes.NearFarPlanes.m._21 = ClipPlanes.NearPlane.v4.z;
    ClipPlanes.NearFarPlanes.m._31 = -dot - global_camera.nearclip;

    ClipPlanes.NearFarPlanes.m._02 = FUN_00552140(ClipPlanes.NearFarPlanes.m._00);
    ClipPlanes.NearFarPlanes.m._12 = FUN_00552140(ClipPlanes.NearFarPlanes.m._10);
    ClipPlanes.NearFarPlanes.m._22 = FUN_00552140(ClipPlanes.NearFarPlanes.m._20);
    ClipPlanes.NearFarPlanes.m._32 = FUN_00552140(ClipPlanes.NearFarPlanes.m._30);

    ClipPlanes.NearFarPlanes.m._03 = FUN_00552140(ClipPlanes.NearFarPlanes.m._01);
    ClipPlanes.NearFarPlanes.m._13 = FUN_00552140(ClipPlanes.NearFarPlanes.m._11);
    ClipPlanes.NearFarPlanes.m._23 = FUN_00552140(ClipPlanes.NearFarPlanes.m._21);
    ClipPlanes.NearFarPlanes.m._33 = FUN_00552140(ClipPlanes.NearFarPlanes.m._31);

    ClipPlanes.AbsFrustrumPlanes.m._00 = FUN_00552140(ClipPlanes.FrustrumPlanes.m._00);
    ClipPlanes.AbsFrustrumPlanes.m._01 = FUN_00552140(ClipPlanes.FrustrumPlanes.m._01);
    ClipPlanes.AbsFrustrumPlanes.m._02 = FUN_00552140(ClipPlanes.FrustrumPlanes.m._02);
    ClipPlanes.AbsFrustrumPlanes.m._03 = FUN_00552140(ClipPlanes.FrustrumPlanes.m._03);

    VuVecFAbs(&ClipPlanes.AbsFrustrumPlanes.v[1].v4, &ClipPlanes.FrustrumPlanes.v[1].v4);

    VuVecFAbs(&ClipPlanes.AbsFrustrumPlanes.v[2].v4, &ClipPlanes.FrustrumPlanes.v[2].v4);

    FUN_005521f0(&ClipPlanes.AbsFrustrumPlanes.v[3].v4, 0.0f, 0.0f, 0.0f, 0.0f);

    ClipPlanes.AbsScissorPlanes.m._00 = FUN_00552140(ClipPlanes.ScissorPlanes.m._00);
    ClipPlanes.AbsScissorPlanes.m._01 = FUN_00552140(ClipPlanes.ScissorPlanes.m._01);
    ClipPlanes.AbsScissorPlanes.m._02 = FUN_00552140(ClipPlanes.ScissorPlanes.m._02);
    ClipPlanes.AbsScissorPlanes.m._03 = FUN_00552140(ClipPlanes.ScissorPlanes.m._03);

    VuVecFAbs(&ClipPlanes.AbsScissorPlanes.v[1].v4, &ClipPlanes.ScissorPlanes.v[1].v4);

    VuVecFAbs(&ClipPlanes.AbsScissorPlanes.v[2].v4, &ClipPlanes.ScissorPlanes.v[2].v4);

    FUN_005521f0(&ClipPlanes.AbsScissorPlanes.v[3].v4, 0.0f, 0.0f, 0.0f, 0.0f);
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

void NuCameraForceFarclip(int enabled) {
    g_unk008fcba4 = enabled;
}

void NuCameraGet(NUCAMERA *camera) {
    *camera = global_camera;
}

/* Applies the camera with a temporary reflection state, handing back the state NuCameraSet leaves. */
void NuCameraSetReflect(NUCAMERA *camera, NUREFLECT *reflect) {
    global_reflect = *reflect;
    NuCameraSet(camera);
    *reflect = global_reflect;
}

void NuCameraSetAxes(NUVEC *axes) {
    cam_axes = *axes;
}

void NuCameraGetAxes(NUVEC *axes) {
    *axes = cam_axes;
}

NUCAMERA *NuCameraGetCam(void) {
    return &global_camera;
}

NUMTX *NuCameraGetMtx(void) {
    return &global_camera.mtx;
}

NUMTX *NuCameraGetViewMtx(void) {
    return &vmtx;
}

NUMTX *NuCameraGetProjectionMtx(void) {
    return &pmtx;
}

NUMTX *NuCameraGetClippingMtx(void) {
    return &cmtx;
}

NUMTX *NuCameraGetScalingMtx(void) {
    return &smtx;
}

NUMTX *NuCameraGetVPCSMtx(void) {
    return &vpsmtx;
}

NUMTX *NuCameraGetVPCMtx(void) {
    return &vpc_vport_mtx;
}

NUMTX *NuCameraGetVPMtx(void) {
    return &vpmtx;
}

NUMTX *NuCameraGetPCMtx(void) {
    return &pc_vport_mtx;
}

void NuCameraGetClipMtx(NUMTX *vport, NUMTX *sci) {
    if (vport != NULL) {
        *vport = vpc_vport_mtx;
    }
    if (sci != NULL) {
        *sci = vpc_sci_mtx;
    }
}

NUMTX *NuCameraGetClipPlanes(void) {
    return &clip_planes;
}

void NuCameraRayCast(NUVEC *p, float x, float y) {
    p->x = zx * x;
    p->y = zy * y;
    p->z = 1.0f;
    NuVecMtxRotate(p, p, &global_camera.mtx);
}

void NuCameraClearStateBuffer(void) {
    cam_state_count = 0;
}

int NuCameraSaveState(void) {
    int ix = -1;
    NUCAMSTATE *state;

    if (cam_state_count < 16) {
        ix = cam_state_count++;
        state = &cam_states[ix];
        state->camera = global_camera;
        state->vmtx = vmtx;
        state->pmtx = pmtx;
        state->smtx = smtx;
        state->vpmtx = vpmtx;
        state->vpc_sci_mtx = vpc_sci_mtx;
        state->vpc_vport_mtx = vpc_vport_mtx;
        state->pc_vport_mtx = pc_vport_mtx;
        state->vpsmtx = vpsmtx;
        state->psmtx = psmtx;
        state->camfx = camfx;
        state->zx = zx;
        state->zy = zy;
        state->zxs = zxs;
        state->zys = zys;
        state->planes = ClipPlanes;
    }
    return ix + 1;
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

void NuCameraTransformScreenClip(NUVEC *screen, NUVEC *world, int count, NUMTX *matrix) {
    NUMTX transform;
    NUVEC *end = world + count;
    if (matrix != NULL) {
        NuMtxMulH(&transform, matrix, &vpc_vport_mtx);
    } else {
        transform = vpc_vport_mtx;
    }
    while (world < end) {
        NuVecMtxTransformH(screen++, world++, &transform);
    }
}

void NuCameraTransformScissorClip(NUVEC *dest, NUVEC *src, int n, NUMTX *w) {
    NUMTX m;
    NUVEC *end = src + n;

    if (w != NULL) {
        NuMtxMulH(&m, w, &vpc_sci_mtx);
    } else {
        m = vpc_sci_mtx;
    }
    while (src < end) {
        NuVecMtxTransformH(dest++, src++, &m);
    }
}

void NuCameraTransformScreen(NUVEC *dest, NUVEC *src, int n, NUMTX *w) {
    NUVEC *end = src + n;
    NUMTX m;

    if (w != NULL) {
        NuMtxMulH(&m, w, &vpsmtx);
    } else {
        m = vpsmtx;
    }
    for (; src < end; src++, dest++) {
        NuVecMtxTransformH(dest, src, &m);
    }
}

void NuCameraTransformScreenVU0(NUVEC4 *screen, NUVEC4 *world, int count, NUMTX *matrix) {
    NUMTX transform;
    NUVEC4 *end = world + count;
    if (matrix != NULL) {
        NuMtxMulVU0(&transform, matrix, &vpsmtx);
    } else {
        transform = vpsmtx;
    }
    while (world < end) {
        NuVec4MtxTransformHVU0(screen++, world++, &transform);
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
#include "nu2api/nu3d/nugscn.h"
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

int NuCameraClipTestPointVport(NUVEC *point) {
    return NuVecClipTestPointVU0(point, &vpc_vport_mtx) == 0;
}

int NuCameraClipTestPointScissor(NUVEC *point) {
    return NuVecClipTestPointVU0(point, &vpc_sci_mtx) == 0;
}

float NuCameraDistSqr(NUVEC *point) {
    return NuVecDistSqr(point, (NUVEC *)&global_camera.mtx._30, NULL);
}

float NuCameraDist(NUVEC *point) {
    return NuVecDist(point, (NUVEC *)&global_camera.mtx._30, NULL);
}

void NuCameraGetPosition(NUVEC *position) {
    *position = *(NUVEC *)&global_camera.mtx._30;
}

void NuCameraGetClippingRatios(float *horizontal, float *vertical) {
    *horizontal = zx;
    *vertical = zy;
}

void NuCameraLock(int lock) {
    if (lock != prev_lock && prev_lock == 0) {
        locked_camera = global_camera;
    }
    if (lock != 0) {
        cam_copy = global_camera;
        NuCameraSet(&locked_camera);
    }
    prev_lock = lock;
}

void NuCameraUnlock(void) {
    if (prev_lock == 1) {
        NuCameraSet(&cam_copy);
    }
}

void NuCameraRelock(void) {
    if (prev_lock == 1) {
        NuCameraSet(&locked_camera);
    }
}

int NuCameraClipTestExtentsAxisAligned(NUVEC4 *center, NUVEC4 *extent, float far_clip) {
    __declspec(align(16)) NUVEC4 distance[2];
    __declspec(align(16)) NUVEC4 radius[2];
    float saved_far = ClipPlanes.NearFarPlanes.f[3][0];
    if (far_clip != 0.0f) {
        ClipPlanes.NearFarPlanes.f[3][0] -= global_camera.farclip;
        ClipPlanes.NearFarPlanes.f[3][0] += far_clip;
    }
    NuVecMtxTransform((NUVEC *)&distance[0], (NUVEC *)center, &ClipPlanes.FrustrumPlanes.m);
    distance[0].w = (center->x * ClipPlanes.FrustrumPlanes.f[0][3]) + (center->y * ClipPlanes.FrustrumPlanes.f[1][3]) +
                    (center->z * ClipPlanes.FrustrumPlanes.f[2][3]) + ClipPlanes.FrustrumPlanes.f[3][3];
    distance[1].x = (center->x * ClipPlanes.NearFarPlanes.f[0][0]) + (center->y * ClipPlanes.NearFarPlanes.f[1][0]) +
                    (center->z * ClipPlanes.NearFarPlanes.f[2][0]) + ClipPlanes.NearFarPlanes.f[3][0];
    distance[1].y = (center->x * ClipPlanes.NearFarPlanes.f[0][1]) + (center->y * ClipPlanes.NearFarPlanes.f[1][1]) +
                    (center->z * ClipPlanes.NearFarPlanes.f[2][1]) + ClipPlanes.NearFarPlanes.f[3][1];
    NuVecMtxTransform((NUVEC *)&radius[0], (NUVEC *)extent, &ClipPlanes.AbsFrustrumPlanes.m);
    radius[0].w = (extent->x * ClipPlanes.AbsFrustrumPlanes.f[0][3]) + (extent->y * ClipPlanes.AbsFrustrumPlanes.f[1][3]) +
                  (extent->z * ClipPlanes.AbsFrustrumPlanes.f[2][3]);
    radius[1].x = (extent->x * ClipPlanes.NearFarPlanes.f[0][2]) + (extent->y * ClipPlanes.NearFarPlanes.f[1][2]) +
                  (extent->z * ClipPlanes.NearFarPlanes.f[2][2]);
    radius[1].y = (extent->x * ClipPlanes.NearFarPlanes.f[0][3]) + (extent->y * ClipPlanes.NearFarPlanes.f[1][3]) +
                  (extent->z * ClipPlanes.NearFarPlanes.f[2][3]);
    ClipPlanes.NearFarPlanes.f[3][0] = saved_far;

    if (distance[0].x < -radius[0].x || distance[0].y < -radius[0].y || distance[0].z < -radius[0].z || distance[0].w < -radius[0].w ||
        distance[1].x < -radius[1].x || distance[1].y < -radius[1].y) {
        return 0;
    }
    if (distance[0].x < radius[0].x || distance[0].y < radius[0].y || distance[0].z < radius[0].z || distance[0].w < radius[0].w) {
        NuVecMtxTransform((NUVEC *)&distance[0], (NUVEC *)center, &ClipPlanes.ScissorPlanes.m);
        distance[0].w = (center->x * ClipPlanes.ScissorPlanes.f[0][3]) + (center->y * ClipPlanes.ScissorPlanes.f[1][3]) +
                        (center->z * ClipPlanes.ScissorPlanes.f[2][3]) + ClipPlanes.ScissorPlanes.f[3][3];
        NuVecMtxTransform((NUVEC *)&radius[0], (NUVEC *)extent, &ClipPlanes.AbsScissorPlanes.m);
        radius[0].w = (extent->x * ClipPlanes.AbsScissorPlanes.f[0][3]) + (extent->y * ClipPlanes.AbsScissorPlanes.f[1][3]) +
                      (extent->z * ClipPlanes.AbsScissorPlanes.f[2][3]);
        if (distance[0].x < radius[0].x || distance[0].y < radius[0].y || distance[0].z < radius[0].z || distance[0].w < radius[0].w) {
            return 2;
        }
    }
    return 1;
}

float FUN_005540f0(float size) {
    float angle = NuAtan2DAF(18.0f / size, 1.0f) * 9.58738e-05f;

    return angle * 2.0f;
}

float FUN_00554120(float fov) {
    float half = fov * 0.5f;

    return 18.0f / (NU_SIN_LUT((int)(half * 10430.378f)) / NU_SIN_LUT(0x4000 - (int)(-half * 10430.378f)));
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

void FUN_00554230(NUMTX *mtx) {
    NuMtxCopy(mtx, &numtx_identity);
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

void NuMtxCalcFaceY(NUMTX *m, NUVEC *v) {
    NUVEC world_up = {0.0f, 1.0f, 0.0f};
    NUVEC right;
    NUVEC up;
    NUVEC forward;
    NUVEC camera_position;

    NuMtxGetTranslation(NuCameraGetMtx(), &camera_position);
    NuVecSub(&forward, &camera_position, v);
    NuVecCross(&right, &world_up, &forward);
    NuVecNorm(&right, &right);
    NuVecCross(&up, &world_up, &right);
    NuVecNorm(&up, &up);

    m->_00 = right.x;
    m->_10 = world_up.x;
    m->_20 = up.x;
    m->_01 = right.y;
    m->_11 = world_up.y;
    m->_21 = up.y;
    m->_02 = right.z;
    m->_12 = world_up.z;
    m->_22 = up.z;
    m->_23 = 0.0f;
    m->_13 = 0.0f;
    m->_03 = 0.0f;
    m->_33 = 1.0f;
    m->_30 = v->x;
    m->_31 = v->y;
    m->_32 = v->z;
}

void NuMtxCalcFaceOn(NUMTX *m, NUVEC *v) {
    NUVEC world_up = {0.0f, 1.0f, 0.0f};
    NUVEC right;
    NUVEC up;
    NUVEC forward;
    NUVEC camera_position;
    f32 projection;

    NuMtxGetTranslation(NuCameraGetMtx(), &camera_position);
    NuVecSub(&forward, &camera_position, v);
    NuVecNorm(&forward, &forward);

    projection = NuVecDot(&world_up, &forward);
    up.x = world_up.x - forward.x * projection;
    up.y = world_up.y - forward.y * projection;
    up.z = world_up.z - forward.z * projection;
    NuVecNorm(&up, &up);
    NuVecCross(&right, &up, &forward);

    m->_00 = right.x;
    m->_10 = up.x;
    m->_20 = forward.x;
    m->_01 = right.y;
    m->_11 = up.y;
    m->_21 = forward.y;
    m->_02 = right.z;
    m->_12 = up.z;
    m->_22 = forward.z;
    m->_23 = 0.0f;
    m->_13 = 0.0f;
    m->_03 = 0.0f;
    m->_33 = 1.0f;
    m->_30 = v->x;
    m->_31 = v->y;
    m->_32 = v->z;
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
