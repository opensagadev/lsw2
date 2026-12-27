// from matohero src/nu2api/nu3d/pc/nurndrstencil.cpp and src/nu2api/nu3d/pc/nurndritem.cpp
#include "common.h"
#include <math.h>
#include <string.h>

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

/* A vertex of a shadow volume. */
typedef struct pcstencilvtx_s {
    float x, y, z;
    unsigned int diffuse;
} PCSTENCILVTX;

typedef struct pcquadvtx_s {
    float x, y, z, rhw;
    unsigned int diffuse;
    float u, v;
} PCQUADVTX;

extern "C" int pc_hw_feature_8; /* pcapi.cpp */

extern "C" {
    extern unsigned int curlightcol;
    void PCSetVertexDeclaration(int type);
    void PCStencilQuadCreate(void);
    void NuDlistReleaseVertexBuffer(void);
    void NuDlistCreateVertexBuffer(void);
    void PCStencilDrawVolumes(void);
    void PCStencilDrawQuad(void);
    void PCStencilVolumePasses(void);
    void PCStencilBuild(unsigned int mask, unsigned int state);
    void PCSetWorldIdentity(void);
    void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext);
    void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2);
    void PCStencilPols(NUMTX *mtx, NUVEC4 *norms, NUVEC4 *verts, NUVEC *ext);
    void PCStencilSetup(NUVEC *dir);
}

/* The screen quad's vertex buffer (4 vertices), the volumes' vertex and index buffers, and
 * whether the vertex buffer holds the volumes already (set after the first, small, upload). */
IDirect3DVertexBuffer9 *pc_stencil_quad_vb;

IDirect3DVertexBuffer9 *pc_stencil_vb;

void *pc_stencil_ib;

int pc_stencil_uploaded;

/* The number of vertices collected. */
int pc_stencil_vertex_count;

PCSTENCILVTX pc_stencil_vertices[14000];

/* The stencil test the screen quad is drawn with: the function, the pass operation and the
 * reference value. */
int pc_stencil_func = 2;

int pc_stencil_pass = 1;

int pc_stencil_ref = 0x60;

extern "C" {
    shadstoretype pc_shadstore[0x118];

    int pc_nshadstore;
}

unsigned int pc_stencil_nstarts;

NUVEC pc_stencil_ring[8];

#define PC_CYL_QUAD(v0, v1)                                                                                                                \
    do {                                                                                                                                   \
        float e0, e1, e2;                                                                                                                  \
        int w = vc;                                                                                                                        \
        vc += 4;                                                                                                                           \
        vq[2].x = ext->x * 5.0f + (v0).x;                                                                                                  \
        e0 = ext->x * 5.0f;                                                                                                                \
        vq[2].y = ext->y * 5.0f + (v0).y;                                                                                                  \
        e1 = ext->y * 5.0f;                                                                                                                \
        pc_stencil_vertex_count = vc;                                                                                                      \
        vq[2].z = ext->z * 5.0f + (v0).z;                                                                                                  \
        e2 = ext->z * 5.0f;                                                                                                                \
        vq[3].x = e0 + (v1).x;                                                                                                             \
        vq[3].y = e1 + (v1).y;                                                                                                             \
        vq[3].z = e2 + (v1).z;                                                                                                             \
        pc_stencil_vertices[w].x = (v0).x;                                                                                                 \
        pc_stencil_vertices[w].y = (v0).y;                                                                                                 \
        pc_stencil_vertices[w].z = (v0).z;                                                                                                 \
        pc_stencil_vertices[w + 1].x = vq[2].x;                                                                                            \
        pc_stencil_vertices[w + 1].y = vq[2].y;                                                                                            \
        pc_stencil_vertices[w + 1].z = vq[2].z;                                                                                            \
        pc_stencil_vertices[w + 2].x = vq[3].x;                                                                                            \
        pc_stencil_vertices[w + 2].y = vq[3].y;                                                                                            \
        pc_stencil_vertices[w + 2].z = vq[3].z;                                                                                            \
        pc_stencil_vertices[w + 3].x = (v1).x;                                                                                             \
        pc_stencil_vertices[w + 3].y = (v1).y;                                                                                             \
        pc_stencil_vertices[w + 3].z = (v1).z;                                                                                             \
        pc_stencil_vertices[w].diffuse = 0xffffffff;                                                                                       \
        pc_stencil_vertices[w + 1].diffuse = 0xffffffff;                                                                                   \
        pc_stencil_vertices[w + 2].diffuse = 0xffffffff;                                                                                   \
        pc_stencil_vertices[w + 3].diffuse = 0xffffffff;                                                                                   \
    } while (0)

/* The angles of a direction: the heading about Y (written to the third argument) and the
 * pitch (written to the second). */
extern "C" void PCStencilDirAngles(NUVEC *dir, float *pitch, float *yaw) {
    *yaw = (float)NuAtan2D(dir->x, dir->z);
    *pitch = (float)NuAtan2D(-dir->y, NuFsqrt(dir->x * dir->x + dir->z * dir->z));
}

/* Rotates a vector by the angle about X, then about Y (angles in NUANG units). */
extern "C" void PCStencilRotate(NUVEC *v, float pitch, float yaw) {
    float sx = NU_SIN_LUT((int)pitch);
    float cx = NU_SIN_LUT((int)(pitch + 16384.0f));
    float sy = NU_SIN_LUT((int)yaw);
    float cy = NU_SIN_LUT((int)(yaw + 16384.0f));
    float t = cx * v->z + sx * v->y;

    v->y = cx * v->y - sx * v->z;
    v->z = t * cy - sy * v->x;
    v->x = t * sy + cy * v->x;
}

/* Turns the light direction into the extrusion vector (in place: (0, 0, its length), turned
 * back by the angles) and fills the ring of 8 unit vectors turned the same way. */
extern "C" void PCStencilSetup(NUVEC *dir) {
    float ang[3];
    int i;
    NUVEC *r;

    PCStencilDirAngles(dir, &ang[0], &ang[1]);
    if (ang[0] < 8192.0f) {
        ang[0] = 8192.0f;
    }
    dir->z = NuFsqrt(dir->z * dir->z + dir->y * dir->y + dir->x * dir->x);
    dir->x = 0.0f;
    dir->y = 0.0f;
    PCStencilRotate(dir, ang[0], ang[1]);
    r = pc_stencil_ring;
    i = 0;
    do {
        r->x = NU_COS_LUT(i / 8);
        r->y = -NU_SIN_LUT(i / 8);
        r->z = 0.0f;
        PCStencilRotate(r, ang[0], ang[1]);
        r++;
        i += 0x10000;
    } while ((INT_PTR)r < (INT_PTR)&pc_stencil_ring[8]);
}

extern "C" {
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

typedef struct nurndrblend_s {
    int unknown_00;
    int unknown_04;
    float weight[1];
} NURNDRBLEND;

/* Adds a blend shape's offset for the vertex at byte offset off, scaled by its weight, to the
 * vertex's sum (a blend shape with no data or no weight adds nothing). */
#define BLEND_ADD(sum, items, idx, t, weights, off)                                                                                        \
    if ((items)[t] != 0) {                                                                                                                 \
        w = (weights)->weight[(idx)[t]];                                                                                                   \
        if (w != 0.0f) {                                                                                                                   \
            v = *(NUVEC *)((char *)(items)[t] + (off));                                                                                    \
            (sum).x = v.x * w + (sum).x;                                                                                                   \
            (sum).y = v.y * w + (sum).y;                                                                                                   \
            (sum).z = v.z * w + (sum).z;                                                                                                   \
        }                                                                                                                                  \
    }

/* Draws an item with an effect that needs no extra passes: in a special mode if its
 * material's byte 0x9e is 0xff, one draw call a pass. */
extern "C" void PCRndrDrawItemSimple(NURNDRITEM *item) {
    unsigned int passes;
    unsigned int i;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (*((unsigned char *)item->unknown_20->mtl + 0x9e) == 0xff) {
            d3dSetRenderState(0x80, 3);
        }
        if (item->unknown_20->vb[0] != 0) {
            d3dSetStreamSource(0, (void *)item->unknown_20->vb[0],
                               item->unknown_20->prim->vtxcount * NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)),
                               NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)));
        }
        effect = pc_effects[item->effect].effect;
        prim = item->unknown_20->prim;
        effect->Begin(&passes, 1);
        for (i = 0; i < passes; i++) {
            effect->BeginPass(i);
            d3dDrawPrimitive(prim->primtype, 0, prim->primcount);
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, NULL);
        if (*((unsigned char *)item->unknown_20->mtl + 0x9e) == 0xff) {
            d3dSetRenderState(0x80, 0);
        }
    }
}

typedef struct nurndrmorph_s {
    int n;
    float blend[10]; /* 0x04 */
    int vb_a;        /* 0x2c the index of the first pose's buffer in the geometry's vbset */
    int vb_b;        /* 0x30 the second pose's */
    float unknown_34[18];
    float colour[10][4]; /* 0x7c */
    NUMTX *mtx[10];      /* 0x11c */
} NURNDRMORPH;

#define MORPH(item) ((NURNDRMORPH *)(item)->unknown_28)

/* Draws a morphing item: streams 0 to 3 from the geometry's vertex buffer set (the two
 * poses as streams 1 and 2), the blend factors, colours and matrices as the effect's
 * parameters, and one draw of the geometry for each pass. */
extern "C" void PCRndrDrawItemMorph(NURNDRITEM *item) {
    NUMTX mtx[10];
    unsigned int passes;
    unsigned int i;
    int n;
    int m;
    PCEFFECT *fx;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;
    NUGEOM *g;
    float *blend;
    float *colour;

    n = MORPH(item)->n;
    if (item->unknown_20->vbset->vb_24 != 0) {
        d3dSetStreamSource(0, (void *)item->unknown_20->vbset->vb_24,
                           item->unknown_20->prim->vtxcount * NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)),
                           NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)));
    }
    g = item->unknown_20;
    d3dSetStreamSource(1, (void *)g->vbset->vb[MORPH(item)->vb_a], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(2, (void *)g->vbset->vb[MORPH(item)->vb_b], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(3, (void *)g->vbset->vb_28, NuPCVertexSize(0x1000) * g->prim->vtxcount, NuPCVertexSize(0x1000));
    if (item->unknown_20->ib != 0) {
        d3dSetIndices((void *)item->unknown_20->ib);
    }
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        effect = pc_effects[item->effect].effect;
        prim = item->unknown_20->prim;
        blend = MORPH(item)->blend;
        fx = &pc_effects[item->effect];
        if (fx->effect->SetFloatArray(fx->params[PCFX_MORPHBLENDFACTOR].handle, blend, n) != 0) {
            fx->effect->SetFloatArray(fx->params[PCFX_MORPHBLENDFACTOR].handle, blend, n);
        }
        fx = &pc_effects[item->effect];
        colour = (float *)MORPH(item)->colour;
        if (fx->effect->SetVectorArray(fx->params[PCFX_MORPHCOLOR].handle, colour, n) != 0) {
            fx->effect->SetVectorArray(fx->params[PCFX_MORPHCOLOR].handle, colour, n);
        }
        for (m = 0; m < n; m++) {
            mtx[m] = *MORPH(item)->mtx[m];
        }
        fx = &pc_effects[item->effect];
        if (fx->effect->SetMatrixArray(fx->params[PCFX_MORPHINSTANCEWORLDMTX].handle, (D3DMATRIX *)mtx, n) != 0) {
            fx->effect->SetMatrixArray(fx->params[PCFX_MORPHINSTANCEWORLDMTX].handle, (D3DMATRIX *)mtx, n);
        }
        effect->Begin(&passes, 1);
        for (i = 0; i < passes; i++) {
            effect->BeginPass(i);
            if (prim->type == 3 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(5, 0, item->unknown_20->nverts - 2);
            } else if (prim->type == 2 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(4, 0, item->unknown_20->nverts / 3);
            } else if (prim->primtype == 4 || prim->primtype == 5) {
                d3dDrawIndexedPrimitive(prim->primtype, 0, prim->minindex, prim->numverts, prim->startindex,
                                        NUGEOMVBSET_COUNT(item->unknown_20->vbset, n) - 2);
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, effect);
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

/* Draws the collected quads, a chunk of up to 0x1000 at a time (uploading each into the
 * vertex buffer unless it was uploaded already). */
extern "C" void PCStencilDrawVolumes(void) {
    int quads;
    int chunk;
    int start;
    int multi;
    int size;
    int nverts;
    void *data;

    quads = pc_stencil_vertex_count / 4;
    multi = quads > 0x1000;
    start = 0;
    for (; quads > 0; quads -= chunk, start += chunk) {
        chunk = quads;
        if (chunk >= 0x1000) {
            chunk = 0x1000;
        }
        if (multi != 0 || pc_stencil_uploaded == 0) {
            nverts = chunk * 4;
            data = NULL;
            if (pc_stencil_vb != NULL && nverts != 0) {
                size = nverts * 16;
                d3dVBLock(0, size, &data, 0x2000, pc_stencil_vb);
                if (data != NULL) {
                    memcpy(data, (char *)pc_stencil_vertices + start * 64, size);
                    d3dVBUnlock(pc_stencil_vb);
                }
            }
            if (multi == 0) {
                pc_stencil_uploaded = 1;
            }
        }
        if (pc_stencil_vb != NULL && pc_stencil_ib != NULL) {
            d3dSetStreamSource(0, pc_stencil_vb, 0, 0x10);
            d3dSetIndices(pc_stencil_ib);
            d3dDrawIndexedPrimitive(4, 0, 0, chunk * 6, 0, chunk * 6 / 3);
        }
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
