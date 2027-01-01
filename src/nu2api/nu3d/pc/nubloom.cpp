// from matohero src/nu2api/nu3d/pc/nurndritem.cpp
#include "common.h"
#include <math.h>
#include <string.h>

#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nu3d/d3dx9_api.h"
extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"
}
#include "nu2api/nu3d/nurndrstencil.h"
#include "nu2api/nu3d/nushader.h"
#include "nu2api/nucore/pcdisplay.h"

/* A vertex of a shadow volume. */ extern "C" {
    int NuPCVertexSize(int vtxtype);
    void PCSetVertexDeclaration(int type);
    NUGLOBALRNDRSTATE *RndrStateGetSharedGlobalState(void);
    extern NUMTX nurndr_envrot;
    extern NUMTX g_unk0388af00;
    void NudxTx_GetTextureSurface(void *texture, int level, void **surface);
    IDirect3DSurface9 *PCGetBackBuffer(void);
    int NuRndrBeginScene(int hRT);
    void NuRndrEndScene(void);
}

#define GEOM_VTXTYPE(g) (((int *)(g))[0x1a])
#define GEOM_STRIDE(g) (((int *)(g))[0x22])

/* The bloom's render targets, each half the size of the last. */
extern "C" int pc_bloom_rt[5] = {-1, -1, -1, -1, -1};

/* The blur's taps, down and across: a weight and an offset in pixels. */
extern "C" float pc_bloom_offsets_v[4][3] = {
    {1.0f / 6.0f, 0.0f, -1.5f}, {1.0f / 3.0f, 0.0f, -0.5f}, {1.0f / 3.0f, 0.0f, 0.5f}, {1.0f / 6.0f, 0.0f, 1.5f}};

extern "C" float pc_bloom_offsets_h[4][3] = {
    {1.0f / 6.0f, -1.5f, 0.0f}, {1.0f / 3.0f, -0.5f, 0.0f}, {1.0f / 3.0f, 0.5f, 0.0f}, {1.0f / 6.0f, 1.5f, 0.0f}};

extern "C" float pc_bloom_scale[2] = {1.0f, 1.0f}; /* down and across */

extern "C" void *pc_bloom_vertex_declaration;
void *pc_bloom_vertex_declaration;

/* A vertex of the bloom's screen quad, with a texture coordinate for each tap of the blur. */
typedef struct pcbloomvert_s {
    float x;
    float y;
    float z;
    unsigned int colour;
    float uv[4][2];
} PCBLOOMVERT;

/* Makes the bloom's render targets (the first 512 pixels square) and its quad's vertex declaration. */
void FUN_005808f0(VARIPTR *buff, VARIPTR buffend) {
    NUTEX tex;
    int i;

    for (i = 0; i < 5; i++) {
        tex.type = NUTEX_RTT24;
        tex.width = (int)(512.0f / (float)(1 << i));
        tex.height = tex.width;
        tex.mmcnt = 1;
        pc_bloom_rt[i] = NuTexCreate(&tex);
    }
    D3DVERTEXELEMENT9 decl[] = {
        {0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 12, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0},
        {0, 16, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        {0, 24, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 1},
        {0, 32, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 2},
        {0, 40, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 3},
        D3DDECL_END(),
    };
    d3dCreateVertexDeclaration(decl, &pc_bloom_vertex_declaration);
}

extern "C" void FUN_00580a40(void) {
}

/* Draws the bloom: the frame is copied to the first target and each following one is the
 * last blurred at half the size. threshold is the high-pass threshold of the first. */
extern "C" void PCRndrBloom(float threshold) {
    unsigned int passes = 1;
    IDirect3DSurface9 *source = NULL;
    ID3DXEffect *effect;
    PCBLOOMVERT verts[4];
    float gaussian0[4];
    float gaussian1[4];
    float hipass[4];
    float weights[4];
    float gaussian0b[4];
    float gaussian1b[4];
    float hipassb[4];
    float ox;
    float oy;
    float fx;
    float fy;
    float f;
    double u;
    double v;
    unsigned int pass;
    int corner;
    int n;
    int i;
    int k;

    effect = pc_effects[91].effect;
    d3dSetVertexDeclaration(pc_bloom_vertex_declaration);
    effect->SetTechnique("TECHNIQUE_CHEAP_BLOOM");
    gaussian0b[0] = gaussian0b[1] = gaussian0b[2] = gaussian0b[3] = 1.0f / 6.0f;
    gaussian1b[0] = gaussian1b[1] = gaussian1b[2] = gaussian1b[3] = 1.0f / 3.0f;
    hipassb[0] = hipassb[1] = hipassb[2] = 0.0f;
    hipassb[3] = 1.0f;
    pc_effects[91].SetVector(PCFX_GAUSSIAN0, gaussian0b);
    pc_effects[91].SetVector(PCFX_GAUSSIAN1, gaussian1b);
    pc_effects[91].SetVector(PCFX_HIPASS, hipassb);
    d3dSetRenderState(0x89, 0);
    d3dSetRenderState(8, 3);
    d3dSetRenderState(15, 0);
    d3dSetRenderState(7, 0);
    d3dSetRenderState(0x34, 0);
    d3dSetRenderState(0x1c, 0);
    d3dSetRenderState(0x1b, 0);
    d3dSetRenderState(0x16, 1);
    d3dSetRenderState(14, 0);
    NudxTx_GetTextureSurface(NuTexGetD3DTexture(pc_bloom_rt[0]), 0, (void **)&source);
    d3dStretchRect(pc_display.GetBackBuffer(), NULL, source, NULL, 2);
    weights[0] = 1.0f;
    weights[1] = 1.2f;
    weights[2] = 1.3f;
    weights[3] = 1.4f;
    for (i = 0; i < 4; i++) {
        effect->SetTexture("textureDiffuse", NuTexGetD3DTexture(pc_bloom_rt[i]));
        if (i == 0) {
            hipass[0] = hipass[1] = hipass[2] = threshold;
            hipass[3] = 0.0f;
        }
        if (i == 1) {
            if (threshold > 0.0f && threshold < 1.0f) {
                f = 1.0f / (1.0f - threshold);
            }
            hipass[0] = hipass[1] = hipass[2] = 0.0f;
        } else {
            f = 1.0f;
        }
        gaussian0[0] = gaussian0[1] = gaussian0[2] = gaussian0[3] = (1.0f / 6.0f) * (f * weights[i]);
        gaussian1[0] = gaussian1[1] = gaussian1[2] = gaussian1[3] = (f * weights[i]) * (1.0f / 3.0f);
        pc_effects[91].SetVector(PCFX_GAUSSIAN0, gaussian0);
        pc_effects[91].SetVector(PCFX_GAUSSIAN1, gaussian1);
        pc_effects[91].SetVector(PCFX_HIPASS, hipass);
        verts[0].x = -1.0f;
        verts[0].y = 1.0f;
        verts[0].z = 1.0f;
        verts[1].x = 1.0f;
        verts[1].y = 1.0f;
        verts[1].z = 1.0f;
        verts[2].x = -1.0f;
        verts[2].y = -1.0f;
        verts[2].z = 1.0f;
        verts[3].x = 1.0f;
        verts[3].y = -1.0f;
        verts[3].z = 1.0f;
        if (i == 0) {
            n = 1;
        } else {
            n = 2 << (i - 1);
        }
        fx = 1.0f / (512.0f / (float)n);
        if (i == 0) {
            n = 1;
        } else {
            n = 2 << (i - 1);
        }
        fx *= pc_bloom_scale[1];
        fx += fx;
        fy = (1.0f / (512.0f / (float)n)) * pc_bloom_scale[0];
        fy += fy;
        for (k = 0, corner = 0; k < 4; k++, corner++) {
            if (i < 4) {
                if (i % 2 == 0) {
                    ox = fx * pc_bloom_offsets_h[k][1];
                    oy = fy * pc_bloom_offsets_h[k][2];
                } else {
                    ox = fx * pc_bloom_offsets_v[k][1];
                    oy = fy * pc_bloom_offsets_v[k][2];
                }
            }
            u = ox;
            verts[0].uv[k][0] = u;
            v = oy;
            verts[0].uv[k][1] = v;
            verts[1].uv[k][0] = ox + 1.0f;
            verts[1].uv[k][1] = v;
            verts[2].uv[k][0] = u;
            verts[2].uv[k][1] = oy + 1.0f;
            verts[3].uv[k][0] = ox + 1.0f;
            verts[3].uv[k][1] = oy + 1.0f;
            verts[corner].colour = 0xff000000;
        }
        NuRndrBeginScene(pc_bloom_rt[i + 1]);
        d3dClear(0, NULL, 1, 0xff000000, 1.0f, 0);
        if (effect->Begin(&passes, 1) == 0) {
            pass = 0;
            while (pass < passes) {
                effect->BeginPass(pass);
                d3dDrawPrimitiveUP(5, 2, verts, 0x30);
                effect->EndPass();
                pass++;
            }
            effect->End();
        }
        NuRndrEndScene();
    }
    source->Release();
    d3dSetRenderTarget(0, PCGetBackBuffer());
}
