#ifndef SHADERGEN_H
#define SHADERGEN_H

#include "nu2api/nucore/pcdisplay.h"

/* PCEFFECTINFO::flags. */
enum {
    SHADERGEN_LIGHTING = 0x1,
    SHADERGEN_TEXTURES = 0x2,
    SHADERGEN_MRT = 0x4,
    SHADERGEN_HDR = 0x8,
    SHADERGEN_ALPHAFADE = 0x10,
    SHADERGEN_UVANIM = 0x20,
    SHADERGEN_ENVMAP = 0x40,
    SHADERGEN_BUMPMAP = 0x80,
    SHADERGEN_SKINNING = 0x100,
    SHADERGEN_ANIMBLEND = 0x200,
    SHADERGEN_SHADOWS = 0x400,
    SHADERGEN_LEGO = 0x800,
    SHADERGEN_SPECULAR = 0x1000,
    SHADERGEN_PIXELLIGHT = 0x2000,
    SHADERGEN_REFRACTION = 0x4000,
    SHADERGEN_WATER = 0x8000,
    SHADERGEN_ENVMAPLAYER = 0x10000,
    SHADERGEN_EMBM = 0x20000,
    SHADERGEN_REFRACTION2 = 0x100000
};

void ShaderGenAppendStrings(char *buf, const char **strings, unsigned int size);
void ShaderGenWriteHeader(char *buf, PCEFFECTINFO *info);
void ShaderGenAdaptDescriptor(PCEFFECTINFO *dst, PCEFFECTINFO *src);
char *ShaderGenAppendSemantic(const char *decl, int index, const char *comment);
void ShaderGenWriteVertexInput(PCEFFECTINFO *info, char *buf);
int ShaderGenWriteVertexOutput(PCEFFECTINFO *info, char *buf);
void ShaderGenWriteVertexShader(char *buf, PCEFFECTINFO *info);
void ShaderGenWritePixelShader(char *buf, PCEFFECTINFO *info);
void ShaderGenGenerate(char *buf, PCEFFECTINFO *info);
extern "C" int ShaderGenCompile(char *file, const void *info, char *buffer, int size);
extern "C" int shader_model;

/* The text a generation pass builds in: the vertex input and output structs, and the line the
 * semantic helper makes. */
extern char shadergen_vertex_input[0x200];
extern char shadergen_vertex_output[0x200];
extern int shadergen_flags_b0;
extern int shadergen_flags_b4;
extern int shadergen_flags_b8;
extern int shadergen_flags_bc;
extern char shadergen_line[0x80];

extern const char *shadergen_strings_0065f330[32];
extern const char *shadergen_strings_0065f3b0[9];
extern const char *shadergen_strings_0065f3d4[1];
extern const char *shadergen_strings_0065f3d8[23];
extern const char *shadergen_strings_0065f434[12];
extern const char *shadergen_strings_0065f464[4];
extern const char *shadergen_strings_0065f474[4];
extern const char *shadergen_strings_0065f484[13];
extern const char *shadergen_strings_0065f4ec[8];
extern const char *shadergen_strings_0065f50c[4];
extern const char *shadergen_strings_0065f51c[3];
extern const char *shadergen_strings_0065f528[4];
extern const char *shadergen_strings_0065f538[4];
extern const char *shadergen_strings_0065f548[5];
extern const char *shadergen_strings_0065f55c[4];
extern const char *shadergen_strings_0065f580[4];
extern const char *shadergen_strings_0065f590[3];
extern const char *shadergen_strings_0065f59c[1];
extern const char *shadergen_strings_0065f5a0[4];
extern const char *shadergen_strings_0065f5c0[9];
extern const char *shadergen_strings_0065f5e4[5];
extern const char *shadergen_strings_0065f5f8[8];
extern const char *shadergen_strings_0065f618[8];
extern const char *shadergen_strings_0065f638[22];
extern const char *shadergen_strings_0065f690[3];
extern const char *shadergen_strings_0065f69c[9];
extern const char *shadergen_strings_0065f6c0[17];
extern const char *shadergen_strings_0065f704[11];
extern const char *shadergen_strings_0065f730[11];
extern const char *shadergen_strings_0065f75c[3];
extern const char *shadergen_strings_0065f768[12];
extern const char *shadergen_strings_0065f798[19];
extern const char *shadergen_strings_0065f7e4[10];
extern const char *shadergen_strings_0065f80c[7];
extern const char *shadergen_strings_0065f828[6];
extern const char *shadergen_strings_0065f840[26];
extern const char *shadergen_strings_0065f8a8[4];
extern const char *shadergen_strings_0065f8b8[2];
extern const char *shadergen_strings_0065f8c0[9];
extern const char *shadergen_strings_0065f8e4[5];
extern const char *shadergen_strings_0065f8f8[4];
extern const char *shadergen_strings_0065f908[7];
extern const char *shadergen_strings_0065f924[7];
extern const char *shadergen_strings_0065f940[4];
extern const char *shadergen_strings_0065f950[8];
extern const char *shadergen_strings_0065f970[14];
extern const char *shadergen_strings_0065f9a8[1];
extern const char *shadergen_strings_0065f9ac[1];
extern const char *shadergen_strings_0065f9b0[1];
extern const char *shadergen_strings_0065f9b4[1];
extern const char *shadergen_strings_0065f9b8[1];
#endif
