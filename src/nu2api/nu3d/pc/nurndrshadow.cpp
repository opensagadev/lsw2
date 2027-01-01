// from matohero src/nu2api/nu3d/pc/nurndrshadow.c
#include <string.h>
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/d3dx9_api.h"

extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/numath.h"
#include "nu2api/nu3d/nurndr.h"

    /* D3DX (d3dx9_30.dll). */
    D3DXMATRIX *__stdcall D3DXMatrixRotationX(D3DXMATRIX *out, float angle);
    D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *out, const D3DXMATRIX *m1, const D3DXMATRIX *m2);
    D3DXMATRIX *__stdcall D3DXMatrixPerspectiveFovLH(D3DXMATRIX *out, float fovy, float aspect, float zn, float zf);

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
        D3DXMATRIX uvmtx;
        IDirect3DTexture9 *texture;
        IDirect3DSurface9 *surface;
    } PCSHADOWVIEW;

    void PCShadowViewInit(PCSHADOWVIEW *view, int width, int height);

    /* The settings of the shadow projection (0x90 bytes; the fields are the values set, their
     * meaning isn't known): a mode, a range of 50, a quarter turn about X with a translation,
     * and two floats. */
    typedef struct pcshadowparams_s {
        int mode;
        float pad0[10];
        float range;
        float pad1[4];
        D3DXMATRIX mtx;
        float pad2;
        float f84;
        float fov;
        float pad3;
    } PCSHADOWPARAMS;

    /* A shadow camera: the light it follows, three matrices and
     * the view. */
    typedef struct pcshadowcam_s {
        PCSHADOWPARAMS *light;
        D3DXMATRIX mtx[3];
        float one;
        PCSHADOWVIEW *view;
        int unused;
    } PCSHADOWCAM;

    extern int pc_depth_texture_supported;

    void d3dCreateTexture(unsigned int width, unsigned int height, unsigned int levels, DWORD usage, DWORD format, DWORD pool,
                          IDirect3DTexture9 **tex);

    void d3dGetRenderTarget(DWORD index, IDirect3DSurface9 **surface);
    void d3dGetDepthStencilSurface(IDirect3DSurface9 **surface);
    void d3dSetRenderTarget(DWORD index, IDirect3DSurface9 *surface);
    void d3dSetDepthStencilSurface(IDirect3DSurface9 *surface);
    void d3dSetVertexShaderConstantF(unsigned int reg, const float *data, unsigned int count);
    void d3dSetVertexShader(void *shader);
    void d3dSetPixelShader(void *shader);
    void d3dSetFVF(DWORD fvf);
    void d3dSetMaterial(const void *material);
    void d3dSetTexture(DWORD stage, IDirect3DTexture9 *texture);
    void d3dSetTextureStageState(DWORD stage, DWORD type, DWORD value);
    void d3dBeginScene(void);
    void d3dDrawPrimitiveUP(DWORD type, unsigned int prim_count, const void *vertices, unsigned int stride);
    void NuTexSetTextureDirect(int stage, IDirect3DTexture9 *tex);

    void PCShadowCamInit(PCSHADOWCAM *cam, PCSHADOWVIEW *view);
    void FUN_0055fe40(void);
    void PCStencilBuffers(int flag);
    void PCReleaseStencilBuffers(void);

    /* Whether the shadow buffers are in use (cleared when the device can't render depth). */
    int pc_shadow_enabled;

    /* The camera, targets and render states to go back to after the shadow map is drawn. */
    NUCAMERA g_unk0330ccd8;

    IDirect3DSurface9 *g_unk0330cd50;

    IDirect3DSurface9 *g_unk0330cd54;

    int g_unk0330cd58;

    int g_unk0330cd5c;

    int pc_shadow_unknown_ac;

    /* The camera NuRndrGetShadowCamera was last asked for. */
    PCSHADOWCAM *pc_shadow_current_cam;

    /* The 512x512 colour render target and its surface, then two flags (the second pair is
     * the view's own texture and surface). */
    IDirect3DTexture9 *pc_shadow_colour_texture;

    IDirect3DSurface9 *pc_shadow_colour_surface;

    int pc_shadow_cam_ready;

    int pc_shadow_unknown_d4;

    PCSHADOWVIEW pc_shadow_view;

    PCSHADOWCAM pc_shadow_cams[1];

    /* The default near clip of a shadow camera. */
    float pc_shadow_nearclip = 0.15f;

    /* Makes the destination view for a size: the texture-space matrix is the usual
     * x * 0.5 + 0.5, y * -0.5 + 0.5. */

    void Unk_0055f230(void) {
    }

    PCSHADOWPARAMS pc_shadow_params;

    static void PCShadowParamsInit(void) {
        memset(&pc_shadow_params, 0, sizeof(pc_shadow_params));
        pc_shadow_params.mode = 2;
        pc_shadow_params.f84 = 0.1f;
        pc_shadow_params.fov = 2.5830874f;
        pc_shadow_params.range = 50.0f;
        D3DXMatrixRotationX(&pc_shadow_params.mtx, 1.5707963f);
        pc_shadow_params.mtx.m[3][0] = -7.21f;
        pc_shadow_params.mtx.m[3][1] = 2.1f;
        pc_shadow_params.mtx.m[3][2] = -0.054f;
    }

    extern int g_unk0369d588;
    extern int g_unk0369d5a8;
    extern int pc_depth_texture_enabled;
    extern int g_unk0330cd4c;

    int NuRndrShadowsEnabled(void) {
        if ((!g_unk0369d588 || g_unk0369d5a8) && pc_shadow_enabled && pc_depth_texture_supported && pc_depth_texture_enabled &&
            g_unk0330cd4c) {
            return 1;
        }
        return 0;
    }

    void FUN_0055f2f0(int enabled) {
        pc_depth_texture_enabled = enabled;
    }

    int FUN_0055f300(void) {
        return pc_depth_texture_enabled;
    }

    /* The number of shadow lights of this frame, 0 if there are no shadows. */
    int FUN_0055f310(void) {
        if ((!g_unk0369d588 || g_unk0369d5a8) && pc_shadow_enabled && pc_depth_texture_supported && pc_depth_texture_enabled &&
            g_unk0330cd4c) {
            return pc_shadow_cam_ready;
        }
        return 0;
    }

    int NuRndrFxItemsDisabled(void) {
        if ((!g_unk0369d588 || g_unk0369d5a8) && pc_shadow_enabled && pc_depth_texture_supported && pc_depth_texture_enabled &&
            g_unk0330cd4c) {
            return pc_shadow_unknown_ac == 1;
        }
        return 0;
    }

    void FUN_0055f3a0(int enabled) {
        g_unk0330cd4c = enabled;
    }

    void PCReleaseStencilBuffers(void) {
        if (pc_shadow_enabled != 0) {
            if (pc_shadow_view.surface != NULL) {
                pc_shadow_view.surface->Release();
                pc_shadow_view.surface = NULL;
            }
            if (pc_shadow_view.texture != NULL) {
                pc_shadow_view.texture->Release();
                pc_shadow_view.texture = NULL;
            }
            if (pc_shadow_colour_surface != NULL) {
                pc_shadow_colour_surface->Release();
                pc_shadow_colour_surface = NULL;
            }
            if (pc_shadow_colour_texture != NULL) {
                pc_shadow_colour_texture->Release();
                pc_shadow_colour_texture = NULL;
            }
        }
    }

    /* Forgets the shadow lights of the last frame. */
    void FUN_0055f420(void) {
        if (pc_shadow_enabled != 0) {
            pc_shadow_cams[0].light = NULL;
            pc_shadow_cams[0].unused = 0;
            pc_shadow_cam_ready = 0;
            pc_shadow_unknown_d4 = 0;
            pc_shadow_unknown_ac = 0;
            pc_shadow_current_cam = NULL;
        }
    }

    /* Gives a light a shadow camera; returns its index, or -1. */
    int FUN_0055f450(PCSHADOWPARAMS *light) {
        if (pc_shadow_enabled == 0) {
            return -1;
        }
        if (pc_shadow_cam_ready >= 1) {
            return -1;
        }
        pc_shadow_cams[pc_shadow_cam_ready].light = light;
        return pc_shadow_cam_ready++;
    }

    int NuRndrGetShadowCamera(int index, NUCAMERA *camera) {
        PCSHADOWCAM *cam;
        int nearclip;

        if (pc_shadow_enabled != 0 && pc_shadow_cam_ready != 0 && index >= 0 && index < 1) {
            cam = &pc_shadow_cams[index];
            pc_shadow_current_cam = cam;
            if (cam->light != NULL) {
                camera->mtx = *(NUMTX *)&cam->light->mtx;
                nearclip = *(int *)&pc_shadow_nearclip;
                camera->fov = cam->light->fov * 0.5f;
                camera->aspect = 1.0f;
                *(int *)&camera->nearclip = nearclip;
                camera->farclip = cam->light->range;
                camera->cnearclip = 1.0f;
                camera->cfarclip = cam->light->range;
                camera->portalnearclip = 0.0f;
                camera->scale.x = 1.0f;
                camera->scale.y = 1.0f;
                camera->scale.z = 1.0f;
                return 0;
            }
        }
        return -1;
    }

    /* Ends the drawing into a shadow map: puts back the camera, the targets and the render states. */
    int FUN_0055f530(int index) {
        if (pc_shadow_enabled == 0) {
            return -1;
        }
        if (index >= 0 && index < 1 && pc_shadow_unknown_ac == 1) {
            NuCameraSet(&g_unk0330ccd8);
            if (g_unk0330cd50 != NULL) {
                g_unk0330cd50->Release();
            }
            if (g_unk0330cd54 != NULL) {
                g_unk0330cd54->Release();
            }
            d3dSetRenderTarget(0, g_unk0330cd50);
            d3dSetDepthStencilSurface(g_unk0330cd54);
            d3dSetRenderState(0xa8, g_unk0330cd58);
            d3dSetRenderState(0xe, g_unk0330cd5c);
            pc_shadow_unknown_ac = 0;
            pc_shadow_current_cam = NULL;
            return index;
        }
        return -1;
    }

    /* Sets the matrix and the texture that draw a shadow map onto what receives the shadow. */
    void FUN_0055f5f0(int index, int unused, int stage) {
        PCSHADOWCAM *cam;

        if (pc_shadow_enabled != 0 && index >= 0 && index < 1) {
            cam = &pc_shadow_cams[index];
            d3dSetVertexShaderConstantF(0, (float *)&cam->mtx[2], 4);
            NuTexSetTextureDirect(stage, cam->view->texture);
        }
    }

    D3DXMATRIX *FUN_0055f640(int index) {
        if (pc_shadow_enabled != 0 && index >= 0 && index < 1) {
            return &pc_shadow_cams[index].mtx[2];
        }
        return NULL;
    }

    D3DXMATRIX *FUN_0055f670(int index) {
        if (pc_shadow_enabled != 0 && index >= 0 && index < 1 && pc_shadow_cams[index].light != NULL) {
            return &pc_shadow_cams[index].light->mtx;
        }
        return NULL;
    }

    IDirect3DTexture9 *FUN_0055f6a0(int index) {
        if (pc_shadow_enabled != 0 && index >= 0 && index < 1) {
            return pc_shadow_cams[index].view->texture;
        }
        return NULL;
    }

    /* Makes a view's depth texture and its surface, if they are not there yet. */
    void FUN_0055f6d0(PCSHADOWVIEW *view) {
        if (view->texture == NULL) {
            d3dCreateTexture(view->width, view->height, 1, 2, 0x4b, 0, &view->texture);
        }
        if (view->surface == NULL) {
            view->texture->GetSurfaceLevel(0, &view->surface);
        }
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
            D3DXMatrixIdentity(&view->uvmtx);
            view->uvmtx.m[0][0] = 0.5f;
            view->uvmtx.m[3][0] = 0.5f;
            view->uvmtx.m[3][1] = 0.5f;
            view->uvmtx.m[1][1] = -0.5f;
            view->uvmtx.m[2][2] = 1.0f;
            view->surface = NULL;
            view->texture = NULL;
        }
    }

    void PCShadowCamInit(PCSHADOWCAM *cam, PCSHADOWVIEW *view) {
        if (pc_shadow_enabled != 0) {
            cam->light = NULL;
            D3DXMatrixIdentity(&cam->mtx[0]);
            D3DXMatrixIdentity(&cam->mtx[1]);
            D3DXMatrixIdentity(&cam->mtx[2]);
            cam->one = 1.0f;
            cam->view = view;
            cam->unused = 0;
        }
    }

    /* The inverse of a matrix that only turns and moves. */
    void MATH_make_view_transform(D3DXMATRIX *out, D3DXMATRIX *in) {
        D3DXMATRIX tmp;
        int i;
        int j;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                tmp.m[i][j] = in->m[j][i];
            }
            tmp.m[i][3] = in->m[i][3];
        }
        for (i = 0; i < 4; i++) {
            tmp.m[3][i] = in->m[3][i];
        }
        for (i = 0; i < 3; i++) {
            tmp.m[3][i] = -(in->m[3][0] * tmp.m[0][i] + in->m[3][1] * tmp.m[1][i] + in->m[3][2] * tmp.m[2][i]);
        }
        *out = tmp;
    }

    /* Works out the matrices of a shadow camera from its light. */
    void FUN_0055f960(PCSHADOWCAM *cam) {
        D3DXMATRIX viewproj;

        if (pc_shadow_enabled != 0 && cam->light != NULL) {
            switch (cam->light->mode) {
                case 2:
                    MATH_make_view_transform(&cam->mtx[0], &cam->light->mtx);
                    D3DXMatrixPerspectiveFovLH(&cam->mtx[1], cam->light->fov * 0.5f, 1.0f, pc_shadow_nearclip, cam->light->range);
                    D3DXMatrixMultiply(&viewproj, &cam->mtx[0], &cam->mtx[1]);
                    D3DXMatrixMultiply(&cam->mtx[2], &viewproj, &cam->view->uvmtx);
                    break;
                default:
                    NuError("Shadow_Map_Light_update() - Un-supported shadow map light type");
                    break;
            }
        }
    }

    /* A corner of the quad that shows a shadow map on the screen. */
    typedef struct pcshadowquadvtx_s {
        float x;
        float y;
        float z;
        float rhw;
        unsigned int diffuse;
        float u;
        float v;
    } PCSHADOWQUADVTX;

    PCSHADOWQUADVTX g_unk00654ed0[4] = {
        {0.0f, 0.0f, 1.01f, 0.1f, 0xffffffff, 0.0f, 0.0f},
        {150.0f, 0.0f, 1.01f, 0.1f, 0xffffffff, 1.0f, 0.0f},
        {0.0f, 150.0f, 1.01f, 0.1f, 0xffffffff, 0.0f, 1.0f},
        {150.0f, 150.0f, 1.01f, 0.1f, 0xffffffff, 1.0f, 1.0f},
    };

    /* Nothing in the game reads these. */
    float g_unk00654f40 = 0.001f;
    float g_unk00654f44 = 1.0f;
    float g_unk00654f48 = 0.001f;
    extern const int g_unk005f3cd4[12] = {5, 6, 1, 5, 2, 1, 1, 6, 3, 9, 5, 1};

    /* d3d9types.h's D3DCOLORVALUE and D3DMATERIAL9. */
    typedef struct pccolourvalue_s {
        float r;
        float g;
        float b;
        float a;
    } PCCOLOURVALUE;

    typedef struct pcmaterial_s {
        PCCOLOURVALUE diffuse;
        PCCOLOURVALUE ambient;
        PCCOLOURVALUE specular;
        PCCOLOURVALUE emissive;
        float power;
    } PCMATERIAL;

    /* Shows the shadow colour target in a corner of the screen. */
    void FUN_0055f9f0(int index) {
        IDirect3DTexture9 *texture;
        PCMATERIAL material;

        if (NuRndrShadowsEnabled() && index >= 0 && index < 1) {
            texture = pc_shadow_colour_texture;
            d3dSetVertexShader(NULL);
            d3dSetFVF(0x144);
            d3dSetPixelShader(NULL);
            d3dSetRenderState(0x16, 1);
            d3dSetRenderState(0x1b, 0);
            d3dSetRenderState(0x1c, 0);
            d3dSetRenderState(0xf, 0);
            d3dSetRenderState(0x8c, 0);
            d3dSetRenderState(7, 0);
            d3dSetRenderState(0x13, 2);
            d3dSetRenderState(0x14, 1);
            material.diffuse.r = 1.0f;
            material.diffuse.g = 1.0f;
            material.diffuse.b = 1.0f;
            material.diffuse.a = 1.0f;
            material.ambient.r = 1.0f;
            material.ambient.g = 1.0f;
            material.ambient.b = 1.0f;
            material.ambient.a = 1.0f;
            material.specular.r = 1.0f;
            material.specular.g = 1.0f;
            material.specular.b = 1.0f;
            material.specular.a = 1.0f;
            material.emissive.r = 1.0f;
            material.emissive.g = 1.0f;
            material.emissive.b = 1.0f;
            material.emissive.a = 1.0f;
            material.power = 1.0f;
            d3dSetMaterial(&material);
            d3dSetTextureStageState(0, 1, 4);
            d3dSetTextureStageState(0, 4, 1);
            d3dSetTexture(0, texture);
            d3dBeginScene();
            d3dDrawPrimitiveUP(5, 2, g_unk00654ed0, sizeof(PCSHADOWQUADVTX));
            d3dEndScene();
        }
    }

    /* Draws a square round a shadow light, or round the position given if the light is not there. */
    void FUN_0055fba0(int index, float x, float y, float z) {
        PCSHADOWCAM *cam;
        // Exact, but this spelling is a guess: the height is added to the position, and it is nothing.
        float height = 0.0f;
        float x0;
        float z1;
        float x1;
        float z0;
        NUVTX_TC1 vtx[5];
        NUVEC centre;

        if (NuRndrShadowsEnabled() && index >= 0 && index < 1) {
            cam = &pc_shadow_cams[index];
            if (cam->light != NULL) {
                centre.x = cam->light->mtx.m[3][0];
                centre.y = cam->light->mtx.m[3][1];
                centre.z = cam->light->mtx.m[3][2];
            } else {
                centre.x = x;
                centre.y = y;
                centre.z = z;
            }
            d3dSetVertexShader(NULL);
            d3dSetPixelShader(NULL);
            x0 = centre.x - 0.5f;
            z1 = centre.z + 0.5f;
            x1 = centre.x + 0.5f;
            z0 = centre.z - 0.5f;
            vtx[0].diffuse = 0xffffffff;
            vtx[1].diffuse = 0xffffffff;
            vtx[2].diffuse = 0xffffffff;
            vtx[3].diffuse = 0xffffffff;
            vtx[0].pnt.x = x0;
            vtx[0].pnt.y = centre.y + height;
            vtx[0].pnt.z = z1;
            vtx[1].pnt.x = x1;
            vtx[1].pnt.y = centre.y + height;
            vtx[1].pnt.z = z1;
            vtx[2].pnt.x = x1;
            vtx[2].pnt.y = centre.y + height;
            vtx[2].pnt.z = z0;
            vtx[3].pnt.x = x0;
            vtx[3].pnt.y = centre.y + height;
            vtx[3].pnt.z = z0;
            vtx[4] = vtx[0];
            NuRndrLine3d(&vtx[0], NULL, NULL);
            NuRndrLine3d(&vtx[1], NULL, NULL);
            NuRndrLine3d(&vtx[2], NULL, NULL);
            NuRndrLine3d(&vtx[3], NULL, NULL);
        }
    }

    /* Puts the shadow light above a position and gives it a camera. */
    void FUN_0055fd50(int unknown, float x, float y, float z) {
        pc_shadow_params.mtx.m[3][0] = x;
        pc_shadow_params.mtx.m[3][1] = y;
        pc_shadow_params.mtx.m[3][2] = z;
        FUN_0055f450(&pc_shadow_params);
    }

    void PCStencilBuffers(int flag) {
        if (pc_shadow_enabled != 0) {
            if (flag == 0) {
                if (pc_shadow_view.texture == NULL) {
                    d3dCreateTexture(pc_shadow_view.width, pc_shadow_view.height, 1, 2, 0x4b, 0, &pc_shadow_view.texture);
                }
                if (pc_shadow_view.surface == NULL) {
                    pc_shadow_view.texture->GetSurfaceLevel(0, &pc_shadow_view.surface);
                }
            } else {
                if (pc_shadow_colour_texture == NULL) {
                    d3dCreateTexture(0x200, 0x200, 1, 1, 0x15, 0, &pc_shadow_colour_texture);
                }
                if (pc_shadow_colour_surface == NULL) {
                    pc_shadow_colour_texture->GetSurfaceLevel(0, &pc_shadow_colour_surface);
                }
            }
        }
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

    /* Starts the drawing into a shadow map: keeps the camera, the targets and the render states, and sets those of the light. */
    int FUN_0055fea0(int index) {
        PCSHADOWCAM *cam;
        NUCAMERA camera;

        if (pc_shadow_enabled == 0) {
            return -1;
        }
        if (pc_shadow_cam_ready == 0) {
            return -1;
        }
        if (index >= 0 && index < 1) {
            cam = &pc_shadow_cams[index];
            pc_shadow_current_cam = cam;
            if (cam->light == NULL) {
                return -1;
            }
            NuRndrGetShadowCamera(index, &camera);
            g_unk0330ccd8 = *NuCameraGetCam();
            NuCameraSet(&camera);
            FUN_0055f960(cam);
            g_unk0330cd50 = NULL;
            d3dGetRenderTarget(0, &g_unk0330cd50);
            g_unk0330cd54 = NULL;
            d3dGetDepthStencilSurface(&g_unk0330cd54);
            d3dSetRenderTarget(0, pc_shadow_colour_surface);
            d3dSetDepthStencilSurface(cam->view->surface);
            pc_shadow_unknown_ac = 1;
            NuRndrClear(0x200, 0, 1.0f);
            d3dGetRenderState(0xa8, &g_unk0330cd58);
            d3dGetRenderState(0xe, &g_unk0330cd5c);
            d3dSetRenderState(0xa8, 0);
            d3dSetRenderState(0xe, 1);
            return index;
        }
        return -1;
    }
}
