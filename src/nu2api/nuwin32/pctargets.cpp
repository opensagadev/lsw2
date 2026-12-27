// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"

IDirect3DTexture9 *pc_extra_texture;
IDirect3DTexture9 *pc_small_textures[4];
IDirect3DTexture9 *pc_chain_textures[8];
IDirect3DSurface9 *pc_chain_surfaces[8];
IDirect3DSurface9 *pc_small_surfaces[4];
IDirect3DSurface9 *pc_readback_surface;
IDirect3DTexture9 *pc_readback_texture;
int pc_chain_count;
unsigned char pc_small_flag;
int pc_extra_disable;
int pc_extra_mode = -1;

unsigned char pc_extra_flag;

/* Makes the extra render target (half float) and its surface. */
int PCCreateExtraTargets(void) {
    int unused_1; /* never used: the original's frame has two slots */
    int unused_2;

    if (rendertarget_cache_surface != NULL) {
        rendertarget_cache_surface->Release();
        rendertarget_cache_surface = NULL;
    }
    if (pc_extra_texture != NULL) {
        pc_extra_texture->Release();
        pc_extra_texture = NULL;
    }
    d3dCreateTexture(pc_display.pp.BackBufferWidth, pc_display.pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F,
                     D3DPOOL_DEFAULT, (void **)&pc_extra_texture);
    if (pc_extra_texture != NULL) {
        pc_extra_texture->GetSurfaceLevel(0, &rendertarget_cache_surface);
    }
    return 0;
}

/* Makes the chain of 256x256 (and each quarter of the size before) targets, four 1x1
 * targets and a system memory one. */
int PCCreateExtraTargetChain(void) {
    int i;
    int size;
    pc_chain_count = 0;
    size = 256;
    do {
        d3dCreateTexture(size, size, 1, D3DUSAGE_RENDERTARGET, D3DFMT_G16R16F, D3DPOOL_DEFAULT,
                         (void **)&pc_chain_textures[pc_chain_count]);
        pc_chain_textures[pc_chain_count]->GetSurfaceLevel(0, &pc_chain_surfaces[pc_chain_count]);
        pc_chain_count++;
        size >>= 2;
    } while (size >= 1);
    for (i = 0; i < 4; i++) {
        d3dCreateTexture(1, 1, 1, D3DUSAGE_RENDERTARGET, D3DFMT_G16R16F, D3DPOOL_DEFAULT, (void **)&pc_small_textures[i]);
        pc_small_textures[i]->GetSurfaceLevel(0, &pc_small_surfaces[i]);
        pc_small_flag = 0;
    }
    d3dCreateTexture(1, 1, 1, 0, D3DFMT_G16R16F, 2, (void **)&pc_readback_texture);
    pc_readback_texture->GetSurfaceLevel(0, &pc_readback_surface);
    return 0;
}

/* Releases the extra targets. */
int PCReleaseExtraTargets(void) {
    int i;

    if (rendertarget_cache_surface != NULL) {
        rendertarget_cache_surface->Release();
        rendertarget_cache_surface = NULL;
    }
    if (pc_extra_texture != NULL) {
        pc_extra_texture->Release();
        pc_extra_texture = NULL;
    }
    for (i = 0; i < pc_chain_count; i++) {
        if (pc_chain_surfaces[i] != NULL) {
            pc_chain_surfaces[i]->Release();
            pc_chain_surfaces[i] = NULL;
        }
        if (pc_chain_textures[i] != NULL) {
            pc_chain_textures[i]->Release();
            pc_chain_textures[i] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        if (pc_small_surfaces[i] != NULL) {
            pc_small_surfaces[i]->Release();
            pc_small_surfaces[i] = NULL;
        }
        if (pc_small_textures[i] != NULL) {
            pc_small_textures[i]->Release();
            pc_small_textures[i] = NULL;
        }
    }
    if (pc_readback_surface != NULL) {
        pc_readback_surface->Release();
        pc_readback_surface = NULL;
    }
    if (pc_readback_texture != NULL) {
        pc_readback_texture->Release();
        pc_readback_texture = NULL;
    }
    return 0;
}

/* Switches rendering into the extra target on (the scene goes into it) or off (back to the
 * back buffer). */
void PCRestoreBackBufferTarget(unsigned char enable) {
    if (pc_extra_disable) {
        enable = 0;
    }
    if (enable && !rendertarget_cache_enabled) {
        rendertarget_cache_enabled = 1;
        if (pc_extra_mode != 1) {
            pc_extra_flag = 1;
        } else {
            pc_extra_flag = 0;
        }
    } else if (!enable && rendertarget_cache_enabled) {
        rendertarget_cache_active = 0;
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
        rendertarget_cache_active = 1;
        rendertarget_cache_enabled = 0;
        pc_extra_flag = 0;
    }
    rendertarget_cache_active = 1;
}
