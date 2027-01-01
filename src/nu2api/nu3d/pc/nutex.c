// from matohero src/nu2api/nu3d/pc/nutex.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nutex.h"

#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/nucore/nustring.h"

#include "nu2api/nucore/nufile.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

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

/* Nothing in the game reads it. */
float g_unk006552e0 = 1.0f;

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

void NudxTx_LockTextureRect(void *tex, int level, void *rect, int flags, void *locked);
void NudxTx_UnlockTextureRect(void *tex, int level);
long __stdcall D3DXFilterTexture(void *tex, void *palette, unsigned int srclevel, unsigned int filter);
long __stdcall D3DXLoadSurfaceFromSurface(void *dst, void *dstpal, void *dstrect, void *src, void *srcpal, void *srcrect,
                                          unsigned int filter, unsigned int colourkey);

/* D3DLOCKED_RECT. */
typedef struct nutexlock_s {
    int pitch;
    void *bits;
} NUTEXLOCK;

typedef union nutexpal_u {
    unsigned int colour;
    unsigned char comp[4];
} NUTEXPAL;

static char g_unk03382568[256];

static unsigned int g_unk03382680[256];

unsigned int NuVecToRGBA(NUVEC *v, float alpha);

int nutex_unknown_348d544;

static char dds_path[256];

void d3dCreateCubeTextureFromFile(char *fname, void **tex);

void d3dCreateTextureFromFile(char *fname, void **tex);

static void **nutex_unknown_348d540;

int nutex_unknown_tid;

int nutex_unknown_348c94c;

void *nutex_ref_white;

void *nutex_ref_grey;

void *nutex_ref_black;

void *g_unk03382e94;

void *nutex_cubemap;

void *nutex_phongmap;

static int tpid;

void NuTexRecreateRenderTargets(void) {
    int i;
    void *surface;

    for (i = 0; i < 2999; i++) {
        if (tinfo[i].d3dtexture == (void *)1 && tinfo[i].unknown_30 != 0 && tinfo[i].usage == 1) {
            NudxTx_CreateTexture(tinfo[i].format, tinfo[i].tex.width, tinfo[i].tex.height, tinfo[i].tex.mmcnt, 1, &tinfo[i].d3dtexture);
            if (tinfo[i].d3dtexture != NULL) {
                NuError("why i am not  NULL");
            }
            NudxTx_GetTextureSurface(tinfo[i].d3dtexture, 0, &surface);
            d3dSetRenderTarget(0, surface);
            d3dSetRenderState(0xa8, 0xf); /* D3DRS_COLORWRITEENABLE: all */
            d3dClear(0, NULL, 1, 0xff000000, 1.0f, 0);
            d3dSetRenderTarget(0, NULL);
            ((NUTEXCOMOBJ *)surface)->lpVtbl->Release(surface);
        } else {
            NuError("NuTexRestoreObjects - object type unknown for restoration");
        }
    }
}

/* The first free slot, 3000 if there is none. */
int FUN_005622c0(void) {
    int i;

    for (i = 0; i < 3000; i++) {
        if (tinfo[i].d3dtexture == NULL) {
            if (i > nutex_max_slot) {
                nutex_max_slot = i;
            }
            return i;
        }
    }
    return 3000;
}

/* Makes the texture of tid's slot as tex describes it. */
int NuTexCreateD3D(int tid, NUTEX *tex) {
    int id = tid - 1;

    if (tex->type == NUTEX_RTT32 || tex->type == NUTEX_RT32 || tex->type == NUTEX_RTT24) {
        tinfo[id].format = 0x15; /* D3DFMT_A8R8G8B8 */
        tinfo[id].unknown_30 = 1;
        tinfo[id].usage = 1;
        tex->mmcnt = 1;
        NudxTx_CreateTexture(tinfo[id].format, tex->width, tex->height, tex->mmcnt, 1, &tinfo[id].d3dtexture);
    } else if (tex->type == 0x1e) {
        tinfo[id].format = 0x15; /* D3DFMT_A8R8G8B8 */
        tinfo[id].unknown_30 = 1;
        tinfo[id].usage = 1;
        tex->mmcnt = 1;
        NudxTx_CreateTexture(tinfo[id].format, tex->width, tex->height, tex->mmcnt, 1, &tinfo[id].d3dtexture);
    } else if (tex->type == NUTEX_RGB24) {
        NuError("NudxTx_CreateTextureFromRGBA24(tex, &tinfo[tid].dds);");
        return 0;
    } else if (tex->type == NUTEX_RGBA32) {
        tinfo[id].unknown_30 = 0;
        tinfo[id].format = 0x15;
        tinfo[id].usage = 0;
        tex->mmcnt = 0;
        NudxTx_CreateTexture(tinfo[id].format, tex->width, tex->height, tex->mmcnt, 0, &tinfo[id].d3dtexture);
    } else {
        tinfo[id].unknown_30 = 0;
        tinfo[id].d3dtexture = NULL;
    }
    tinfo[id].tex.bits = NULL;
    tinfo[id].tex.d3dsurface = NULL;
    tinfo[id].tex.type = tex->type;
    tinfo[id].tex.unknown_18 = tex->unknown_18;
    tinfo[id].tex.unknown_1a = tex->unknown_1a;
    tinfo[id].tex.width = tex->width;
    tinfo[id].tex.height = tex->height;
    tinfo[id].tex.mmcnt = tex->mmcnt;
    return tid;
}

int NuTexCreateEx(NUTEX *tex, int flags);

int NuTexCreate(NUTEX *tex) {
    int id;

    for (id = 0; id < 3000; id++) {
        if (tinfo[id].d3dtexture == NULL) {
            goto found;
        }
    }
    id = 3000;
    goto alloc;
found:
    if (id > nutex_max_slot) {
        nutex_max_slot = id;
    }
alloc:
    if (tex->type == NUTEX_RTT32 || tex->type == NUTEX_RT32 || tex->type == NUTEX_RTT24) {
        tinfo[id].format = 0x15; /* D3DFMT_A8R8G8B8 */
        tinfo[id].unknown_30 = 1;
        tinfo[id].usage = 1;
        tex->mmcnt = 1;
        NudxTx_CreateTexture(tinfo[id].format, tex->width, tex->height, tex->mmcnt, 1, &tinfo[id].d3dtexture);
    } else if (tex->type == 0x1e) {
        tinfo[id].format = 0x15; /* D3DFMT_A8R8G8B8 */
        tinfo[id].unknown_30 = 1;
        tinfo[id].usage = 1;
        tex->mmcnt = 1;
        NudxTx_CreateTexture(tinfo[id].format, tex->width, tex->height, tex->mmcnt, 1, &tinfo[id].d3dtexture);
    } else if (tex->type == NUTEX_RGB24) {
        NuError("NudxTx_CreateTextureFromRGBA24(tex, &tinfo[tid].dds);");
        return 0;
    } else if (tex->type == NUTEX_RGBA32) {
        tinfo[id].unknown_30 = 0;
        tinfo[id].usage = 0;
        tinfo[id].format = 0x15;
        NudxTx_CreateTexture(0x15, tex->width, tex->height, tex->mmcnt, 0, &tinfo[id].d3dtexture);
    } else {
        tinfo[id].unknown_30 = 0;
        tinfo[id].d3dtexture = NULL;
    }
    tinfo[id].tex.bits = NULL;
    tinfo[id].tex.d3dsurface = NULL;
    tinfo[id].tex.type = tex->type;
    tinfo[id].tex.unknown_18 = tex->unknown_18;
    tinfo[id].tex.unknown_1a = tex->unknown_1a;
    tinfo[id].tex.width = tex->width;
    tinfo[id].tex.height = tex->height;
    tinfo[id].tex.mmcnt = tex->mmcnt;
    if (nutex_unknown_348d544 != 0) {
        tinfo[id].tex.unknown_18 = 0xfe;
        tinfo[id].tex.unknown_1a = 0xfe;
    }
    nutex_alloc_cnt++;
    return id + 1;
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

int FUN_00562660(int tid) {
    return tinfo[tid - 1].tex.unknown_18 | (tinfo[tid - 1].tex.unknown_1a << 16);
}

int NuTexCreateEx(NUTEX *tex, int flags) {
    return NuTexCreate(tex);
}

int FUN_00562690(NUTEX *tex, void *d3dtexture) {
    int i;
    int id;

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
    tinfo[id].tex = *tex;
    tinfo[id].d3dtexture = d3dtexture;
    tinfo[id].tex.bits = NULL;
    nutex_alloc_cnt++;
    return id + 1;
}

NUSYSTEX *NuTexGetSysTex(int tid) {
    return &tinfo[tid - 1];
}

void NuTexDestroy(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        if (tinfo[id].tex.bits != NULL) {
            NuMemFreeFn(tinfo[id].tex.bits, ".\\pc\\nutex.c", 0x47e);
            tinfo[id].tex.bits = NULL;
        }
        if (tinfo[id].d3dtexture != NULL) {
            d3dRelease(&tinfo[id].d3dtexture);
            tinfo[id].d3dtexture = NULL;
        }
        if (tinfo[id].tex.d3dsurface != NULL) {
            d3dRelease(&tinfo[id].tex.d3dsurface);
            tinfo[id].tex.d3dsurface = NULL;
        }
        nutex_alloc_cnt--;
    }
}

/* As NuTexDestroy but keeps the slot counted (used to free textures for a device
 * reset). */
void NuTexReleaseD3D(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        if (tinfo[id].tex.bits != NULL) {
            NuMemFreeFn(tinfo[id].tex.bits, ".\\pc\\nutex.c", 0x493);
            tinfo[id].tex.bits = NULL;
        }
        if (tinfo[id].d3dtexture != NULL) {
            d3dRelease(&tinfo[id].d3dtexture);
            tinfo[id].d3dtexture = NULL;
        }
        if (tinfo[id].tex.d3dsurface != NULL) {
            d3dRelease(&tinfo[id].tex.d3dsurface);
            tinfo[id].tex.d3dsurface = NULL;
        }
    }
}

int NuTexRef(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        return ++tinfo[id].ref;
    }
    return 0;
}

int NuTexUnRef(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        return --tinfo[id].ref;
    }
    return 0;
}

int NuTexType(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        return tinfo[id].tex.type;
    }
    return 0;
}

int NuTexWidth(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        return tinfo[id].tex.width;
    }
    return 0;
}

int NuTexHeight(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0) {
        return tinfo[id].tex.height;
    }
    return 0;
}

int NuTexHasAlpha(int tid) {
    int id;

    id = tid - 1;
    if (id >= 0 && (tinfo[id].tex.type == NUTEX_RGBA16 || tinfo[id].tex.type == NUTEX_RGBA32)) {
        return 1;
    }
    return 0;
}

int NuTexIsLinear(int tid) {
    return 0;
}

int NuTexAlphaBits(int type) {
    switch (type) {
        case NUTEX_RGB16:
            return 0;
        case NUTEX_RGBA16:
            return 4;
        case NUTEX_RGB24:
            return 0;
        case NUTEX_RGBA32:
            return 8;
    }
    return 0;
}

int NuTexPixelBits(int type) {
    switch (type) {
        case NUTEX_RGB16:
        case NUTEX_RGBA16:
            return 16;
        case NUTEX_RGB24:
            return 24;
        case NUTEX_RGBA32:
            return 32;
        case NUTEX_PAL4:
            return 4;
        case NUTEX_PAL8:
        case NUTEX_NRMBUMP8:
            return 8;
        default:
            NuError("Unknown tex type in get req size.");
            break;
    }
    return 0;
}

int NuTexImageSize(int type, int width, int height) {
    return NuTexPixelBits(type) * width * height / 8;
}

int FUN_005629b0(int type, int width, int height, int mmcnt) {
    int size;
    int i;

    size = NuTexPixelBits(type) * width * height >> 3;
    for (i = 0; i < mmcnt;) {
        i++;
        size += NuTexPixelBits(type) * ((width >> i) * (height >> i)) >> 3;
    }
    return size;
}

int NuTexPalSize(int type) {
    switch (type) {
        case NUTEX_PAL4:
            return 64;
        case NUTEX_PAL8:
        case NUTEX_NRMBUMP8:
            return 1024;
    }
    return 0;
}

void NuTexSetReference(int stage) {
    d3dSetTexture(stage, nutex_ref_white);
}

void NuTexSetReferenceBlack(int stage) {
    d3dSetTexture(stage, nutex_ref_black);
}

void *NuTexGetD3DTexture(int tid) {
    return tinfo[tid - 1].d3dtexture;
}

void NuTexSetTextureDirect(int stage, void *tex) {
    d3dSetTexture(stage, tex);
}

void NuTexSetStageTexture(int stage, int tid) {
    if (tid < 3000 && tid >= 0) {
        d3dSetTexture(stage, tinfo[tid - 1].d3dtexture);
    }
}

int NuTexReadBitmapMM2(char *fname, int mmcnt, NUTEX *tex) {
    NUFILE fh;
    int palsize;
    int linesize;
    int size;
    int width;
    int height;
    int i;
    int level;
    char *top;
    char *bottom;
    char *temp;
    NUTEXPAL colour;
    unsigned char red;

    struct {
        short pad;
        BITMAPFILEHEADER header;
    } bmp;

    BITMAPINFOHEADER info;

    fh = NuFileOpen(fname, NUFILE_READ);
    if (fh != 0) {
        if (tex != NULL) {
            memset(tex, 0, sizeof(*tex));
            NuFilePos(fh);
            NuFileRead(fh, &bmp.header, sizeof(bmp.header));
            NuFileRead(fh, &info, sizeof(info));
            switch (info.biBitCount) {
                case 32:
                    tex->type = NUTEX_RGBA32;
                    palsize = 0;
                    break;
                case 24:
                    tex->type = NUTEX_RGB24;
                    palsize = 0;
                    break;
                case 4:
                    tex->type = NUTEX_PAL4;
                    palsize = 64;
                    NuFileRead(fh, g_unk03382680, 64);
                    for (i = 0; i < 16; i++) {
                        colour.colour = g_unk03382680[i];
                        red = colour.comp[0];
                        colour.comp[0] = colour.comp[2];
                        colour.comp[2] = red;
                        g_unk03382680[i] = colour.colour;
                    }
                    break;
                case 8:
                    tex->type = NUTEX_PAL8;
                    palsize = 1024;
                    NuFileRead(fh, g_unk03382680, 1024);
                    for (i = 0; i < 256; i++) {
                        colour.colour = g_unk03382680[i];
                        red = colour.comp[0];
                        colour.comp[0] = colour.comp[2];
                        colour.comp[2] = red;
                        g_unk03382680[i] = colour.colour;
                    }
                    break;
                default:
                    NuError("NuTexLoadBitmap:Bad BitCount <%d> on loading bitmap <%s>", info.biBitCount, fname);
                    break;
            }
            tex->width = info.biWidth;
            tex->height = info.biHeight;
            tex->mmcnt = mmcnt;
            linesize = (NuTexPixelBits(tex->type) * tex->width + 7) / 8;
            width = tex->width;
            height = tex->height;
            level = tex->mmcnt + 1;
            size = 0;
            do {
                size += NuTexPixelBits(tex->type) * height * width / 8;
                level--;
                width >>= 1;
                height >>= 1;
            } while (level != 0);
            tex->bits = NuMemAllocFn(size, ".\\pc\\nutex.c", 1674);
            if (palsize != 0) {
                tex->pal = NuMemAllocFn(palsize, ".\\pc\\nutex.c", 1677);
            } else {
                tex->pal = NULL;
            }
            _flushall();
            NuFileSeek(fh, bmp.header.bfOffBits, 0);
            NuFileRead(fh, tex->bits, NuTexPixelBits(tex->type) * tex->height * tex->width / 8);
            temp = NuMemAllocFn(linesize, ".\\pc\\nutex.c", 1685);
            top = tex->bits;
            bottom = top + NuTexPixelBits(tex->type) * tex->height * tex->width / 8 - linesize;
            while (bottom > top) {
                memcpy(temp, top, linesize);
                memcpy(top, bottom, linesize);
                memcpy(bottom, temp, linesize);
                top += linesize;
                bottom -= linesize;
            }
            NuMemFreeFn(temp, ".\\pc\\nutex.c", 1700);
            if (palsize != 0) {
                memcpy(tex->pal, g_unk03382680, palsize);
            }
        }
        NuFileClose(fh);
        return 1;
    }
    sprintf(g_unk03382568, "Cannot open file: %s", fname);
    return 0;
}

static NUTEX *FUN_00562ee0(char *fname) {
    NUTEX *tex;

    tex = NuMemAllocFn(sizeof(NUTEX), ".\\pc\\nutex.c", 1750);
    if (NuTexReadBitmapMM2(fname, 0, tex) == 0) {
        NuMemFreeFn(tex, ".\\pc\\nutex.c", 1754);
        return NULL;
    }
    return tex;
}

static NUTEX *FUN_00562f30(char *fname) {
    NUTEX *tex;

    tex = NuMemAllocFn(sizeof(NUTEX), ".\\pc\\nutex.c", 1766);
    if (NuTexReadBitmapMM2(fname, 0, tex) == 0) {
        NuMemFreeFn(tex, ".\\pc\\nutex.c", 1770);
        return NULL;
    }
    return tex;
}

NUTEX *FUN_00562f80(char *fname) {
    return FUN_00562ee0(fname);
}

void FUN_00562fd0(char *fname, NUTEX *tex) {
    *tex = *FUN_00562f30(fname);
}

NUTEX *NuTexReadBitmapMem(char *data) {
    NUTEX *tex;
    char *src;
    char *top;
    char *bottom;
    char *temp;
    int palsize;
    int linesize;
    int size;
    int width;
    int height;
    int bit;
    int longest;
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    unsigned int pal[256];

    tex = NuMemAllocFn(sizeof(NUTEX), ".\\pc\\nutex.c", 1812);
    if (tex != NULL) {
        memset(tex, 0, sizeof(*tex));
        src = data;
        memcpy(&header, src, 12);
        src += 12;
        memcpy(&info, src, sizeof(info));
        src += sizeof(info);
        switch (info.biBitCount) {
            case 32:
                tex->type = NUTEX_RGBA32;
                palsize = 0;
                break;
            case 24:
                tex->type = NUTEX_RGB24;
                palsize = 0;
                break;
            case 4:
                tex->type = NUTEX_PAL4;
                palsize = 64;
                memcpy(pal, src, 64);
                break;
            case 8:
                tex->type = NUTEX_PAL8;
                palsize = 1024;
                memcpy(pal, src, 1024);
                break;
            default:
                NuError("NuTexLoadBitmap:Bad BitCount <%d> on loading memory bitmap", info.biBitCount);
                break;
        }
        width = info.biWidth;
        height = info.biHeight;
        bit = 31;
        longest = width > height ? width : height;
        while ((longest & (1 << bit)) == 0) {
            bit--;
        }
        tex->width = width;
        tex->height = height;
        tex->mmcnt = 0;
        linesize = (NuTexPixelBits(tex->type) * width + 7) / 8;
        size = NuTexPixelBits(tex->type) * height * width / 8;
        tex->bits = NuMemAllocFn(size + palsize, ".\\pc\\nutex.c", 1866);
        _flushall();
        memcpy(tex->bits, data + header.bfOffBits, size);
        temp = NuMemAllocFn(linesize, ".\\pc\\nutex.c", 1872);
        top = tex->bits;
        bottom = top + NuTexPixelBits(tex->type) * tex->height * tex->width / 8 - linesize;
        while (bottom > top) {
            memcpy(temp, top, linesize);
            memcpy(top, bottom, linesize);
            memcpy(bottom, temp, linesize);
            top += linesize;
            bottom -= linesize;
        }
        NuMemFreeFn(temp, ".\\pc\\nutex.c", 1882);
        if (palsize != 0) {
            tex->pal = (int *)((char *)tex->bits + NuTexPixelBits(tex->type) * tex->height * tex->width / 8);
            memcpy(tex->pal, pal, palsize);
        }
    }
    return tex;
}

void *NuTexLoadCubeMap(char *fname) {
    NuError("NuTexLoadCubeMap");
    return NULL;
}

/* Loads a cube texture from fname with its extension replaced by "dds" (type unused). */
void *NuTexLoadCubeDDS(char *fname, int type) {
    void *tex;
    int len;
    char ext[8];

    tex = NULL;
    strcpy(dds_path, fname);
    len = strlen(dds_path);
    ext[0] = 'd';
    ext[1] = 'd';
    ext[2] = 's';
    dds_path[len - 3] = ext[0];
    dds_path[len - 2] = ext[1];
    dds_path[len - 1] = ext[2];
    d3dCreateCubeTextureFromFile(dds_path, &tex);
    return tex;
}

void *NuTexLoadLinearTextureFromDDSFile(char *fname, int format) {
    void *tex;

    NuError("not good");
    return tex;
}

void *NuTexLoadTextureFromFileInMemory(void *data, int size) {
    void *tex;

    NuError("does not work NuTexLoadTextureFromFileInMemory");
    return tex;
}

/* As NuTexLoadCubeDDS for a 2D texture. */
void *NuTexLoadDDS(char *fname, int type) {
    void *tex;
    int len;
    char ext[8];

    tex = NULL;
    strcpy(dds_path, fname);
    len = strlen(dds_path);
    ext[0] = 'd';
    ext[1] = 'd';
    ext[2] = 's';
    dds_path[len - 3] = ext[0];
    dds_path[len - 2] = ext[1];
    dds_path[len - 1] = ext[2];
    d3dCreateTextureFromFile(dds_path, &tex);
    return tex;
}

/* Reads size bytes of a DDS file after its header into buff. */
void FUN_005633f0(void *buff, char *fname, int unused, int size) {
    NUFILE fh;

    fh = NuFileOpen(fname, NUFILE_READ);
    if (fh != 0) {
        NuFileSeek(fh, 128, 0);
        NuFileRead(fh, buff, size);
        NuFileClose(fh);
    }
}

void NuTexConvertToNormalMap(int tid) {
    void *tex;
    void *dst;
    void *src;
    void *tmp;
    NUTEXLOCK lock;
    int width;
    int height;
    int x;
    int y;
    int *bits;
    float h0;
    float h1;
    float h2;
    NUVEC p0;
    NUVEC p1;
    NUVEC p2;
    NUVEC d1;
    NUVEC d2;
    NUVEC norm;

    height = NuTexHeight(tid);
    width = NuTexWidth(tid);
    tex = tinfo[tid - 1].d3dtexture;
    NuError("pCopyTex = NudxTx_CreateTexture(D3DFMT_LIN_A8R8G8B8, width, height, 0, 0);");
    D3DXLoadSurfaceFromSurface(dst, NULL, NULL, src, NULL, NULL, -1, 0);
    NudxTx_LockTextureRect(tmp, 0, NULL, 0, &lock);
    bits = lock.bits;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            h0 = ((bits[0] >> 16) & 0xff) * (1.0f / 255.0f);
            h1 = ((bits[1] >> 16) & 0xff) * (1.0f / 255.0f);
            h2 = ((bits[width] >> 16) & 0xff) * (1.0f / 255.0f);
            p0.x = x;
            p0.y = y;
            p0.z = h0;
            p1.x = x + 0.1f;
            p1.y = y;
            p1.z = h1;
            p2.x = x;
            p2.y = y + 0.1f;
            p2.z = h2;
            NuVecSub(&d1, &p1, &p0);
            NuVecSub(&d2, &p2, &p0);
            NuVecCross(&norm, &d1, &d2);
            NuVecNorm(&norm, &norm);
            *bits++ = NuVecToRGBA(&norm, 1.0f);
        }
    }
    NudxTx_UnlockTextureRect(tmp, 0);
    D3DXLoadSurfaceFromSurface(src, NULL, NULL, dst, NULL, NULL, -1, 0);
    D3DXFilterTexture(tex, NULL, -1, -1);
    d3dRelease(dst);
    d3dRelease(tmp);
    d3dRelease(src);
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

void Unk_005636d0(void) {
}

void Unk_005636e0(void) {
}

int FUN_005636f0(int count) {
    return count * sizeof(NUSYSTEX);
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

void FUN_00563750(int tid, int l, int k) {
    if (tid > 0) {
        tinfo[tid - 1].tex.unknown_18 = l;
        tinfo[tid - 1].tex.unknown_1a = k;
    }
}

void Unk_00563780(void) {
}

/* With mark, paints the whole texture magenta, by way of a texture of its size. */
int FUN_00563790(int tid, int mark) {
    void *surface;
    void *marksurface;
    void *marktex;
    NUTEXLOCK lock;
    void *tex;
    int width;
    int height;
    int size;
    unsigned int *bits;
    int i;

    height = NuTexHeight(tid);
    width = NuTexWidth(tid);
    tex = tinfo[tid - 1].d3dtexture;
    if (!mark) {
        return 0;
    }
    size = width * height;
    if (size != 0) {
        NudxTx_CreateTexture(0x15, width, height, 0, 0, &marktex);
        NudxTx_GetTextureSurface(marktex, 0, &marksurface);
        NudxTx_GetTextureSurface(tex, 0, &surface);
        D3DXLoadSurfaceFromSurface(marksurface, NULL, NULL, surface, NULL, NULL, 0xffffffff, 0);
        NudxTx_LockTextureRect(marktex, 0, NULL, 0, &lock);
        bits = lock.bits;
        for (i = 0; i < size; i++) {
            bits[i] = 0xffff00ff;
        }
        NudxTx_UnlockTextureRect(marktex, 0);
        D3DXLoadSurfaceFromSurface(surface, NULL, NULL, marksurface, NULL, NULL, 0xffffffff, 0);
        D3DXFilterTexture(tex, NULL, 0xffffffff, 0xffffffff);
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

void NuTexClose(void) {
    int i;
    if (nutex_unknown_348d540 != NULL) {
        d3dRelease(nutex_unknown_348d540);
        nutex_unknown_348d540 = NULL;
    }
    if (nutex_unknown_tid != 0) {
        NuTexDestroy(nutex_unknown_tid);
        nutex_unknown_tid = 0;
        nutex_unknown_348c94c = 0;
    }
    d3dRelease(&nutex_ref_white);
    d3dRelease(&nutex_ref_grey);
    d3dRelease(&nutex_ref_black);
    d3dRelease(&nutex_cubemap);
    d3dRelease(&nutex_phongmap);
    d3dRelease(&g_unk03382e94);
    for (i = 0; i < 3000; i++) {
        NuTexReleaseD3D(i);
    }
    nutex_alloc_cnt = 0;
    tpid = 0;
    initialised = 0;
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

void NuTexLoadDefaults(void) {
    nutex_ref_black = NuTexLoadDDS("pc\\stuff\\ref_black.dds", 23);

    nutex_ref_white = NuTexLoadDDS("pc\\stuff\\ref_white.dds", 23);

    nutex_ref_grey = NuTexLoadDDS("pc\\stuff\\ref_grey.dds", 23);

    g_unk03382e94 = NuTexLoadDDS("pc\\default.dds", 21);
    nutex_cubemap = NuTexLoadCubeDDS("pc\\stuff\\LegoCubeMap.dds", 21);

    nutex_phongmap = NuTexLoadCubeDDS("pc\\stuff\\PhongMap.dds", 21);
}

/* Sets up texture stage 0 (and disables stage 1) for drawing with mtl, or with no
 * texture for NULL: the texture (or an animated one), the colour and alpha ops (alpha
 * mode 13 blends to a texture factor from the material's alpha), and the U/V address
 * modes for all four samplers. The V test for clamp checks utc, as in the original.
 * Direct3D numbers: stage states 1-6 colour/alpha op and args, 11 tex coord index,
 * 24 transform flags; render state 60 the texture factor; samplers 1/2 address U/V. */
void NuTexSetMtl(NUMTL *mtl) {
    int i;

    d3dSetTextureStageState(1, 1, 1);
    if (mtl == NULL) {
        d3dSetTexture(0, NULL);
        d3dSetRenderState(60, -1);
        d3dSetTextureStageState(0, 1, 2);
        d3dSetTextureStageState(0, 2, 0);
        d3dSetTextureStageState(0, 4, 5);
        d3dSetTextureStageState(0, 5, 0);
        d3dSetTextureStageState(0, 6, 3);
        return;
    }
    if (mtl->tid == 0) {
        d3dSetTexture(0, NULL);
        if (mtl->attrib.lighting == 2) {
            d3dSetRenderState(60, -1);
            d3dSetTextureStageState(0, 2, 0);
            d3dSetTextureStageState(0, 1, 2);
        } else {
            d3dSetTextureStageState(0, 3, 2);
            d3dSetTextureStageState(0, 1, 4);
            d3dSetTextureStageState(0, 2, 0);
        }
        d3dSetTextureStageState(0, 4, 5);
        d3dSetTextureStageState(0, 5, 0);
        d3dSetTextureStageState(0, 6, 3);
        d3dSetSamplerState(0, 1, 3);
        d3dSetSamplerState(0, 2, 3);
    } else {
        d3dSetTexture(1, NULL);
        if (mtl->tid & (short)0x8000) {
            d3dSetTexture(0, mtl->anim_textures[mtl->tid & 0x7fff]);
        } else if (mtl != NULL) {
            NuTexSetStageTexture(0, mtl->tid);
        } else {
            NuError("what is this");
            // Exact, but this spelling is a guess: the untextured case of nurndr.c, never reached here
            NuTexSetStageTexture(0, 0);
        }
        if (mtl->attrib.lighting == 2) {
            d3dSetTextureStageState(0, 1, 5);
            d3dSetTextureStageState(0, 3, 2);
            d3dSetTextureStageState(0, 2, 0);
        } else {
            d3dSetTextureStageState(0, 3, 2);
            d3dSetTextureStageState(0, 1, 5);
            d3dSetTextureStageState(0, 2, 0);
        }
        d3dSetTextureStageState(0, 4, 5);
        d3dSetTextureStageState(0, 5, 0);
        d3dSetTextureStageState(0, 6, 2);
        d3dSetTextureStageState(0, 11, 0);
        d3dSetTextureStageState(0, 24, 0);
    }
    if (mtl->attrib.utc == 0) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 1, 1);
        }
    } else if (mtl->attrib.utc == 2) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 1, 1);
        }
    } else if (mtl->attrib.utc == 3) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 1, 1);
        }
    } else if (mtl->attrib.utc == 1) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 1, 3);
        }
    } else {
        NuError("samperstate for u is not set");
    }
    if (mtl->attrib.vtc == 0) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 2, 1);
        }
    } else if (mtl->attrib.vtc == 2) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 2, 1);
        }
    } else if (mtl->attrib.vtc == 3) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 2, 1);
        }
    } else if (mtl->attrib.utc == 1) {
        for (i = 0; i < 4; i++) {
            d3dSetSamplerState(i, 2, 3);
        }
    } else {
        NuError("samperstate for v is not set");
    }
}

int NuTexRead(char *fname, VARIPTR *buff, VARIPTR buffend) {
    char filename[1024];

    NuStrFixExt(filename, fname, "dds", sizeof(filename));
    return NuTexCreateFromDDS(filename);
}

void NuTexInit(void) {
    if (initialised) {
        NuTexClose();
    }
    memset(tinfo, 0, sizeof(tinfo));
    nutex_alloc_cnt = 0;
    tpid = 0;
    initialised = 1;
    NuTexLoadDefaults();
}

/* As NuTexInit but releases the textures of an earlier one first. */
void FUN_00563e50(void) {
    if (initialised != 0) {
        NuTexClose();
    }
    memset(tinfo, 0, sizeof(tinfo));
    nutex_alloc_cnt = 0;
    tpid = 0;
    initialised = 1;
    NuTexLoadDefaults();
}

int FUN_00563e90(int unused, char *fname) {
    NuError("Should not be in here. Throw something at Roland");
    return NuTexCreateFromDDS(fname);
}
