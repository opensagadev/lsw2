// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"
extern "C" {
#include "nu2api/nu3d/numtl.h"
}

extern "C" {
    void PCReleaseStencilBuffers(void);
    void FUN_005b42b0(void);
    int pc_shadow_map_supported;
}

/* Printed a message in a debug build. */
static void FUN_0059edc0(const char *format, ...) {
}

int pc_shadow_map_enabled;
IDirect3DSurface9 *shadow_surface;
IUnknown *shadow_unknown_314;
IUnknown *shadow_unknown_318;
IDirect3DTexture9 *shadow_texture;
IUnknown *shadow_unknown_7a8;
IUnknown *shadow_unknown_7ac;
IDirect3DTexture9 *pc_offscreen_768;
IDirect3DTexture9 *pc_shadow_atten_texture;
IDirect3DTexture9 *pc_white_texture;
IDirect3DTexture9 *pc_debris_glass_texture;
IDirect3DTexture9 *pc_target_full_texture;
IDirect3DSurface9 *pc_target_full_surface;
IDirect3DTexture9 *pc_target_quarter_texture;
IDirect3DSurface9 *pc_target_quarter_surface;
IDirect3DTexture9 *pc_target_half_texture;

extern "C" {
    IDirect3DSurface9 *pc_target_half_surface;
}

IDirect3DVertexBuffer9 *pc_offscreen_vb;
IUnknown *pc_effect_pool;

/* Creates the shadow map render texture (back buffer sized) and its surface. */
void PCCreateShadowMap(void) {
    d3dCreateTexture(pc_display.pp.BackBufferWidth, pc_display.pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET,
                     pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&shadow_texture);
    if (shadow_texture != NULL) {
        shadow_texture->GetSurfaceLevel(0, &shadow_surface);
    }
}

/* Sets (or clears) the second render target to the shadow surface. */
void PCSetShadowTarget(unsigned char shadow, unsigned char force) {
    if (NuRndrFxItemsDisabled()) {
        FUN_0059edc0("shadow map casting on reflective geoms");
    } else if (force) {
        d3dSetRenderTarget(1, shadow_surface);
    } else if (shadow) {
        if (pc_shadow_map_enabled) {
            d3dSetRenderTarget(1, shadow_surface);
        } else {
            d3dSetRenderTarget(1, NULL);
        }
    } else {
        d3dSetRenderTarget(1, NULL);
    }
}

/* Releases the shadow map targets. */
void PCReleaseShadowMap(void) {
    PCSetShadowTarget(0, 0);
    if (shadow_surface != NULL) {
        shadow_surface->Release();
        shadow_surface = NULL;
    }
    if (shadow_unknown_314 != NULL) {
        shadow_unknown_314->Release();
        shadow_unknown_314 = NULL;
    }
    if (shadow_unknown_318 != NULL) {
        shadow_unknown_318->Release();
        shadow_unknown_318 = NULL;
    }
    if (shadow_texture != NULL) {
        shadow_texture->Release();
        shadow_texture = NULL;
    }
    if (shadow_unknown_7a8 != NULL) {
        shadow_unknown_7a8->Release();
        shadow_unknown_7a8 = NULL;
    }
    if (shadow_unknown_7ac != NULL) {
        shadow_unknown_7ac->Release();
        shadow_unknown_7ac = NULL;
    }
}

/* Releases the offscreen targets and textures. */
int PCReleaseOffscreenTargets(void) {
    if (pc_target_full_surface != NULL) {
        pc_target_full_surface->Release();
        pc_target_full_surface = NULL;
    }
    if (pc_target_full_texture != NULL) {
        pc_target_full_texture->Release();
        pc_target_full_texture = NULL;
    }
    if (pc_debris_glass_texture != NULL) {
        pc_debris_glass_texture->Release();
        pc_debris_glass_texture = NULL;
    }
    if (pc_offscreen_vb != NULL) {
        pc_offscreen_vb->Release();
        pc_offscreen_vb = NULL;
    }
    if (pc_offscreen_768 != NULL) {
        pc_offscreen_768->Release();
        pc_offscreen_768 = NULL;
    }
    if (pc_shadow_atten_texture != NULL) {
        pc_shadow_atten_texture->Release();
        pc_shadow_atten_texture = NULL;
    }
    if (pc_white_texture != NULL) {
        pc_white_texture->Release();
        pc_white_texture = NULL;
    }
    if (pc_target_quarter_surface != NULL) {
        pc_target_quarter_surface->Release();
        pc_target_quarter_surface = NULL;
    }
    if (pc_target_quarter_texture != NULL) {
        pc_target_quarter_texture->Release();
        pc_target_quarter_texture = NULL;
    }
    if (pc_target_half_surface != NULL) {
        pc_target_half_surface->Release();
        pc_target_half_surface = NULL;
    }
    if (pc_target_half_texture != NULL) {
        pc_target_half_texture->Release();
        pc_target_half_texture = NULL;
    }
    if (pc_shadow_map_supported) {
        PCReleaseShadowMap();
    }
    PCReleaseExtraTargets();
    FUN_005b42b0();
    PCReleaseStencilBuffers();
    return 1;
}

/* Releases the effect pool. */
int PCReleaseEffectPool(void) {
    if (pc_effect_pool != NULL) {
        pc_effect_pool->Release();
        pc_effect_pool = NULL;
    }
    return 1;
}
