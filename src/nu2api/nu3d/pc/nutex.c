// from matohero src/nu2api/nu3d/pc/nutex.c
#include "nu2api/nu3d/nutex.h"

#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/nustring.h"

#include <string.h>

void NudxTx_GetTextureSurface(void *tex, int level, void **surface);
void NudxTx_CreateTexture(int format, int width, int height, int levels, int rendertarget, void **tex);
void d3dSetRenderTarget(int index, void *surface);
void d3dClear(int count, void *rects, int flags, unsigned int colour, float z, int stencil);
void PCFrameLock(void);
void PCFrameUnlock(void);
void d3dRelease(void **obj);
void d3dSetTexture(int stage, void *texture);
void d3dSetTextureStageState(int stage, int type, int value);
void d3dCreateTextureFromMemory(void *data, int size, void **tex);

/* The Direct3D 9 surface description (layout of D3DSURFACE_DESC). */
typedef struct d3dsurface_desc_pc_s {
    int Format;
    int Type;
    int Usage;
    int Pool;
    int MultiSampleType;
    int MultiSampleQuality;
    int Width;
    int Height;
} D3DSURFACE_DESC_PC;

D3DSURFACE_DESC_PC *NudxTx_GetTextureDesc(void *tex, int level);

int gs_botfree;

static int reserve_stack[256];

int nutex_alloc_cnt;

static int nutex_reserve_sp;

NUSYSTEX tinfo[3000];

static int initialised;

int nutex_max_slot;

typedef struct nutexcomvtbl_s {
    void *QueryInterface;
    void *AddRef;
    unsigned long(__stdcall *Release)(void *self);
} NUTEXCOMVTBL;

typedef struct nutexcomobj_s {
    NUTEXCOMVTBL *lpVtbl;
} NUTEXCOMOBJ;

void NuTexRecreateRenderTargets(void) {
    int i;
    void *surface;

    for (i = 0; i < 2999; i++) {
        if (tinfo[i].d3dtexture == (void *)1 && tinfo[i].unknown_30 != 0 && tinfo[i].usage == 1) {
            NudxTx_CreateTexture(tinfo[i].format, tinfo[i].tex.width, tinfo[i].tex.height, tinfo[i].tex.mmcnt, 1, &tinfo[i].d3dtexture);
            NudxTx_GetTextureSurface(tinfo[i].d3dtexture, 0, &surface);
            d3dSetRenderTarget(0, surface);
            d3dSetRenderState(0xa8, 0xf); /* D3DRS_COLORWRITEENABLE: all */
            d3dClear(0, NULL, 1, 0xff000000, 1.0f, 0);
            d3dSetRenderTarget(0, NULL);
            ((NUTEXCOMOBJ *)surface)->lpVtbl->Release(surface);
        }
    }
}

int NuTexCreateNative(NUTEX *tex) {
    int i;
    int id;
    int size;
    D3DSURFACE_DESC_PC *desc;

    size = NUTEX_NATIVE_SIZE(tex) + 0x80; /* the DDS file's header and its top level (NUTEX_NATIVE) */
    for (i = 0; i < 3000; i++) {
        if (tinfo[i].d3dtexture == NULL) {
            goto found;
        }
    }
    id = 3000;
    goto alloc;
found:
    if (i > nutex_max_slot) {
        nutex_max_slot = i;
    }
    id = i;
alloc:
    memset(&tinfo[id], 0, sizeof(NUSYSTEX));
    d3dCreateTextureFromMemory(tex, size, &tinfo[id].d3dtexture);
    tinfo[id].tex.bits = NULL;
    tinfo[id].unknown_30 = 0;
    if (tinfo[id].d3dtexture == NULL) {
        return 0;
    }
    desc = NudxTx_GetTextureDesc(tinfo[id].d3dtexture, 0);
    if (desc != NULL) {
        tinfo[id].tex.width = desc->Width;
        tinfo[id].tex.height = desc->Height;
        tinfo[id].format = desc->Format;
        tinfo[id].usage = desc->Usage;
    } else {
        tinfo[id].tex.width = 0;
        tinfo[id].tex.height = 0;
        tinfo[id].format = 0;
        tinfo[id].usage = 0;
    }
    nutex_alloc_cnt++;
    return id + 1;
}

NUSYSTEX *NuTexGetSysTex(int tid) {
    return &tinfo[tid - 1];
}

int NuTexUnRef(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        return --tinfo[id].ref;
    }
    return 0;
}

int NuTexPixelBits(int type);

int NuTexImageSize(int type, int width, int height) {
    return NuTexPixelBits(type) * width * height / 8;
}

void *NuTexGetD3DTexture(int tid) {
    return tinfo[tid - 1].d3dtexture;
}

void NuTexSetStageTexture(int stage, int tid) {
    if (tid < 3000 && tid >= 0) {
        d3dSetTexture(stage, tinfo[tid - 1].d3dtexture);
    }
}

/* Reserves bytes of texture memory (in 256-byte blocks, 32-block aligned) and returns
 * its address, or 0 when the stack of reservations is full. */
int NuTexReserveEx(int bytes, int *reserveid) {
    int addr;

    if (nutex_reserve_sp >= 256) {
        return 0;
    }
    reserve_stack[nutex_reserve_sp++] = gs_botfree;
    gs_botfree = (gs_botfree + 31) & ~31;
    addr = gs_botfree;
    gs_botfree += (bytes + 255) / 256;
    return addr;
}

void NuTexUnReserveEx(int *reserveid) {
    if (nutex_reserve_sp != 0) {
        gs_botfree = reserve_stack[--nutex_reserve_sp];
    }
}

int NuTexTypeFlag(int tid) {
    if (tid > 0) {
        switch (tinfo[tid - 1].tex.type) {
            case NUTEX_RGB16:
            case NUTEX_RGBA16:
            case NUTEX_RGB24:
            case NUTEX_RGBA32:
            case NUTEX_PAL4:
            case NUTEX_PAL8:
            case NUTEX_PAL4_S:
            case NUTEX_PAL8_S:
            case NUTEX_RT8:
            case NUTEX_RTT8:
            case NUTEX_RT8H:
            case NUTEX_RT32:
            case NUTEX_RT24:
            case NUTEX_RT16:
            case NUTEX_RTT32:
            case NUTEX_RTT24:
            case NUTEX_RTT16:
            case NUTEX_RZT32:
            case NUTEX_RZT24:
            case NUTEX_RZT16:
            case NUTEX_NUMTEXTURETYPES:
                return 0x40000;
            case NUTEX_NRMBUMP8:
            case NUTEX_RTT8H:
            case NUTEX_RTT16S:
                return 0;
        }
    }
    return 0;
}

void NuTexReleaseForReset(void) {
    int i;

    for (i = 0; i < 2999; i++) {
        if (tinfo[i].d3dtexture != NULL && tinfo[i].unknown_30 != 0) {
            NuTexReleaseD3D(i + 1);
            tinfo[i].d3dtexture = (void *)1;
        }
    }
}

int NuTexCreateFromDDS(char *fname) {
    int i;
    int id;
    D3DSURFACE_DESC_PC *desc;

    for (i = 0; i < 3000; i++) {
        if (tinfo[i].d3dtexture == NULL) {
            goto found;
        }
    }
    id = 3000;
    goto alloc;
found:
    if (i > nutex_max_slot) {
        nutex_max_slot = i;
    }
    id = i;
alloc:
    memset(&tinfo[id], 0, sizeof(NUSYSTEX));
    tinfo[id].d3dtexture = NuTexLoadDDS(fname, 21);
    tinfo[id].tex.bits = NULL;
    tinfo[id].unknown_30 = 0;
    if (tinfo[id].d3dtexture == NULL) {
        return 0;
    }
    desc = NudxTx_GetTextureDesc(tinfo[id].d3dtexture, 0);
    if (desc != NULL) {
        tinfo[id].tex.width = desc->Width;
        tinfo[id].tex.height = desc->Height;
        tinfo[id].format = desc->Format;
        tinfo[id].usage = desc->Usage;
    } else {
        tinfo[id].tex.width = 0;
        tinfo[id].tex.height = 0;
        tinfo[id].format = 0;
        tinfo[id].usage = 0;
    }
    nutex_alloc_cnt++;
    return id + 1;
}

int NuTexRead(char *fname, VARIPTR *buff, VARIPTR buffend) {
    char filename[1024];

    NuStrFixExt(filename, fname, "dds", sizeof(filename));
    return NuTexCreateFromDDS(filename);
}
