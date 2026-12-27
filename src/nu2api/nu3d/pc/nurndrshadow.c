// from matohero src/nu2api/nu3d/pc/nurndrshadow.c
#include "nu2api/nu3d/nucamera.h"
#include <string.h>
#include "nu2api/numath/numath.h"
#include "nu2api/nu3d/nurndr.h"

/* D3DX (d3dx9_30.dll): rotation about X. */
NUMTX *__stdcall D3DXMatrixRotationX(NUMTX *out, float angle);

/* A render target for a shadow view: its size, the matrix that maps clip space to the
 * texture (the 0.5 bias), and the texture and its surface. */
typedef struct pcshadowview_s {
    int width;
    int height;
    int x;
    int y;
    int width2;
    int height2;
    int z0;
    float z1;
    NUMTX uvmtx;
    void *texture;
    void *surface;
} PCSHADOWVIEW;

void PCShadowViewInit(PCSHADOWVIEW *view, int width, int height);

/* A shadow camera: the light it follows (NuRndr_shadowLight's type), three matrices and
 * the view. */
typedef struct pcshadowcam_s {
    NUDYNAMICLIGHT *light;
    NUMTX mtx[3];
    float one;
    PCSHADOWVIEW *view;
    int unused;
} PCSHADOWCAM;

extern int pc_depth_texture_supported;

/* COM calls on the textures and surfaces held as plain pointers. */
#define PC_SHADOW_GET_SURFACE(tex, surf) ((long(__stdcall *)(void *, unsigned int, void **))(*(void ***)(tex))[0x48 / 4])((tex), 0, (surf))
#define PC_SHADOW_RELEASE(obj) ((unsigned long(__stdcall *)(void *))(*(void ***)(obj))[8 / 4])(obj)

void d3dCreateTexture(unsigned int width, unsigned int height, unsigned int levels, unsigned long usage, unsigned long format,
                      unsigned long pool, void **tex);

void FUN_0055f1f0(void *matrix);
void PCShadowCamInit(PCSHADOWCAM *cam, PCSHADOWVIEW *view);
void FUN_0055fe40(void);
void PCStencilBuffers(int flag);
void PCReleaseStencilBuffers(void);

/* Whether the shadow buffers are in use (cleared when the device can't render depth). */
int pc_shadow_enabled;

int pc_shadow_unknown_ac;

/* The camera NuRndrGetShadowCamera was last asked for. */
PCSHADOWCAM *pc_shadow_current_cam;

/* The 512x512 colour render target and its surface, then two flags (the second pair is
 * the view's own texture and surface). */
void *pc_shadow_colour_texture;

void *pc_shadow_colour_surface;

int pc_shadow_cam_ready;

int pc_shadow_unknown_d4;

PCSHADOWVIEW pc_shadow_view;

PCSHADOWCAM pc_shadow_cams[1];

/* The default near clip of a shadow camera. */
float pc_shadow_nearclip = 0.15f;

/* Sets a matrix to the identity (the original calls this function from the display code
 * too). */
__inline void FUN_0055f1f0(void *matrix) {
    NUMTX *m = (NUMTX *)matrix;

    m->_01 = m->_02 = m->_03 = m->_10 = m->_12 = m->_13 = m->_20 = m->_21 = m->_23 = m->_30 = m->_31 = m->_32 = 0.0f;
    m->_00 = m->_11 = m->_22 = m->_33 = 1.0f;
}

/* Makes the destination view for a size: the texture-space matrix is the usual
 * x * 0.5 + 0.5, y * -0.5 + 0.5. */

void Unk_0055f230(void) {
}

void PCShadowViewInit(PCSHADOWVIEW *view, int width, int height) {
    if (pc_shadow_enabled != 0) {
        view->width = width;
        view->width2 = width;
        view->x = 0;
        view->y = 0;
        view->z0 = 0;
        view->z1 = 1.0f;
        view->height = height;
        view->height2 = height;
        FUN_0055f1f0(&view->uvmtx);
        view->uvmtx._00 = 0.5f;
        view->uvmtx._30 = 0.5f;
        view->uvmtx._31 = 0.5f;
        view->uvmtx._11 = -0.5f;
        view->uvmtx._22 = 1.0f;
        view->surface = NULL;
        view->texture = NULL;
    }
}

void PCShadowCamInit(PCSHADOWCAM *cam, PCSHADOWVIEW *view) {
    if (pc_shadow_enabled != 0) {
        cam->light = NULL;
        FUN_0055f1f0(&cam->mtx[0]);
        FUN_0055f1f0(&cam->mtx[1]);
        FUN_0055f1f0(&cam->mtx[2]);
        cam->one = 1.0f;
        cam->view = view;
        cam->unused = 0;
    }
}

int NuRndrGetShadowCamera(int index, NUCAMERA *camera) {
    PCSHADOWCAM *cam;
    int near;

    if (pc_shadow_enabled != 0 && pc_shadow_cam_ready != 0 && index >= 0 && index < 1) {
        cam = &pc_shadow_cams[index];
        pc_shadow_current_cam = cam;
        if (cam->light != NULL) {
            camera->mtx = cam->light->projection;
            near = *(int *)&pc_shadow_nearclip;
            camera->fov = cam->light->warpTransform._02 * 0.5f;
            camera->aspect = 1.0f;
            *(int *)&camera->nearclip = near;
            camera->farclip = cam->light->view._23;
            camera->cnearclip = 1.0f;
            camera->cfarclip = cam->light->view._23;
            camera->portalnearclip = 0.0f;
            camera->scale.x = 1.0f;
            camera->scale.y = 1.0f;
            camera->scale.z = 1.0f;
            return 0;
        }
    }
    return -1;
}

/* The settings of the shadow projection (0x90 bytes; the fields are the values set, their
 * meaning isn't known): a mode, a range of 50, a quarter turn about X with a translation,
 * and two floats. */
typedef struct pcshadowparams_s {
    int mode;
    float pad0[10];
    float range;
    float pad1[4];
    NUMTX mtx;
    float pad2;
    float f84;
    float f88;
    float pad3;
} PCSHADOWPARAMS;

PCSHADOWPARAMS pc_shadow_params;

static void PCShadowParamsInit(void) {
    memset(&pc_shadow_params, 0, sizeof(pc_shadow_params));
    pc_shadow_params.mode = 2;
    pc_shadow_params.f84 = 0.1f;
    pc_shadow_params.f88 = 2.5830874f;
    pc_shadow_params.range = 50.0f;
    D3DXMatrixRotationX(&pc_shadow_params.mtx, 1.5707963f);
    pc_shadow_params.mtx._30 = -7.21f;
    pc_shadow_params.mtx._31 = 2.1f;
    pc_shadow_params.mtx._32 = -0.054f;
}

extern int g_unk0369d588;
extern int g_unk0369d5a8;
extern int pc_depth_texture_enabled;
extern int g_unk0330cd4c;

int NuRndrShadowsEnabled(void) {
    if ((!g_unk0369d588 || g_unk0369d5a8) && pc_shadow_enabled && pc_depth_texture_supported && pc_depth_texture_enabled && g_unk0330cd4c) {
        return 1;
    }
    return 0;
}

int NuRndrFxItemsDisabled(void) {
    if ((!g_unk0369d588 || g_unk0369d5a8) && pc_shadow_enabled && pc_depth_texture_supported && pc_depth_texture_enabled && g_unk0330cd4c) {
        return pc_shadow_unknown_ac == 1;
    }
    return 0;
}

void FUN_0055fe40(void) {
    if (pc_depth_texture_supported == 0) {
        pc_shadow_enabled = 0;
    } else if (pc_shadow_enabled != 0) {
        PCShadowViewInit(&pc_shadow_view, 0x200, 0x200);
        PCShadowCamInit(&pc_shadow_cams[0], &pc_shadow_view);
        pc_shadow_cam_ready = 0;
        pc_shadow_unknown_d4 = 0;
        pc_shadow_unknown_ac = 0;
        pc_shadow_current_cam = NULL;
        PCShadowParamsInit();
    }
}

void PCStencilBuffers(int flag) {
    if (pc_shadow_enabled != 0) {
        if (flag == 0) {
            if (pc_shadow_view.texture == NULL) {
                d3dCreateTexture(pc_shadow_view.width, pc_shadow_view.height, 1, 2, 0x4b, 0, &pc_shadow_view.texture);
            }
            if (pc_shadow_view.surface == NULL) {
                PC_SHADOW_GET_SURFACE(pc_shadow_view.texture, &pc_shadow_view.surface);
            }
        } else {
            if (pc_shadow_colour_texture == NULL) {
                d3dCreateTexture(0x200, 0x200, 1, 1, 0x15, 0, &pc_shadow_colour_texture);
            }
            if (pc_shadow_colour_surface == NULL) {
                PC_SHADOW_GET_SURFACE(pc_shadow_colour_texture, &pc_shadow_colour_surface);
            }
        }
    }
}

void PCReleaseStencilBuffers(void) {
    if (pc_shadow_enabled != 0) {
        if (pc_shadow_view.surface != NULL) {
            PC_SHADOW_RELEASE(pc_shadow_view.surface);
            pc_shadow_view.surface = NULL;
        }
        if (pc_shadow_view.texture != NULL) {
            PC_SHADOW_RELEASE(pc_shadow_view.texture);
            pc_shadow_view.texture = NULL;
        }
        if (pc_shadow_colour_surface != NULL) {
            PC_SHADOW_RELEASE(pc_shadow_colour_surface);
            pc_shadow_colour_surface = NULL;
        }
        if (pc_shadow_colour_texture != NULL) {
            PC_SHADOW_RELEASE(pc_shadow_colour_texture);
            pc_shadow_colour_texture = NULL;
        }
    }
}
