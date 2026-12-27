// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"

extern "C" {
    int ShaderGenCompile(char *file, const void *info, char *buffer, int size);
    extern char pc_shader_buffer[];
    extern int pc_shader_count;
}

/* Printed a message in a debug build. */
static void FUN_005ac080(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_005ac090(const char *format, ...) {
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
