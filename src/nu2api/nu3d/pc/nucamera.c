// from matohero src/nu2api/nu3d/pc/nucamera.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nucamera.h"

#include <string.h>

#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/numath/nutrig.h"

i32 g_unk006543d0 = 1;
float g_unk006543d4 = 0.1f;

void *__stdcall D3DXMatrixLookAtLH(void *out, NUVEC *eye, NUVEC *at, NUVEC *up);

float FUN_00554920(float f) {
    float rv;

    *(int *)&rv = *(int *)&f & 0x7fffffff;
    return rv;
}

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
    } else {
        NuError("Camera Stack Overflow");
    }
}

void NuCameraPop(void) {
    if (NuCameraStackTop != NuCameraStack) {
        NuCameraStackTop--;
        if (NuCameraStackTop->camera_id != render_state.state.camera_id) {
            NuCameraSetEx(&NuCameraStackTop->camera, 0);
            render_state.state.camera_id = NuCameraStackTop->camera_id;
        }
    } else {
        NuError("Camera Stack Underflow");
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

typedef __declspec(align(16)) union pcvu4_s {
    unsigned int u[4];
    float f[4];
} PCVU4;

PCVU4 pcvu_out_near = {{0x20, 0x20, 0x20, 0x20}};
PCVU4 pcvu_out_far = {{0x10, 0x10, 0x10, 0x10}};
PCVU4 pcvu_out_left = {{1, 1, 1, 1}};
PCVU4 pcvu_out_right = {{2, 2, 2, 2}};
PCVU4 pcvu_out_top = {{8, 8, 8, 8}};
PCVU4 pcvu_out_bottom = {{4, 4, 4, 4}};
PCVU4 pcvu_minus_one = {{0xbf800000, 0xbf800000, 0xbf800000, 0xbf800000}};
/* Nothing in the game reads these. */
float g_unk0065433c = 320.0f;
float g_unk00654340 = 112.0f;
float g_unk00654344 = 2047.0f;
float g_unk00654348 = 2047.0f;
float g_unk0065434c = 0.019999333f;

PCVU4 g_unk00654480 = {{0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000}};
PCVU4 pcvu_one = {{0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000}};
/* Nothing in the game reads these two. */
PCVU4 g_unk006544a0 = {{0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000}};
PCVU4 g_unk006544b0 = {{0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000}};

void PCVecMtxTransformClipBlocks(float *dst, float *src, float *mtx, int n, unsigned int *oc);

_VUMTX clip_test_mtx;

PCVU4 pc_clip_dst[6];

PCVU4 pc_clip_src[6];

unsigned int pc_clip_oc[8];

extern int PCClipUseSSE; /* nuwin32/cpu_features.cpp */

#define PC_CLIP_OUTCODE(i)                                                                                                                 \
    if (dest[i].z < global_camera.nearclip) {                                                                                              \
        oc[i] |= NUCAMERA_OUT_NEAR;                                                                                                        \
    }                                                                                                                                      \
    if (dest[i].z > farclip) {                                                                                                             \
        oc[i] |= NUCAMERA_OUT_FAR;                                                                                                         \
    }                                                                                                                                      \
    if (dest[i].x < -(dest[i].z * zx)) {                                                                                                   \
        oc[i] |= NUCAMERA_OUT_LEFT;                                                                                                        \
    }                                                                                                                                      \
    if (dest[i].x > dest[i].z * zx) {                                                                                                      \
        oc[i] |= NUCAMERA_OUT_RIGHT;                                                                                                       \
    }                                                                                                                                      \
    if (dest[i].y < -(dest[i].z * zy)) {                                                                                                   \
        oc[i] |= NUCAMERA_OUT_TOP;                                                                                                         \
    }                                                                                                                                      \
    if (dest[i].y > dest[i].z * zy) {                                                                                                      \
        oc[i] |= NUCAMERA_OUT_BOTTOM;                                                                                                      \
    }

int NuCameraClipTestExtents(NUVEC *min, NUVEC *max, NUMTX *wm, float farclip, int clip_to_screen) {
    NUVEC src[8];
    NUVEC dest[8];
    unsigned char oc[8];
    int i;

    if (!g_unk006543d0) {
        return 1;
    }
    if (clip_to_screen) {
        for (;;) {
        }
    }
    if (farclip == 0.0f) {
        if (global_camera.cfarclip != 0.0f) {
            farclip = global_camera.cfarclip;
        } else {
            farclip = global_camera.farclip;
        }
    }
    if (wm == NULL || wm == &numtx_identity) {
        clip_test_mtx.m = vmtx;
    } else {
        NuMtxMul(&clip_test_mtx.m, wm, &vmtx);
    }
    pcvu_one.f[0] = pcvu_one.f[1] = pcvu_one.f[2] = pcvu_one.f[3] = farclip;

    if (!PCClipUseSSE) {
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
        NuVecMtxTransformBlock(dest, src, &clip_test_mtx.m, 8);

        memset(oc, 0, sizeof(oc));
        for (i = 0; i < 8; i++) {
            if (dest[i].z < global_camera.nearclip) {
                oc[i] |= NUCAMERA_OUT_NEAR;
            }
            if (dest[i].z > farclip) {
                oc[i] |= NUCAMERA_OUT_FAR;
            }
            if (dest[i].x < -(dest[i].z * zx)) {
                oc[i] |= NUCAMERA_OUT_LEFT;
            }
            if (dest[i].x > dest[i].z * zx) {
                oc[i] |= NUCAMERA_OUT_RIGHT;
            }
            if (dest[i].y < -(dest[i].z * zy)) {
                oc[i] |= NUCAMERA_OUT_TOP;
            }
            if (dest[i].y > dest[i].z * zy) {
                oc[i] |= NUCAMERA_OUT_BOTTOM;
            }
        }
        if (oc[0] & oc[1] & oc[2] & oc[3] & oc[4] & oc[5] & oc[6] & oc[7]) {
            return 0;
        }
        return (oc[0] | oc[1] | oc[2] | oc[3] | oc[4] | oc[5] | oc[6] | oc[7]) ? 2 : 1;
    }

    pc_clip_src[0].f[0] = min->x;
    pc_clip_src[1].f[0] = min->y;
    pc_clip_src[2].f[0] = min->z;
    pc_clip_src[0].f[1] = max->x;
    pc_clip_src[1].f[1] = max->y;
    pc_clip_src[2].f[1] = max->z;
    pc_clip_src[0].f[2] = min->x;
    pc_clip_src[1].f[2] = min->y;
    pc_clip_src[2].f[2] = max->z;
    pc_clip_src[0].f[3] = max->x;
    pc_clip_src[1].f[3] = max->y;
    pc_clip_src[2].f[3] = min->z;
    pc_clip_src[3].f[0] = min->x;
    pc_clip_src[4].f[0] = max->y;
    pc_clip_src[5].f[0] = min->z;
    pc_clip_src[3].f[1] = min->x;
    pc_clip_src[4].f[1] = max->y;
    pc_clip_src[5].f[1] = max->z;
    pc_clip_src[3].f[2] = max->x;
    pc_clip_src[4].f[2] = min->y;
    pc_clip_src[5].f[2] = min->z;
    pc_clip_src[3].f[3] = max->x;
    pc_clip_src[4].f[3] = min->y;
    pc_clip_src[5].f[3] = max->z;
    PCVecMtxTransformClipBlocks((float *)pc_clip_dst, (float *)pc_clip_src, (float *)&clip_test_mtx, 8, pc_clip_oc);
    if (pc_clip_oc[0] & pc_clip_oc[1] & pc_clip_oc[2] & pc_clip_oc[3] & pc_clip_oc[4] & pc_clip_oc[5] & pc_clip_oc[6] & pc_clip_oc[7]) {
        return 0;
    }
    return (pc_clip_oc[0] | pc_clip_oc[1] | pc_clip_oc[2] | pc_clip_oc[3] | pc_clip_oc[4] | pc_clip_oc[5] | pc_clip_oc[6] | pc_clip_oc[7])
               ? 2
               : 1;
}

void Unk_00555580(i32 value) {
    g_unk006543d0 = value;
}

void NuCameraRestoreState(int handle) {
    int index = handle - 1;

    if (index < cam_state_count) {
        NUCAMSTATE *state = &cam_states[index];
        global_camera = state->camera;
        vmtx = state->vmtx;
        pmtx = state->pmtx;
        smtx = state->smtx;
        vpmtx = state->vpmtx;
        vpc_sci_mtx = state->vpc_sci_mtx;
        vpc_vport_mtx = state->vpc_vport_mtx;
        pc_vport_mtx = state->pc_vport_mtx;
        vpsmtx = state->vpsmtx;
        psmtx = state->psmtx;
        camfx = state->camfx;
        zx = state->zx;
        zy = state->zy;
        zxs = state->zxs;
        zys = state->zys;
        FaceYDirStream(NuAtan2D(-global_camera.mtx._20, -global_camera.mtx._22));
        NuRndrSetViewMtx(&vpsmtx, &vpc_vport_mtx, &vpc_sci_mtx);
    }
}

NUMTX *FUN_005556e0(void) {
    return &smtx;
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

int NuCameraClipTestExtentsDefault(NUVEC *min, NUVEC *max) {
    return NuCameraClipTestExtents(min, max, NuCameraGetClippingMtx(), 0.0f, 0);
}

void NuVecMtxTransformBlock(NUVEC *out, NUVEC *vectors, NUMTX *mtx, int count) {
    int i;

    for (i = 0; i < count; ++i) {
        out->x = (vectors->x * mtx->_00) + (vectors->y * mtx->_10) + (vectors->z * mtx->_20) + mtx->_30;
        out->y = (vectors->x * mtx->_01) + (vectors->y * mtx->_11) + (vectors->z * mtx->_21) + mtx->_31;
        out->z = (vectors->x * mtx->_02) + (vectors->y * mtx->_12) + (vectors->z * mtx->_22) + mtx->_32;
        out++;
        vectors++;
    }
}

/* Transforms points by a matrix four at a time (4 x, 4 y and 4 z in and out) and builds their frustum outcodes. It was
 * inline assembly in the original: it saves every register that it uses itself, inside the frame the compiler made. */
void PCVecMtxTransformClipBlocks(float *dst, float *src, float *mtx, int n, unsigned int *oc) {
    n = (n + 3) >> 2;
    if (n > 0) {
        __asm {
            push esi
            push edi
            push ebx
            push ecx
            push edx
            mov edi, dst
            mov esi, src
            mov ebx, oc
            mov ecx, mtx
            mov edx, n
            movaps xmm4, [ecx]
            movaps xmm5, [ecx + 0x10]
            movaps xmm6, [ecx + 0x20]
            movaps xmm7, [ecx + 0x30]
        top:
            movaps xmm0, [esi]
            movaps xmm1, xmm4
            shufps xmm1, xmm1, 0x0
            mulps xmm1, xmm0
            movaps xmm0, [esi + 0x10]
            movaps xmm2, xmm5
            shufps xmm2, xmm2, 0x0
            mulps xmm2, xmm0
            movaps xmm0, [esi + 0x20]
            movaps xmm3, xmm6
            shufps xmm3, xmm3, 0x0
            mulps xmm3, xmm0
            movaps xmm0, xmm7
            shufps xmm0, xmm0, 0x0
            addps xmm0, xmm1
            addps xmm0, xmm2
            addps xmm0, xmm3
            movaps [edi], xmm0
            add edi, 0x10
            movaps xmm0, [esi]
            movaps xmm1, xmm4
            shufps xmm1, xmm1, 0x55
            mulps xmm1, xmm0
            movaps xmm0, [esi + 0x10]
            movaps xmm2, xmm5
            shufps xmm2, xmm2, 0x55
            mulps xmm2, xmm0
            movaps xmm0, [esi + 0x20]
            movaps xmm3, xmm6
            shufps xmm3, xmm3, 0x55
            mulps xmm3, xmm0
            movaps xmm0, xmm7
            shufps xmm0, xmm0, 0x55
            addps xmm0, xmm1
            addps xmm0, xmm2
            addps xmm0, xmm3
            movaps [edi], xmm0
            add edi, 0x10
            movaps xmm0, [esi]
            movaps xmm1, xmm4
            shufps xmm1, xmm1, 0xaa
            mulps xmm1, xmm0
            movaps xmm0, [esi + 0x10]
            movaps xmm2, xmm5
            shufps xmm2, xmm2, 0xaa
            mulps xmm2, xmm0
            movaps xmm0, [esi + 0x20]
            movaps xmm3, xmm6
            shufps xmm3, xmm3, 0xaa
            mulps xmm3, xmm0
            movaps xmm0, xmm7
            shufps xmm0, xmm0, 0xaa
            addps xmm0, xmm1
            addps xmm0, xmm2
            addps xmm0, xmm3
            movaps [edi], xmm0
            add edi, 0x10
            movaps xmm3, xmm0
            movss xmm1, global_camera.nearclip
            shufps xmm1, xmm1, 0x0
            cmpltps xmm0, xmm1
            andps xmm0, pcvu_out_near
            movaps xmm2, xmm0
            movaps xmm0, xmm3
            cmpnleps xmm0, pcvu_one
            andps xmm0, pcvu_out_far
            orps xmm2, xmm0
            movss xmm1, zx
            shufps xmm1, xmm1, 0x0
            mulps xmm1, xmm3
            mulps xmm1, pcvu_minus_one
            movaps xmm0, [edi - 0x30]
            cmpltps xmm0, xmm1
            andps xmm0, pcvu_out_left
            orps xmm2, xmm0
            mulps xmm1, pcvu_minus_one
            movaps xmm0, [edi - 0x30]
            cmpnleps xmm0, xmm1
            andps xmm0, pcvu_out_right
            orps xmm2, xmm0
            movss xmm1, zy
            shufps xmm1, xmm1, 0x0
            mulps xmm1, xmm3
            mulps xmm1, pcvu_minus_one
            movaps xmm0, [edi - 0x20]
            cmpltps xmm0, xmm1
            andps xmm0, pcvu_out_top
            orps xmm2, xmm0
            mulps xmm1, pcvu_minus_one
            movaps xmm0, [edi - 0x20]
            cmpnleps xmm0, xmm1
            andps xmm0, pcvu_out_bottom
            orps xmm2, xmm0
            movaps [ebx], xmm2
            add ebx, 0x10
            add esi, 0x30
            dec edx
            jne top
            pop edx
            pop ecx
            pop ebx
            pop edi
            pop esi
        }
    }
}

void Unk_00555b50(void) {
    NuError("Not yet implemented");
}

void Unk_00555b60(void) {
}

void Unk_00555b70(void) {
}
