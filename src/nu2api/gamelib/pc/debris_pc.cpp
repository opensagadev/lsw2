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

extern "C" void DebrisCreateD3DBuffers(void) {
    DebrisReleaseD3DBuffers();
    d3dCreateVertexBuffer(0x258000, 0x208, 0, 0, (void **)&debris_vb);
    d3dCreateTexture(pc_display.pp.BackBufferWidth >> 1, pc_display.pp.BackBufferHeight >> 1, 1, 1, 0x15, 0, (void **)&debris_rt_texture);
    debris_rt_texture->GetSurfaceLevel(0, &debris_rt_surface);
}

extern "C" {
    extern float pc_unknown_351a510[16];
    extern int pc_app_active;
    extern int pc_render_inactive;
    void PCSetVertexDeclaration(int type);
    void PCCopyBackBuffer(IDirect3DSurface9 *surface);
}
extern IDirect3DTexture9 *pc_debris_glass_texture; /* d3dCalls.cpp */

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
