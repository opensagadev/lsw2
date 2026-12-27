// from matohero src/nu2api/numath/nugamma.c
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/numtx.h"

/* A Direct3D object as C sees it. */
struct NUD3DOBJECT {
    struct NUD3DOBJECTVTABLE *vtable;
};

struct NUD3DOBJECTVTABLE {
    void *QueryInterface;
    void *AddRef;
    unsigned long(__stdcall *Release)(struct NUD3DOBJECT *object);
};

void PCDeviceSetGammaRamp(const void *ramp);
void d3dSetVertexShader(void *shader);
void d3dSetPixelShader(void *shader);
void d3dSetVertexDeclaration(void *declaration);
void d3dSetVertexShaderConstantF(unsigned int first, const float *data, unsigned int count);
void d3dSetRenderState(int state, unsigned long value);
void d3dSetTexture(unsigned long stage, void *texture);
void d3dSetSamplerState(unsigned long sampler, int state, unsigned long value);
void d3dGetRenderTarget(unsigned long index, void **surface);
void d3dGetDepthStencilSurface(void **surface);
void d3dClear(unsigned long count, const void *rects, unsigned long flags, unsigned long colour, float z, unsigned long stencil);
void NuTexSetReference(int stage);
void FUN_005577a0(float x, float y, float z, float w, float h, float u0, float v0, float u1, float v1, unsigned int colour);

/* The vertical light, a flash's parts and what the stencil pass draws with. */
NUMTX g_unk036f5f80;
NUVEC g_unk036f5fc0;
NUVEC g_unk036f5fcc;
float g_unk036f5fd8;
NUVEC g_unk036f5fdc;
float g_unk036f5fe8[4];
NUVEC g_unk036f5ff8;
float g_unk036f6004[4];
void *g_unk036f601c;
struct NUD3DOBJECT *g_unk036f6024;
struct NUD3DOBJECT *g_unk036f6028;
unsigned char g_unk036f602c;
unsigned char g_unk036f602d;
void *g_unk036f6030;
void *g_unk036f6034;
void *g_unk036f603c;

struct {
    float a;
    float b;
} g_unk00660c1c = {95.0f, -95.0f};

float g_unk00660c2c = 100.0f;

/* Gives the screen a straight gamma ramp with that slope. */
void FUN_005dc0d0(float slope) {
    unsigned short ramp[3][256];
    int i;
    int value;
    int high;

    for (i = 0; i < 256; i++) {
        value = i * slope * 255.0f;
        high = 0;
        if (value > 0x7fff) {
            value -= 0x7fff;
            high = 1;
            if (value > 0x7fff) {
                value = 0x7fff;
            }
        }
        high = -high << 15 | value;
        ramp[0][i] = high;
        ramp[1][i] = high;
        ramp[2][i] = high;
    }
    PCDeviceSetGammaRamp(ramp);
}

void FUN_005dc170(void) {
}

/* Puts a colour through a gamma table and adds to it. Black gets the table's first value alone. */
void FUN_005dc180(unsigned char *colour, unsigned char *table, int add) {
    int r;
    int g;
    int b;

    if (colour[0] == 0 && colour[1] == 0 && colour[2] == 0) {
        b = g = r = table[0];
    } else {
        r = table[colour[0]] + add;
        g = table[colour[1]] + add;
        b = table[colour[2]] + add;
    }
    if (r > 255) {
        r = 255;
    }
    if (g > 255) {
        g = 255;
    }
    if (b > 255) {
        b = 255;
    }
    if (r < 0) {
        r = 0;
    }
    if (g < 0) {
        g = 0;
    }
    if (b < 0) {
        b = 0;
    }
    colour[0] = r;
    colour[1] = g;
    colour[2] = b;
}

/* Fills a 256-entry table with i^gamma scaled so 255 maps to 255 * brightness, clamped to
 * 255. */
void NuBuildGammaTable(float gamma, float brightness, unsigned char *table) {
    float scale;
    float v;
    int i;

    scale = brightness * 255.0f / NuPowFast(255.0f, gamma);
    for (i = 0; i < 256; i++) {
        v = NuPowFast((float)i, gamma) * scale;
        if (v > 255.0f) {
            v = 255.0f;
        }
        table[i] = (unsigned char)(int)v;
    }
}

void Unk_005dc2a0(void) {
}

void Unk_005dc2b0(void) {
}

void FUN_005dc2c0(void) {
    g_unk036f5fdc.x = 0.0f;
    g_unk036f5fdc.y = -1.0f;
    g_unk036f5fdc.z = 0.0f;
}

/* Darkens what the stencil marks, with a grey square. */
void FUN_005dc2e0(void) {
    NUMTX identity;

    d3dSetVertexShader(g_unk036f6034);
    d3dSetPixelShader(g_unk036f6030);
    d3dSetVertexDeclaration(g_unk036f603c);
    NuMtxSetIdentity(&identity);
    d3dSetVertexShaderConstantF(0, (float *)&identity, 4);
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, 1);
    d3dSetRenderState(56 /* D3DRS_STENCILFUNC */, 5 /* D3DCMP_GREATER */);
    d3dSetRenderState(23 /* D3DRS_ZFUNC */, 8 /* D3DCMP_ALWAYS */);
    d3dSetRenderState(27 /* D3DRS_ALPHABLENDENABLE */, 0);
    d3dSetRenderState(57 /* D3DRS_STENCILREF */, 0);
    d3dSetRenderState(56 /* D3DRS_STENCILFUNC */, 2 /* D3DCMP_LESS */);
    NuTexSetReference(0);
    NuTexSetReference(1);
    FUN_005577a0(0.0f, 0.0f, 1.0f, 128.0f, 128.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0xff888888);
}

/* Clears the target and the stencil, and sets up counting what is drawn in the stencil. */
void FUN_005dc3a0(void) {
    d3dGetRenderTarget(0, (void **)&g_unk036f6024);
    d3dGetDepthStencilSurface((void **)&g_unk036f6028);
    d3dClear(0, 0, 7 /* the target, the depth and the stencil */, 0xffffffff, 1.0f, 0);
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, 1);
    d3dSetRenderState(59 /* D3DRS_STENCILWRITEMASK */, 0xffffffff);
    d3dSetRenderState(54 /* D3DRS_STENCILZFAIL */, 4 /* D3DSTENCILOP_INCRSAT */);
    d3dSetRenderState(53 /* D3DRS_STENCILFAIL */, 4 /* D3DSTENCILOP_INCRSAT */);
    d3dSetRenderState(55 /* D3DRS_STENCILPASS */, 4 /* D3DSTENCILOP_INCRSAT */);
    d3dSetRenderState(56 /* D3DRS_STENCILFUNC */, 8 /* D3DCMP_ALWAYS */);
    d3dSetRenderState(168 /* D3DRS_COLORWRITEENABLE */, 0);
}

void FUN_005dc420(void) {
    FUN_005dc2e0();
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, 0);
    g_unk036f6024->vtable->Release(g_unk036f6024);
    g_unk036f6028->vtable->Release(g_unk036f6028);
}

void FUN_005dc450(NUVEC *direction, NUMTX *mtx) {
    g_unk036f5fc0.x = -direction->x;
    g_unk036f5fc0.y = -direction->y;
    g_unk036f5fc0.z = -direction->z;
    g_unk036f5ff8 = *direction;
    g_unk036f5f80 = *mtx;
}

/* Sets the second texture, if it's on. */
void FUN_005dc4b0(void) {
    if (g_unk036f602d) {
        d3dSetTexture(1, g_unk036f601c);
        d3dSetSamplerState(1, 5 /* D3DSAMP_MAGFILTER */, 2 /* D3DTEXF_LINEAR */);
        d3dSetSamplerState(1, 6 /* D3DSAMP_MINFILTER */, 2 /* D3DTEXF_LINEAR */);
        d3dSetSamplerState(1, 7 /* D3DSAMP_MIPFILTER */, 2 /* D3DTEXF_LINEAR */);
    } else {
        NuTexSetReference(1);
    }
}

NUVEC *FUN_005dc500(void) {
    return &g_unk036f5fc0;
}

NUVEC *FUN_005dc510(void) {
    return &g_unk036f5ff8;
}

/* Sets a light: its place and its colour. */
void FUN_005dc520(NUVEC *pos, unsigned int colour) {
    g_unk036f6004[0] = (unsigned char)colour * (1.0f / 128.0f);
    g_unk036f6004[1] = (unsigned char)((unsigned short)colour >> 8) * (1.0f / 128.0f);
    g_unk036f6004[2] = (unsigned char)(colour >> 16) * (1.0f / 128.0f);
    g_unk036f6004[3] = (unsigned char)((unsigned short)(colour >> 16) >> 8) * (1.0f / 128.0f);
    g_unk036f602c = 1;
    g_unk036f5fcc = *pos;
    g_unk036f5fd8 = g_unk00660c2c;
}

void *FUN_005dc5b0(void) {
    return &g_unk00660c1c;
}

void FUN_005dc5c0(float *range) {
    g_unk00660c1c.a = range[0];
    g_unk00660c1c.b = range[1];
}

void FUN_005dc5e0(void) {
    g_unk036f602c = 0;
}

unsigned char FUN_005dc5f0(void) {
    return g_unk036f602c;
}

float *FUN_005dc600(void) {
    return g_unk036f6004;
}

NUVEC *FUN_005dc610(void) {
    return &g_unk036f5fcc;
}

/* The light from above, with a w of 1. */
float *FUN_005dc620(void) {
    g_unk036f5fe8[0] = g_unk036f5fdc.x;
    g_unk036f5fe8[1] = g_unk036f5fdc.y;
    g_unk036f5fe8[2] = g_unk036f5fdc.z;
    g_unk036f5fe8[3] = 1.0f;
    return g_unk036f5fe8;
}

void FUN_005dc660(int on) {
    g_unk036f602d = on != 0;
}
