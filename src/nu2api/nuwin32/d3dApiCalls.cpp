// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nuwin32/d3dCalls.h"
extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nuthread.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/numath/numath.h"
    void NuVpSetSize(float w, float h);
    void NuVpUpdate(void);
    extern int nurndr_pixel_width;
    extern int nurndr_pixel_height;
    extern int PS2_VCNTR_X;
    extern int PS2_VCNTR_Y;

    extern "C" void PcInput_ClearPolled(void);
    extern "C" void PCFrameLock(void);
    extern "C" void PCFrameUnlock(void);

    /* Later in this file. */
    int PCSetRenderTarget(int target);
    extern "C" void FUN_005dc2c0(void);
    extern "C" void NuRndrQueueCreateBuffers(void);
    void FUN_0055f1f0(void *matrix);
    void PCShutdownRender(void);
}

/* Printed a message in a debug build. */
static void FUN_005a5fd0(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_005a5fe0(const char *format, ...) {
}

extern NuKeyboardOwner nu_keyboard_owner;
int pc_frame_section;
D3DMATRIX pc_world_identity;

extern "C" void PCSetWorldIdentity(void) {
    FUN_0055f1f0(&pc_world_identity);
    d3dSetTransform(D3DTS_WORLD, &pc_world_identity);
}

int pc_rendertarget_dirty;
int pc_rendertarget_current;

extern "C" void PCInvalidateRenderTarget(void) {
    pc_rendertarget_dirty = 1;
    pc_rendertarget_current = -1;
}

/* Steps with nothing to do on the PC. */
extern "C" {
    int FUN_004db260(void);
    int FUN_004db270(void);
    void FUN_00555ed0(void);
    void FUN_005621f0(void);
    void FUN_00562200(void);
    void FUN_00581250(void);
    void FUN_00581260(void);
}

/* A texture's surface for a level. */
extern "C" void NudxTx_GetTextureSurface(void *texture, int level, void **surface) {
    if (texture == NULL) {
        FUN_005a5fe0("NudxTx_GetTextureSurface , pTexture = NULL");
    } else if (((IDirect3DTexture9 *)texture)->GetSurfaceLevel(level, (IDirect3DSurface9 **)surface) < 0) {
        FUN_005a5fd0("Failed to d3dGetSurfaceLevel");
    }
}

/* A texture's surface description for a level (in one buffer). */
static D3DSURFACE_DESC pc_texture_desc;

extern "C" D3DSURFACE_DESC *NudxTx_GetTextureDesc(void *texture, int level) {
    if (texture != NULL) {
        if (((IDirect3DTexture9 *)texture)->GetLevelDesc(level, &pc_texture_desc) < 0) {
            FUN_005a5fd0("Failed to d3dGetLevelDesc");
        }
    } else {
        return NULL;
    }
    return &pc_texture_desc;
}

/* Starts a frame on a render target, setting it first unless it's the current one. */
extern "C" int PCBeginScene(int target) {
    if (target - 1 != pc_rendertarget_current || target != -1) {
        PCSetRenderTarget(target);
    }
    d3dBeginScene();
    return 0;
}

extern "C" {
    void DebrisReleaseD3DBuffers(void);
    void NuRndrQueueReleaseBuffers(void);
    void NuRndrQueueCreateBuffers(void);
    void PCResetDevice(void);
    void NuRndrReleaseVertexBuffer(void);
    void NuRndrCreateVertexBuffer(void);
    void NuDlistReleaseVertexBuffer(void);
    void NuDlistCreateVertexBuffer(void);
    void DebrisCreateD3DBuffers(void);
    void NuWaterReleaseForReset(void);
    void NuTexReleaseForReset(void);
    void NuTexRecreateRenderTargets(void);
}

void NuFmvLostDevice(void);
void NuFmvMtlLostDevice(void);
void NuFmvResetDevice(void);
void NuFmvMtlResetDevice(void);

/* Releases the default-pool resources before a device reset (or at shutdown): unbinds the
 * textures and streams, then the effects, the render queue's buffers, the display's
 * surfaces and targets, every module's vertex buffers, the font and the movie player's. */
extern "C" void PCReleaseRenderResources(void) {
    if (!PCDeviceIsAbsent()) {
        d3dSetTexture(0, NULL);
        d3dSetTexture(1, NULL);
        d3dSetTexture(2, NULL);
        d3dSetTexture(3, NULL);
        d3dSetStreamSource(0, NULL, 0, 0);
        d3dSetStreamSource(1, NULL, 0, 0);
        d3dSetStreamSource(2, NULL, 0, 0);
        d3dSetStreamSource(3, NULL, 0, 0);
    }
    PCEffectsOnLostDevice();
    FUN_00562200();
    FUN_004db270();
    FUN_00581250();
    NuRndrQueueReleaseBuffers();
    if (pc_display.back_buffer != NULL) {
        pc_display.back_buffer->Release();
        pc_display.back_buffer = NULL;
    }
    if (pc_display.depth_surface != NULL) {
        pc_display.depth_surface->Release();
        pc_display.depth_surface = NULL;
    }
    if (pc_display.unknown_200 != NULL) {
        pc_display.unknown_200->Release();
        pc_display.unknown_200 = NULL;
    }
    if (pc_display.unknown_1fc != NULL) {
        pc_display.unknown_1fc->Release();
        pc_display.unknown_1fc = NULL;
    }
    pc_display.ReleaseDefaultTargets();
    PCReleaseOffscreenTargets();
    NuRndrReleaseVertexBuffer();
    NuDlistReleaseVertexBuffer();
    NuEmptyFolded();
    DebrisReleaseD3DBuffers();
    NuWaterReleaseForReset();
    NuTexReleaseForReset();
    if (pc_display.font != NULL) {
        pc_display.font->Release();
        pc_display.font = NULL;
    }
    NuFmvLostDevice();
    NuFmvMtlLostDevice();
}

/* Makes everything PCReleaseRenderResources released again, after the reset. */
extern "C" void PCRecreateRenderResources(void) {
    pc_display.DetectFeatureSupport();
    PCInvalidateRenderTarget();
    pc_display.CreateDefaultTargets();
    FUN_00581260();
    NuRndrQueueCreateBuffers();
    PCEffectsOnResetDevice();
    pc_display.ReleaseDefaultPoolResources();
    PCCreateOffscreenTargets();
    NuRndrCreateVertexBuffer();
    NuDlistCreateVertexBuffer();
    DebrisCreateD3DBuffers();
    NuEmptyFolded();
    FUN_004db260();
    FUN_005621f0();
    NuTexRecreateRenderTargets();
    d3dxCreateFont(14, 0, 0, 0, FALSE, 0, 0, 0, 0, "Arial", (void **)&pc_display.font);
    PCResetDevice();
    NuFmvResetDevice();
    NuFmvMtlResetDevice();
}

/* Switches the display to a mode: full screen at the refresh rate, or a window. */
extern "C" void PCSetVideoMode(int width, int height, int refresh, int windowed) {
    if (windowed == 0) {
        pc_display.SetRequestedMode(width, height, refresh);
        pc_display.SetRequestedWindowed(0);
    } else {
        pc_display.SetRequestedWindowed(1);
        pc_display.SetRequestedMode(width, height, 0);
    }
    pc_display.CreateOrResetDevice();
}

extern "C" int PCGetRefreshRates(int width, int height, int *rates) {
    return pc_display.GetRefreshRates(width, height, rates);
}

extern "C" int PCDisplayGetField188(void) {
    return pc_display.GetField188();
}

extern "C" void PCCopyBackBuffer(IDirect3DSurface9 *surface) {
    d3dStretchRect(pc_display.GetBackBuffer(), NULL, surface, NULL, D3DTEXF_NONE);
}

/* Releases a COM object, if there is one. */
extern "C" int PCReleaseComObject(IUnknown *object) {
    if (object != NULL) {
        object->Release();
        object = NULL;
    }
    return 0;
}

/* Creates a texture: a managed one with its mip levels, or a one-level render target. */
extern "C" void NudxTx_CreateTexture(int format, int width, int height, int levels, int rendertarget, void **texture) {
    if (rendertarget == 0) {
        d3dCreateTexture(width, height, levels, 0, format, D3DPOOL_MANAGED, texture);
    } else {
        d3dCreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT, texture);
    }
}

NUVEC pc_stored_vec;

extern "C" NUVEC PCStoreVec3(float x, float y, float z) {
    pc_stored_vec.x = x;
    pc_stored_vec.y = y;
    pc_stored_vec.z = z;
    return pc_stored_vec;
}

int pc_rendertarget_index;

extern "C" int PCSetRenderTarget(int target) {
    NUSYSTEX *systex;
    IDirect3DSurface9 *surface;
    D3DVIEWPORT9 viewport;
    D3DSURFACE_DESC desc;
    int ind;
    ind = target - 1;
    if (ind == pc_rendertarget_index) {
        /* (already current) */
    } else {
        pc_rendertarget_index = ind;
    }
    if (ind == 0) {
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
        d3dSetDepthStencilSurface(pc_display.depth_surface);
        pc_display.GetBackBuffer()->GetDesc(&desc);
        nurndr_pixel_width = desc.Width;
        nurndr_pixel_height = desc.Height;
        nurndr_pixel_width = pc_display.pp.BackBufferWidth;
        nurndr_pixel_height = pc_display.pp.BackBufferHeight;
    } else {
        surface = NULL;
        systex = NuTexGetSysTex(ind + 1);
        ((IDirect3DTexture9 *)systex->d3dtexture)->GetSurfaceLevel(0, &surface);
        d3dSetRenderTarget(0, surface);
        d3dSetDepthStencilSurface(NULL);
        desc = *NudxTx_GetTextureDesc(systex->d3dtexture, 0);
        nurndr_pixel_width = desc.Width;
        nurndr_pixel_height = desc.Height;
        if (surface != NULL) {
            surface->Release();
            surface = NULL;
        }
    }
    viewport.Height = nurndr_pixel_height;
    viewport.Width = nurndr_pixel_width;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    viewport.X = 0;
    viewport.Y = 0;
    d3dSetViewport(&viewport);
    NuVpSetSize(nurndr_pixel_width * 16.0f, nurndr_pixel_height * 16.0f);
    NuVpUpdate();
    PS2_VCNTR_X = nurndr_pixel_width / 2;
    PS2_VCNTR_Y = nurndr_pixel_height / 2;
    return 0;
}

/* Puts the device's render, sampler and texture stage states back to the game's defaults. */
extern "C" void PCResetDevice(void) {
    int i;
    PCFrameLock();
    d3dSetRenderState(D3DRS_LIGHTING, FALSE);
    d3dSetRenderState(7 /* D3DRS_ZENABLE */, TRUE);
    d3dSetRenderState(14 /* D3DRS_ZWRITEENABLE */, TRUE);
    d3dSetRenderState(15 /* D3DRS_ALPHATESTENABLE */, FALSE);
    d3dSetRenderState(D3DRS_SRCBLEND, 2 /* D3DBLEND_ONE */);
    d3dSetRenderState(D3DRS_DESTBLEND, 1 /* D3DBLEND_ZERO */);
    d3dSetRenderState(24 /* D3DRS_ALPHAREF */, 0);
    d3dSetRenderState(25 /* D3DRS_ALPHAFUNC */, 8 /* D3DCMP_ALWAYS */);
    d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, FALSE);
    for (i = 0; i < 8; i++) {
        d3dSetSamplerState(i, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(i, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(i, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    }
    d3dSetTexture(0, NULL);
    d3dSetTexture(1, NULL);
    d3dSetRenderState(22 /* D3DRS_CULLMODE */, D3DCULL_NONE);
    d3dSetTextureStageState(1, 1 /* D3DTSS_COLOROP */, 1 /* D3DTOP_DISABLE */);
    d3dSetTextureStageState(1, 4 /* D3DTSS_ALPHAOP */, 1 /* D3DTOP_DISABLE */);
    PCFrameUnlock();
}

/* Meant to pick the value nearest a target (75, for refresh rates); as written it keeps
 * any value within 10000 of the one before. */
extern "C" int PCPickClosestValue(int unused, int *values, int count) {
    int target;
    int bestdiff;
    int i;
    int closest;
    target = 75;
    closest = 0;
    bestdiff = 10000;
    for (i = 0; i < count; i++) {
        if (abs(values[i] - closest) < bestdiff) {
            closest = values[i];
        }
    }
    return closest;
}

/* Chains the particle sets' DMA tags: each points at the next, the last ends the chain. */
extern "C" void LinkDmaParticalSets(int **table, int count) {
    int *tag;
    int i;
    tag = table[count - 1];
    *tag = (*tag & 0x8fffffff) + 0x60000000;
    for (i = count - 2; i >= 0; i--) {
        tag = table[i];
        *tag = (*tag & 0x8fffffff) + 0x20000000;
        tag[1] = (int)table[i + 1];
    }
}

extern int pc_extra_targets_enabled;
extern "C" void PCSetVertexDeclaration(int type);
extern "C" void DebrisReleaseD3DBuffers(void);
extern "C" void PCReleaseRenderResources(void);
extern "C" void NuRndrQueueReleaseBuffers(void);
extern "C" int pc_render_flags;
extern IDirect3DSurface9 *pc_target_quarter_surface;
int pc_copy_back_buffer_pending;
int pc_unknown_3518780;
int pc_feature_3513dec;
int pc_feature_3513e0c;

struct PC_SCREEN_VERTEX {
    NUVEC pos;
    float rhw;
    unsigned int colour;
    float u;
    float v;
};

/* Draws the render texture over the screen (half-texel offset, clamped, linear) into the
 * back buffer; while the device is being created, only resets the state. */
extern "C" void PCDrawFullscreenQuad(void) {
    PC_SCREEN_VERTEX quad[4];

    if (pc_display.IsCreated()) {
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        d3dSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    } else {
        d3dSetRenderTarget(0, pc_display.back_buffer);
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dBeginScene();
        quad[0].pos = PCStoreVec3(0.0f, 0.0f, 0.5f);
        quad[0].rhw = 1.0f;
        quad[0].colour = 0xffffffff;
        quad[0].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 0.0f;
        quad[0].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 0.0f;
        quad[1].pos = PCStoreVec3((float)pc_display.pp.BackBufferWidth, 0.0f, 0.5f);
        quad[1].rhw = 1.0f;
        quad[1].colour = 0xffffffff;
        quad[1].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 1.0f;
        quad[1].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 0.0f;
        quad[2].pos = PCStoreVec3((float)pc_display.pp.BackBufferWidth, (float)pc_display.pp.BackBufferHeight, 0.5f);
        quad[2].rhw = 1.0f;
        quad[2].colour = 0xffffffff;
        quad[2].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 1.0f;
        quad[2].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 1.0f;
        quad[3].pos = PCStoreVec3(0.0f, (float)pc_display.pp.BackBufferHeight, 0.5f);
        quad[3].rhw = 1.0f;
        quad[3].colour = 0xffffffff;
        quad[3].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 0.0f;
        quad[3].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 1.0f;
        d3dSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        d3dSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        d3dSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        d3dSetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        d3dSetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        PCSetVertexDeclaration(0x13);
        d3dSetTexture(0, (IDirect3DBaseTexture9 *)pc_display.GetRenderTexture());
        d3dSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        d3dSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        d3dSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d3dSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(PC_SCREEN_VERTEX));
        d3dEndScene();
    }
}

/* Ends the frame (NuRndrClear calls it): the back buffer copy if one was asked for, the
 * full-screen pass, Present, back to the back buffer; counts the frame, clears the polled
 * pads and sets up the next frame's target. */
extern "C" int PCPresentFrame(void) {
    if (pc_copy_back_buffer_pending) {
        PCCopyBackBuffer(pc_target_quarter_surface);
    }
    pc_copy_back_buffer_pending = 0;
    PCDrawFullscreenQuad();
    d3dPresent(NULL, NULL, NULL, NULL);
    d3dSetRenderTarget(0, pc_display.GetBackBuffer());
    pc_unknown_3518780 = 0;
    pc_render_flags++;
    PcInput_ClearPolled();
    if (pc_extra_targets_enabled) {
        if (pc_feature_3513dec && pc_feature_3513e0c) {
            PCRestoreBackBufferTarget(1);
        } else {
            PCRestoreBackBufferTarget(0);
        }
    } else {
        PCRestoreBackBufferTarget(0);
    }
    return 0;
}

/* Sets up the display adapter and frame timer, the keyboard and mouse, the render queue
 * buffers and the warning box; the frame critical section unless the device is
 * multithreaded. */
extern "C" void PCInitPlatform(HWND hwnd, HINSTANCE instance) {
    if (!pc_display.multithreaded) {
        pc_frame_section = NuThreadCreateCriticalSection();
    }
    pc_display.InitializeAdapter();
    pc_display.ResetFrameTimer();
    nu_keyboard_owner.Setup(hwnd, instance);
    PCInvalidateRenderTarget();
    FUN_005dc2c0();
    FUN_00581260();
    NuRndrQueueCreateBuffers();
    PCNativeWarningDebugState.Initialize();
}

/* Releases the effects, the textures, the render queue buffers and the debris buffers. */
extern "C" void PCShutdownRender(void) {
    PCReleaseEffectPool();
    FUN_00555ed0();
    NuTexClose();
    FUN_00581250();
    NuRndrQueueReleaseBuffers();
    DebrisReleaseD3DBuffers();
}
