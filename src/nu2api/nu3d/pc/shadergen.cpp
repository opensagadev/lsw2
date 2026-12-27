// from matohero src/nu2api/nu3d/pc/shadergen.cpp
#include <string.h>

extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
}
#include "nu2api/nu3d/d3dx9_api.h"
#include "nu2api/nu3d/shadergen.h"

/* The text of the vertex input and output structs (built before the header is written) and
 * what the generation passes note about the effect. */
char shadergen_vertex_input[0x200];
char shadergen_vertex_output[0x200];
int shadergen_flags_b0;
int shadergen_flags_b4;
int shadergen_flags_b8;
int shadergen_flags_bc;
char shadergen_line[0x80];

/* Appends each of the strings and a newline (size is in bytes). */
void ShaderGenAppendStrings(char *buf, const char **strings, unsigned int size) {
    int i;
    int count = size >> 2;

    for (i = 0; i < count; i++) {
        NuStrCat(buf, (char *)strings[i]);

        NuStrCat(buf, "\n");
    }
}

/* The comment block at the top, with the flags that are set. */
void ShaderGenWriteHeader(char *buf, PCEFFECTINFO *info) {
    int i;

    NuStrCat(buf, "//   generated shader\n");
    if (info) {
        NuStrCat(buf, "//     \n");

        NuStrCat(buf, "//  Title:   ");
        NuStrCat(buf, info->name);

        NuStrCat(buf, "\n//       \n");
    }

    NuStrCat(buf, "\n\n//  Parameters..\n\n");
    if ((info->flags & 0x10)) {
        NuStrCat(buf, "// alpha fade\n");
    }
    if ((info->flags & 0x200)) {
        NuStrCat(buf, "// anim blending\n");
    }
    if ((info->flags & 0x80)) {
        NuStrCat(buf, "// bumpmap\n");
    }
    if ((info->flags & 0x20000)) {
        NuStrCat(buf, "// embm\n");
    }
    if ((info->flags & 0x800)) {
        NuStrCat(buf, "// lego\n");
    }
    if ((info->flags & 0x40)) {
        NuStrCat(buf, "// environment map\n");
    }
    if ((info->flags >> 16) & 1) {
        NuStrCat(buf, "// environment map layer\n");
    }
    if ((info->flags & 0x8)) {
        NuStrCat(buf, "// hdr\n");
    }
    if ((info->flags & 0x1)) {
        NuStrCat(buf, "// lighting\n");
    }
    if ((info->flags & 0x4)) {
        NuStrCat(buf, "// mrt\n");
    }
    if ((info->flags & 0x400)) {
        NuStrCat(buf, "// shadows\n");
    }
    if ((info->flags & 0x100)) {
        NuStrCat(buf, "// skinning\n");
    }
    if ((info->flags & 0x2)) {
        NuStrCat(buf, "// textures\n");
    }
    if ((info->flags & 0x1000)) {
        NuStrCat(buf, "// specular\n");
    }
    if ((info->flags & 0x2000)) {
        NuStrCat(buf, "// pixel light\n");
    }
    if ((info->flags & 0x4000)) {
        NuStrCat(buf, "// refraction\n");
    }
    if ((info->flags & 0x20)) {
        NuStrCat(buf, "// uv anim\n");
    }
    if ((info->flags & 0x8000)) {
        NuStrCat(buf, "// water\n");
    }

    NuStrCat(buf, "\n\n");
    for (i = 0; i < 32; i++) {
        NuStrCat(buf, (char *)shadergen_strings_619e00[i]);
        NuStrCat(buf, "\n");
    }
    if ((info->flags & 0x80)) {
        for (i = 0; i < 9; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619e80[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x40) || (info->flags & 0x10000)) {
        for (i = 0; i < 12; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619f04[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x20000)) {
        for (i = 0; i < 23; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619ea8[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x1000)) {
        for (i = 0; i < 9; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a090[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x300)) {
        NuStrCat(buf, (char *)shadergen_strings_619ea4[0]);
        NuStrCat(buf, "\n");
    }
    if ((info->flags & 0x800)) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a0c8[i]);
            NuStrCat(buf, "\n");
        }
        shadergen_flags_bc = 1;
    }
    if ((info->flags & 0x400)) {
        for (i = 0; i < 26; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a310[i]);
            NuStrCat(buf, "\n");
        }
        shadergen_flags_bc = 1;
    }
    if ((info->flags & 0x4000)) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a4a4[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x8000)) {
        for (i = 0; i < 14; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a4ec[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x41) || (info->flags & 0x12000)) {
        if ((info->flags & 0x800) || (!(info->flags & 0x80) && !(info->flags & 0x20000))) {
            for (i = 0; i < 13; i++) {
                NuStrCat(buf, (char *)shadergen_strings_619f54[i]);
                NuStrCat(buf, "\n");
            }
        }
        NuStrCat(buf, "\n\n");
    }
    if (((info->flags >> 10) | info->flags) & 0x40) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a16c[i]);
            NuStrCat(buf, "\n");
        }
        NuStrCat(buf, "\n\n");
    }
    if (info->flags & SHADERGEN_MRT) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619f44[i]);
            NuStrCat(buf, "\n");
        }
    } else {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619f34[i]);
            NuStrCat(buf, "\n");
        }
    }
    NuStrCat(buf, shadergen_vertex_input);
    NuStrCat(buf, "\n");
    NuStrCat(buf, shadergen_vertex_output);
    NuStrCat(buf, "\n");
}

/* Copies the flags of an effect, with those that others imply and without those that the shader model can't do. */
void ShaderGenAdaptDescriptor(PCEFFECTINFO *dst, PCEFFECTINFO *src) {
    *dst = *src;
    if (src->flags & 0x200) {
        dst->flags |= 0x100;
    }
    if (src->flags & 0x20) {
        dst->flags |= 2;
    }
    if (src->flags & 0x40) {
        dst->flags &= ~2;
    }
    if (shader_model == 1) {
        dst->flags &= ~(0x4 | 0x8 | 0x80 | 0x2000 | 0x20000 | 0x40000);
    } else if (shader_model == 2) {
        dst->flags &= ~8;
    }
}

/* The declaration with its register number after it (the line is built in a shared buffer). */
inline char *ShaderGenAppendSemantic(const char *decl, int index, const char *comment) {
    int len;
    int extra;

    extra = 0;
    if (comment) {
        extra = NuStrLen((char *)comment);
    }
    len = NuStrLen((char *)decl);
    if (len < 0x7e - extra) {
        NuStrCpy(shadergen_line, (char *)decl);
        shadergen_line[len] = (char)(index + '0');
        shadergen_line[len + 1] = 0;

        NuStrCat(shadergen_line, ";  //");
        if (comment) {
            NuStrCat(shadergen_line, (char *)comment);
        }
        NuStrCat(shadergen_line, "\n");
    }
    return shadergen_line;
}

/* The vertex shader's input struct. */
void ShaderGenWriteVertexInput(PCEFFECTINFO *info, char *buf) {
    NuStrCpy(buf, "\nstruct VSIN_TC1\n");

    NuStrCat(buf, "{\n");

    NuStrCat(buf, "\tfloat4 Position\t\t: POSITION;");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\tfloat4 Normal\t\t: NORMAL;");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\tfloat4 Diffuse\t\t: COLOR0;");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\tfloat2 UV0\t\t\t: TEXCOORD0;");
    NuStrCat(buf, "\n");
    if ((info->flags & 0x80) || (info->flags & 0x20000)) {
        if (info->flags & 0x40000) {
            NuStrCat(buf, "\tfloat2 UV1\t\t\t: TEXCOORD1;");
            NuStrCat(buf, "\n");
        }

        NuStrCat(buf, "\tfloat3 Tangent\t\t: TANGENT;");
        NuStrCat(buf, "\n");
        if (info->flags & 0x80000) {
            NuStrCat(buf, "\tfloat3 Binormal\t\t: BINORMAL;");
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & 0x8000) {
        if (info->flags & 0x40000) {
            NuStrCat(buf, "\tfloat  Index\t\t: TEXCOORD2;");
            NuStrCat(buf, "\n");
        } else {
            NuStrCat(buf, "\tfloat  Index\t\t: TEXCOORD1;");
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & 0x100)) {
        NuStrCat(buf, "\tfloat2 Weights\t\t: BLENDWEIGHT0;");
        NuStrCat(buf, "\n");

        NuStrCat(buf, "\tfloat3 BlendIndices\t: BLENDINDICES0;");
        NuStrCat(buf, "\n");
    }
    if ((info->flags & 0x200)) {
        NuStrCat(buf, "\tfloat3 BlendOffsets0 : BLENDINDICES1;");
        NuStrCat(buf, "\n");
    }

    NuStrCat(buf, "};\n");
}

/* The vertex output struct (and, with no buffer, what the effect's flags need of it: how many
 * interpolators there will be). Notes in the shared flags what the shaders after it must write. */
int ShaderGenWriteVertexOutput(PCEFFECTINFO *info, char *buf) {
    int index;
    int uvs = 0;
    int lights = 0;
    int count = 0;
    int hdr = 0;
    int envmap = 0;
    int shadows = 0;
    int refraction = 0;
    int lego = 0;
    int specular = 0;
    int mrt = 0;
    int tangent = 0;
    int binormal = 0;
    int incident = 0;

    if (info->flags & SHADERGEN_LIGHTING) {
        shadergen_flags_b4 |= 1;
    }
    if (info->flags & SHADERGEN_TEXTURES) {
        uvs = 1;
        shadergen_flags_b8 = 1;
        count = 1;
    }
    if (info->flags & SHADERGEN_WATER) {
        uvs = 1;
        count = 1;
    }
    if ((info->flags & SHADERGEN_BUMPMAP) || (info->flags & SHADERGEN_EMBM)) {
        uvs = (info->flags & 0x40000) ? 2 : 1;
        shadergen_flags_b8 = 1;
        count = 1;
        lights = 0;
        shadergen_flags_b4 |= 3;
        if (info->flags & 0x81) {
            lights = 3;
        }
        if (info->flags & SHADERGEN_EMBM) {
            tangent = 1;
            binormal = (info->flags >> 19) & 1;
            incident = 1;
        }
    }
    if (info->flags & SHADERGEN_LEGO) {
        count += 2;
        lego = 1;
        shadergen_flags_b4 |= 3;
    }
    if (info->flags & SHADERGEN_SHADOWS) {
        shadows = 2;
        count += 2;
    }
    if (info->flags & SHADERGEN_REFRACTION) {
        refraction = 1;
        shadergen_flags_b4 |= 1;
        count++;
    }
    if (info->flags & SHADERGEN_SPECULAR) {
        shadergen_flags_b4 |= 3;
        specular = 1;
        count++;
    }
    if (info->flags & SHADERGEN_PIXELLIGHT) {
        shadergen_flags_b4 |= 3;
    }
    if (info->flags & SHADERGEN_MRT) {
        mrt = 1;
    }
    if (info->flags & SHADERGEN_HDR) {
        hdr = 1;
    }
    if (info->flags & SHADERGEN_ENVMAP) {
        uvs = 1;
        shadergen_flags_b8 = 1;
        envmap = 1;
        shadergen_flags_b4 |= 1;
    }
    if ((info->flags >> 16) & 1) {
        envmap = 1;
        shadergen_flags_b4 |= 1;
    }
    if (!buf) {
        return count + lights;
    }
    index = 0;

    NuStrCpy(buf, "struct VSOUT\n");
    NuStrCat(buf, "{\n");

    NuStrCat(buf, "\tfloat4 Position\t\t: POSITION;   // Proj vertex");
    NuStrCat(buf, "\n");
    if (!(info->flags & 0x50400) && (!(info->flags & 0x4000) || (info->flags & SHADERGEN_WATER))) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat2 UV01\t\t\t: TEXCOORD", 0,

                          " UV0"));
        index = 1;
    } else if (uvs) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat4 UV01\t\t\t: TEXCOORD", 0,

                          " UV0 and UV1"));
        index = 1;
    }
    if (envmap) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat2 UVemap\t\t: TEXCOORD", index, NULL));
        index++;
    }
    if (shadows >= 1) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat4 UVshadow1\t: TEXCOORD", index, NULL));
        index++;
    }
    if (shadows >= 2) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat  UVshadow2\t: TEXCOORD", index, NULL));
        index++;
    }
    if (specular) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat2 UVspec\t\t: TEXCOORD", index, NULL));
        index++;
    }
    if (refraction) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat2 UVglass\t\t: TEXCOORD", index, NULL));
        index++;
    }
    if (lego) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat3 View\t\t\t: TEXCOORD", index, NULL));
        index++;

        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat3 LocalView\t: TEXCOORD", index, NULL));
        index++;
    }
    if (tangent) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Tangent\t\t: TEXCOORD", index,

                          " Tangent"));
        index++;
    }
    if (binormal) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Binormal\t\t: TEXCOORD", index,

                          " Binormal"));
        index++;
    }
    if (incident) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Incident\t\t: TEXCOORD", index,

                          " EMBM view vector"));
        index++;
    }

    NuStrCat(buf, "\tfloat4 Color[1]\t\t: COLOR0;     // Backbuffer colour");
    NuStrCat(buf, "\n");
    if (lights >= 1) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Light0\t\t: TEXCOORD", index,

                          " Light"));
        index++;
    }
    if (lights >= 2) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Light1\t\t: TEXCOORD", index, " Light"));
        index++;
    }
    if (lights >= 3) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Light2\t\t: TEXCOORD", index, " Light"));
        index++;
    }
    if (hdr) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat1 LightDist\t: TEXCOORD", index,

                          " HDR"));
        index++;
    }
    if (shadergen_flags_b4 > 1 || mrt) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat4 Normal\t\t: TEXCOORD", index,

                          " Normal | mrt"));
        index++;
    }

    NuStrCat(buf, "\tfloat1 Fog\t\t\t: FOG;   // Fog distance \n");
    NuStrCat(buf, "};\n");
    return index;
}

/* The vertex shader's body. */
void ShaderGenWriteVertexShader(char *buf, PCEFFECTINFO *info) {
    int i;
    unsigned int flags;

    NuStrCat(buf, "void VertexShader(in VSIN_TC1 vinput, out VSOUT output)\n{\n\tVSIN_TC1 input = vinput;\n\n");
    if (info->flags & SHADERGEN_WATER) {
        NuStrCat(buf, (char *)shadergen_strings_61a524[0]);
        NuStrCat(buf, "\n");
    }
    if (info->flags & SHADERGEN_ANIMBLEND) {
        for (i = 0; i < 19; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a268[i]);
            NuStrCat(buf, "\n");
        }
    } else if (info->flags & SHADERGEN_SKINNING) {
        ShaderGenAppendStrings(buf, shadergen_strings_61a190, 0x44);
    } else {
        NuStrCat(buf, "\t//\tWorld Transformation\n");

        NuStrCat(buf, "\tfloat4 worldPos = mul(input.Position, mtxWorld);");
        NuStrCat(buf, "\n\n");
    }

    NuStrCat(buf, "\t//\tFog\n");

    NuStrCat(buf, "\tfloat4 FogPos = mul(worldPos, mtxView);\n output.Fog.x = FogPos.w;\n");
    NuStrCat(buf, "\n\n");
    if (shadergen_flags_b4 & 1) {
        flags = info->flags;
        if (flags & SHADERGEN_ANIMBLEND) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a2b4, 0x28);
            if (info->flags & SHADERGEN_BUMPMAP) {
                NuStrCat(buf, "\t//\tCopy tangent\n");

                NuStrCat(buf, "\tfloat3 Tan = input.Tangent;");
                NuStrCat(buf, "\n\n");
                if (info->flags & 0x80000) {
                    NuStrCat(buf, "\t//\tCopy binormal\n");

                    NuStrCat(buf, "\tfloat3 Bin = input.Binormal;");
                    NuStrCat(buf, "\n\n");
                } else {
                    NuStrCat(buf, "\t//\tGenerate binormal\n");

                    NuStrCat(buf, "\tfloat3 Bin = cross(input.Tangent, input.Normal);");
                    NuStrCat(buf, "\n\n");
                }
            }
        } else if (flags & SHADERGEN_SKINNING) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a1d4, 0x2c);
            if ((info->flags & SHADERGEN_BUMPMAP) || (info->flags & SHADERGEN_EMBM)) {
                ShaderGenAppendStrings(buf, shadergen_strings_61a200, 0x2c);
                if (info->flags & 0x80000) {
                    ShaderGenAppendStrings(buf, shadergen_strings_61a238, 0x2c);
                } else {
                    ShaderGenAppendStrings(buf, shadergen_strings_61a22c, 0xc);
                }
            }
        } else {
            if ((flags & SHADERGEN_WATER) && !(flags & 0x21000)) {
                NuStrCat(buf, "\t//\tNormal declaration\n");
                NuStrCat(buf, "\tfloat3 Normal;");
            } else {
                NuStrCat(buf, "\t//\tNormal transformation\n");

                NuStrCat(buf, "\tfloat3 Normal = normalize(mul(input.Normal, (float3x3)mtxWorld));");
            }
            if ((info->flags & SHADERGEN_BUMPMAP) || (info->flags & SHADERGEN_EMBM)) {
                NuStrCat(buf, "\n\n\t//\tUnskinned tangent\n");

                NuStrCat(buf, "\tfloat3 Tan = normalize(mul(input.Tangent, (float3x3)mtxWorld));\n");
                flags = info->flags;
                if (flags & 0x80000) {
                    NuStrCat(buf, "\tfloat3 Bin = normalize(mul(input.Binormal, (float3x3)mtxWorld));\n");
                } else if ((flags & SHADERGEN_LIGHTING) || !(flags & SHADERGEN_EMBM)) {
                    NuStrCat(buf, "\tfloat3 Bin = cross(Tan, Normal);\n");
                }
                NuStrCat(buf, "\n");
            }
        }
    }
    if (info->flags & SHADERGEN_EMBM) {
        if (info->flags & 0x80000) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a018, 0x14);
        } else {
            ShaderGenAppendStrings(buf, shadergen_strings_61a008, 0x10);
        }
    }
    flags = info->flags;
    if ((flags & SHADERGEN_BUMPMAP) || ((flags & SHADERGEN_LIGHTING) && (flags & SHADERGEN_EMBM))) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a02c[i]);
            NuStrCat(buf, "\n");
        }
    }
    flags = info->flags;
    if ((flags & SHADERGEN_BUMPMAP) || ((flags & SHADERGEN_LIGHTING) && (flags & SHADERGEN_EMBM))) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a050[i]);
            NuStrCat(buf, "\n");
        }
    }

    NuStrCat(buf, "\t//\tProjection Transformation\n");

    NuStrCat(buf, "\toutput.Position = mul(worldPos, mtxViewProjection);");
    NuStrCat(buf, "\n\n");
    if (!(info->flags & 0x41) && !(info->flags & 0x12000)) {
        NuStrCat(buf, "\t//\tDiffuse colour\n");

        NuStrCat(buf, "\toutput.Color[0] = input.Diffuse;");
        NuStrCat(buf, "\n\n");
    } else {
        NuStrCat(buf, "\t//\tMaterial colour\n");

        NuStrCat(buf, "\toutput.Color[0] = MaterialColor;");
        NuStrCat(buf, "\n\n");
    }
    if (info->flags & SHADERGEN_UVANIM) {
        NuStrCat(buf, "\t//\tUV animation\n");

        NuStrCat(buf, "\toutput.UV01.xy = input.UV0 + AlphaAnimUV.xy;");
        NuStrCat(buf, "\n\n");
    } else if (shadergen_flags_b8 && !(info->flags & SHADERGEN_WATER)) {
        NuStrCat(buf, "\t//\tUV output\n");

        NuStrCat(buf, "\toutput.UV01.xy = input.UV0;\n");
        NuStrCat(buf, "\n");
        if (info->flags & 0x40000) {
            NuStrCat(buf, "\t//\tUV1 output\n");

            NuStrCat(buf, "\toutput.UV01.zw = input.UV1;\n");
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_ALPHAFADE) {
        NuStrCat(buf, "\t//\tAlpha fade\n");

        NuStrCat(buf, "\toutput.Color[0].w *= AlphaAnimUV.w;");
        NuStrCat(buf, "\n\n");
    }
    if (info->flags & SHADERGEN_MRT) {
        NuStrCat(buf, "\t//\tMrt\n");

        NuStrCat(buf, "\tif((worldPos.y + fFloorLevelY) > 0.0f)\n\t\toutput.Normal.w = 0.0f;\n\telse\n\t\toutput.Normal.w = -(worldPos + "
                      "fFloorLevelY);");
        NuStrCat(buf, "\n\n");
    } else if (shadergen_flags_b4 > 1) {
        NuStrCat(buf, "\t//\tSet Normal.w\n");

        NuStrCat(buf, "\toutput.Normal.w = 0.0f;");
        NuStrCat(buf, "\n\n");
    }
    flags = info->flags;
    if (((flags & SHADERGEN_LIGHTING) && !(flags & SHADERGEN_BUMPMAP) && !(flags & SHADERGEN_EMBM)) || (flags & SHADERGEN_ENVMAP) ||
        (flags & SHADERGEN_ENVMAPLAYER)) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a070[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_LEGO) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a0e8[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((info->flags & SHADERGEN_ENVMAP) || (info->flags & SHADERGEN_ENVMAPLAYER)) {
        NuStrCat(buf, "\t//\tEnvmap reflection uv\n");

        NuStrCat(buf, "\toutput.UVemap = ComputeEnvMapVector(worldPos, Normal, CameraPosition);");
        NuStrCat(buf, "\n\n");
    }
    if (info->flags & SHADERGEN_SPECULAR) {
        NuStrCat(buf, (char *)shadergen_strings_61a06c[0]);
        NuStrCat(buf, "\n");
    }
    if (info->flags & SHADERGEN_SHADOWS) {
        for (i = 0; i < 7; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a2dc[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_WATER) {
        NuStrCat(buf, (char *)shadergen_strings_61a528[0]);
        NuStrCat(buf, "\n");
        if (info->flags & 0x40000) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a52c, 4);
        }
        if (info->flags & SHADERGEN_REFRACTION) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a3f0, 0x14);
        }
    } else {
        if (info->flags & SHADERGEN_REFRACTION) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a3b8, 0x24);
        }
    }
    if (info->flags & SHADERGEN_HDR) {
        NuStrCat(buf, "\t//\thdr\n");

        NuStrCat(buf, "\toutput.LightDist = length(worldPos.xyz - hdrLight1.xyz);");
        NuStrCat(buf, "\n\n");
    }
    if (shadergen_flags_b4 & 2) {
        NuStrCat(buf, "\t//\tNormal\n");

        NuStrCat(buf, "\toutput.Normal.xyz = Normal;");
        NuStrCat(buf, "\n");
    }
    if (shadergen_flags_b4 < 2 && (info->flags & SHADERGEN_MRT)) {
        NuStrCat(buf, "\t//\tZero Normal.xyz\n");

        NuStrCat(buf, "\toutput.Normal.xyz = 0.0f;");
        NuStrCat(buf, "\n");
    }

    NuStrCat(buf, "}\n\n");
}

/* The pixel shader's body. */
void ShaderGenWritePixelShader(char *buf, PCEFFECTINFO *info) {
    int i;
    int water;

    NuStrCat(buf, "PSOUT PixelShader(in VSOUT pinput)\n{\n\tPSOUT poutput;\n");
    NuStrCat(buf, "\n");
    water = (info->flags >> 15) & 1;
    if (water && !(info->flags & 0x4000)) {
        NuStrCat(buf, "\t//\tTexture pixel\n");

        NuStrCat(buf, "\tfloat2 wuv = pinput.UV01.xy;\n\tpoutput.Color[0] = tex2D(samplerWater, wuv);");
        NuStrCat(buf, "\n\n");
    } else if (!((info->flags & 0x4000) && water)) {
        if (info->flags & SHADERGEN_TEXTURES) {
            NuStrCat(buf, "\t//\tApply diffuse texture\n");

            NuStrCat(
                buf,
                "\tfloat2 duv = pinput.UV01.xy;\n\tpoutput.Color[0] = saturate((tex2D(samplerDiffuse, duv) * pinput.Color[0]) * 2.0f);");
            NuStrCat(buf, "\n\n");
        } else {
            NuStrCat(buf, "\t//\tApply plain diffuse colour\n");

            NuStrCat(buf, "\tpoutput.Color[0] = pinput.Color[0];");
            NuStrCat(buf, "\n\n");
        }
    }
    if (info->flags & SHADERGEN_MRT) {
        NuStrCat(buf, "\t//\tMrt\n");

        NuStrCat(buf, "\tpoutput.Color[1] = pinput.Normal.w;");
        NuStrCat(buf, "\n\n");
    }
    if ((info->flags & SHADERGEN_EMBM) || (info->flags & SHADERGEN_BUMPMAP)) {
        NuStrCat(buf, "\t//\tSample the bumpmap\n");
        if (info->flags & 0x40000) {
            NuStrCat(buf, "\tfloat2 buv = pinput.UV01.zw;\n\tfloat4 BumpPixel = tex2D(samplerBump, buv);\n\tBumpPixel.xyz = (BumpPixel.xyz "
                          "- 0.5f) * 2.0f;\n\n");
        } else {
            NuStrCat(buf, "\tfloat2 buv = pinput.UV01.xy;\n\tfloat4 BumpPixel = tex2D(samplerBump, buv);\n\tBumpPixel.xyz = (BumpPixel.xyz "
                          "- 0.5f) * 2.0f;\n\n");
        }
    }
    if ((info->flags & SHADERGEN_BUMPMAP) || ((info->flags & SHADERGEN_LIGHTING) && (info->flags & SHADERGEN_EMBM))) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619fbc[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_EMBM) {
        if (info->flags & 0x80000) {
            ShaderGenAppendStrings(buf, shadergen_strings_619fec, 0xc);
        } else {
            ShaderGenAppendStrings(buf, shadergen_strings_619fdc, 0x10);
        }
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_619ff8[i]);
            NuStrCat(buf, "\n");
        }
        if (!(info->flags & SHADERGEN_WATER)) {
            ShaderGenAppendStrings(buf, shadergen_strings_61a494, 0x10);
        }
    }
    if (info->flags & SHADERGEN_SHADOWS) {
        for (i = 0; i < 6; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a2f8[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_LEGO) {
        for (i = 0; i < 22; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a108[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_PIXELLIGHT) {
        for (i = 0; i < 3; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a160[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (info->flags & SHADERGEN_REFRACTION) {
        if (info->flags & SHADERGEN_WATER) {
            if (info->flags & SHADERGEN_EMBM) {
                ShaderGenAppendStrings(buf, shadergen_strings_61a45c, 0x1c);
            } else {
                ShaderGenAppendStrings(buf, shadergen_strings_61a424, 0x1c);
            }
        } else {
            ShaderGenAppendStrings(buf, shadergen_strings_61a404, 0x10);
        }
    }
    if (info->flags & SHADERGEN_ENVMAP) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a378[i]);
            NuStrCat(buf, "\n");
        }
    } else if (info->flags & SHADERGEN_ENVMAPLAYER) {
        ShaderGenAppendStrings(buf, shadergen_strings_61a388, 8);
    }
    if (info->flags & SHADERGEN_SPECULAR) {
        for (i = 0; i < 3; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a060[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (shadergen_flags_bc) {
        NuStrCat(buf, "\n");

        NuStrCat(buf, "\tpoutput.Color[0].xyz = saturate(poutput.Color[0].xyz * 2);");
        NuStrCat(buf, "\n");
    }
    if (info->flags & SHADERGEN_HDR) {
        for (i = 0; i < 5; i++) {
            NuStrCat(buf, (char *)shadergen_strings_61a0b4[i]);
            NuStrCat(buf, "\n");
        }
    }
    NuStrCat(buf, "\n");
    NuStrCat(buf, "");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\treturn(poutput);\n}\n\n");
}

/* Sets or clears flags that every effect then gets. */
void FUN_005b5ae0(unsigned int flags, int set) {
    if (set) {
        shadergen_flags_b0 |= flags;
    } else {
        shadergen_flags_b0 &= -1 - flags;
    }
}

/* The whole source of an effect: the adapted flags go through the passes that write the vertex
 * structs, then the header, the vertex shader, the pixel shader and the technique. */
void ShaderGenGenerate(char *buf, PCEFFECTINFO *info) {
    PCEFFECTINFO adapted;

    shadergen_flags_b4 = 0;
    shadergen_flags_b8 = 0;
    shadergen_flags_bc = 0;
    buf[0] = 0;
    ShaderGenAdaptDescriptor(&adapted, info);
    ShaderGenWriteVertexOutput(&adapted, NULL);
    ShaderGenWriteVertexOutput(&adapted, NULL);
    ShaderGenWriteVertexInput(&adapted, shadergen_vertex_input);
    ShaderGenWriteVertexOutput(&adapted, shadergen_vertex_output);
    ShaderGenWriteHeader(buf, &adapted);
    ShaderGenWriteVertexShader(buf, &adapted);
    ShaderGenWritePixelShader(buf, &adapted);
    if (shader_model == 1) {
        NuStrCat(buf, (char *)shadergen_strings_61a534[0]);
    } else {
        NuStrCat(buf, (char *)shadergen_strings_61a530[0]);
    }
}

/* The source of an effect (to a file, when one is given), compiled: the code is copied to the
 * buffer and its size returned. */
extern "C" int ShaderGenCompile(char *file, const void *info, char *buffer, int size) {
    char text[0x2000];
    char dir[0x100];
    char path[0x100];
    PCEFFECTINFO adapted;
    ID3DXEffectCompiler *compiler;
    ID3DXBuffer *code;
    NUFILE fh;
    int result;

    adapted = *(const PCEFFECTINFO *)info;
    adapted.flags |= shadergen_flags_b0;
    text[0] = 0;
    ShaderGenGenerate(text, &adapted);
    if (file != NULL) {
        NuFileGetCurrentDirectory(dir);
        NuStrLen(dir);
        NuFileSetCurrentDirectory("");

        if (strstr(file, ".fx") != NULL) {
            fh = NuFileOpen(file, NUFILE_WRITE);
        } else {
            NuStrCpy(path, path);
            NuStrCat(path, adapted.name);
            NuStrCat(path, ".fx");
            fh = NuFileOpen(path, NUFILE_WRITE);
        }
        NuFileSetCurrentDirectory(dir);
        NuFileWrite(fh, text, NuStrLen(text));
        NuFileClose(fh);
    }
    result = 0;
    if (buffer != NULL) {
        D3DXCreateBuffer(0x80, &code);
        D3DXCreateEffectCompiler(text, NuStrLen(text), NULL, NULL, 0, &compiler, NULL);
        compiler->CompileEffect(0x20, &code, NULL);
        compiler->Release();
        result = code->GetBufferSize();
        NuMemMove(buffer, code->GetBufferPointer(), result);
        code->Release();
    }
    return result;
}
