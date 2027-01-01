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

/* Draws an item with an effect that needs no extra passes: in a special mode if its
 * material's byte 0x9e is 0xff, one draw call a pass. */

void Unk_0057f250(void) {
}

extern "C" void PCRndrDrawItem(NURNDRITEM *item) {
    unsigned int passes;
    unsigned int i;
    int stencil;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    i = 0;
    if (item->unknown_20->vb[0] != 0) {
        d3dSetStreamSource(0, (void *)item->unknown_20->vb[0], item->unknown_20->prim->vtxcount * NuPCVertexSize(item->unknown_20->vtxtype),
                           NuPCVertexSize(item->unknown_20->vtxtype));
    } else {
        NuError("i don't have a vb");
    }
    if (item->unknown_20->ib != 0) {
        d3dSetIndices((void *)item->unknown_20->ib);
    }
    if ((item->type == 2 || item->type == 3) && item->unknown_34->unknown_1a8 == 0) {
        stencil = 1;
    } else if (item->type == 0 && item->unknown_20 != NULL && item->unknown_20->mtl->attrib.fill) {
        stencil = 1;
    } else {
        stencil = 0;
    }
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (stencil) {
            d3dSetRenderState(0x34, 1);
            d3dSetRenderState(0x37, 3);
            d3dSetRenderState(0x38, 8);
            d3dSetRenderState(0x36, 1);
            d3dSetRenderState(0x39, 0);
        }
        effect = pc_effects[item->effect].effect;
        prim = item->unknown_20->prim;
        effect->Begin(&passes, 1);
        for (i = 0; i < passes; i++) {
            effect->BeginPass(i);
            if (prim->type == 3 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(5, 0, item->unknown_20->nverts - 2);
            } else if (prim->type == 2 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(4, 0, item->unknown_20->nverts / 3);
            } else if (prim->primtype == 4 || prim->primtype == 5) {
                d3dDrawIndexedPrimitive(prim->primtype, 0, prim->minindex, prim->numverts, prim->startindex, prim->primcount);
            } else {
                NuError("unknwon vertex type");
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, effect);
        if (stencil) {
            d3dSetRenderState(0x34, 0);
        }
    }
}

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
            if (prim->primtype < 4) {
                NuError("unknwon vertex type");
            }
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

/* One vertex of a face-on sprite (0x18 bytes; vertex type 0x51: position, colour, uv). */
typedef struct pcfaceonvert_s {
    NUVEC pos;
    unsigned int colour;
    float u;
    float v;
} PCFACEONVERT;

/* The sprites' vertices: six for each sprite of a geometry, drawn together. */
PCFACEONVERT pc_faceon_verts[6000];

/* Sets the effect's diffuse texture from a material's texture id (0: the white texture;
 * bit 15: one of the material's animated textures). */
#define SET_DIFFUSE_TEXTURE(fx, mtl)                                                                                                       \
    if ((mtl)->tid != 0) {                                                                                                                 \
        if ((mtl)->tid & (short)0x8000) {                                                                                                  \
            (fx)->SetTexture("textureDiffuse", (mtl)->anim_textures[(mtl)->tid & 0x7fff]);                                                 \
        } else {                                                                                                                           \
            (fx)->SetTexture("textureDiffuse", NuTexGetD3DTexture((mtl)->tid));                                                            \
        }                                                                                                                                  \
    } else {                                                                                                                               \
        (fx)->SetTexture("textureDiffuse", pc_white_texture);                                                                              \
    }

/* Appends a vertex of the sprite being built (its position, colour and uv). */
#define ADD_VERT(pos_, u_, v_)                                                                                                             \
    pc_faceon_verts[nverts].pos = (pos_);                                                                                                  \
    pc_faceon_verts[nverts].colour = sprite->colour;                                                                                       \
    pc_faceon_verts[nverts].u = (u_);                                                                                                      \
    pc_faceon_verts[nverts].v = (v_);                                                                                                      \
    nverts++;

/* Draws a list of face-on sprite geometries: each sprite is a quad of two triangles facing
 * the camera, sized by the geometry's mean scale. */
extern "C" void PCRndrDrawItemFaceOn(NURNDRITEM *item) {
    NUFACEONGEOM *fgeom;
    ID3DXEffect *effect;
    NUMTL *mtl = NULL;
    NUMTX face;
    NUVEC pos;
    NUVEC rot;
    unsigned int passes;
    DWORD state;
    DWORD state_z;
    float magsqr;
    float magsqr2;
    float scale;
    int nverts;
    int n;
    NUFACEON *sprite;
    NUVEC t;
    float p0x;
    float p0y;
    float p0z;
    float p1x;
    float p1y;
    float p1z;
    float rx;
    float ry;
    float rz;
    float ux;
    float uy;
    float uz;
    float width;
    float height;

    nverts = 0;
    fgeom = (NUFACEONGEOM *)item->unknown_24;
    mtl = fgeom->mtl;
    magsqr = NuVecMagSqr((NUVEC *)((char *)item->unknown_1c + 0x10));
    magsqr2 = NuVecMagSqr((NUVEC *)item->unknown_1c);
    NUMTX mtx = *(NUMTX *)item->unknown_1c;
    mtx._30 = 0.0f;
    mtx._31 = 0.0f;
    mtx._32 = 0.0f;
    scale = (magsqr2 + magsqr) * 0.5f;
    scale = sqrtf(scale) * 0.5f;
    unsigned int pass;
    if (pc_effects[item->effect].effect != NULL) {
        PCSetVertexDeclaration(0x14);
        effect = pc_effects[item->effect].effect;
        pc_effects[item->effect].Begin(item, NULL);
        effect->Begin(&passes, 1);
        if (item->effect != 22 && mtl != NULL) {
            SET_DIFFUSE_TEXTURE(effect, mtl);
        }
        for (pass = 0; pass < passes; pass++) {
            effect->BeginPass(pass);
            if (fgeom != NULL) {
                do {
                    if (fgeom->mtl != mtl) {
                        NuTexSetMtl(fgeom->mtl);
                        NuMtlSetRenderStates(fgeom->mtl);
                        if (22 != item->effect) {
                            SET_DIFFUSE_TEXTURE(effect, ((NUFACEONGEOM *)item->unknown_24)->mtl);
                        }
                        effect->CommitChanges();
                        mtl = fgeom->mtl;
                    }
                    sprite = fgeom->faceons;
                    n = fgeom->nfaceons;
                    while (n > 0) {
                        width = scale * sprite->width;
                        height = scale * sprite->height;
                        NuVecMtxRotate(&rot, &sprite->pos, &mtx);
                        pos.x = rot.x + ((NUMTX *)item->unknown_1c)->_30;
                        pos.y = rot.y + ((NUMTX *)item->unknown_1c)->_31;
                        pos.z = rot.z + ((NUMTX *)item->unknown_1c)->_32;
                        NuMtxCalcCheapFaceOn(&face, &pos);
                        rx = face._00 * width;
                        ux = face._10 * height;
                        ry = face._01 * width;
                        uy = face._11 * height;
                        rz = face._02 * width;
                        uz = face._12 * height;
                        // The corners are built about the sprite's world position, face's translation row
                        t.x = p0x = face._30 - rx + ux;
                        t.y = p0y = face._31 - ry + uy;
                        t.z = p0z = face._32 - rz + uz;
                        ADD_VERT(t, 1.0f, 0.0f);
                        t.x = p1x = rx - ux + face._30;
                        t.y = p1y = ry - uy + face._31;
                        t.z = p1z = rz - uz + face._32;
                        ADD_VERT(t, 0.0f, 1.0f);
                        t.x = face._30 + ux + rx;
                        t.y = face._31 + uy + ry;
                        t.z = face._32 + uz + rz;
                        ADD_VERT(t, 0.0f, 0.0f);
                        t.x = p0x;
                        t.y = p0y;
                        t.z = p0z;
                        ADD_VERT(t, 1.0f, 0.0f);
                        t.x = face._30;
                        t.y = face._31;
                        t.z = face._32;
                        t.x -= ux + rx;
                        t.y -= uy + ry;
                        t.z -= uz + rz;
                        ADD_VERT(t, 1.0f, 1.0f);
                        t.x = p1x;
                        t.y = p1y;
                        t.z = p1z;
                        ADD_VERT(t, 0.0f, 1.0f);
                        sprite++;
                        n--;
                    }
                    NuMtlSetAlphaTest(mtl);
                    if (mtl->attrib.alpha == 10) {
                        if (1 == mtl->attrib.atst) {
                            d3dSetRenderState(15, 1);
                            d3dSetRenderState(25, 7);
                            d3dSetRenderState(24, 0x80);
                        }
                        d3dGetRenderState(14, &state);
                        d3dSetRenderState(14, 1);
                        d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                        d3dSetRenderState(14, state);
                    } else {
                        d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                        if (mtl->attrib.alpha != 0 && mtl->attrib.atst != 1) {
                            d3dGetRenderState(168, &state);
                            d3dGetRenderState(14, &state_z);
                            NuMtlSetAlphaFail(mtl);
                            d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                            d3dSetRenderState(168, state);
                            d3dSetRenderState(14, state_z);
                        }
                    }
                    nverts = 0;
                    fgeom = fgeom->next;
                } while (NULL != fgeom);
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, NULL);
    }
}

extern "C" void PCRndrDrawItemInstanced(NURNDRITEM *item) {
    float *alphas;
    unsigned int passes;
    int n;
    unsigned int i;
    PCEFFECT *fx;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    prim = item->unknown_20->prim;
    D3DXVECTOR4 v(0.0f, 0.0f, 0.0f, 1.0f);
    alphas = (float *)item->unknown_28;
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (item->unknown_20->vb[0] != 0) {
            d3dSetStreamSource(0, (void *)item->unknown_20->vb[0],
                               item->unknown_20->prim->vtxcount * NuPCVertexSize(item->unknown_20->vtxtype),
                               NuPCVertexSize(item->unknown_20->vtxtype));
        } else {
            NuError("i don't have a vb");
        }
        if (item->unknown_20->ib != 0) {
            d3dSetIndices((void *)item->unknown_20->ib);
        } else {
            NuError("i don't have an ib");
        }
        if (item->unknown_20->nverts != 0) {
            effect = pc_effects[item->effect].effect;
            effect->Begin(&passes, 1);
            for (n = 0; n < item->unknown_30; n++) {
                fx = &pc_effects[item->effect];
                fx->effect->SetMatrix(fx->params[PCFX_MTXWORLD].handle, (D3DMATRIX *)&((NUMTX *)item->unknown_1c)[n]);
                if (alphas != NULL) {
                    v.w = alphas[n];
                }
                fx = &pc_effects[item->effect];
                fx->effect->SetVector(fx->params[PCFX_ALPHAANIMUV].handle, (float *)&v);
                for (i = 0; i < passes; i++) {
                    effect->BeginPass(i);
                    d3dDrawIndexedPrimitive(prim->primtype, 0, prim->minindex, prim->numverts, prim->startindex, prim->primcount);
                    effect->EndPass();
                }
            }
            effect->End();
            PCEffectEnd(item, NULL, NULL);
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
    } else {
        NuError("i don't have a vb");
    }
    g = item->unknown_20;
    d3dSetStreamSource(1, (void *)g->vbset->vb[MORPH(item)->vb_a], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(2, (void *)g->vbset->vb[MORPH(item)->vb_b], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(3, (void *)g->vbset->vb_28, NuPCVertexSize(0x1000) * g->prim->vtxcount, NuPCVertexSize(0x1000));
    if (item->unknown_20->ib != 0) {
        d3dSetIndices((void *)item->unknown_20->ib);
    } else {
        NuError("i don't have an ib");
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
            } else {
                NuError("unknwon vertex type");
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, effect);
    }
}
