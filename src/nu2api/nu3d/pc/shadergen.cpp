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

/* The declaration with its register number after it (the line is built in a shared buffer). */
char *ShaderGenAppendSemantic(const char *decl, int index, const char *comment) {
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
