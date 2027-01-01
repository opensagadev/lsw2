// from matohero src/nu2api/nu3d/pc/nurndrstencil.cpp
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

typedef struct pcquadvtx_s {
    float x;
    float y;
    float z;
    float rhw;
    unsigned int diffuse;
    float u;
    float v;
} PCQUADVTX;

extern "C" int pc_hw_feature_8; /* pcapi.cpp */

extern "C" {
    void PCSetVertexDeclaration(int type);
    void PCStencilQuadCreate(void);
    void NuDlistReleaseVertexBuffer(void);
    void NuDlistCreateVertexBuffer(void);
    void PCStencilDrawVolumes(void);
    void PCStencilDrawQuad(void);
    void PCStencilVolumePasses(void);
    void PCSetWorldIdentity(void);
}

/* The screen quad's vertex buffer (4 vertices), the volumes' vertex and index buffers, and
 * whether the vertex buffer holds the volumes already (set after the first, small, upload). */
IDirect3DVertexBuffer9 *pc_stencil_quad_vb;

IDirect3DVertexBuffer9 *pc_stencil_vb;

void *pc_stencil_ib;

int pc_stencil_uploaded;

/* The stencil test the screen quad is drawn with: the function, the pass operation and the
 * reference value. */
int pc_stencil_func = 2;

int pc_stencil_pass = 1;

int pc_stencil_ref = 0x60;

/* Makes the screen-sized quad (the back buffer's size, in the screen's pre-transformed
 * coordinates, black with alpha 0x4b). */

extern "C" void PCStencilQuadCreate(void) {
    PCQUADVTX *v;

    if (pc_stencil_quad_vb != NULL) {
        pc_stencil_quad_vb->Release();
        pc_stencil_quad_vb = NULL;
    }
    d3dCreateVertexBuffer(0x70, 0, 0, 1, (void **)&pc_stencil_quad_vb);
    if (pc_stencil_quad_vb->Lock(0, 0, (void **)&v, 0) >= 0) {
        v[0].x = 0.0f;
        v[0].y = 0.0f;
        v[0].z = 0.5f;
        v[1].x = (float)pc_display.pp.BackBufferWidth;
        v[1].y = 0.0f;
        v[1].z = 0.5f;
        v[2].x = (float)pc_display.pp.BackBufferWidth;
        v[2].y = (float)pc_display.pp.BackBufferHeight;
        v[2].z = 0.5f;
        v[3].x = 0.0f;
        v[3].y = (float)pc_display.pp.BackBufferHeight;
        v[3].z = 0.5f;
        v[3].diffuse = 0x3c000000;
        v[2].diffuse = 0x3c000000;
        v[1].diffuse = 0x3c000000;
        v[0].diffuse = 0x3c000000;
        v[3].rhw = 1.0f;
        v[2].rhw = 1.0f;
        v[1].rhw = 1.0f;
        v[0].rhw = 1.0f;
        pc_stencil_quad_vb->Unlock();
    }
}

/* Builds and draws the stencil shadows at the end of the scene, if the device does them and
 * any casters were queued (flags 0x80 = state 0), then empties the queue. */
extern "C" void NuRndrStencilShadows(void) {
    if (pc_hw_feature_8 != 0 && pc_nshadstore != 0) {
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dSetRenderState(0xf, 0);
        d3dSetRenderState(0x17, 4);
        d3dSetTexture(0, NULL);
        PCSetWorldIdentity();
        PCStencilBuild(0x80, 0);
        PCStencilVolumePasses();
        PCStencilDrawQuad();
        d3dSetRenderState(7, 1);
        d3dSetRenderState(0x34, 0);
        d3dSetRenderState(0xe, 1);
        d3dSetRenderState(0x1b, 0);
        d3dSetRenderState(0x16, 3);
        pc_stencil_vertex_count = 0;
        pc_nshadstore = 0;
        return;
    }
    pc_nshadstore = 0;
}

extern "C" void NuDlistReleaseVertexBuffer(void) {
    d3dRelease((IUnknown **)&pc_stencil_vb);
}

extern "C" void NuDlistCreateVertexBuffer(void) {
    d3dRelease((IUnknown **)&pc_stencil_vb);
    d3dCreateVertexBuffer(0x40000, 0x208, 0, 0, (void **)&pc_stencil_vb);
    PCStencilQuadCreate();
}

extern "C" void PCStencilBuffersCreate(void) {
    u16 *indices;
    int base;
    int n;

    if (pc_stencil_vb != NULL) {
        pc_stencil_vb->Release();
        pc_stencil_vb = NULL;
    }
    if (pc_stencil_ib != NULL) {
        ((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Release();
        pc_stencil_ib = NULL;
    }
    d3dRelease((IUnknown **)&pc_stencil_vb);
    d3dCreateVertexBuffer(0x40000, 0x208, 0, 0, (void **)&pc_stencil_vb);
    PCStencilQuadCreate();
    d3dCreateIndexBuffer(0xc000, 0, 0x65, 1, &pc_stencil_ib, NULL);
    if (((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Lock(0, 0, (void **)&indices, 0) >= 0) {
        base = 0;
        for (n = 0x1000; n > 0; n--) {
            *indices++ = base;
            *indices++ = base + 1;
            *indices++ = base + 2;
            *indices++ = base;
            *indices++ = base + 2;
            *indices++ = base + 3;
            base += 4;
        }
        ((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Unlock();
    }
}

extern "C" {
    NUMTX nurndr_envrot = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};

    NUMTX nurndr_envrot_t;

    float nurndr_envrot_turns;

    float nurndr_envrot_last;

    unsigned int nurndr_envrot_flags;

    extern NUMTX g_unk0388af00;
}

/* Copies collected vertices, from start on, into the vertex buffer. */
static void FUN_00580220(int start, int nverts) {
    int size;
    void *data;

    data = NULL;
    if (pc_stencil_vb != NULL && nverts != 0) {
        size = nverts * sizeof(PCSTENCILVTX);
        d3dVBLock(0, size, &data, 0x2000, pc_stencil_vb);
        if (data != NULL) {
            memcpy(data, &pc_stencil_vertices[start], size);
            d3dVBUnlock(pc_stencil_vb);
        }
    }
}

/* Draws the collected quads, a chunk of up to 0x1000 at a time (uploading each into the
 * vertex buffer unless it was uploaded already). */
extern "C" void PCStencilDrawVolumes(void) {
    int quads;
    int chunk;
    int start;
    int multi;

    quads = pc_stencil_vertex_count / 4;
    multi = quads > 0x1000;
    start = 0;
    while (quads > 0) {
        chunk = quads;
        if (chunk >= 0x1000) {
            chunk = 0x1000;
        }
        if (multi != 0 || pc_stencil_uploaded == 0) {
            FUN_00580220(start * 4, chunk * 4);
            if (multi == 0) {
                pc_stencil_uploaded = 1;
            }
        }
        if (pc_stencil_vb != NULL && pc_stencil_ib != NULL) {
            d3dSetStreamSource(0, pc_stencil_vb, 0, 0x10);
            d3dSetIndices(pc_stencil_ib);
            d3dDrawIndexedPrimitive(4, 0, 0, chunk * 6, 0, chunk * 6 / 3);
        }
        quads -= chunk;
        start += chunk;
    }
}

/* Draws the screen quad with the stencil test, to darken the shadowed parts. */
extern "C" void PCStencilDrawQuad(void) {
    d3dSetVertexShader(NULL);
    d3dSetPixelShader(NULL);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0xe, 0);
    d3dSetRenderState(0x89, 0);
    d3dSetRenderState(0x1d, 0);
    d3dSetTexture(0, NULL);
    d3dSetTextureStageState(0, 1, 2);
    d3dSetTextureStageState(0, 2, 0);
    d3dSetTextureStageState(0, 4, 2);
    d3dSetTextureStageState(0, 5, 0);
    d3dSetTextureStageState(1, 1, 1);
    d3dSetTextureStageState(1, 4, 1);
    d3dSetRenderState(0x38, pc_stencil_func);
    d3dSetRenderState(0x37, pc_stencil_pass);
    d3dSetRenderState(0x39, pc_stencil_ref);
    d3dSetRenderState(7, 0);
    d3dSetRenderState(0x16, 1);
    d3dSetRenderState(0xab, 1);
    d3dSetRenderState(0x13, 5);
    d3dSetRenderState(0x14, 6);
    PCSetVertexDeclaration(0x13);
    d3dSetStreamSource(0, pc_stencil_quad_vb, 0, 0x1c);
    d3dDrawPrimitive(6, 0, 2);
}

/* Draws the volumes into the stencil buffer in two passes: one counting up where a front
 * face is behind the scene's depth, one counting down for the back faces. */
extern "C" void PCStencilVolumePasses(void) {
    PCSetVertexDeclaration(0x15);
    d3dSetRenderState(0xe, 0);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0x13, 1);
    d3dSetRenderState(0x14, 2);
    d3dSetRenderState(7, 1);
    d3dSetRenderState(0x36, 1);
    d3dSetRenderState(0x34, 1);
    d3dSetRenderState(0x38, 8);
    d3dSetRenderState(0x37, 4);
    d3dSetRenderState(0x39, 1);
    d3dSetRenderState(0x16, 3);
    pc_stencil_uploaded = 0;
    PCStencilDrawVolumes();
    d3dSetRenderState(0x16, 2);
    d3dSetRenderState(0x37, 5);
    PCStencilDrawVolumes();
}

extern "C" void FUN_005808e0(void) {
    PCStencilQuadCreate();
    PCStencilBuffersCreate();
}
