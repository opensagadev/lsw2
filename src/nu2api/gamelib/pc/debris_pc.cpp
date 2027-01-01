// from matohero src/nu2api/gamelib/pc/debris_d3d.cpp and src/nu2api/gamelib/pc/debris_pc.c
#include "common.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nu3d/d3dx9_api.h"
extern "C" {
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
}

#include <string.h>

IDirect3DTexture9 *debris_rt_texture;

IDirect3DSurface9 *debris_rt_surface;

IDirect3DVertexBuffer9 *debris_vb;

/* A box the particles repeat in: its corner and its size. */
extern "C" {
    NUVEC NuRndrDebBase;
    NUVEC NuRndrDebRange;
}

/* The matrix the batch's particles are placed with. */
NUMTX debris_mtx;

static int debris_nbatches = 0;

static float debris_zclip_div = 2.0f;
float g_unk0065374c = 10.0f;
float g_unk00653750 = 10.0f;
float g_unk00653754 = 0.05f;
static float debris_gravity_scale = 1.89f;

extern "C" unsigned char g_unk0369d4f8;

extern "C" void NuRndrUpdateCameraPlane(void) {
    NUCAMERA cam;

    NuCameraGet(&cam);
    ed_camera_plane[0] = cam.mtx._20;
    ed_camera_plane[1] = cam.mtx._21;
    ed_camera_plane[2] = cam.mtx._22;
    ed_camera_plane[3] = -(cam.mtx._32 * cam.mtx._22 + cam.mtx._31 * cam.mtx._21 + cam.mtx._30 * cam.mtx._20);
}

/* Wraps a position into the box, so particles loop around the camera. */
extern "C" void DebrisWrapPosition(NUVEC *pos) {
    float fx;
    float fy;
    float fz;

    pos->x = (pos->x - NuRndrDebBase.x) / NuRndrDebRange.x;
    pos->y = (pos->y - NuRndrDebBase.y) / NuRndrDebRange.y;
    pos->z = (pos->z - NuRndrDebBase.z) / NuRndrDebRange.z;
    pos->x -= (float)((int)(pos->x + 65536.0f) - 0x10000);
    pos->y -= (float)((int)(pos->y + 65536.0f) - 0x10000);
    pos->z -= (float)((int)(pos->z + 65536.0f) - 0x10000);
    pos->x = pos->x * NuRndrDebRange.x + NuRndrDebBase.x;
    pos->y = pos->y * NuRndrDebRange.y + NuRndrDebBase.y;
    pos->z = pos->z * NuRndrDebRange.z + NuRndrDebBase.z;
}

extern "C" void DebrisReleaseD3DBuffers(void) {
    if (debris_rt_surface) {
        debris_rt_surface->Release();
        debris_rt_surface = 0;
    }
    if (debris_rt_texture) {
        debris_rt_texture->Release();
        debris_rt_texture = 0;
    }
    if (debris_vb) {
        debris_vb->Release();
        debris_vb = 0;
    }
}

/* Fills a DMA particle type's 64 quads from its effect type: for each quad, the size,
 * rotation, jitter and colour at that point of the effect's life. Takes a DMA type from
 * the pool the first time. */
extern "C" void GenericDebinfoDmaTypeUpdate(debinftype *debinfo) {
    PartHeader *Header;
    PartList *PartData;
    int i;
    int j;
    float time;
    float dt;
    float tt;
    float vr;
    float vg;
    float vb;
    float va;
    float vw;
    float vh;
    float vrot;
    float vjx;
    float vjy;
    float *sinv;
    float *cosv;
    float f;
    float wq;
    float hq;
    float hh;
    float ca;
    float sb;
    float cc;
    float cd;
    float se;
    float ce;
    float x0;
    float y0;
    float x1;
    float y1;

    if (freeDmaDebType == EDPP_MAX_DMADEBTYPES) {
        return;
    }
    if (debinfo->DmaDebTypePointer == NULL) {
        debinfo->DmaDebTypePointer = DmaDebTypes[freeDmaDebType];
        freeDmaDebType++;
    }
    Header = (PartHeader *)debinfo->DmaDebTypePointer;
    Header->ZClip = debinfo->grav;
    Header->u0 = (float)((unsigned int)(int)debinfo->u1 & 0x1ff) * 0.003921569f;
    Header->v0 = (float)((unsigned int)(int)debinfo->v1 & 0x1ff) * 0.003921569f;
    Header->u1 = (float)((unsigned int)(int)debinfo->u2 & 0x1ff) * 0.003921569f;
    Header->v1 = (float)((unsigned int)(int)debinfo->v2 & 0x1ff) * 0.003921569f;
    for (i = 0; i < 64; i++) {
        vh = 0.0f;
        vw = 0.0f;
        vrot = 0.0f;
        va = 0.0f;
        vb = 0.0f;
        vg = 0.0f;
        vr = 0.0f;
        time = (float)i / 64.0f;
        for (j = 0; j < 7; j++) {
            if (debinfo->wslot[j].t <= time && debinfo->wslot[j + 1].t >= time) {
                dt = debinfo->wslot[j + 1].t - debinfo->wslot[j].t;
                tt = time - debinfo->wslot[j].t;
                if (tt == 0.0f) {
                    vw = debinfo->wslot[j].w;
                } else {
                    vw = (debinfo->wslot[j + 1].w - debinfo->wslot[j].w) * (tt / dt) + debinfo->wslot[j].w;
                }
                break;
            }
        }
        for (j = 0; j < 7; j++) {
            if (debinfo->hslot[j].t <= time && debinfo->hslot[j + 1].t >= time) {
                dt = debinfo->hslot[j + 1].t - debinfo->hslot[j].t;
                tt = time - debinfo->hslot[j].t;
                if (tt == 0.0f) {
                    vh = debinfo->hslot[j].h;
                } else {
                    vh = (debinfo->hslot[j + 1].h - debinfo->hslot[j].h) * (tt / dt) + debinfo->hslot[j].h;
                }
                break;
            }
        }
        for (j = 0; j < 7; j++) {
            if (debinfo->rotslot[j].t <= time && debinfo->rotslot[j + 1].t >= time) {
                dt = debinfo->rotslot[j + 1].t - debinfo->rotslot[j].t;
                tt = time - debinfo->rotslot[j].t;
                if (tt == 0.0f) {
                    vrot = debinfo->rotslot[j].r;
                } else {
                    vrot = (debinfo->rotslot[j + 1].r - debinfo->rotslot[j].r) * (tt / dt) + debinfo->rotslot[j].r;
                }
                break;
            }
        }
        vjx = NU_SIN_LUT((int)(time * debinfo->jibxfreq * 65536.0f)) * debinfo->jibxamp;
        vjy = NU_SIN_LUT((int)(time * debinfo->jibyfreq * 65536.0f)) * debinfo->jibyamp;
        PartData = &((PartHeader *)debinfo->DmaDebTypePointer)->Data[i];
        vw = vw * 0.8f;
        vh = vh * 0.8f;
        cosv = &NuTrigTable[((int)(vrot + 16384.0f) >> 1) & 0x7fff];
        wq = vw / 4.0f;
        ca = wq * *cosv;
        sinv = &NuTrigTable[((int)vrot >> 1) & 0x7fff];
        hq = vh / 4.0f;
        sb = hq * *sinv;
        x0 = vjx - (sb + ca);
        cc = wq * *sinv;
        cd = hq * *cosv;
        y0 = cc - cd + vjy;
        x1 = (ca - sb) + vjx;
        y1 = vjy - (cd + cc);
        hh = vh / 2.0f;
        se = hh * *sinv;
        ce = hh * *cosv;
        PartData->p0.x = x0 / 2048.0f;
        PartData->p0.y = y0 / 2048.0f;
        PartData->p0.z = 0.0f;
        PartData->p1.x = x1 / 2048.0f;
        PartData->p1.y = y1 / 2048.0f;
        PartData->p1.z = 0.0f;
        PartData->p2.x = (se + x1) / 2048.0f;
        PartData->p2.y = (ce + y1) / 2048.0f;
        PartData->p2.z = 0.0f;
        for (j = 0; j < 7; j++) {
            if (debinfo->colslot[j].t <= time && debinfo->colslot[j + 1].t >= time) {
                dt = debinfo->colslot[j + 1].t - debinfo->colslot[j].t;
                tt = time - debinfo->colslot[j].t;
                if (tt == 0.0f) {
                    vr = debinfo->colslot[j].r;
                    vg = debinfo->colslot[j].g;
                    vb = debinfo->colslot[j].b;
                } else {
                    vr = (float)(debinfo->colslot[j + 1].r - debinfo->colslot[j].r) * (tt / dt) + debinfo->colslot[j].r;
                    vg = (float)(debinfo->colslot[j + 1].g - debinfo->colslot[j].g) * (tt / dt) + debinfo->colslot[j].g;
                    vb = (float)(debinfo->colslot[j + 1].b - debinfo->colslot[j].b) * (tt / dt) + debinfo->colslot[j].b;
                }
                break;
            }
        }
        vr = vr * 2.0f;
        if (vr > 255.0) {
            vr = 255.0f;
        }
        vg = vg * 2.0f;
        if (vg > 255.0) {
            vg = 255.0f;
        }
        vb = vb * 2.0f;
        if (vb > 255.0) {
            vb = 255.0f;
        }
        for (j = 0; j < 7; j++) {
            if (debinfo->alpslot[j].t <= time && debinfo->alpslot[j + 1].t >= time) {
                dt = debinfo->alpslot[j + 1].t - debinfo->alpslot[j].t;
                tt = time - debinfo->alpslot[j].t;
                if (tt == 0.0f) {
                    va = debinfo->alpslot[j].a;
                } else {
                    va = (debinfo->alpslot[j + 1].a - debinfo->alpslot[j].a) * (tt / dt) + debinfo->alpslot[j].a;
                }
                break;
            }
        }
        PartData->colour = ((((int)va << 8 | (int)vr) << 8 | (int)vg) << 8) | (int)vb;
    }
}

extern "C" void *DebrisInitChunk(void *buffer, int *size) {
    VARIPTR buff;
    uv1deb *deb;

    union {
        unsigned int u32[4];
        u16 u16[8];
    } giftag[2];

    int lp;

    buff.voidptr = buffer;
    buff = vpDmaTag_EndEx(buff, 0, 0x60418000);
    giftag[0].u32[0] = 0x8020;
    giftag[0].u32[1] = 0;
    giftag[0].u32[2] = 0x35353531;
    giftag[0].u32[3] = 5;
    *buff.u32++ = giftag[0].u32[0];
    *buff.u32++ = giftag[0].u32[1];
    *buff.u32++ = giftag[0].u32[2];
    *buff.u32++ = giftag[0].u32[3];
    deb = (uv1deb *)buff.voidptr;
    for (lp = 0; lp < 32; lp++) {
        deb->x = 1.0f;
        deb->y = 2.0f;
        deb->z = 3.0f;
        deb->mx = 4.0f;
        deb->my = 5.0f;
        deb->mz = 6.0f;
        deb->time = -1.0f;
        deb->etime = 128.0f;
        deb++;
    }
    buff.voidptr = deb;
    *buff.u32++ = 0x17000000;
    buff = vpDmaTag_End(buff);
    *size = (int)(buff.intaddr - (unsigned int)buffer);
    return buffer;
}

extern "C" void *DebrisInitDmaDebType(void *buffer, int *size) {
    PartHeader *hdr;
    PartList *PartData;
    VARIPTR buff;
    int lp;

    hdr = (PartHeader *)buffer;
    buff.voidptr = buffer;
    vpDmaTag_EndEx(buff, 0, 0);
    buff.intaddr = (unsigned int)&hdr->DmaBody[0];
    vpDmaTag_End(buff);
    buff.intaddr = (unsigned int)&hdr->DmaBody[0];
    vpDmaTag_EndEx(buff, 0, 0);
    hdr->v0 = 72.0f;
    hdr->v1 = 72.0f;
    hdr->ZClip = 0.0f;
    hdr->u0 = 56.0f;
    hdr->u1 = 200.0f;
    PartData = hdr->Data;
    for (lp = 0; lp < 64; lp++) {
        PartData++;
    }
    buff.voidptr = PartData;
    buff = vpDmaTag_End(buff);
    *size = (int)(buff.intaddr - (unsigned int)buffer);
    return hdr;
}

/* Transforms a point by the batch's matrix. */
extern "C" void DebrisTransformPoint(NUVEC *out, NUVEC *in) {
    NUMTX *matrix = &debris_mtx;
    out->x = ((matrix->_00 * in->x + matrix->_10 * in->y) + matrix->_20 * in->z) + matrix->_30;
    out->y = ((matrix->_01 * in->x + matrix->_11 * in->y) + matrix->_21 * in->z) + matrix->_31;
    out->z = ((matrix->_02 * in->x + matrix->_12 * in->y) + matrix->_22 * in->z) + matrix->_32;
}

extern "C" void DebrisCreateD3DBuffers(void) {
    DebrisReleaseD3DBuffers();
    d3dCreateVertexBuffer(0x258000, 0x208, 0, 0, (void **)&debris_vb);
    d3dCreateTexture(pc_display.pp.BackBufferWidth >> 1, pc_display.pp.BackBufferHeight >> 1, 1, 1, 0x15, 0, (void **)&debris_rt_texture);
    debris_rt_texture->GetSurfaceLevel(0, &debris_rt_surface);
}

extern "C" {
    extern int pc_app_active;
    extern int pc_render_inactive;
    void PCSetVertexDeclaration(int type);
    void PCCopyBackBuffer(IDirect3DSurface9 *surface);
}
extern IDirect3DTexture9 *pc_debris_glass_texture;
extern D3DXMATRIX g_unk036ae478;

/* Draws the queued particles (debris_batches, whose vertices are in debris_verts): the
 * ordinary batches with the particle effect's texture technique, then, with shader model 1,
 * the glass ones against the render target the back buffer was copied to; and empties the
 * queue. */
extern "C" void NuRndrFlushPrims(void) {
    ID3DXEffect *fx;
    int i;
    UINT pass;
    void *data;

    if (!pc_app_active && !pc_render_inactive) {
        debris_nverts = 0;
        debris_nbatches = 0;
        return;
    }
    if (NULL == debris_vb) {
        DebrisCreateD3DBuffers();
    }
    if (debris_nverts == 0) {
        return;
    }
    fx = pc_effects[4].FUN_00547bf0();
    if (fx == NULL) {
        debris_nverts = 0;
        debris_nbatches = 0;
        return;
    }
    debris_vb->Lock(0, debris_nverts * sizeof(DEBRISVTX), &data, 0x2000);
    memcpy(data, debris_verts, debris_nverts * sizeof(DEBRISVTX));
    debris_vb->Unlock();
    d3dSetStreamSource(0, debris_vb, 0, sizeof(DEBRISVTX));
    PCSetVertexDeclaration(0x14);
    if (debris_glass_used) {
        PCCopyBackBuffer(debris_rt_surface);
    }
    if (shader_model == 0) {
        fx->SetMatrixTranspose("mtxView", (D3DMATRIX *)NuCameraGetViewMtx());
        fx->SetMatrixTranspose("mtxProjection", (D3DMATRIX *)NuCameraGetProjectionMtx());
        fx->SetMatrixTranspose("mtxWorld", &g_unk036ae478);
    } else {
        fx->SetMatrix("mtxViewProjection", (D3DMATRIX *)NuCameraGetVPMtx());
        fx->SetMatrix("mtxWorld", &g_unk036ae478);
    }
    d3dSetRenderState(0xa8, 0xf);
    d3dSetTransform(0x100, (D3DMATRIX *)&numtx_identity);
    if (shader_model == 0) {
        fx->SetTechnique("TECHNIQUE_TEXTURE");
    } else {
        fx->SetTechnique("Textured");
    }
    UINT npasses;
    fx->Begin(&npasses, 1);
    for (pass = 0; pass < npasses; pass++) {
        fx->BeginPass(pass);
        for (i = 0; i < debris_nbatches; i++) {
            if (!debris_batches[i].glass && debris_batches[i].nverts > 0) {
                NuTexSetMtl(&debris_batches[i].mtl);
                NuMtlSetRenderStates(&debris_batches[i].mtl);
                d3dSetRenderState(0xe, 0);
                if (shader_model == 0) {
                    if (debris_batches[i].mtl.tid & (i16)0x8000) {
                        d3dSetTexture(0, (IDirect3DBaseTexture9 *)debris_batches[i].mtl.anim_textures[debris_batches[i].mtl.tid & 0x7fff]);
                    } else {
                        d3dSetTexture(0, (IDirect3DBaseTexture9 *)NuTexGetD3DTexture(debris_batches[i].mtl.tid));
                    }
                } else {
                    if (debris_batches[i].mtl.tid & (i16)0x8000) {
                        fx->SetTexture("textureDiffuse", debris_batches[i].mtl.anim_textures[debris_batches[i].mtl.tid & 0x7fff]);
                    } else {
                        fx->SetTexture("textureDiffuse", NuTexGetD3DTexture(debris_batches[i].mtl.tid));
                    }
                }
                fx->CommitChanges();
                d3dDrawPrimitive(4, debris_batches[i].start, debris_batches[i].nverts / 3);
            }
        }
        fx->EndPass();
    }
    fx->End();
    if (shader_model != 0) {
        d3dSetSamplerState(0, 1, 3);
        d3dSetSamplerState(0, 2, 3);
        d3dSetSamplerState(1, 1, 3);
        d3dSetSamplerState(1, 2, 3);
        d3dSetSamplerState(2, 1, 3);
        d3dSetSamplerState(2, 2, 3);
        d3dSetSamplerState(3, 1, 3);
        d3dSetSamplerState(3, 2, 3);
        fx->SetTexture("textureGlassFallOff", pc_debris_glass_texture);
        fx->SetTexture("textureDiffuse", debris_rt_texture);
        fx->SetTechnique("Glass_Textured");
        fx->Begin(&npasses, 1);
        for (pass = 0; pass < npasses; pass++) {
            fx->BeginPass(pass);
            for (i = 0; i < debris_nbatches; i++) {
                if (debris_batches[i].glass && debris_batches[i].nverts > 0) {
                    NuMtlSetRenderStates(&debris_batches[i].mtl);
                    NuMtlSetAlphaTest(&debris_batches[i].mtl);
                    d3dSetRenderState(0xe, 0);
                    fx->CommitChanges();
                    d3dDrawPrimitive(4, debris_batches[i].start, debris_batches[i].nverts / 3);
                }
            }
            fx->EndPass();
        }
        fx->End();
    }
    d3dSetVertexShader(0);
    d3dSetPixelShader(0);
    debris_nverts = 0;
    debris_nbatches = 0;
    d3dSetRenderState(0xe, 1);
    debris_glass_used = 0;
}

extern "C" uv1deb *NuPartDrawBatch(int qwc, void *start, PartHeader *hdr, NUMTL *mtl, float ltime, NUMTX *mtx, float distortx,
                                   float distorty, int mode, float camcutoff) {
    D3DXMATRIX scale;
    uv1deb *deb;
    PartList *quad;
    NUVEC *pp;
    NUVEC pa;
    NUVEC pb;
    NUVEC pc;
    NUVEC pd;
    NUVEC pos;
    float g;
    float zclip;
    unsigned int colour;
    float dt;
    float dist;
    float tx;
    float ty;
    float tz;
    float u0;
    float v0;
    float u1;
    float v1;
    int idx;
    int cur;
    int nverts;
    int vert;
    int i;
    char same = 0;
    char used;

    if (g_unk0369d4f8 & 2) {
        return NULL;
    }
    deb = (uv1deb *)((char *)start + 0x20);
    g = hdr->ZClip;
    g = g / debris_zclip_div;
    D3DXMatrixScaling(&scale, distortx * 25.0f, distorty * 25.0f, 1.0f);
    NuMtxCalcDebrisFaceOn(&debris_mtx);
    u0 = hdr->u0;
    v0 = hdr->v0;
    u1 = hdr->u1;
    v1 = hdr->v1;
    if (debris_nbatches > 0) {
        same = 1;
        if (debris_batches[debris_nbatches - 1].mtl.tid != mtl->tid) {
            same = 0;
        }
        if (debris_batches[debris_nbatches - 1].mtl.fxid != mtl->fxid) {
            same = 0;
        }
        if (debris_batches[debris_nbatches - 1].mtl.sort_pri != mtl->sort_pri) {
            same = 0;
        }
        if (mtl->attrib.alpha != debris_batches[debris_nbatches - 1].mtl.attrib.alpha) {
            same = 0;
        }
        if (mtl->attrib.zmode != debris_batches[debris_nbatches - 1].mtl.attrib.zmode) {
            same = 0;
        }
        if (mtl->attrib.uvmode != debris_batches[debris_nbatches - 1].mtl.attrib.uvmode) {
            same = 0;
        }
        if (mtl->attrib.cull != debris_batches[debris_nbatches - 1].mtl.attrib.cull) {
            same = 0;
        }
        if (mtl->attrib.afail != debris_batches[debris_nbatches - 1].mtl.attrib.afail) {
            same = 0;
        }
        if (mtl->attrib.atst != debris_batches[debris_nbatches - 1].mtl.attrib.atst) {
            same = 0;
        }
        if (debris_batches[debris_nbatches - 1].glass != (char)(mtl->fxid == 0x82)) {
            same = 0;
        }
        if (debris_batches[debris_nbatches - 1].distortx != distortx) {
            same = 0;
        }
        if (debris_batches[debris_nbatches - 1].distorty != distorty) {
            same = 0;
        }
        if (same) {
            cur = debris_nbatches - 1;
            if (cur >= 0x200) {
                return deb;
            }
        }
    }
    if (!same) {
        cur = debris_nbatches;
        if (debris_nbatches >= 0x200) {
            return deb;
        }
        debris_batches[cur].start = debris_nverts;
        memcpy(&debris_batches[cur].mtl, mtl, sizeof(NUMTL));
        debris_batches[cur].nverts = 0;
        if (mtl->fxid == 0x82) {
            debris_glass_used = 1;
            debris_batches[cur].glass = 1;
        } else {
            debris_batches[cur].glass = 0;
        }
        debris_batches[cur].distortx = distortx;
        debris_batches[cur].distorty = distorty;
    }
    nverts = debris_nverts;
    vert = nverts;
    used = 0;
    for (i = 0x20; i != 0; i--) {
        dt = ltime - deb->time;
        idx = (int)(dt * deb->etime);
        if ((idx & 0xffffffc0) == 0) {
            used = 1;
            pos.x = dt * deb->mx + deb->x;
            pos.y = ((debris_gravity_scale * dt) * dt * g + (deb->my * dt)) + deb->y;
            pos.z = dt * deb->mz + deb->z;
            tx = pos.x * mtx->_00 + pos.y * mtx->_10 + pos.z * mtx->_20;
            ty = pos.x * mtx->_01 + pos.y * mtx->_11 + pos.z * mtx->_21;
            tz = pos.x * mtx->_02 + pos.y * mtx->_12 + pos.z * mtx->_22;
            debris_mtx._30 = tx + mtx->_30;
            debris_mtx._31 = ty + mtx->_31;
            debris_mtx._32 = tz + mtx->_32;
            if (mode == 6) {
                DebrisWrapPosition((NUVEC *)&debris_mtx._30);
            }
            dist = ed_camera_plane[0] * debris_mtx._30 + ed_camera_plane[1] * debris_mtx._31 + ed_camera_plane[2] * debris_mtx._32 +
                   ed_camera_plane[3];
            if (dist < camcutoff) {
                deb++;
                continue;
            }
            quad = &hdr->Data[idx];
            colour = quad->colour;
            pp = &quad->p0;
            DebrisTransformPoint(&pa, pp);
            pp++;
            debris_verts[nverts].pos = pa;
            debris_verts[vert].diffuse = colour;
            if (mtl->fxid == 0x82) {
                debris_verts[vert].u = 0.0f;
                debris_verts[vert].v = 1.0f;
            } else {
                debris_verts[vert].u = u1;
                debris_verts[vert].v = v1;
            }
            debris_nverts++;
            nverts++;
            vert++;
            DebrisTransformPoint(&pb, pp);
            pp++;
            debris_verts[nverts].pos = pb;
            debris_verts[vert].diffuse = colour;
            if (mtl->fxid == 0x82) {
                debris_verts[vert].u = 0.0f;
                debris_verts[vert].v = 0.0f;
            } else {
                debris_verts[vert].u = u1;
                debris_verts[vert].v = v0;
            }
            debris_nverts++;
            nverts++;
            vert++;
            DebrisTransformPoint(&pc, pp);
            pp++;
            debris_verts[nverts].pos = pc;
            debris_verts[vert].diffuse = colour;
            if (mtl->fxid == 0x82) {
                debris_verts[vert].u = 1.0f;
                debris_verts[vert].v = 0.0f;
            } else {
                debris_verts[vert].u = u0;
                debris_verts[vert].v = v0;
            }
            debris_nverts++;
            nverts++;
            vert++;
            debris_verts[nverts].pos = pa;
            debris_verts[vert].diffuse = colour;
            if (mtl->fxid == 0x82) {
                debris_verts[vert].u = 0.0f;
                debris_verts[vert].v = 1.0f;
            } else {
                debris_verts[vert].u = u1;
                debris_verts[vert].v = v1;
            }
            debris_nverts++;
            nverts++;
            vert++;
            debris_verts[nverts].pos = pc;
            debris_verts[vert].diffuse = colour;
            if (mtl->fxid == 0x82) {
                debris_verts[vert].u = 1.0f;
                debris_verts[vert].v = 0.0f;
            } else {
                debris_verts[vert].u = u0;
                debris_verts[vert].v = v0;
            }
            debris_nverts++;
            nverts++;
            vert++;
            pd.x = (pc.x - pb.x) + pa.x;
            pd.y = (pc.y - pb.y) + pa.y;
            pd.z = (pc.z - pb.z) + pa.z;
            debris_verts[nverts].pos = pd;
            debris_verts[vert].diffuse = colour;
            if (mtl->fxid == 0x82) {
                debris_verts[vert].u = 1.0f;
                debris_verts[vert].v = 1.0f;
            } else {
                debris_verts[vert].u = u0;
                debris_verts[vert].v = v1;
            }
            debris_nverts++;
            nverts++;
            vert++;
            debris_batches[cur].nverts += 6;
        }
        deb++;
    }
    if (used && !same) {
        debris_nbatches++;
        if (debris_nbatches >= 0x200) {
            return deb;
        }
    }
    return deb;
}

/* Draws a chunk of particles by walking its DMA chain: each tag's batch goes to
 * NuPartDrawBatch, the chain's end tag draws a full batch of 32 and stops. */
extern "C" void NuPartDrawChunk(void *chunk, PartHeader *hdr, NUMTL *mtl, float ltime, NUMTX *mtx, int mode, float distortx, float distorty,
                                float cutoff, float camcutoff) {
    u16 *tag;
    u16 *start;
    u16 *next;
    int done;
    int n;

    *(int *)&hdr->grav = *(int *)&ltime;
    tag = (u16 *)chunk;
    start = tag;
    done = 0;
    n = 0;
    do {
        next = *(u16 **)(tag + 2);
        switch (*((unsigned char *)tag + 3) >> 4) {
            case 0:
            case 3:
            case 4:
            case 5:
                break;
            case 2:
                if (next != 0) {
                    NuPartDrawBatch(*tag, start, hdr, mtl, ltime, mtx, distortx, distorty, mode, camcutoff);
                    start = next;
                    tag = next;
                }
                break;
            case 6:
                NuPartDrawBatch(0x20, start, hdr, mtl, ltime, mtx, distortx, distorty, mode, camcutoff);
            case 7:
                done = 1;
                break;
            default:
                done = 1;
        }
        n++;
    } while (n <= 0x100 && !done);
}

extern "C" void Unk_00549400(void) {
}

extern "C" void Unk_00549410(void) {
}
