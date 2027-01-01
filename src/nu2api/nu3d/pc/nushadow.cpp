// from matohero src/nu2api/numath/nugamma.c
#include "common.h"

#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
extern "C" {
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"

    void NuTexSetReference(int stage);
    void FUN_005577a0(float x, float y, float z, float w, float h, float u0, float v0, float u1, float v1, unsigned int colour);
}

static void NuDebugMsg(const char *format, ...) {
}

extern "C" {
    /* The vertical light, a flash's parts and what the stencil pass draws with. */
    NUMTX g_unk036f5f80;
    NUVEC g_unk036f5fc0;
    NUVEC g_unk036f5fcc;
    float g_unk036f5fd8;
    NUVEC g_unk036f5fdc;
    float g_unk036f5fe8[4];
    NUVEC g_unk036f5ff8;
    float g_unk036f6004[4];
    IDirect3DBaseTexture9 *g_unk036f601c;
    IDirect3DSurface9 *g_unk036f6024;
    IDirect3DSurface9 *g_unk036f6028;
    unsigned char g_unk036f602c;
    unsigned char g_unk036f602d;
    void *g_unk036f6030;
    void *g_unk036f6034;
    void *g_unk036f603c;

    struct {
        float a;
        float b;
    } g_unk00660c1c = {95.0f, -95.0f};

    /* Nothing reads these two. */
    float g_unk00660c24[2] = {0.0f, 64.0f};

    float g_unk00660c2c = 100.0f;
}

extern "C" void NuInitShadowBuffers(void) {
    g_unk036f5fdc.x = 0.0f;
    g_unk036f5fdc.y = -1.0f;
    g_unk036f5fdc.z = 0.0f;
}

/* Darkens what the stencil marks, with a grey square. */
extern "C" void renderShadowIntoTexture(void) {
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
extern "C" void NuSetShadowRenderTarget(void) {
    d3dGetRenderTarget(0, &g_unk036f6024);
    d3dGetDepthStencilSurface(&g_unk036f6028);
    d3dClear(0, 0, 7 /* the target, the depth and the stencil */, 0xffffffff, 1.0f, 0);
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, 1);
    d3dSetRenderState(59 /* D3DRS_STENCILWRITEMASK */, 0xffffffff);
    d3dSetRenderState(54 /* D3DRS_STENCILZFAIL */, 4 /* D3DSTENCILOP_INCRSAT */);
    d3dSetRenderState(53 /* D3DRS_STENCILFAIL */, 4 /* D3DSTENCILOP_INCRSAT */);
    d3dSetRenderState(55 /* D3DRS_STENCILPASS */, 4 /* D3DSTENCILOP_INCRSAT */);
    d3dSetRenderState(56 /* D3DRS_STENCILFUNC */, 8 /* D3DCMP_ALWAYS */);
    d3dSetRenderState(168 /* D3DRS_COLORWRITEENABLE */, 0);
    NuDebugMsg("NudxFw_BeginScene(0);");
    NuDebugMsg("d3dSetRenderTargetSurface(g_sbSurface,g_sbStencilSurface);");
}

extern "C" void NuUnsetShadowRenderTarget(void) {
    renderShadowIntoTexture();
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, 0);
    NuDebugMsg("d3dSetRenderState(D3DRS_COLORWRITEENABLE,D3DCOLORWRITEENABLE_ALL);");
    NuDebugMsg("NudxFw_SetRenderTargetSurface(g_oldSurface,g_oldZBuffer);");
    g_unk036f6024->Release();
    g_unk036f6028->Release();
}

extern "C" void NuSetShadowPos(NUVEC *direction, NUMTX *mtx) {
    g_unk036f5fc0.x = -direction->x;
    g_unk036f5fc0.y = -direction->y;
    g_unk036f5fc0.z = -direction->z;
    g_unk036f5ff8 = *direction;
    g_unk036f5f80 = *mtx;
}

/* Sets the second texture, if it's on. */
extern "C" void NuShadowRndrInit(void) {
    if (g_unk036f602d) {
        d3dSetTexture(1, g_unk036f601c);
        d3dSetSamplerState(1, 5 /* D3DSAMP_MAGFILTER */, 2 /* D3DTEXF_LINEAR */);
        d3dSetSamplerState(1, 6 /* D3DSAMP_MINFILTER */, 2 /* D3DTEXF_LINEAR */);
        d3dSetSamplerState(1, 7 /* D3DSAMP_MIPFILTER */, 2 /* D3DTEXF_LINEAR */);
    } else {
        NuTexSetReference(1);
    }
}

extern "C" NUVEC *NuShadowGetTranslation(void) {
    return &g_unk036f5fc0;
}

extern "C" NUVEC *NuShadowGetObjPos(void) {
    return &g_unk036f5ff8;
}

/* Sets a light: its place and its colour. */
extern "C" void NuShadowAddSpotHack(NUVEC *pos, unsigned int colour) {
    unsigned char *c = (unsigned char *)&colour;

    g_unk036f6004[0] = c[0] * (1.0f / 128.0f);
    g_unk036f6004[1] = c[1] * (1.0f / 128.0f);
    g_unk036f6004[2] = c[2] * (1.0f / 128.0f);
    g_unk036f6004[3] = c[3] * (1.0f / 128.0f);
    g_unk036f602c = 1;
    g_unk036f5fcc = *pos;
    g_unk036f5fd8 = g_unk00660c2c;
}

extern "C" void *NuShadowGetTextureScale(void) {
    return &g_unk00660c1c;
}

extern "C" void NuShadowSetTextureScale(float *range) {
    g_unk00660c1c.a = range[0];
    g_unk00660c1c.b = range[1];
}

void NuShadowDisablePLHack(void) {
    g_unk036f602c = 0;
}

unsigned char NuShadowGetPLHackStatus(void) {
    return g_unk036f602c;
}

float *NuShadowGetPLColour(void) {
    return g_unk036f6004;
}

NUVEC *NuShadowGetPL(void) {
    return &g_unk036f5fcc;
}

/* The light from above, with a w of 1. */
extern "C" float *NuShadowGetLightDir(void) {
    g_unk036f5fe8[0] = g_unk036f5fdc.x;
    g_unk036f5fe8[1] = g_unk036f5fdc.y;
    g_unk036f5fe8[2] = g_unk036f5fdc.z;
    g_unk036f5fe8[3] = 1.0f;
    return g_unk036f5fe8;
}

extern "C" void NuShadowSetStatus(int on) {
    g_unk036f602d = on != 0;
}
