// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nu3d/d3dx9_api.h"

extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nutex.h"
    void *FUN_0055f640(int i);
    void *FUN_0055f670(int i);
    void *FUN_0055f6a0(int i);
    void FUN_0056fa10(NUMTL *mtl, NUGEOM *geom, ID3DXEffect *effect);
    extern float g_unk03898cf0;
    extern NUVEC g_unk038985b0;
    extern NUMTX g_unk0388af00;
    extern int numtl_shadowblend[4];
    extern float numtl_shadowblend_params[4];
    int ShaderGenCompile(char *file, const void *info, char *buffer, int size);
    extern char pc_shader_buffer[];
    extern char g_unk036f0488[];
    extern int pc_shader_count;
}

/* Printed a message in a debug build. */
static void FUN_005ac080(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_005ac090(const char *format, ...) {
}

extern IDirect3DSurface9 *shadow_surface;
extern IDirect3DTexture9 *shadow_texture;
extern IDirect3DTexture9 *pc_offscreen_768;
extern IDirect3DTexture9 *pc_shadow_atten_texture;
extern IDirect3DTexture9 *pc_target_full_texture;
extern IDirect3DTexture9 *pc_target_quarter_texture;
extern IDirect3DTexture9 *pc_target_half_texture;
extern D3DMATRIX g_unk036ae478;
extern float g_unk036ec480;

/* A matrix with the constructor of Direct3D's. */
struct PCSKINMATRIX : D3DMATRIX {
    PCSKINMATRIX(void) {
    }
};

extern NUVEC g_unk036f5590;
extern float g_unk036f558c;
extern float g_unk0369d628;
extern float g_unk0065dec8;
extern unsigned char g_unk0065f328;

PCEFFECT::PCEFFECT(void) {
    memset(this, 0, sizeof(PCEFFECT));
}

PCEFFECT::~PCEFFECT(void) {
    if (type != 90 && effect != NULL) {
        effect->Release();
        effect = NULL;
    }
}

/* Sets one of the effect's vector parameters. */
void PCEFFECT::SetVector(int index, const void *vector) {
    if (params[index].handle != NULL) {
        effect->SetVector(params[index].handle, vector);
    }
}

/* Creates the effect (from the compiled data, or a shader generated for the info), finds
 * its parameters by their semantic names and its techniques. */
int PCEFFECT::Create(const void *data, UINT size, int fx_type, void *pool, const PCEFFECTINFO *effect_info) {
    int generated_size;

    if (effect_info) {
        info = *effect_info;
        default_info = *effect_info;
    } else {
        info.flags = 0;
        default_info.flags = 0;
    }
    if (!effect_info && !data) {
        FUN_005ac080("No shader parameters");
    }
    if (!data) {
        generated_size = ShaderGenCompile(NULL, effect_info, pc_shader_buffer, 0x4000);
        if (generated_size > 0x4000) {
            FUN_005ac080("Shader data buffer too small");
        }
        pc_shader_count++;
        d3dxCreateEffect(pc_shader_buffer, generated_size, NULL, NULL, 0, pool, (void **)&effect, NULL);
    } else {
        d3dxCreateEffect(data, size, NULL, NULL, 0, pool, (void **)&effect, NULL);
    }
    type = fx_type;
    if (effect == NULL) {
        FUN_005ac090("Failed to create shader <fxtype><%i>", fx_type);
        return 0;
    }
    effect->GetDesc(description);
    params[PCFX_TEXTUREDIFFUSE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSE");

    params[PCFX_MTXWORLD].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXWORLD");

    params[PCFX_MTXVIEWPROJECTION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXVIEWPROJECTION");

    params[PCFX_AMBIENTCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_AMBIENTCOLOR");

    params[PCFX_DIRLIGHT0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT0");

    params[PCFX_COLORLIGHT0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT0");

    params[PCFX_DIRLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT1");

    params[PCFX_COLORLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT1");

    params[PCFX_DIRLIGHT2].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT2");

    params[PCFX_COLORLIGHT2].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT2");

    params[PCFX_MATERIALCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MATERIALCOLOR");

    params[PCFX_ALPHAANIMUV].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_ALPHAANIMUV");

    params[PCFX_BUMPANIMUV].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_BUMPANIMUV");

    params[PCFX_TEXTUREENVIROMENTCUBE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREENVIROMENTCUBE");

    params[PCFX_TEXTUREENVCUBE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREENVCUBE");

    params[PCFX_TEXTUREBUMP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREBUMP");

    params[PCFX_PLAYERPOSITION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_PLAYERPOSITION");

    params[PCFX_LEGOPARAMETERS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LEGOPARAMETERS");

    params[PCFX_MTXSKINMATRIX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSKINMATRIX");

    params[PCFX_CAMERAPOSITION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_CAMERAPOSITION");

    params[PCFX_MTXSPECULARMATRIX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSPECULARMATRIX");

    params[PCFX_SPECULARSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SPECULARSTRENGTH");

    params[PCFX_TEXTURESPECULAR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURESPECULAR");

    params[PCFX_SPECULARPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SPECULARPOWER");

    params[PCFX_TEXTURE_FLOORBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_FLOORBACKBUFFER");

    params[PCFX_TEXTURE_ENVBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_ENVBACKBUFFER");

    params[PCFX_TEXTURE_GLASSWATERBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_GLASSWATERBACKBUFFER");

    params[PCFX_ENVIROMENTMAPSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_ENVIROMENTMAPSTRENGTH");

    params[PCFX_FRESNELBIAS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELBIAS");

    params[PCFX_FRESNELSCALE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELSCALE");

    params[PCFX_FRESNELPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELPOWER");

    params[PCFX_MTXWATERTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXWATERTABLE");

    params[PCFX_REFRACTSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_REFRACTSTRENGTH");

    params[PCFX_TEXTUREGLASSFALLOFF].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREGLASSFALLOFF");

    params[PCFX_MTXSHADOWMAPTRANSFORM1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSHADOWMAPTRANSFORM1");

    params[PCFX_MTXSHADOWLIGHTWORLD1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSHADOWLIGHTWORLD1");

    params[PCFX_SHADOWMAP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWMAP");

    params[PCFX_SHADOWATTENMAP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWATTENMAP");

    params[PCFX_GLASSSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GLASSSTRENGTH");

    params[PCFX_TEXTURERTY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURERTY");

    params[PCFX_BLOOMINTENSITY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_BLOOMINTENSITY");

    params[PCFX_TEXTUREWATER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREWATER");

    params[PCFX_MTXVIEW].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXVIEW");

    params[PCFX_MTXPROJECTION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXPROJECTION");

    params[PCFX_FLOORLEVELY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FLOORLEVELY");

    params[PCFX_HDRLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_HDRLIGHT1");

    params[PCFX_HDRLIGHTFALLOFF1].handle = effect->GetParameterBySemantic(NULL, "SEMANTRIC_HDRLIGHTFALLOFF1");

    params[PCFX_MTXENVIRONMENT].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXENVIRONMENT");

    params[PCFX_MORPHBLENDFACTOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHBLENDFACTOR");

    params[PCFX_MORPHCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHCOLOR");

    params[PCFX_MORPHINSTANCEWORLDMTX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHINSTANCEWORLDMTX");

    params[PCFX_WATERATTRIBUTES].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WATERATTRIBUTES");

    params[PCFX_TEXTUREDIFFUSEA].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEA");

    params[PCFX_TEXTUREDIFFUSEB].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEB");

    params[PCFX_TEXTUREDIFFUSEC].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEC");

    params[PCFX_TEXTUREDIFFUSED].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSED");

    params[PCFX_SHADOWBLENDFACTORS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWBLENDFACTORS");

    params[PCFX_TEXTUREHEIGHT].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREHEIGHT");

    params[PCFX_TEXTURENORMAL].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURENORMAL");

    params[PCFX_TIME].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TIME");

    params[PCFX_WAVEAMPLITUDE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WAVEAMPLITUDE");

    params[PCFX_WAVEFREQUENCY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WAVEFREQUENCY");

    params[PCFX_LIGHTFALLOFFDISTTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTFALLOFFDISTTABLE");

    params[PCFX_LIGHTFALLOFFSLOPETABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTFALLOFFSLOPETABLE");

    params[PCFX_LIGHTATTENUATIONTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTATTENUATIONTABLE");

    params[PCFX_LIGHTCOLOURTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTCOLOURTABLE");

    params[PCFX_LIGHTPOSITIONTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTPOSITIONTABLE");

    params[PCFX_KDIFFUSE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KDIFFUSE");

    params[PCFX_KOPACITY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KOPACITY");

    params[PCFX_KNORMAL].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KNORMAL");

    params[PCFX_KPARALLAX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KPARALLAX");

    params[PCFX_KSPECULAR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KSPECULAR");

    params[PCFX_KCOSPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KCOSPOWER");

    params[PCFX_AMBIENTCOLOUR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_AMBIENTCOLOUR");

    params[PCFX_GAUSSIAN0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GAUSSIAN0");

    params[PCFX_GAUSSIAN1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GAUSSIAN1");

    params[PCFX_HIPASS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_HIPASS");
    if (!data) {
        technique_b = effect->GetTechniqueByName("TECHNIQUE_BUILTSHADER");
        technique_a = NULL;
        technique_c = NULL;
        technique_d = NULL;
    } else {
        technique_a = effect->GetTechniqueByName("TECHNIQUE_TEXTURE");

        technique_c = effect->GetTechniqueByName("TECHNIQUE_NOTEXTURE");

        technique_d = effect->GetTechniqueByName("TECHNIQUE_SPECIAL0");
        technique_b = NULL;
    }
    return 1;
}

/* Creates the effect again, with the shader generated for other info. */
int PCEFFECT::FUN_005ac0a0(int fx_type, void *pool, const PCEFFECTINFO *effect_info) {
    int generated_size;

    info = *effect_info;
    generated_size = ShaderGenCompile(NULL, effect_info, g_unk036f0488, 0x4000);
    if (generated_size > 0x4000) {
        FUN_005ac080("Shader data buffer too small");
    }
    d3dxCreateEffect(g_unk036f0488, generated_size, NULL, NULL, 0, pool, (void **)&effect, NULL);
    type = fx_type;
    if (effect == NULL) {
        FUN_005ac090("Failed to create shader <fxtype><%i>", fx_type);
        return 0;
    }
    effect->GetDesc(description);
    params[PCFX_TEXTUREDIFFUSE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSE");

    params[PCFX_MTXWORLD].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXWORLD");

    params[PCFX_MTXVIEWPROJECTION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXVIEWPROJECTION");

    params[PCFX_AMBIENTCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_AMBIENTCOLOR");

    params[PCFX_DIRLIGHT0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT0");

    params[PCFX_COLORLIGHT0].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT0");

    params[PCFX_DIRLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT1");

    params[PCFX_COLORLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT1");

    params[PCFX_DIRLIGHT2].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_DIRLIGHT2");

    params[PCFX_COLORLIGHT2].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_COLORLIGHT2");

    params[PCFX_MATERIALCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MATERIALCOLOR");

    params[PCFX_ALPHAANIMUV].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_ALPHAANIMUV");

    params[PCFX_BUMPANIMUV].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_BUMPANIMUV");

    params[PCFX_TEXTUREENVIROMENTCUBE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREENVIROMENTCUBE");

    params[PCFX_TEXTUREENVCUBE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREENVCUBE");

    params[PCFX_TEXTUREBUMP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREBUMP");

    params[PCFX_PLAYERPOSITION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_PLAYERPOSITION");

    params[PCFX_LEGOPARAMETERS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LEGOPARAMETERS");

    params[PCFX_MTXSKINMATRIX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSKINMATRIX");

    params[PCFX_CAMERAPOSITION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_CAMERAPOSITION");

    params[PCFX_MTXSPECULARMATRIX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSPECULARMATRIX");

    params[PCFX_SPECULARSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SPECULARSTRENGTH");

    params[PCFX_TEXTURESPECULAR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURESPECULAR");

    params[PCFX_SPECULARPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SPECULARPOWER");

    params[PCFX_TEXTURE_FLOORBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_FLOORBACKBUFFER");

    params[PCFX_TEXTURE_ENVBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_ENVBACKBUFFER");

    params[PCFX_TEXTURE_GLASSWATERBACKBUFFER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURE_GLASSWATERBACKBUFFER");

    params[PCFX_ENVIROMENTMAPSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_ENVIROMENTMAPSTRENGTH");

    params[PCFX_FRESNELBIAS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELBIAS");

    params[PCFX_FRESNELSCALE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELSCALE");

    params[PCFX_FRESNELPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FRESNELPOWER");

    params[PCFX_MTXWATERTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXWATERTABLE");

    params[PCFX_REFRACTSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_REFRACTSTRENGTH");

    params[PCFX_TEXTUREGLASSFALLOFF].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREGLASSFALLOFF");

    params[PCFX_MTXSHADOWMAPTRANSFORM1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSHADOWMAPTRANSFORM1");

    params[PCFX_MTXSHADOWLIGHTWORLD1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXSHADOWLIGHTWORLD1");

    params[PCFX_SHADOWMAP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWMAP");

    params[PCFX_SHADOWATTENMAP].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWATTENMAP");

    params[PCFX_GLASSSTRENGTH].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_GLASSSTRENGTH");

    params[PCFX_TEXTURERTY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURERTY");

    params[PCFX_BLOOMINTENSITY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_BLOOMINTENSITY");

    params[PCFX_TEXTUREWATER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREWATER");

    params[PCFX_MTXVIEW].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXVIEW");

    params[PCFX_MTXPROJECTION].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXPROJECTION");

    params[PCFX_FLOORLEVELY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_FLOORLEVELY");

    params[PCFX_HDRLIGHT1].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_HDRLIGHT1");

    params[PCFX_HDRLIGHTFALLOFF1].handle = effect->GetParameterBySemantic(NULL, "SEMANTRIC_HDRLIGHTFALLOFF1");

    params[PCFX_MTXENVIRONMENT].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MTXENVIRONMENT");

    params[PCFX_MORPHBLENDFACTOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHBLENDFACTOR");

    params[PCFX_MORPHCOLOR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHCOLOR");

    params[PCFX_MORPHINSTANCEWORLDMTX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_MORPHINSTANCEWORLDMTX");

    params[PCFX_WATERATTRIBUTES].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WATERATTRIBUTES");

    params[PCFX_TEXTUREDIFFUSEA].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEA");

    params[PCFX_TEXTUREDIFFUSEB].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEB");

    params[PCFX_TEXTUREDIFFUSEC].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSEC");

    params[PCFX_TEXTUREDIFFUSED].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREDIFFUSED");

    params[PCFX_SHADOWBLENDFACTORS].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_SHADOWBLENDFACTORS");

    params[PCFX_TEXTUREHEIGHT].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTUREHEIGHT");

    params[PCFX_TEXTURENORMAL].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TEXTURENORMAL");

    params[PCFX_TIME].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_TIME");

    params[PCFX_WAVEAMPLITUDE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WAVEAMPLITUDE");

    params[PCFX_WAVEFREQUENCY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_WAVEFREQUENCY");

    params[PCFX_LIGHTFALLOFFDISTTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTFALLOFFDISTTABLE");

    params[PCFX_LIGHTFALLOFFSLOPETABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTFALLOFFSLOPETABLE");

    params[PCFX_LIGHTATTENUATIONTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTATTENUATIONTABLE");

    params[PCFX_LIGHTCOLOURTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTCOLOURTABLE");

    params[PCFX_LIGHTPOSITIONTABLE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_LIGHTPOSITIONTABLE");

    params[PCFX_KDIFFUSE].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KDIFFUSE");

    params[PCFX_KOPACITY].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KOPACITY");

    params[PCFX_KNORMAL].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KNORMAL");

    params[PCFX_KPARALLAX].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KPARALLAX");

    params[PCFX_KSPECULAR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KSPECULAR");

    params[PCFX_KCOSPOWER].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_KCOSPOWER");

    params[PCFX_AMBIENTCOLOUR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_AMBIENTCOLOUR");

    params[PCFX_INCANDESCENTCOLOUR].handle = effect->GetParameterBySemantic(NULL, "SEMANTIC_INCANDESCENTCOLOUR");
    technique_b = effect->GetTechniqueByName("TECHNIQUE_BUILTSHADER");
    technique_a = NULL;
    technique_c = NULL;
    technique_d = NULL;
    return 1;
}

/* Sets the parameters that the effect has, from the item, its material and that material's layers. */
void PCEFFECT::FUN_005acae0(NURNDRITEM *item) {
    NUMTL *mtl;
    float opacity;
    NUMTL *nextmtl;

    if (params[PCFX_TIME].handle) {
        effect->SetFloat(params[PCFX_TIME].handle, g_unk03898cf0);
    }
    if (params[PCFX_MTXVIEW].handle) {
        effect->SetMatrix(params[PCFX_MTXVIEW].handle, (D3DMATRIX *)&item->unknown_34->view);
    }
    if (params[PCFX_MTXPROJECTION].handle) {
        effect->SetMatrix(params[PCFX_MTXPROJECTION].handle, (D3DMATRIX *)&item->unknown_34->projection);
    }
    if (params[PCFX_PLAYERPOSITION].handle) {
        effect->SetVector(
            params[PCFX_PLAYERPOSITION].handle,
            &D3DXVECTOR4(((NUMTX *)item->unknown_1c)->_30, ((NUMTX *)item->unknown_1c)->_31, ((NUMTX *)item->unknown_1c)->_32, 1.0f));
    }
    if (params[PCFX_CAMERAPOSITION].handle) {
        effect->SetVector(params[PCFX_CAMERAPOSITION].handle, &D3DXVECTOR4(g_unk038985b0.x, g_unk038985b0.y, g_unk038985b0.z, 1.0f));
    }
    if (params[PCFX_TEXTUREENVIROMENTCUBE].handle) {
        effect->SetTexture(params[PCFX_TEXTUREENVIROMENTCUBE].handle, pc_offscreen_768);
    }
    if (params[PCFX_MTXSKINMATRIX].handle) {
        FUN_005aefa0(item);
    }
    if (params[PCFX_MTXSPECULARMATRIX].handle) {
        effect->SetMatrixTranspose(params[PCFX_MTXSPECULARMATRIX].handle, (D3DMATRIX *)&item->unknown_34->specular);
    }
    if (params[PCFX_TEXTURE_GLASSWATERBACKBUFFER].handle) {
        effect->SetTexture(params[PCFX_TEXTURE_GLASSWATERBACKBUFFER].handle, pc_target_half_texture);
    }
    if (params[PCFX_MTXENVIRONMENT].handle) {
        effect->SetMatrixTranspose(params[PCFX_MTXENVIRONMENT].handle, (D3DMATRIX *)&g_unk0388af00);
    }
    if (params[PCFX_MTXSHADOWMAPTRANSFORM1].handle) {
        effect->SetMatrix(params[PCFX_MTXSHADOWMAPTRANSFORM1].handle, (D3DMATRIX *)FUN_0055f640(0));
    }
    if (params[PCFX_MTXSHADOWLIGHTWORLD1].handle) {
        effect->SetMatrixTranspose(params[PCFX_MTXSHADOWLIGHTWORLD1].handle, (D3DMATRIX *)FUN_0055f670(0));
    }
    if (params[PCFX_SHADOWMAP].handle) {
        effect->SetTexture(params[PCFX_SHADOWMAP].handle, FUN_0055f6a0(0));
    }
    if (params[PCFX_SHADOWATTENMAP].handle) {
        effect->SetTexture(params[PCFX_SHADOWATTENMAP].handle, pc_shadow_atten_texture);
    }
    if (params[PCFX_TEXTURERTY].handle) {
        effect->SetTexture(params[PCFX_TEXTURERTY].handle, shadow_texture);
    }
    if (params[PCFX_TEXTURE_FLOORBACKBUFFER].handle) {
        effect->SetTexture(params[PCFX_TEXTURE_FLOORBACKBUFFER].handle, pc_target_full_texture);
    }
    if (params[PCFX_FLOORLEVELY].handle) {
        effect->SetFloat(params[PCFX_FLOORLEVELY].handle, g_unk036ec480);
    }
    if (params[PCFX_MTXWORLD].handle) {
        effect->SetMatrix(params[PCFX_MTXWORLD].handle, (D3DMATRIX *)item->unknown_1c);
    }
    if (params[PCFX_HDRLIGHT1].handle) {
        effect->SetVector(params[PCFX_HDRLIGHT1].handle, &D3DXVECTOR4(g_unk036f5590.x, g_unk036f5590.y, g_unk036f5590.z, 0.0f));
    }
    if (params[PCFX_HDRLIGHTFALLOFF1].handle) {
        effect->SetFloat(params[PCFX_HDRLIGHTFALLOFF1].handle, g_unk036f558c);
    }
    mtl = item->unknown_20->mtl;
    nextmtl = item->unknown_20->mtl->next;
    if (item->unknown_20 && item->unknown_34->mtl) {
        mtl = item->unknown_34->mtl;
        nextmtl = item->unknown_34->mtl->next;
    }
    if (!params[PCFX_TEXTUREHEIGHT].handle &&
        (mtl->attrib.lighting != 2 || item->unknown_20->tangent_type == 0x400 || item->unknown_20->tangent_type == 0x480 ||
         item->unknown_20->tangent_type == 0xc00 || item->unknown_20->tangent_type == 0xc80)) {
        effect->SetVector(params[PCFX_DIRLIGHT0].handle, &D3DXVECTOR4(item->unknown_34->light_dir[0].x, item->unknown_34->light_dir[0].y,
                                                                      item->unknown_34->light_dir[0].z, 1.0f));
        effect->SetVector(params[PCFX_COLORLIGHT0].handle,
                          &D3DXVECTOR4(item->unknown_34->light_col[0].col.r / 2.0f, item->unknown_34->light_col[0].col.g / 2.0f,
                                       item->unknown_34->light_col[0].col.b / 2.0f, item->unknown_34->light_col[0].one));
        effect->SetVector(params[PCFX_DIRLIGHT1].handle, &D3DXVECTOR4(item->unknown_34->light_dir[1].x, item->unknown_34->light_dir[1].y,
                                                                      item->unknown_34->light_dir[1].z, 1.0f));
        effect->SetVector(params[PCFX_COLORLIGHT1].handle,
                          &D3DXVECTOR4(item->unknown_34->light_col[1].col.r / 2.0f, item->unknown_34->light_col[1].col.g / 2.0f,
                                       item->unknown_34->light_col[1].col.b / 2.0f, item->unknown_34->light_col[1].one));
        effect->SetVector(params[PCFX_DIRLIGHT2].handle, &D3DXVECTOR4(item->unknown_34->light_dir[2].x, item->unknown_34->light_dir[2].y,
                                                                      item->unknown_34->light_dir[2].z, 1.0f));
        effect->SetVector(params[PCFX_COLORLIGHT2].handle,
                          &D3DXVECTOR4(item->unknown_34->light_col[2].col.r / 2.0f, item->unknown_34->light_col[2].col.g / 2.0f,
                                       item->unknown_34->light_col[2].col.b / 2.0f, item->unknown_34->light_col[2].one));
        effect->SetVector(params[PCFX_AMBIENTCOLOR].handle,
                          &D3DXVECTOR4(item->unknown_34->ambient.col.r / 2.0f, item->unknown_34->ambient.col.g / 2.0f,
                                       item->unknown_34->ambient.col.b / 2.0f, item->unknown_34->ambient.one));
        if (mtl->tid && mtl->fxid != 0x98) {
            effect->SetVector(params[PCFX_MATERIALCOLOR].handle,
                              &D3DXVECTOR4(mtl->diffuse.r / 2.0f, mtl->diffuse.g / 2.0f, mtl->diffuse.b / 2.0f, 1.0f));
        } else {
            effect->SetVector(params[PCFX_MATERIALCOLOR].handle, &D3DXVECTOR4(mtl->diffuse.r, mtl->diffuse.g, mtl->diffuse.b, 1.0f));
        }
    }
    if (params[PCFX_WAVEAMPLITUDE].handle) {
        effect->SetFloat(params[PCFX_WAVEAMPLITUDE].handle, mtl->unknown_6c * 0.3f);
    }
    if (params[PCFX_WAVEFREQUENCY].handle) {
        effect->SetFloat(params[PCFX_WAVEFREQUENCY].handle, mtl->power * 0.03f);
    }
    if (params[PCFX_LEGOPARAMETERS].handle) {
        effect->SetVector(params[PCFX_LEGOPARAMETERS].handle,
                          &D3DXVECTOR4((float)(g_unk0369d628 * mtl->power + 0.05), g_unk0065dec8 * mtl->power, 0.2f, 0.8f));
    }
    if (params[PCFX_GLASSSTRENGTH].handle) {
        effect->SetFloat(params[PCFX_GLASSSTRENGTH].handle, mtl->power);
    }
    if (params[PCFX_MTXWATERTABLE].handle) {
        FUN_0056fa10(mtl, item->unknown_20, effect);
    }
    if (params[PCFX_BLOOMINTENSITY].handle) {
        if (g_unk0065f328) {
            effect->SetFloat(params[PCFX_BLOOMINTENSITY].handle, mtl->unknown_64f);
        } else {
            effect->SetFloat(params[PCFX_BLOOMINTENSITY].handle, 1.0f - mtl->unknown_64f * 0.1f);
        }
    }
    opacity = 1.0f;
    if (item->unknown_34->alpha >= 0.0f) {
        opacity = item->unknown_34->alpha;
    }
    if (params[PCFX_ALPHAANIMUV].handle) {
        if (params[PCFX_TEXTUREWATER].handle && params[PCFX_TEXTUREENVCUBE].handle && nextmtl) {
            effect->SetVector(params[PCFX_ALPHAANIMUV].handle, &D3DXVECTOR4(nextmtl->uoffset, nextmtl->voffset, 0.0f, opacity));
        } else {
            effect->SetVector(params[PCFX_ALPHAANIMUV].handle, &D3DXVECTOR4(mtl->uoffset, mtl->voffset, 0.0f, opacity));
        }
    }
    if (params[PCFX_TEXTUREDIFFUSEA].handle) {
        effect->SetTexture(params[PCFX_TEXTUREDIFFUSEA].handle, mtl->anim_textures[numtl_shadowblend[0] & 0x7fff]);
    }
    if (params[PCFX_TEXTUREDIFFUSEB].handle) {
        effect->SetTexture(params[PCFX_TEXTUREDIFFUSEB].handle, mtl->anim_textures[numtl_shadowblend[1] & 0x7fff]);
    }
    if (params[PCFX_TEXTUREDIFFUSEC].handle) {
        effect->SetTexture(params[PCFX_TEXTUREDIFFUSEC].handle, mtl->anim_textures[numtl_shadowblend[2] & 0x7fff]);
    }
    if (params[PCFX_TEXTUREDIFFUSED].handle) {
        effect->SetTexture(params[PCFX_TEXTUREDIFFUSED].handle, mtl->anim_textures[numtl_shadowblend[3] & 0x7fff]);
    }
    if (params[PCFX_SHADOWBLENDFACTORS].handle) {
        effect->SetVector(params[PCFX_SHADOWBLENDFACTORS].handle, numtl_shadowblend_params);
    }
    if (params[PCFX_TEXTURESPECULAR].handle) {
        if (nextmtl) {
            effect->SetTexture(params[PCFX_TEXTURESPECULAR].handle, nextmtl->anim_textures[nextmtl->tid & 0x7fff]);
        } else {
            effect->SetTexture(params[PCFX_TEXTURESPECULAR].handle, pc_white_texture);
        }
    }
    if (params[PCFX_TEXTURE_ENVBACKBUFFER].handle) {
        if (nextmtl) {
            if (!(nextmtl->tid & 0x7fff)) {
                effect->SetTexture(params[PCFX_TEXTURE_ENVBACKBUFFER].handle, pc_target_quarter_texture);
            } else {
                effect->SetTexture(params[PCFX_TEXTURE_ENVBACKBUFFER].handle, nextmtl->anim_textures[nextmtl->tid & 0x7fff]);
            }
        } else {
            effect->SetTexture(params[PCFX_TEXTURE_ENVBACKBUFFER].handle, pc_target_quarter_texture);
        }
    }
    if (params[PCFX_TEXTUREWATER].handle) {
        if (nextmtl) {
            if (nextmtl->tid & 0xffff8000) {
                effect->SetTexture(params[PCFX_TEXTUREWATER].handle, nextmtl->anim_textures[nextmtl->tid & 0x7fff]);
            } else {
                effect->SetTexture(params[PCFX_TEXTUREWATER].handle, NuTexGetD3DTexture(nextmtl->tid));
            }
        } else {
            if (mtl->tid & 0xffff8000) {
                effect->SetTexture(params[PCFX_TEXTUREWATER].handle, mtl->anim_textures[mtl->tid & 0x7fff]);
            } else {
                effect->SetTexture(params[PCFX_TEXTUREWATER].handle, NuTexGetD3DTexture(mtl->tid));
            }
        }
    }
    if (params[PCFX_SPECULARSTRENGTH].handle) {
        if (nextmtl) {
            effect->SetFloat(params[PCFX_SPECULARSTRENGTH].handle, nextmtl->diffuse.r * 0.3f);
        } else {
            effect->SetFloat(params[PCFX_SPECULARSTRENGTH].handle, mtl->diffuse.r * 0.3f);
        }
    }
    if (params[PCFX_REFRACTSTRENGTH].handle) {
        if (nextmtl) {
            effect->SetFloat(params[PCFX_REFRACTSTRENGTH].handle, nextmtl->unknown_64f * 0.2f);
        } else {
            effect->SetFloat(params[PCFX_REFRACTSTRENGTH].handle, mtl->unknown_64f * 0.2f);
        }
    }
    if (params[PCFX_ENVIROMENTMAPSTRENGTH].handle) {
        if (nextmtl) {
            effect->SetFloat(params[PCFX_ENVIROMENTMAPSTRENGTH].handle, nextmtl->diffuse.r);
        } else {
            effect->SetFloat(params[PCFX_ENVIROMENTMAPSTRENGTH].handle, mtl->diffuse.r);
        }
    }
    if (params[PCFX_WATERATTRIBUTES].handle) {
        if (nextmtl) {
            effect->SetVector(params[PCFX_WATERATTRIBUTES].handle,
                              &D3DXVECTOR4(nextmtl->power * 0.1f, nextmtl->unknown_64f, nextmtl->unknown_68, nextmtl->unknown_6c));
        } else {
            effect->SetVector(params[PCFX_WATERATTRIBUTES].handle,
                              &D3DXVECTOR4(mtl->power * 0.1f, mtl->unknown_64f, mtl->unknown_68, mtl->unknown_6c));
        }
    }
    if (nextmtl) {
        if (params[PCFX_TEXTUREENVCUBE].handle) {
            NUMTL *envmap = nextmtl;

            while (envmap) {
                if (envmap->fxid == 0x89) {
                    effect->SetTexture(params[PCFX_TEXTUREENVCUBE].handle, envmap->anim_textures[envmap->tid & 0x7fff]);
                    break;
                }
                envmap = envmap->next;
            }
        }
        if (params[PCFX_TEXTUREBUMP].handle) {
            NUMTL *pass2 = nextmtl;

            while (pass2) {
                if (pass2->fxid == 0x87) {
                    effect->SetTexture(params[PCFX_TEXTUREBUMP].handle, pass2->anim_textures[pass2->tid & 0x7fff]);
                    if (params[PCFX_BUMPANIMUV].handle) {
                        effect->SetVector(params[PCFX_BUMPANIMUV].handle, &D3DXVECTOR4(pass2->uoffset, pass2->voffset, 0.0f, opacity));
                    }
                    break;
                }
                pass2 = pass2->next;
            }
        }
        if (params[PCFX_TEXTUREHEIGHT].handle) {
            NUMTL *height = nextmtl;

            while (height) {
                if (height->fxid == 0x99) {
                    effect->SetTexture(params[PCFX_TEXTUREHEIGHT].handle, height->anim_textures[height->tid & 0x7fff]);
                    break;
                }
                height = height->next;
            }
        }
        if (params[PCFX_TEXTURENORMAL].handle) {
            NUMTL *normal = nextmtl;

            while (normal) {
                if (normal->fxid == 0x9a) {
                    effect->SetTexture(params[PCFX_TEXTURENORMAL].handle, normal->anim_textures[normal->tid & 0x7fff]);
                    break;
                }
                normal = normal->next;
            }
        }
    }
}

/* What a card without shaders needs after an effect: the vertices processed by the card again. */
int PCEFFECT::FUN_005adf90(NURNDRITEM *item, void *arg) {
    if (type == 15 || type == 0x13 || type == 9 || type == 1 || type == 0x10 || type == 2 || type == 3) {
        d3dSetSoftwareVertexProcessing(0);
        d3dSetVertexShader(NULL);
    }
    return 1;
}

/* Starts drawing an item with the effect on a card without shaders. */
int PCEFFECT::FUN_005ae000(NURNDRITEM *item, void *arg) {
    effect->SetTechnique(technique_a);
    if (type == 15 || type == 0x13 || type == 9 || type == 1 || type == 0x10 || type == 2 || type == 3) {
        d3dSetSoftwareVertexProcessing(1);
        effect->SetMatrix("mtxWorld", (D3DMATRIX *)item->unknown_1c);
        effect->SetMatrix("mtxViewProjection", (D3DMATRIX *)&item->unknown_34->viewproj);
    } else {
        if (item->effect == 14) {
            effect->SetMatrixTranspose(params[PCFX_MTXWORLD].handle, &g_unk036ae478);
        } else {
            effect->SetMatrixTranspose(params[PCFX_MTXWORLD].handle, (D3DMATRIX *)item->unknown_1c);
        }
        effect->SetMatrixTranspose(params[PCFX_MTXVIEW].handle, (D3DMATRIX *)&item->unknown_34->view);
        effect->SetMatrixTranspose(params[PCFX_MTXPROJECTION].handle, (D3DMATRIX *)&item->unknown_34->projection);
    }
    if (item->unknown_20) {
        if (item->unknown_20->mtl->attrib.lighting != 2 && type != 10) {
            effect->SetVector(
                params[PCFX_DIRLIGHT0].handle,
                &D3DXVECTOR4(item->unknown_34->light_dir[0].x, item->unknown_34->light_dir[0].y, item->unknown_34->light_dir[0].z, 1.0f));
            effect->SetVector(params[PCFX_COLORLIGHT0].handle,
                              &D3DXVECTOR4(item->unknown_34->light_col[0].col.r / 2.0f, item->unknown_34->light_col[0].col.g / 2.0f,
                                           item->unknown_34->light_col[0].col.b / 2.0f, item->unknown_34->light_col[0].one));
            effect->SetVector(
                params[PCFX_DIRLIGHT1].handle,
                &D3DXVECTOR4(item->unknown_34->light_dir[1].x, item->unknown_34->light_dir[1].y, item->unknown_34->light_dir[1].z, 1.0f));
            effect->SetVector(params[PCFX_COLORLIGHT1].handle,
                              &D3DXVECTOR4(item->unknown_34->light_col[1].col.r / 2.0f, item->unknown_34->light_col[1].col.g / 2.0f,
                                           item->unknown_34->light_col[1].col.b / 2.0f, item->unknown_34->light_col[1].one));
            effect->SetVector(
                params[PCFX_DIRLIGHT2].handle,
                &D3DXVECTOR4(item->unknown_34->light_dir[2].x, item->unknown_34->light_dir[2].y, item->unknown_34->light_dir[2].z, 1.0f));
            effect->SetVector(params[PCFX_COLORLIGHT2].handle,
                              &D3DXVECTOR4(item->unknown_34->light_col[2].col.r / 2.0f, item->unknown_34->light_col[2].col.g / 2.0f,
                                           item->unknown_34->light_col[2].col.b / 2.0f, item->unknown_34->light_col[2].one));
            effect->SetVector(params[PCFX_AMBIENTCOLOR].handle,
                              &D3DXVECTOR4(item->unknown_34->ambient.col.r / 2.0f, item->unknown_34->ambient.col.g / 2.0f,
                                           item->unknown_34->ambient.col.b / 2.0f, item->unknown_34->ambient.one));
            if (item->unknown_20->mtl->tid) {
                effect->SetVector(params[PCFX_MATERIALCOLOR].handle,
                                  &D3DXVECTOR4(item->unknown_20->mtl->diffuse.r / 2.0f, item->unknown_20->mtl->diffuse.g / 2.0f,
                                               item->unknown_20->mtl->diffuse.b / 2.0f, 1.0f));
            } else {
                effect->SetVector(params[PCFX_MATERIALCOLOR].handle,
                                  &D3DXVECTOR4(item->unknown_20->mtl->diffuse.r, item->unknown_20->mtl->diffuse.g,
                                               item->unknown_20->mtl->diffuse.b, 1.0f));
            }
        }
        switch (item->unknown_20->vtxtype) {
            case NUVT_TC1:
                if (type == 6 || type == 7 || type == 5 || type == 8) {
                    PCSetVertexDeclaration(6);
                } else if (type == 0x50) {
                    PCSetVertexDeclaration(0x17);
                } else if (type == 0x51) {
                    PCSetVertexDeclaration(0x18);
                } else if (type == 0x52) {
                    PCSetVertexDeclaration(0x19);
                } else if (type == 0x53) {
                    PCSetVertexDeclaration(0x1a);
                } else {
                    PCSetVertexDeclaration(1);
                }
                break;
            case NUVT_SK3TC1:
                FUN_005aefa0(item);
                if (item->unknown_28 && item->unknown_20->vbset) {
                    PCSetVertexDeclaration(0x12);
                } else {
                    PCSetVertexDeclaration(8);
                }
                break;
        }
    }
    if (item->effect == 14) {
        PCSetVertexDeclaration(0x14);
    }
    if (item->unknown_28 && item->unknown_20->vbset) {
        FUN_005af170(item);
    }
    return 1;
}

/* Starts drawing an item with the effect: the cull mode, the technique, the matrices, the textures and the vertices. */
int PCEFFECT::Begin(NURNDRITEM *item, void *arg) {
    int vsize;
    NUMTL *material;
    int tangent_type;
    unsigned char textured;
    HRESULT res;
    unsigned char binormals;
    unsigned char tangents;

    material = NULL;
    if (effect == NULL) {
        return 2;
    }
    if (shader_model == 0) {
        return FUN_005ae000(item, arg);
    }
    if (item->unknown_20) {
        if (item->unknown_34->mtl) {
            material = item->unknown_34->mtl;
        } else {
            material = item->unknown_20->mtl;
        }
    }
    textured = 0;
    if (item->unknown_20) {
        if (material->tid) {
            textured = 1;
        } else if (item->unknown_24) {
            if (item->unknown_24->mtl->tid) {
                textured = 1;
            }
        }
    }
    if (item->unknown_34->unknown_1a8) {
        if (info.flags & 4) {
            PCSetShadowTarget(1, 0);
        }
        if (item->unknown_20) {
            if (material->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else if (material->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        } else {
            if (item->unknown_24->mtl->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else if (item->unknown_24->mtl->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        }
    }
    if (technique_a) {
        effect->SetTechnique(technique_a);
    } else if (technique_b) {
        effect->SetTechnique(technique_b);
    }
    if (params[PCFX_MTXVIEWPROJECTION].handle) {
        effect->SetMatrix(params[PCFX_MTXVIEWPROJECTION].handle, (D3DMATRIX *)&item->unknown_34->viewproj);
    }
    if (item->unknown_24) {
        effect->SetMatrixTranspose(params[PCFX_MTXWORLD].handle, &g_unk036ae478);
        return 1;
    }
    if (type == 12) {
        effect->SetVector(params[PCFX_MATERIALCOLOR].handle,
                          &D3DXVECTOR4(material->diffuse.r, material->diffuse.g, material->diffuse.b, 1.0f));
    } else if (type == 5 || type == 0x50 || type == 0x51) {
        effect->SetVector(params[PCFX_MATERIALCOLOR].handle,
                          &D3DXVECTOR4(material->diffuse.r, material->diffuse.g, material->diffuse.b, 1.0f));
    }
    if (params[PCFX_TEXTUREDIFFUSE].handle && item->effect != 0x16) {
        if (textured) {
            if (material->tid & 0xffff8000) {
                res = effect->SetTexture(params[PCFX_TEXTUREDIFFUSE].handle, material->anim_textures[material->tid & 0x7fff]);
            } else {
                res = effect->SetTexture(params[PCFX_TEXTUREDIFFUSE].handle, NuTexGetD3DTexture(material->tid));
            }
        } else {
            effect->SetTexture(params[PCFX_TEXTUREDIFFUSE].handle, pc_white_texture);
        }
    }
    FUN_005acae0(item);
    if (item->unknown_28 && item->unknown_20->vbset && type != 0x56) {
        FUN_005af170(item);
    }
    tangent_type = item->unknown_20->tangent_type;
    tangents = (tangent_type == 0x400 || tangent_type == 0x480 || tangent_type == 0xc00 || tangent_type == 0xc80) ? 1 : 0;
    binormals = (tangent_type == 0xc00 || tangent_type == 0xc80) ? 1 : 0;
    if (tangents) {
        if (tangent_type == 0x400) {
            vsize = 12;
        } else if (tangent_type == 0x480) {
            vsize = 20;
        } else if (tangent_type == 0xc00) {
            vsize = 24;
        } else if (tangent_type == 0xc80) {
            vsize = 32;
        }
        if (item->unknown_28 && item->unknown_20->vbset) {
            d3dSetStreamSource(2, (void *)item->unknown_20->vb[1], 0, vsize);
        } else {
            d3dSetStreamSource(1, (void *)item->unknown_20->vb[1], 0, vsize);
        }
    }
    switch (item->unknown_20->vtxtype) {
        case NUVT_TC1:
            if (type == 6 || type == 7 || type == 5 || type == 8) {
                PCSetVertexDeclaration(6);
            } else if (type == 0x50) {
                PCSetVertexDeclaration(0x17);
            } else if (type == 0x51) {
                PCSetVertexDeclaration(0x18);
            } else if (type == 0x52) {
                PCSetVertexDeclaration(0x19);
            } else if (type == 0x53 || type == 0x54) {
                PCSetVertexDeclaration(0x1a);
            } else if (tangents) {
                if (binormals) {
                    if (tangent_type == 0xc00) {
                        PCSetVertexDeclaration(3);
                    } else {
                        PCSetVertexDeclaration(5);
                    }
                } else {
                    if (tangent_type == 0x400) {
                        PCSetVertexDeclaration(2);
                    } else {
                        PCSetVertexDeclaration(4);
                    }
                }
            } else {
                PCSetVertexDeclaration(1);
            }
            break;
        case NUVT_SK3TC1:
            if (item->unknown_28 && item->unknown_20->vbset) {
                if (tangents) {
                    if (binormals) {
                        if (tangent_type == 0xc00) {
                            PCSetVertexDeclaration(11);
                        } else {
                            PCSetVertexDeclaration(13);
                        }
                    } else {
                        if (tangent_type == 0x400) {
                            PCSetVertexDeclaration(10);
                        } else {
                            PCSetVertexDeclaration(12);
                        }
                    }
                } else {
                    PCSetVertexDeclaration(18);
                }
            } else {
                if (tangents) {
                    if (binormals) {
                        if (tangent_type == 0xc00) {
                            PCSetVertexDeclaration(15);
                        } else {
                            PCSetVertexDeclaration(17);
                        }
                    } else {
                        if (tangent_type == 0x400) {
                            PCSetVertexDeclaration(14);
                        } else {
                            PCSetVertexDeclaration(16);
                        }
                    }
                } else {
                    PCSetVertexDeclaration(8);
                }
            }
            break;
        case 0x40:
            if (item->unknown_20->vbset) {
                PCSetVertexDeclaration(0x16);
            }
            break;
    }
    if (item->effect == 0x16) {
        d3dSetRenderState(D3DRS_ALPHABLENDENABLE, 0);
    }
    return 1;
}

/* Ends drawing an item with the effect: no shaders, the cull mode back. */
int PCEFFECT::End(NURNDRITEM *item, void *arg) {
    if (shader_model == 0) {
        return FUN_005adf90(item, arg);
    }
    d3dSetVertexShader(NULL);
    d3dSetPixelShader(NULL);
    if (type == 0x1a || type == 0x1b) {
        d3dSetTexture(0, NULL);
        d3dSetTexture(1, NULL);
        d3dSetTexture(2, NULL);
        d3dSetTexture(3, NULL);
    }
    if (shader_model == 0 && item && item->unknown_20 && item->unknown_20->mtl->attrib.lighting != 2) {
        d3dSetSoftwareVertexProcessing(0);
    }
    if (item->unknown_34->unknown_1a8) {
        if (info.flags & 4) {
            PCSetShadowTarget(0, 0);
        }
        if (item->unknown_20) {
            if (item->unknown_20->mtl->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else if (item->unknown_20->mtl->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        } else {
            if (item->unknown_24->mtl->attrib.cull == 0) {
                d3dSetRenderState(D3DRS_CULLMODE, 3);
            } else if (item->unknown_24->mtl->attrib.cull == 1) {
                d3dSetRenderState(D3DRS_CULLMODE, 2);
            } else {
                d3dSetRenderState(D3DRS_CULLMODE, 1);
            }
        }
    }
    return 1;
}

/* Sets the matrices of a skinned geometry's part, transposed, three rows each. */
void PCEFFECT::FUN_005aefa0(NURNDRITEM *item) {
    int boneid;
    NUMTX mtx;
    PCSKINMATRIX matrices[16];
    int i;

    for (i = 0; i < item->unknown_20->prim->nbones; i++) {
        boneid = item->unknown_20->prim->bones[i];
        mtx = ((NUMTX *)item->unknown_1c)[item->unknown_20->prim->bones[i]];
        NuMtxTranspose(&mtx, &mtx);
        matrices[i].m[0][0] = mtx._00;
        matrices[i].m[0][1] = mtx._01;
        matrices[i].m[0][2] = mtx._02;
        matrices[i].m[0][3] = mtx._03;
        matrices[i].m[1][0] = mtx._10;
        matrices[i].m[1][1] = mtx._11;
        matrices[i].m[1][2] = mtx._12;
        matrices[i].m[1][3] = mtx._13;
        matrices[i].m[2][0] = mtx._20;
        matrices[i].m[2][1] = mtx._21;
        matrices[i].m[2][2] = mtx._22;
        matrices[i].m[2][3] = mtx._23;
    }
    effect->SetMatrixTransposeArray(params[PCFX_MTXSKINMATRIX].handle, (D3DMATRIX *)matrices, item->unknown_20->prim->nbones);
}

/* Adds up the blend targets' offsets, by the item's weights, into the vertex buffer that goes with the geometry's. */
void PCEFFECT::FUN_005af170(NURNDRITEM *item) {
    int j;
    float epsilon;
    NUGEOMPRIM *prim;
    int total;
    int left;
    NUGEOMDLSET *bset;
    NUVEC acc;
    float weight;
    NUVEC *dst;
    NUVEC vec;
    int v;
    int id;

    bset = (NUGEOMDLSET *)item->unknown_20->vbset;
    prim = item->unknown_20->prim;
    total = 30;
    epsilon = 0.1f;
    left = 2000;
    d3dVBLock(0, 0, (void **)&dst, 0x2000, pc_offscreen_vb);
    for (v = 0; v < item->unknown_20->nverts; v++) {
        acc.x = acc.y = acc.z = 0.0f;
        for (j = 0; j < bset->n; j++) {
            if (bset->items[j]) {
                id = ((int *)bset->unknown_08)[j];
                weight = ((float *)item->unknown_28)[id + 2];
                if (weight != 0.0f) {
                    vec = ((NUVEC *)bset->items[j])[v];
                    acc.x += vec.x * weight;
                    acc.y += vec.y * weight;
                    acc.z += vec.z * weight;
                }
            }
        }
        *dst = acc;
        dst++;
        left--;
    }
    if (left < 0) {
        FUN_005ac080("BlendsVB overrun - increase BLEND_VB_SIZE");
    }
    d3dVBUnlock(pc_offscreen_vb);
    d3dSetStreamSource(1, pc_offscreen_vb, 0, sizeof(NUVEC));
}

void PCEFFECT::OnResetDevice(void) {
    if (effect) {
        effect->OnResetDevice();
    }
}

void PCEFFECT::OnLostDevice(void) {
    if (effect) {
        effect->OnLostDevice();
    }
}

/* What the effect's shader was generated from: now, or at first. */
PCEFFECTINFO *PCEFFECT::FUN_005af370(int current) {
    if (current == 1) {
        return &info;
    }
    return &default_info;
}

void PCEFFECT::FUN_005af3a0(void) {
    if (effect) {
        effect->Release();
    }
}
