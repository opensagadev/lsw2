// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nu3d/d3dx9_api.h"

extern "C" {
#include "nu2api/numath/nuvec.h"
    void PCSetVertexDeclaration(int type);
    NUVEC PCStoreVec3(float x, float y, float z);
}

/* What a flash's time is multiplied by, and its size. */
static const double g_unk0060eb78 = 3.0;
static const float g_unk0060eb80 = 200.0f;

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

/* Chooses the tone mapping: 1, or 2 for anything else, and whether it's off. */
int FUN_005b2c00(int mode, int disable) {
    if (mode == 1 || mode == 2) {
        pc_extra_mode = mode;
    } else {
        pc_extra_mode = 2;
    }
    pc_extra_disable = disable;
    return 0;
}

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

struct PCTARGETVERTEX {
    NUVEC pos;
    float rhw;
    unsigned int colour;
    float u;
    float v;
};

/* The middle grey of the tone mapping. */
float g_unk0065f324 = 1.0f;
unsigned char g_unk0065f328 = 1;
float g_unk036f54c0;

/* Where a down-sampling pass reads its 16 texels. */
D3DXVECTOR2 g_unk036f55a8[16];

/* Draws one pass over the whole target: 0 plain, else a technique of the brightness or tone mapping. */
void FUN_005b2fb0(int pass, float width, float height) {
    UINT n;
    UINT i;
    PCTARGETVERTEX corner[4];
    int unused4; /* never used: the original's frame has room for it */
    ID3DXEffect *shader;

    corner[0].pos = PCStoreVec3(-0.5f, -0.5f, 0.5f);
    corner[0].rhw = 1.0f;
    corner[0].colour = 0xffffffff;
    corner[0].u = 0.0f;
    corner[0].v = 0.0f;
    corner[1].pos = PCStoreVec3(width - 0.5f, -0.5f, 0.5f);
    corner[1].rhw = 1.0f;
    corner[1].colour = 0xffffffff;
    corner[1].u = 1.0f;
    corner[1].v = 0.0f;
    corner[2].pos = PCStoreVec3(width - 0.5f, height - 0.5f, 0.5f);
    corner[2].rhw = 1.0f;
    corner[2].colour = 0xffffffff;
    corner[2].u = 1.0f;
    corner[2].v = 1.0f;
    corner[3].pos = PCStoreVec3(-0.5f, height - 0.5f, 0.5f);
    corner[3].rhw = 1.0f;
    corner[3].colour = 0xffffffff;
    corner[3].u = 0.0f;
    corner[3].v = 1.0f;
    d3dSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    d3dSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    d3dSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    d3dSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    d3dSetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    d3dSetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    PCSetVertexDeclaration(0x13);
    d3dSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    d3dSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    d3dSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    d3dSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    d3dSetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    d3dSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    d3dSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    d3dSetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    d3dSetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    d3dSetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    shader = pc_effects[49].FUN_00547bf0();
    switch (pass) {
        case 0:
            d3dBeginScene();
            d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
            d3dEndScene();
            break;
        case 1:
            d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dSetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dBeginScene();
            shader->SetTechnique("SampleAvgLum");
            shader->SetValue("g_avSampleOffsets", g_unk036f55a8, sizeof(g_unk036f55a8));
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 2:
            d3dBeginScene();
            shader->SetTechnique("ToneMap");
            shader->SetFloat("g_fMiddleGray", g_unk0065f324);
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 3:
            d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dSetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dBeginScene();
            shader->SetTechnique("ResampleAvgLum");
            shader->SetValue("g_avSampleOffsets", g_unk036f55a8, sizeof(g_unk036f55a8));
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 4:
            d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dSetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dBeginScene();
            shader->SetTechnique("ResampleAvgLumExp");
            shader->SetValue("g_avSampleOffsets", g_unk036f55a8, sizeof(g_unk036f55a8));
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 5:
            d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dSetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            d3dSetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            d3dBeginScene();
            shader->SetTechnique("CalculateAdaptedLum");
            shader->SetFloat("g_fElapsedTime", g_unk036f54c0);
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 6:
            d3dBeginScene();
            shader->SetTechnique("InitialiseAdaptedLum");
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 7:
            d3dBeginScene();
            shader->SetTechnique("ToneMap2");
            shader->SetFloat("g_fMiddleGray", g_unk0065f324);
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 8:
            d3dBeginScene();
            g_unk0065f324 = 0.0f;
            shader->SetTechnique("ToneMap3");
            shader->SetFloat("g_fMiddleGray", g_unk0065f324);
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
        case 9:
            d3dBeginScene();
            shader->SetTechnique("DiffImage");
            shader->Begin(&n, 1);
            for (i = 0; i < n; i++) {
                shader->BeginPass(i);
                d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, corner, sizeof(PCTARGETVERTEX));
                shader->EndPass();
            }
            shader->End();
            d3dEndScene();
            break;
    }
}

/* Scales a texture down into a target, each texel from 16. */
void FUN_005b3a80(IDirect3DTexture9 *src, IDirect3DTexture9 *dst, IDirect3DSurface9 *surface, int pass) {
    int k;
    int row;
    float ustep;
    float dv;
    int n;
    D3DSURFACE_DESC desc;

    if (pc_extra_mode == 1) {
        pass = 3;
    }
    src->GetLevelDesc(0, &desc);
    ustep = 1.0f / desc.Width;
    dv = 1.0f / desc.Height;
    n = 0;
    for (row = 0; row < 4; row++) {
        for (k = 0; k < 4; k++) {
            g_unk036f55a8[n].x = (k - 1.5f) * ustep;
            g_unk036f55a8[n].y = (row - 1.5f) * dv;
            n++;
        }
    }
    d3dSetRenderTarget(0, surface);
    d3dSetTexture(0, (IDirect3DBaseTexture9 *)src);
    surface->GetDesc(&desc);
    FUN_005b2fb0(pass, (float)desc.Width, (float)desc.Height);
}

/* Brings the scene's brightness down to one texel, through the chain. */
void FUN_005b3bb0(void) {
    char name[256] = "c:\\lumX.bmp";
    int i;

    FUN_005b3a80(pc_extra_texture, pc_chain_textures[0], pc_chain_surfaces[0], 1);
    for (i = 1; i < pc_chain_count - 1; i++) {
        FUN_005b3a80(pc_chain_textures[i - 1], pc_chain_textures[i], pc_chain_surfaces[i], 3);
        name[6] = i + '0';
    }
    FUN_005b3a80(pc_chain_textures[i - 1], pc_chain_textures[i], pc_chain_surfaces[i], 4);
}

/* The strength of a flash's three parts when that much of it is over. */
void FUN_005b3cb0(float time, float *a, float *b, float *c) {
    if (time > 1.0f) {
        time = 1.0f;
    }
    *a = 1.0 - time * g_unk0060eb78;
    if (*a < 0.0f) {
        *a = 0.0f;
    }
    *b = 1.0 - time * g_unk0060eb78;
    if (*b < 0.0f) {
        *b = 0.0f;
    }
    *c = 1.0 - time;
}

float g_unk036f55a4;
unsigned char g_unk036f55a0;
NUVEC g_unk036f54f4;
NUVEC g_unk036f5590;
float g_unk036f558c;

/* Starts a flash of light at a place. */
void FUN_005b3d40(NUVEC *pos, float time) {
    g_unk036f55a4 = 0.0f;
    g_unk036f55a0 = 1;
    g_unk036f54f4 = *pos;
    g_unk036f54c0 = time;
}

/* Runs the flash on. */
void FUN_005b3d80(void) {
    float c;
    float s1;
    float b;

    if (pc_extra_mode != 2) {
        return;
    }
    if (!g_unk036f55a0) {
        return;
    }
    FUN_005b3cb0(g_unk036f55a4, &s1, &b, &c);
    g_unk0065f324 = 1.0f - 0.6f * c;
    g_unk036f55a4 += g_unk036f54c0 * 0.55f;
    g_unk036f5590 = g_unk036f54f4;
    g_unk036f558c = g_unk0060eb80 * s1;
    if (g_unk036f55a4 >= 1.0f) {
        g_unk036f55a0 = 0;
    }
}

void FUN_005b3ee0(void) {
}

int g_unk036f5580;

/* Tone maps the scene from the extra target to the back buffer, by a brightness that follows the scene's. */
int FUN_005b3ef0(int unused) {
    int unused_2; /* never used: the original's frame has room for it */

    if (!rendertarget_cache_enabled) {
        return 0;
    }
    if (pc_extra_mode == 1) {
        g_unk0065f324 = 0.25f;
    }
    FUN_005b3bb0();
    if (!pc_small_flag) {
        pc_small_flag = 1;
        d3dSetRenderTarget(0, pc_small_surfaces[g_unk036f5580]);
        d3dSetTexture(0, (IDirect3DBaseTexture9 *)pc_chain_textures[pc_chain_count - 1]);
        d3dSetTexture(1, (IDirect3DBaseTexture9 *)pc_chain_textures[pc_chain_count - 1]);
        FUN_005b2fb0(5, 1.0f, 1.0f);
        d3dSetRenderTarget(0, pc_small_surfaces[g_unk036f5580 == 0]);
        FUN_005b2fb0(5, 1.0f, 1.0f);
    }
    d3dSetRenderTarget(0, pc_small_surfaces[g_unk036f5580]);
    d3dSetTexture(0, (IDirect3DBaseTexture9 *)pc_small_textures[g_unk036f5580 == 0]);
    d3dSetTexture(1, (IDirect3DBaseTexture9 *)pc_chain_textures[pc_chain_count - 1]);
    FUN_005b2fb0(5, 1.0f, 1.0f);
    rendertarget_cache_enabled = 0;
    d3dSetRenderTarget(0, pc_display.GetBackBuffer());
    rendertarget_cache_enabled = 1;
    if (pc_extra_mode == 1) {
        d3dSetTexture(0, (IDirect3DBaseTexture9 *)pc_extra_texture);
        d3dSetTexture(1, (IDirect3DBaseTexture9 *)pc_small_textures[g_unk036f5580]);
        FUN_005b2fb0(8, (float)pc_display.pp.BackBufferWidth, (float)pc_display.pp.BackBufferHeight);
    } else {
        d3dSetTexture(0, (IDirect3DBaseTexture9 *)pc_extra_texture);
        d3dSetTexture(1, (IDirect3DBaseTexture9 *)pc_chain_textures[pc_chain_count - 1]);
        FUN_005b2fb0(7, (float)pc_display.pp.BackBufferWidth, (float)pc_display.pp.BackBufferHeight);
    }
    d3dSetRenderTarget(0, pc_display.GetBackBuffer());
    g_unk036f5580 = g_unk036f5580 == 0;
    FUN_005b3d80();
    return 0;
}

/* Ends the drawing into the extra target: tone maps it, and goes back to the back buffer. */
void FUN_005b4150(float time) {
    FUN_005b3ef0(0);
    rendertarget_cache_active = 0;
    d3dSetRenderTarget(0, pc_display.back_buffer);
    g_unk036f54c0 = time;
}

/* Draws the scene's bright parts into a target. */
void FUN_005b4180(ID3DXEffect *effect, IDirect3DSurface9 *surface) {
    UINT n;
    UINT i;

    if (!rendertarget_cache_enabled) {
        return;
    }
    effect->SetTechnique("bloom_s2_0_downsample");
    effect->SetTechnique("BrightFilter");
    effect->SetTexture("BlurMeTexture", pc_display.GetRenderTexture());
    d3dSetRenderTarget(0, surface);
    d3dClear(0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    d3dBeginScene();
    effect->Begin(&n, 1);
    for (i = 0; i < n; i++) {
        effect->BeginPass(i);
        d3dDrawPrimitive(D3DPT_TRIANGLEFAN, 0, 2);
        effect->EndPass();
    }
    effect->End();
    d3dEndScene();
    effect->SetTechnique("bloom_s2_0_downsample");
}

/* Steps with nothing to do. */
extern "C" void FUN_005b42a0(int after) {
}

extern "C" void FUN_005b42b0(void) {
}

extern "C" void FUN_005b42c0(void) {
}

extern "C" void FUN_005b42d0(void) {
}
