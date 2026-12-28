// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nu3d/d3dx9_api.h"
extern "C" {
#include "nu2api/nu3d/numtl.h"
}

extern "C" {
    void PCReleaseStencilBuffers(void);
    void FUN_005b42b0(void);
    int pc_shadow_map_supported;
    void FUN_005b42a0(int after);
    void FUN_005b42c0(void);
    void FUN_005b42d0(void);
    void PCStencilBuffers(int flag);
    int NuRndIsShadowReceiveRenderGobj(void);
    extern NUMTL *nurndr_forced_mtl;
    extern NUMTL **nurndr_forced_mtl_table;
    void FUN_0055fe40(void);
    int FUN_0055f310(void);
    HRESULT __stdcall D3DXCreateEffectPool(void **ppPool);
}

void FUN_005b5ae0(unsigned int flags, int set);

extern int pc_extra_targets_supported;
extern int pc_feature_3513e1c;
extern int pc_feature_3513dd0;
extern int pc_hw_feature_1;
extern int pc_hw_feature_4;
extern unsigned char pc_extra_flag;
extern int g_unk0369d590;
extern int g_unk0369d5b0;
extern D3DXMATRIX g_unk036ae478;

extern const unsigned char g_unk005f5028[4704]; /* slot 0x11 */
extern const unsigned char g_unk005f6288[4708]; /* slot 0x13 */
extern const unsigned char g_unk005f74f0[2356]; /* slot 0x04 */
extern const unsigned char g_unk005f7e28[2356]; /* slot 0x0e */
extern const unsigned char g_unk005f8760[4704]; /* slot 0x0f */
extern const unsigned char g_unk005f99c0[2292]; /* slot 0x01 */
extern const unsigned char g_unk005fa2b8[2040]; /* slot 0x0c */
extern const unsigned char g_unk005faab0[2040]; /* slot 0x0a */
extern const unsigned char g_unk005fb2a8[2292]; /* slot 0x02 */
extern const unsigned char g_unk005fbba0[2520]; /* slot 0x09 */
extern const unsigned char g_unk005fc578[2040]; /* slot 0x06 */
extern const unsigned char g_unk005fcd70[2040]; /* slot 0x05 */
extern const unsigned char g_unk005fd568[3748]; /* slot 0x04 */
extern const unsigned char g_unk005fe410[2316]; /* slot 0x0b */
extern const unsigned char g_unk005fed20[2536]; /* slot 0x0d */
extern const unsigned char g_unk005ff708[3804]; /* slot 0x56 */
extern const unsigned char g_unk006005e8[2680]; /* slot 0x57 */
extern const unsigned char g_unk00601060[1736]; /* slot 0x5b */
extern const unsigned char g_unk00601728[2916]; /* slot 0x16 */
extern const unsigned char g_unk00602290[8868]; /* slot 0x15 */
extern const unsigned char g_unk00604538[2804]; /* slot 0x17 */
extern const unsigned char g_unk00605030[3608]; /* slot 0x52 */
extern const unsigned char g_unk00605e48[6968]; /* slot 0x53 */
extern const unsigned char g_unk00607980[6536]; /* slot 0x54 */

/* Printed a message in a debug build. */
static void FUN_0059edc0(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_005a20a0(const char *format, ...) {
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
extern "C" IDirect3DSurface9 *pc_target_full_surface = NULL;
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

/* Creates the offscreen targets, and loads the textures that the effects use. */
int PCCreateOffscreenTargets(void) {
    if (pc_extra_targets_supported) {
        PCCreateExtraTargets();
    }
    if (pc_feature_3513e1c) {
        FUN_005b42a0(0);
    }
    if (pc_shadow_map_supported) {
        d3dCreateTexture(pc_display.pp.BackBufferWidth, pc_display.pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET,
                         pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&pc_target_full_texture);
        pc_target_full_texture->GetSurfaceLevel(0, &pc_target_full_surface);
    }
    if (pc_shadow_map_supported) {
        PCReleaseShadowMap();
        PCCreateShadowMap();
    }
    PCStencilBuffers(0);
    if (pc_feature_3513e1c) {
        FUN_005b42a0(1);
    }
    d3dCreateTexture(pc_display.pp.BackBufferWidth / 4, pc_display.pp.BackBufferHeight / 4, 1, D3DUSAGE_RENDERTARGET,
                     pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&pc_target_quarter_texture);
    pc_target_quarter_texture->GetSurfaceLevel(0, &pc_target_quarter_surface);
    d3dCreateTexture(pc_display.pp.BackBufferWidth / 4, pc_display.pp.BackBufferHeight / 4, 1, D3DUSAGE_RENDERTARGET,
                     pc_display.pp.BackBufferFormat, D3DPOOL_DEFAULT, (void **)&pc_target_half_texture);
    pc_target_half_texture->GetSurfaceLevel(0, &pc_target_half_surface);
    d3dCreateVertexBuffer(24000, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, (void **)&pc_offscreen_vb);
    if (pc_extra_targets_supported) {
        PCCreateExtraTargetChain();
    }
    PCStencilBuffers(1);
    d3dCreateCubeTextureFromFile("PC\\CM_TMP.dds", (void **)&pc_offscreen_768);
    d3dCreateTextureFromFile("PC\\shadow_atten_map.dds", (void **)&pc_shadow_atten_texture);
    d3dCreateTextureFromFile("PC\\debrisglass.dds", (void **)&pc_debris_glass_texture);
    d3dCreateTextureFromFile("PC\\white.bmp", (void **)&pc_white_texture);
    return 1;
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

/* Tells every effect (but one) the device was lost. */
void PCEffectsOnLostDevice(void) {
    int i;

    for (i = 0; i < 92; i++) {
        if (i != 90) {
            pc_effects[i].OnLostDevice();
        }
    }
}

/* Tells every effect (but one) the device was reset. */
void PCEffectsOnResetDevice(void) {
    int i;

    for (i = 0; i < 92; i++) {
        if (i != 90) {
            pc_effects[i].OnResetDevice();
        }
    }
}

/* Turns the flag on or off in every effect that was made with it, and makes their shaders again. */
void FUN_0059f2e0(unsigned int flag, int enable) {
    PCEFFECTINFO *original;
    unsigned int bits;
    PCEFFECTINFO *cur;
    int i;
    PCEFFECTINFO changed;

    for (i = 0; i < 92; i++) {
        original = pc_effects[i].FUN_005af370(0);
        cur = pc_effects[i].FUN_005af370(1);
        bits = original->flags & flag;
        if (bits) {
            pc_effects[i].FUN_005af3a0();
            changed = *cur;
            if (enable) {
                changed.flags |= bits;
            } else {
                changed.flags &= 0x7fffffff - bits;
            }
            pc_effects[i].FUN_005ac0a0(i, pc_effect_pool, &changed);
        }
    }
}

/* The effects (slot = type), from compiled data or from what shader to generate. Which of them there are depends on the
 * shader model. Then the offscreen targets. */
int PCCreateEffects(void) {
    D3DXCreateEffectPool((void **)&pc_effect_pool);
    PCEFFECTINFO faceon = {"faceon", 0x2};
    PCEFFECTINFO simple = {"simple", 0x32};
    PCEFFECTINFO simple_vertex_lit_type = {"simple vertex lit", 0x33};
    PCEFFECTINFO tex_spec_lit = {"tex spec lit", 0x1003};
    PCEFFECTINFO tex_spec_unlit = {"tex spec unlit", 0x1002};
    PCEFFECTINFO envmap_lit = {"envmap lit", 0x43};
    PCEFFECTINFO envmap_layer_lit_desc = {"envmap layer lit", 0x10001};
    PCEFFECTINFO skin_lit = {"skin lit", 0x123};
    PCEFFECTINFO blend_lit = {"blend lit", 0x203};
    PCEFFECTINFO bump_lit = {"bump lit", 0x83};
    PCEFFECTINFO bump_lit_tc_shader = {"bump lit tc", 0x40083};
    PCEFFECTINFO bump_unlit = {"bump unlit", 0x82};
    PCEFFECTINFO bump_unlit_tc = {"bump unlit tc", 0x40082};
    PCEFFECTINFO bumpLit2Fx = {"bump lit", 0x80083};
    PCEFFECTINFO bumpLitTc2Desc = {"bump lit tc", 0xc0083};
    PCEFFECTINFO bumpUnlit2Fx = {"bump unlit", 0x80082};
    PCEFFECTINFO infoBumpUnlitTc2Info = {"bump unlit tc", 0xc0082};
    PCEFFECTINFO skin_envmap_lit = {"skin envmap lit", 0x143};
    PCEFFECTINFO fxSkinTextSpecFx = {"skin text spec", 0x1103};
    PCEFFECTINFO shadow_lit = {"shadow lit", 0x401};
    PCEFFECTINFO shadow_unlit = {"shadow unlit", 0x400};
    PCEFFECTINFO skin_bumpmap_lit_info = {"skin bumpmap lit", 0x183};
    PCEFFECTINFO skin_bumpmap_lit_tc_params = {"skin bumpmap lit tc", 0x40183};
    PCEFFECTINFO infoBlendBumpmapLitFx = {"blend bumpmap lit", 0x283};
    PCEFFECTINFO fxBlendBumpmapLitTcEffect = {"blend bumpmap lit tc", 0x40283};
    PCEFFECTINFO fxSkinBumpmapLit2Info = {"skin bumpmap lit", 0x80183};
    PCEFFECTINFO skin_bumpmap_lit_tc_2_desc = {"skin bumpmap lit tc", 0xc0183};
    PCEFFECTINFO blendBumpmapLit2Info = {"blend bumpmap lit", 0x80283};
    PCEFFECTINFO blendBumpmapLitTc2Type = {"blend bumpmap lit tc", 0xc0283};
    PCEFFECTINFO glass = {"glass", 0x4000};
    PCEFFECTINFO wateruv = {"water uv", 0x8000};
    PCEFFECTINFO wateruvrefract = {"water uv refract", 0xc000};
    PCEFFECTINFO wateruvspecular = {"water uv specular", 0xd000};
    PCEFFECTINFO legolit = {"lego lit", 0x2802};
    PCEFFECTINFO legounlit = {"lego unlit", 0x802};
    PCEFFECTINFO lego_blend = {"lego blend", 0x2a02};
    PCEFFECTINFO lego_skin = {"lego skin", 0x2902};
    PCEFFECTINFO lego_bump_info = {"lego bump", 0x882};
    PCEFFECTINFO lego_bumplit = {"lego bumplit", 0x2882};
    PCEFFECTINFO lego_skinbump = {"lego skinbump", 0x2982};
    PCEFFECTINFO lego_blendbump = {"lego blendbump", 0x2a80};
    PCEFFECTINFO legoSkinTexSpecEffect = {"lego skin tex spec", 0x3902};
    PCEFFECTINFO legoBlendTexSpecEffect = {"lego blend tex spec", 0x3a02};
    PCEFFECTINFO legoTexSpecLitInfo = {"lego tex spec lit", 0x3802};
    PCEFFECTINFO legotexspecunlit = {"lego tex spec unlit", 0x1802};
    PCEFFECTINFO tc1_hdr = {"tc1 hdr", 0xb};
    PCEFFECTINFO fxEmbmEffect = {"embm", 0x20002};
    PCEFFECTINFO embmtc = {"embm tc", 0x60002};
    PCEFFECTINFO skin_embm = {"skin embm", 0x20102};
    PCEFFECTINFO skinEmbmTc = {"skin embm tc", 0x60102};
    PCEFFECTINFO shaderEmbmBinormalInfo = {"embm binormal", 0xa0002};
    PCEFFECTINFO shaderEmbmTcBinormal = {"embm tc binormal", 0xe0002};
    PCEFFECTINFO skinEmbmBinormalEffect = {"skin embm binormal", 0xa0102};
    PCEFFECTINFO skinembmtcbinormal = {"skin embm tc binormal", 0xe0102};
    PCEFFECTINFO shaderWaterRefractEmbmShader = {"water refract embm", 0x2c000};
    PCEFFECTINFO waterRefractEmbmTcDesc = {"water refract embm tc", 0x6c000};
    PCEFFECTINFO embm_lit = {"embm lit", 0x20003};
    PCEFFECTINFO embmLitTcInfo = {"embm lit tc", 0x60003};
    PCEFFECTINFO skin_embm_lit = {"skin embm lit", 0x20103};
    PCEFFECTINFO skinEmbmLitTcShader = {"skin embm lit tc", 0x60103};
    PCEFFECTINFO infoEmbmLitBinormalShader = {"embm lit binormal", 0xa0003};
    PCEFFECTINFO embmLitTcBinormal = {"embm lit tc binormal", 0xe0003};
    PCEFFECTINFO skin_embm_lit_binormal = {"skin embm lit binormal", 0xa0103};
    PCEFFECTINFO skin_embm_lit_tc_binormal_shader = {"skin embm lit tc binormal", 0xe0103};

    if (shader_model == 0) {
        pc_effects[0x13].Create(g_unk005f6288, sizeof(g_unk005f6288), 0x13, pc_effect_pool, NULL);
        pc_effects[0x04].Create(g_unk005f74f0, sizeof(g_unk005f74f0), 0x04, pc_effect_pool, NULL);
        pc_effects[0x0e].Create(g_unk005f7e28, sizeof(g_unk005f7e28), 0x0e, pc_effect_pool, NULL);
        pc_effects[0x0f].Create(g_unk005f8760, sizeof(g_unk005f8760), 0x0f, pc_effect_pool, NULL);
        pc_effects[0x01].Create(g_unk005f99c0, sizeof(g_unk005f99c0), 0x01, pc_effect_pool, NULL);
        pc_effects[0x0c].Create(g_unk005fa2b8, sizeof(g_unk005fa2b8), 0x0c, pc_effect_pool, NULL);
        pc_effects[0x0a].Create(g_unk005faab0, sizeof(g_unk005faab0), 0x0a, pc_effect_pool, NULL);
        pc_effects[0x02].Create(g_unk005fb2a8, sizeof(g_unk005fb2a8), 0x02, pc_effect_pool, NULL);
        pc_effects[0x09].Create(g_unk005fbba0, sizeof(g_unk005fbba0), 0x09, pc_effect_pool, NULL);
        pc_effects[0x06].Create(g_unk005fc578, sizeof(g_unk005fc578), 0x06, pc_effect_pool, NULL);
        pc_effects[0x05].Create(g_unk005fcd70, sizeof(g_unk005fcd70), 0x05, pc_effect_pool, NULL);
        pc_effects[0x11].Create(g_unk005f5028, sizeof(g_unk005f5028), 0x11, pc_effect_pool, NULL);
    }
    if (shader_model >= 1) {
        pc_effects[0x0d].Create(g_unk005fed20, sizeof(g_unk005fed20), 0x0d, pc_effect_pool, NULL);
        pc_effects[0x04].Create(g_unk005fd568, sizeof(g_unk005fd568), 0x04, pc_effect_pool, NULL);
        pc_effects[0x0b].Create(g_unk005fe410, sizeof(g_unk005fe410), 0x0b, pc_effect_pool, NULL);
        pc_effects[0x56].Create(g_unk005ff708, sizeof(g_unk005ff708), 0x56, pc_effect_pool, NULL);
        pc_effects[0x57].Create(g_unk006005e8, sizeof(g_unk006005e8), 0x57, pc_effect_pool, NULL);
        pc_effects[0x5b].Create(g_unk00601060, sizeof(g_unk00601060), 0x5b, pc_effect_pool, NULL);
        pc_effects[0x0e].Create(NULL, 0, 0x0e, pc_effect_pool, &faceon);
        pc_effects[0x01].Create(NULL, 0, 0x01, pc_effect_pool, &envmap_lit);
        pc_effects[0x58].Create(NULL, 0, 0x58, pc_effect_pool, &envmap_layer_lit_desc);
        pc_effects[0x10].Create(NULL, 0, 0x10, pc_effect_pool, &skin_envmap_lit);
        pc_effects[0x02].Create(NULL, 0, 0x02, pc_effect_pool, &tex_spec_lit);
        pc_effects[0x03].Create(NULL, 0, 0x03, pc_effect_pool, &tex_spec_unlit);
        pc_effects[0x05].Create(NULL, 0, 0x05, pc_effect_pool, &wateruvrefract);
        pc_effects[0x06].Create(NULL, 0, 0x06, pc_effect_pool, &wateruv);
        pc_effects[0x07].Create(NULL, 0, 0x07, pc_effect_pool, &wateruvspecular);
        pc_effects[0x08].Create(NULL, 0, 0x08, pc_effect_pool, &wateruvrefract);
        pc_effects[0x09].Create(NULL, 0, 0x09, pc_effect_pool, &simple_vertex_lit_type);
        pc_effects[0x0a].Create(NULL, 0, 0x0a, pc_effect_pool, &simple);
        pc_effects[0x0c].Create(NULL, 0, 0x0c, pc_effect_pool, &glass);
        pc_effects[0x0f].Create(NULL, 0, 0x0f, pc_effect_pool, &skin_lit);
        pc_effects[0x13].Create(NULL, 0, 0x13, pc_effect_pool, &blend_lit);
        pc_effects[0x11].Create(NULL, 0, 0x11, pc_effect_pool, &fxSkinTextSpecFx);
    }
    if (shader_model >= 2) {
        pc_effects[0x15].Create(g_unk00602290, sizeof(g_unk00602290), 0x15, pc_effect_pool, NULL);
        pc_effects[0x16].Create(g_unk00601728, sizeof(g_unk00601728), 0x16, pc_effect_pool, NULL);
        pc_effects[0x17].Create(g_unk00604538, sizeof(g_unk00604538), 0x17, pc_effect_pool, NULL);
        pc_effects[0x2b].Create(NULL, 0, 0x2b, pc_effect_pool, &legounlit);
        pc_effects[0x2a].Create(NULL, 0, 0x2a, pc_effect_pool, &legolit);
        pc_effects[0x1c].Create(NULL, 0, 0x1c, pc_effect_pool, &bump_lit);
        pc_effects[0x1e].Create(NULL, 0, 0x1e, pc_effect_pool, &bump_unlit);
        pc_effects[0x20].Create(NULL, 0, 0x20, pc_effect_pool, &bump_lit_tc_shader);
        pc_effects[0x22].Create(NULL, 0, 0x22, pc_effect_pool, &bump_unlit_tc);
        pc_effects[0x1d].Create(NULL, 0, 0x1d, pc_effect_pool, &bumpLit2Fx);
        pc_effects[0x1f].Create(NULL, 0, 0x1f, pc_effect_pool, &bumpUnlit2Fx);
        pc_effects[0x21].Create(NULL, 0, 0x21, pc_effect_pool, &bumpLitTc2Desc);
        pc_effects[0x23].Create(NULL, 0, 0x23, pc_effect_pool, &infoBumpUnlitTc2Info);
        pc_effects[0x27].Create(NULL, 0, 0x27, pc_effect_pool, &lego_bump_info);
        pc_effects[0x26].Create(NULL, 0, 0x26, pc_effect_pool, &lego_bumplit);
        pc_effects[0x32].Create(NULL, 0, 0x32, pc_effect_pool, &skin_bumpmap_lit_info);
        pc_effects[0x33].Create(NULL, 0, 0x33, pc_effect_pool, &fxSkinBumpmapLit2Info);
        pc_effects[0x34].Create(NULL, 0, 0x34, pc_effect_pool, &skin_bumpmap_lit_tc_params);
        pc_effects[0x35].Create(NULL, 0, 0x35, pc_effect_pool, &skin_bumpmap_lit_tc_2_desc);
        pc_effects[0x36].Create(NULL, 0, 0x36, pc_effect_pool, &lego_skin);
        pc_effects[0x37].Create(NULL, 0, 0x37, pc_effect_pool, &lego_skinbump);
        pc_effects[0x39].Create(NULL, 0, 0x39, pc_effect_pool, &infoBlendBumpmapLitFx);
        pc_effects[0x3a].Create(NULL, 0, 0x3a, pc_effect_pool, &blendBumpmapLit2Info);
        pc_effects[0x3b].Create(NULL, 0, 0x3b, pc_effect_pool, &fxBlendBumpmapLitTcEffect);
        pc_effects[0x3c].Create(NULL, 0, 0x3c, pc_effect_pool, &blendBumpmapLitTc2Type);
        pc_effects[0x3d].Create(NULL, 0, 0x3d, pc_effect_pool, &lego_blend);
        pc_effects[0x3e].Create(NULL, 0, 0x3e, pc_effect_pool, &lego_blendbump);
        pc_effects[0x18].Create(NULL, 0, 0x18, pc_effect_pool, &shadow_unlit);
        pc_effects[0x19].Create(NULL, 0, 0x19, pc_effect_pool, &shadow_lit);
        pc_effects[0x38].Create(NULL, 0, 0x38, pc_effect_pool, &legoSkinTexSpecEffect);
        pc_effects[0x3f].Create(NULL, 0, 0x3f, pc_effect_pool, &legoBlendTexSpecEffect);
        pc_effects[0x2e].Create(NULL, 0, 0x2e, pc_effect_pool, &legoTexSpecLitInfo);
        pc_effects[0x2f].Create(NULL, 0, 0x2f, pc_effect_pool, &legotexspecunlit);
        pc_effects[0x40].Create(NULL, 0, 0x40, pc_effect_pool, &fxEmbmEffect);
        pc_effects[0x44].Create(NULL, 0, 0x44, pc_effect_pool, &skin_embm);
        pc_effects[0x42].Create(NULL, 0, 0x42, pc_effect_pool, &embmtc);
        pc_effects[0x46].Create(NULL, 0, 0x46, pc_effect_pool, &skinEmbmTc);
        pc_effects[0x41].Create(NULL, 0, 0x41, pc_effect_pool, &shaderEmbmBinormalInfo);
        pc_effects[0x45].Create(NULL, 0, 0x45, pc_effect_pool, &skinEmbmBinormalEffect);
        pc_effects[0x43].Create(NULL, 0, 0x43, pc_effect_pool, &shaderEmbmTcBinormal);
        pc_effects[0x47].Create(NULL, 0, 0x47, pc_effect_pool, &skinembmtcbinormal);
        pc_effects[0x50].Create(NULL, 0, 0x50, pc_effect_pool, &shaderWaterRefractEmbmShader);
        pc_effects[0x51].Create(NULL, 0, 0x51, pc_effect_pool, &waterRefractEmbmTcDesc);
        pc_effects[0x48].Create(NULL, 0, 0x48, pc_effect_pool, &embm_lit);
        pc_effects[0x4c].Create(NULL, 0, 0x4c, pc_effect_pool, &skin_embm_lit);
        pc_effects[0x4a].Create(NULL, 0, 0x4a, pc_effect_pool, &embmLitTcInfo);
        pc_effects[0x4e].Create(NULL, 0, 0x4e, pc_effect_pool, &skinEmbmLitTcShader);
        pc_effects[0x49].Create(NULL, 0, 0x49, pc_effect_pool, &infoEmbmLitBinormalShader);
        pc_effects[0x4d].Create(NULL, 0, 0x4d, pc_effect_pool, &skin_embm_lit_binormal);
        pc_effects[0x4b].Create(NULL, 0, 0x4b, pc_effect_pool, &embmLitTcBinormal);
        pc_effects[0x4f].Create(NULL, 0, 0x4f, pc_effect_pool, &skin_embm_lit_tc_binormal_shader);
    }
    if (shader_model >= 4) {
        pc_effects[0x30].Create(NULL, 0, 0x30, pc_effect_pool, &tc1_hdr);
        pc_effects[0x52].Create(g_unk00605030, sizeof(g_unk00605030), 0x52, pc_effect_pool, NULL);
        pc_effects[0x53].Create(g_unk00605e48, sizeof(g_unk00605e48), 0x53, pc_effect_pool, NULL);
    }
    switch (shader_model) {
        case 0:
            break;
        case 1:
            pc_effects[0x54].Create(g_unk00607980, sizeof(g_unk00607980), 0x54, pc_effect_pool, NULL);
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
        default:
            FUN_0059edc0("Shaders do not exist for this GPU");
            break;
    }
    FUN_005b5ae0(4, 1);
    D3DXMatrixIdentity(&g_unk036ae478);
    FUN_0055fe40();
    PCCreateOffscreenTargets();
    FUN_005b42c0();
    return 1;
}

/* Ends the item's effect. */
int PCEffectEnd(NURNDRITEM *item, void *arg, void *unused) {
    if (item->effect) {
        return pc_effects[item->effect].End(item, arg);
    }
    return 2;
}

/* Begins the item's effect. */
int PCEffectBegin(NURNDRITEM *item, void *arg, void *unused) {
    if (item->effect) {
        return pc_effects[item->effect].Begin(item, arg);
    }
    return 2;
}

extern "C" void FUN_005a1630(void) {
    FUN_005b42d0();
}

int FUN_005a1640(void) {
    return 0;
}

/* Picks the effect slot for an item from its material's effect, its vertices and how it is lit. */
int PCSelectEffect(NURNDRITEM *item) {
    unsigned char morphed;
    NUMTL *mtl;
    unsigned char skinning;
    unsigned char islit;

    if (item->type == 4) {
        return 14;
    }
    if (nurndr_forced_mtl) {
        mtl = nurndr_forced_mtl;
    } else if (nurndr_forced_mtl_table && item->unknown_20->mtl->special_id) {
        if (nurndr_forced_mtl_table[item->unknown_20->mtl->special_id]) {
            mtl = nurndr_forced_mtl_table[item->unknown_20->mtl->special_id];
        } else {
            mtl = item->unknown_20->mtl;
        }
    } else if (item->unknown_20) {
        mtl = item->unknown_20->mtl;
    } else {
        mtl = item->unknown_24->mtl;
    }
    if (mtl->fxid == 0xe3) {
        return 0x57;
    }
    skinning = 0;
    morphed = 0;
    islit = 0;
    if (item->unknown_20) {
        if (item->unknown_20->unknown_30[1] || item->unknown_20->vtxtype == NUVT_SK3TC1) {
            skinning = 1;
        }
        if (item->unknown_20->vbset && item->unknown_28) {
            morphed = 1;
        }
        if (item->unknown_20->mtl->attrib.lighting != 2) {
            islit = 1;
        }
    }
    if (pc_hw_feature_4 && mtl->fxid == 0x91) {
        if (skinning) {
            if (morphed) {
                return 0x3d;
            }
            return 0x36;
        }
        if (islit) {
            return 0x2a;
        }
        return 0x2b;
    }
    if (pc_hw_feature_1) {
        int tangent_type = item->unknown_20->tangent_type;
        unsigned char bumped = (tangent_type == 0x400 || tangent_type == 0x480 || tangent_type == 0xc00 || tangent_type == 0xc80) ? 1 : 0;

        if (bumped && mtl->fxid == 0x87) {
            if (pc_hw_feature_4 && item->unknown_20->mtl->power != 0.0f) {
                if (skinning) {
                    if (morphed) {
                        return 0x3e;
                    }
                    return 0x37;
                }
                if (islit) {
                    return 0x26;
                }
                return 0x27;
            }
            if (skinning) {
                if (tangent_type == 0x400) {
                    if (morphed) {
                        return 0x39;
                    }
                    return 0x32;
                }
                if (tangent_type == 0x480) {
                    if (morphed) {
                        return 0x3b;
                    }
                    return 0x34;
                }
                if (tangent_type == 0xc00) {
                    if (morphed) {
                        return 0x3a;
                    }
                    return 0x33;
                }
                if (morphed) {
                    return 0x3c;
                }
                return 0x35;
            }
            if (tangent_type == 0x400) {
                if (islit) {
                    return 0x1c;
                }
                return 0x1e;
            }
            if (tangent_type == 0x480) {
                if (islit) {
                    return 0x20;
                }
                return 0x22;
            }
            if (tangent_type == 0xc00) {
                if (islit) {
                    return 0x1d;
                }
                return 0x1f;
            }
            if (islit) {
                return 0x21;
            }
            return 0x23;
        }
        if (bumped) {
            if (mtl->fxid == 0x98 || mtl->fxid == 0x9c) {
                if (mtl->fxid == 0x9c && pc_feature_3513dd0) {
                    return 0x53;
                }
                if (tangent_type == 0x400) {
                    return 0x50;
                }
                if (tangent_type == 0x480) {
                    return 0x51;
                }
            }
            if (mtl->fxid == 0x95) {
                if (tangent_type == 0x400) {
                    if (skinning) {
                        if (morphed) {
                            return 0;
                        }
                        if (islit) {
                            return 0x4c;
                        }
                        return 0x44;
                    }
                    if (islit) {
                        return 0x48;
                    }
                    return 0x40;
                }
                if (tangent_type == 0x480) {
                    if (skinning) {
                        if (morphed) {
                            return 0;
                        }
                        if (islit) {
                            return 0x4e;
                        }
                        return 0x46;
                    }
                    if (islit) {
                        return 0x4a;
                    }
                    return 0x42;
                }
                if (tangent_type == 0xc00) {
                    if (skinning) {
                        if (morphed) {
                            return 0;
                        }
                        if (islit) {
                            return 0x4d;
                        }
                        return 0x45;
                    }
                    if (islit) {
                        return 0x49;
                    }
                    return 0x41;
                }
                if (skinning) {
                    if (morphed) {
                        return 0;
                    }
                    if (islit) {
                        return 0x4f;
                    }
                    return 0x47;
                }
                if (islit) {
                    return 0x4b;
                }
                return 0x43;
            }
        }
    }
    if (mtl->fxid == 0x94 && rendertarget_cache_enabled) {
        return 0x55;
    }
    if (mtl->fxid == 0x93 && pc_shadow_map_enabled && g_unk0369d590 && g_unk0369d5b0) {
        if (!FUN_0055f310()) {
            return 0x1a;
        }
        return 0x1b;
    }
    switch (mtl->fxid) {
        case 0x83:
            if (skinning) {
                if (morphed) {
                    return 0x3d;
                }
                return 0x10;
            }
            return 1;
        case 0x82:
            return 12;
        case 0x81:
            if (FALSE) {
                if (skinning) {
                    if (morphed) {
                        return 0x3f;
                    }
                    return 0x38;
                }
                if (islit) {
                    return 0x2e;
                }
                return 0x2f;
            }
            if (skinning) {
                if (morphed) {
                    return 0x11;
                }
                return 0x11;
            }
            if (islit) {
                return 2;
            }
            return 3;
        case 0x9b:
            if (pc_feature_3513dd0) {
                return 0x52;
            }
            return 5;
        case 0x85:
            if (mtl->next) {
                FUN_005a20a0("NUMTL_FX_WATER_SPECULAR water case not handled");
            }
            return 7;
        case 0x84:
            if (mtl->next) {
                FUN_005a20a0("NUMTL_FX_WATER_REFRACTION water case not handled");
            }
            return 8;
        case 0x9c:
            return 0x54;
        case 0x86:
        case 0x98:
            return 5;
        case 0x8e:
            if (mtl->next) {
                FUN_005a20a0("NUMTL_FX_WATER_UV_MAPPED_ONLY water case not handled");
            }
            return 6;
        case 0x9f:
            return 0x59;
    }
    if (skinning) {
        if (morphed) {
            return 0x13;
        }
        return 15;
    }
    if (item->unknown_20->mtl->attrib.alpha == 6) {
        if (item->unknown_20->vtxtype == NUVT_TC1) {
            return 11;
        }
        FUN_005a20a0("Shadowed alpha scale is only supported on NUVT_TC1");
    }
    if (item->unknown_20->mtl->attrib.lighting != 2) {
        if (item->unknown_20->vtxtype == NUVT_TC1) {
            return 9;
        }
        FUN_005a20a0("Dynamic Lighting is only supported on NUVT_TC1");
    }
    switch (item->unknown_20->vtxtype) {
        case NUVT_TC1:
            if (pc_extra_flag) {
                return 0x30;
            }
            if (!FUN_0055f310() || !NuRndIsShadowReceiveRenderGobj()) {
                return 10;
            }
            return 0x18;
        case NUVT_TC2:
            FUN_0059edc0("Vertex Type <NUVT_TC2> not supported");
        case NUVT_SK3TC1:
            FUN_0059edc0("Vertex Type <NUVT_SK3TC1> not supported");
        case NUVT_SK3TC2:
            FUN_0059edc0("Vertex Type <NUVT_SK3TC2> not supported");
        case NUVT_TLTC1:
            FUN_0059edc0("Vertex Type <NUVT_TLTC1> not supported");
        case NUVT_LC1:
            FUN_0059edc0("Vertex Type <NUVT_LC1> not supported");
        case NUVT_PS:
            FUN_0059edc0("Vertex Type <NUVT_PS> not supported");
        case NUVT_OFFSET:
            FUN_0059edc0("Vertex Type <NUVT_OFFSET> not supported");
        case NUVT_BLENDOFFSETS:
            FUN_0059edc0("Vertex Type <NUVT_BLENDOFFSETS> not supported");
        case NUVT_DEBRIS:
            FUN_0059edc0("Vertex Type <NUVT_DEBRIS> not supported");
    }
    FUN_005a20a0("Failed to find appropriate effect. Object(s) may not render properly or not render at all");
    return 0;
}
