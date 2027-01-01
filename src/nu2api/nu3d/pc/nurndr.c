// from matohero src/nu2api/nu3d/pc/nurndr.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nurndr2d.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuvport.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nu3d/nurndrstencil.h"
#include "nu2api/nu3d/nuanim.h"

#include <string.h>

void NuRndrBloom(float threshold, float strength);
void FUN_005a6c60(void);
void FUN_005a6c70(void);
void NuTexSetTextureDirect(int stage, void *tex);
void *FUN_0057b600(NUGEOM *geom, int use_copy);
void FUN_0057b650(NUGEOM *geom, int use_copy);
int NuPCVertexSize(int vtxtype);
void PCSetVertexDeclaration(int id);
void d3dDrawPrimitiveUP(int type, unsigned int prim_count, const void *vertices, unsigned int stride);
void d3dSetTextureStageState(int stage, int type, int value);
void d3dSetTexture(int stage, void *tex);
void d3dSetVertexShader(void *shader);
void d3dSetPixelShader(void *shader);
void FUN_00580a40(void);
int NuRndrGobjSkinX(NUGOBJ *gobj, int njoints, NUMTX *wm, void *mtxarg, int flag);
int NuRndrGobjSkinX2(NUGOBJ *gobj, int njoints, NUMTX *wm, void *arg28, void *mtxarg, int flag);

extern int pc_shadow_map_supported;
extern int pc_render_flags;
extern int pc_app_active;
extern int pc_render_inactive;
extern int numtl_fx_nitems;
extern int g_unk0369d550;
int NuRndrFxItemsDisabled(void);
int PCPresentFrame();
void d3dBeginScene(void);
void d3dClear(unsigned long count, const void *rects, unsigned long flags, unsigned long colour, float z, unsigned long stencil);
void d3dSetRenderTarget(unsigned long index, void *surface);
void *PCGetBackBuffer(void);
void PCFrameLock(void);
void PCFrameUnlock(void);
void PCCopyBackBuffer(void *surface);
void PCRndrDrawItem(NURNDRITEM *item);
void PCRndrDrawItemInstanced(NURNDRITEM *item);
void PCRndrDrawItemFaceOn(NURNDRITEM *item);
void PCRndrDrawItemSimple(NURNDRITEM *item);
void PCRndrDrawItemMorph(NURNDRITEM *item);
extern int shader_model;
extern void *pc_target_half_surface;
extern unsigned char g_unk0369d4f8;
extern int g_unk0338240c;
extern int pc_copy_back_buffer_pending;
extern int pc_unknown_3518780;
extern void *pc_target_full_surface;

NUVEC curlight;

unsigned int curlightcol;

float curlightfade;

float curlightfadefar;

float nurndr_alpha = -1.0f;
int g_unk0065d164 = 1;

int g_unk02b49488[256];

static int g_unk00654574 = 0x1800;

static int g_unk00654578 = 0x4000;

int g_unk0065457c = 0x2000;

/* Count down from the pool size; both pools are carved from the top. */
int nurndr_dwa_free = 0xef00;

int nurndr_dwaptr_free = 0x800;

int g_unk00654588 = 1;

int g_unk006545bc = 0x2000;

int nurndr_vtxmax = 0x4b0;

int g_unk0330a00c;

int g_unk0330a010;

int NuRndrShadowCnt;

/* 32 records of 0x28 bytes, whose first short NuRndrInitPC clears. */
typedef struct nurndr_rec_s {
    short first;
    char rest[0x26];
} NURNDR_REC;

extern NUMTX nurndr_mtx_pool[1];
extern NUMTL *g_unk0330a114;
extern int nurndr_unk_337a288;
extern int nurndr_unk_2cb9f18;

NURNDR_REC g_unk03830760[32];

NUMTX g_unk0388af00;

NUMTX g_unk03896740;

int g_unk0330a004;

void *nurndr_streams;

int nurndr_nstreams;

int nurndr_fogblack;

unsigned int nurndr_fogcolour;

int nurndr_fogon;

int nurndr_inscene;

int g_unk0330a034;

int nurndr_rendertarget;

void *nurndr_vb;

static int nurndr_vtxcount;

char nurndr_vtxbuf[0x2000];

/* 0xef00 elements. */
char nurndr_dwa_pool[0x208];

DEFORMERWEIGHTSARRAY *nurndr_dwaptr_pool[0x800];

static NUGOBJ *nurndr_burst_gobj;

static nurndrburst_fn *nurndr_burst_fn;

static NUMTX *nurndr_burst_mtx;

static NUMTX *nurndr_burst_mtx_base;

static float *nurndr_burst_alpha;

static float *nurndr_burst_alpha_base;

static int nurndr_burst_count;

static NUMTX nurndr_burst_mtxs[128];

static float nurndr_burst_alphas[128];

static int nurndr_burst_clips[128];

int nurndr_burst_max = 128;
/* Nothing in the game reads it. */
float g_unk00654c44 = 1.0f;

static int *nurndr_burst_clip;

static int *g_unk02c49d48;

extern NURNDRITEM nurndr_items[1];

extern int nurndr_unk_337a288;

extern int nurndr_unk_2cb9f18;

/*H nu2api/nuwin32/d3dCalls.h*/
int PCSelectEffect(struct nurndritem_s *item);

extern NURNDRITEMGEOM nurndr_itemdata[1];

extern NUMTL *nurndr_override_mtl;

/* Display lists are built in the render buffer from now on. */
static void FUN_00555c90(void) {
    display_list_buffer = &render_buffer;
    display_list_buffer_end = render_buffer_end;
}

/* Resets the renderer's per-frame pools. */
void NuRndrInitDefaults(void) {
    g_unk00654574 = 0x1800;
    g_unk00654578 = 0x4000;
    g_unk0065457c = 0x2000;
    g_unk00654588 = 1;
    g_unk0330a004 = 0;
    memset(g_unk02b49488, 0, sizeof(g_unk02b49488));
    nurndr_dwa_free = 0xef00;
    nurndr_dwaptr_free = 0x800;
    g_unk006545bc = 0x2000;
}

#define NURNDR_STREAMS_BYTES 0xed4e0

typedef struct nurndr_streamrec_s {
    int count;
    float unknown_04[8];

    struct {
        int slot;
        int value;
    } ent[10];

    int pad_74[2];
    float w[10][4];
    NUMTX *mtx[10];
} NURNDR_STREAMREC;

#define NURNDR_STREAMREC_SIZE 0x144

int nurndr_slot_tags[8];

NURNDR_STREAMREC *nurndr_slot_recs[8];

void NuRndrInitBuffers(void) {
    nurndr_streams = NuMemAllocFn(NURNDR_STREAMS_BYTES, ".\\pc\\nurndr.c", 642);
    nurndr_nstreams = 0;
}

NURNDR_STREAMREC *NuRndrStreamSlotNew(int slot) {
    NURNDR_STREAMREC *rec = (NURNDR_STREAMREC *)((char *)nurndr_streams + nurndr_nstreams * NURNDR_STREAMREC_SIZE);

    nurndr_nstreams++;
    if (slot < 8) {
        nurndr_slot_recs[slot] = rec;
        rec->count = 0;
        nurndr_slot_tags[slot] = 0;
    }
    return rec;
}

#define D3DRS_FOGCOLOR 34

/* The blend shape draw the next blend shape geometry joins: the slot and value its stream record is looked up by, and the
 * four weights in 0 to 255. */
typedef struct nurndrblend_s {
    float unknown_00;
    int unknown_04;
    int slot;
    int value;
    int w[4];
} NURNDRBLEND;

static NURNDRBLEND nurndr_blend;

int g_unk0330a05c;

int g_unk0330a060;

NUMTX g_unk03862ee0[1];

NUVEC g_unk0388ef40[1];

int NuRndrSetBlendData(NURNDRBLEND *blend) {
    nurndr_blend = *blend;
    return 1;
}

NUMTX *NuRndrGetTempMatrices(int n) {
    int i = g_unk0330a05c;

    g_unk0330a05c += n;
    return &g_unk03862ee0[i];
}

void NuRndrReleaseTempMatrices(int n) {
    g_unk0330a05c -= n;
}

NUVEC *NuRndrGetTempVertices(int n) {
    int i = g_unk0330a060;

    g_unk0330a060 += n;
    return &g_unk0388ef40[i];
}

void NuRndrReleaseTempVertices(int n) {
    g_unk0330a060 -= n;
}

void NuRndrResetStreams(void) {
    int i;

    nurndr_nstreams = 0;
    for (i = 0; i < 8; i++) {
        nurndr_slot_recs[i] = NULL;
        nurndr_slot_tags[i] = 0;
    }
}

void Unk_00555ed0(void) {
}

int Unk_00555ee0(void) {
    return nurndr_inscene;
}

void Unk_00555f60(void) {
}

void Unk_005560c0(NUMTL *value) {
    nurndr_override_mtl = value;
}

void NuRndrGlobalAlpha(int enable, int a, int b) {
    nurndr_unk_337a288 = a;
    nurndr_unk_2cb9f18 = b;
    if (enable) {
        g_unk0330a004 |= 2;
    } else {
        g_unk0330a004 &= ~2;
    }
}

void NuRndrPixelBlend(int enable) {
    if (enable) {
        g_unk0330a004 |= 0x100;
    } else {
        g_unk0330a004 &= ~0x100;
    }
}

void PCFogSetColour(unsigned int colour) {
    nurndr_fogcolour = colour & 0xffffff;
    d3dSetRenderState(D3DRS_FOGCOLOR, colour);
    nurndr_fogblack = 0;
}

#define D3DRS_FOGSTART 36
#define D3DRS_FOGEND 37

#define D3DRS_FOGDENSITY 38

void NuRndrFogExponent(float density) {
    d3dSetRenderState(D3DRS_FOGDENSITY, *(int *)&density);
}

void PCFogSetRange(float start, float end) {
    d3dSetRenderState(D3DRS_FOGSTART, *(unsigned int *)&start);
    d3dSetRenderState(D3DRS_FOGEND, *(unsigned int *)&end);
}

#include "nu2api/numath/numath.h"

typedef struct RENDERER_CLEAR_RECORD {
    NUVEC position;
    float start_radius;
    float end_radius;
    float radius;
    unsigned int colour;
    unsigned int current_colour;
    short active;
    short duration;
    unsigned short extra_bytes;
    unsigned char unknown_26[2];
} RENDERER_CLEAR_RECORD;
extern struct RENDERER_CLEAR_RECORD RendererClearRecords[32];

void NuRndrFogDensity(float density) {
    d3dSetRenderState(D3DRS_FOGDENSITY, *(int *)&density);
}

NUMTX *NuRndrGobjtestskin(NUGOBJ *gobj, int njoints, NUMTX *wm, int *rv) {
    *rv = 1;
    g_unk00654574 -= njoints;
    if (g_unk00654574 < 0) {
        NuError("NuRndrGobjSkin : No free matrix slots!");
    }
    return &nurndr_mtx_pool[g_unk00654574];
}

void NuRndrSetXYOffset(void) {
    NuError("setXYOoffset");
    FUN_005a6c60();
    FUN_005a6c70();
}

i32 Unk_005562a0(void) {
    NuError("Empty function <NuRndrScene>");
    return 1;
}

f32 Unk_005562b0(void) {
    return 0.0f;
}

/* How many items were drawn: all of types 0, 2 and 3, the instanced, faceon, simple and morph ones, and those of types 0,
 * 2 and 3 without and with a stencil mode. */
int nurndr_stat_items;

int nurndr_stat_instanced;

int nurndr_stat_faceon;

int nurndr_stat_simple;

int nurndr_stat_morph;

int nurndr_stat_plain;

int nurndr_stat_stencil;

/* Nothing in the game reads this. */
int g_unk006547f8 = -1;

void NuRndrItem(NURNDRITEM *item) {
    NUMTL *mtl;

    if ((item->flags & 1) != 0) {
        if (g_unk00654588 != 0) {
            g_unk00654588 = 0;
        }
    } else if (g_unk00654588 == 0) {
        g_unk00654588 = 1;
    }
    PCFrameLock();
    if (item->effect == 0xc || item->effect == 5 || item->effect == 0x50 || item->effect == 0x51 || item->effect == 0x52 ||
        item->effect == 0x53 || item->effect == 0x54) {
        if (g_unk0338240c == 0) {
            PCCopyBackBuffer(pc_target_half_surface);
        }
        g_unk0338240c++;
    }
    if (item->effect == 1 || item->effect == 0x10 || item->effect == 0x58) {
        pc_copy_back_buffer_pending = 1;
    }
    if (item->effect == 0x1a || item->effect == 0x1b) {
        if (pc_unknown_3518780 == 0) {
            PCCopyBackBuffer(pc_target_full_surface);
            pc_unknown_3518780 = 1;
        }
    }
    switch (item->type) {
        case 0:
        case 2:
        case 3:
            if (item->unknown_20 == NULL || (mtl = item->unknown_20->mtl) == NULL || (*(unsigned char *)&mtl->attrib & 0xf) == 0) {
                nurndr_stat_plain++;
            } else {
                if ((g_unk0369d4f8 & 8) != 0) {
                    PCFrameUnlock();
                    return;
                }
                nurndr_stat_stencil++;
            }
            nurndr_stat_items++;
            PCRndrDrawItem(item);
            break;
        case 5:
            nurndr_stat_instanced++;
            PCRndrDrawItemInstanced(item);
            break;
        case 4:
            nurndr_stat_faceon++;
            PCRndrDrawItemFaceOn(item);
            break;
        case 7:
            nurndr_stat_simple++;
            PCRndrDrawItemSimple(item);
            break;
        case 8:
            nurndr_stat_morph++;
            PCRndrDrawItemMorph(item);
            break;
        default:
            NuError("NuRndrItem : Unknown render item type!");
            break;
    }
    PCFrameUnlock();
}

/* Nothing in the game reads these. */
int g_unk00654824 = -1;
int g_unk00654828 = 8;
int g_unk0065482c = 3;

i32 Unk_00556480(void) {
    return -1;
}

/* A foot print: its corners, its fading strength and the picture's first corner in the tables of coordinates. */
typedef struct nurndrfootprint_s {
    NUVEC pnt[4];
    short alpha;
    signed char life;
    signed char uv;
    int unknown_34;
} NURNDRFOOTPRINT;

NURNDRFOOTPRINT g_unk03834c40[64];

int g_unk0388aee0;

NUVTX_TC1 g_unk008fcbb0[256];

void NuRndrAddFootPrint(NUMTX *mtx, float w, float h, int alpha, int type, int arg5) {
    NUVEC4 p[4];
    int i;
    int ix;

    w *= 0.75f;
    h *= 0.75f;
    p[0].x = w;
    p[0].z = h;
    p[1].x = -w;
    p[1].z = h;
    p[2].x = w;
    p[2].z = -h;
    p[3].x = -w;
    p[3].z = -h;
    p[0].y = p[1].y = p[2].y = p[3].y = 0.0f;
    p[0].w = p[1].w = p[2].w = p[3].w = 1.0f;
    NuVec4MtxTransformH(&p[0], &p[0], mtx);
    NuVec4MtxTransformH(&p[1], &p[1], mtx);
    NuVec4MtxTransformH(&p[2], &p[2], mtx);
    NuVec4MtxTransformH(&p[3], &p[3], mtx);
    i = g_unk0388aee0;
    ix = i & 0x3f;
    g_unk03834c40[ix].pnt[0].x = p[0].x;
    g_unk03834c40[ix].pnt[0].y = p[0].y;
    g_unk03834c40[ix].pnt[0].z = p[0].z;
    g_unk03834c40[ix].pnt[1].x = p[1].x;
    g_unk03834c40[ix].pnt[1].y = p[1].y;
    g_unk03834c40[ix].pnt[1].z = p[1].z;
    g_unk03834c40[ix].pnt[2].x = p[2].x;
    g_unk03834c40[ix].pnt[2].y = p[2].y;
    g_unk03834c40[ix].pnt[2].z = p[2].z;
    g_unk03834c40[ix].pnt[3].x = p[3].x;
    g_unk03834c40[ix].pnt[3].y = p[3].y;
    g_unk03834c40[ix].pnt[3].z = p[3].z;
    g_unk03834c40[ix].uv = type * 4;
    g_unk03834c40[ix].alpha = alpha;
    g_unk03834c40[ix].unknown_34 = arg5;
    g_unk03834c40[ix].life = 0x10;
    i++;
    g_unk0388aee0 = i;
    for (; i < g_unk0388aee0 + 8; i++) {
        if (g_unk03834c40[i & 0x3f].life >= 0x10) {
            g_unk03834c40[i & 0x3f].life = 0xf;
        }
    }
}

void NuRndrFootPrints(NUMTL *mtl, float *u, float *v) {
    NUVTX_TC1 *vtx;
    int i;
    int n;

    n = 0;
    for (i = 0; i < 64; i++) {
        if (g_unk03834c40[i].life > 0) {
            if (g_unk03834c40[i].life < 0x10) {
                g_unk03834c40[i].life--;
            }
            g_unk008fcbb0[n].pnt = g_unk03834c40[i].pnt[0];
            g_unk008fcbb0[n].tc[0] = u[g_unk03834c40[i].uv];
            g_unk008fcbb0[n].tc[1] = v[g_unk03834c40[i].uv];
            g_unk008fcbb0[n + 1].pnt = g_unk03834c40[i].pnt[1];
            g_unk008fcbb0[n + 1].tc[0] = u[g_unk03834c40[i].uv + 1];
            g_unk008fcbb0[n + 1].tc[1] = v[g_unk03834c40[i].uv + 1];
            g_unk008fcbb0[n + 2].pnt = g_unk03834c40[i].pnt[2];
            g_unk008fcbb0[n + 2].tc[0] = u[g_unk03834c40[i].uv + 2];
            g_unk008fcbb0[n + 2].tc[1] = v[g_unk03834c40[i].uv + 2];
            g_unk008fcbb0[n + 3].pnt = g_unk03834c40[i].pnt[3];
            g_unk008fcbb0[n + 3].tc[0] = u[g_unk03834c40[i].uv + 3];
            g_unk008fcbb0[n + 3].tc[1] = v[g_unk03834c40[i].uv + 3];
            g_unk008fcbb0[n].diffuse = g_unk008fcbb0[n + 1].diffuse = g_unk008fcbb0[n + 2].diffuse = g_unk008fcbb0[n + 3].diffuse =
                (((g_unk03834c40[i].alpha * g_unk03834c40[i].life) >> 3) << 23) | 0x80808080;
            n += 4;
        }
    }
    if (n != 0) {
        vtx = g_unk008fcbb0;
        for (i = 0; i < n; i += 4) {
            NuRndrStrip3d(vtx, mtl, NULL, 4);
            vtx += 4;
        }
    }
}

void NuRndrInitWorld(void) {
    int i;

    for (i = 0; i < 64; i++) {
        g_unk03834c40[i].life = 0;
    }
}

/* A step of a trail: its two edges and a colour. */
typedef struct nurndrtrail_s {
    NUVEC a;
    NUVEC b;
    unsigned int colour;
    int unknown_1c;
} NURNDRTRAIL;

extern NUMTL *NuLightAddMat;

/* Draws the steps of a ring of cnt (a power of two) from head backwards; an unused one has -10000 for x. */
void NuRndrTrailEx(int head, NURNDRTRAIL *pts, int cnt, int alpha) {
    NUVTX_TC1 vtx[2048];
    int last;
    int first;
    int col;
    int oldcol;
    int ix;
    int prev;
    int i;
    int end;
    int n;

    col = 0;
    first = 0;
    end = head - cnt + 1;
    n = 0;
    last = -1;
    for (i = head; i > end; i--) {
        ix = i & (cnt - 1);
        if (pts[ix].a.x != -10000.0f) {
            if (last != -1) {
                oldcol = col;
                prev = i - 1;
                if (pts[prev & (cnt - 1)].a.x != -10000.0f && prev > head - cnt + 1) {
                    if (pts[(prev - 1) & (cnt - 1)].a.x != -10000.0f && first == 0) {
                        col = (((pts[i & (cnt - 1)].colour >> 24) * alpha) >> 7) << 24;
                    } else {
                        col = (((pts[i & (cnt - 1)].colour >> 24) * alpha) >> 8) << 24;
                    }
                } else {
                    col = 0;
                }
                first = 0;
                vtx[n].pnt = pts[last].a;
                vtx[n + 1].pnt = pts[(cnt - 1) & i].a;
                vtx[n + 2].pnt.x = (pts[last].b.x - pts[last].a.x) * 0.25f + pts[last].a.x;
                vtx[n + 2].pnt.y = (pts[last].b.y - pts[last].a.y) * 0.25f + pts[last].a.y;
                vtx[n + 2].pnt.z = (pts[last].b.z - pts[last].a.z) * 0.25f + pts[last].a.z;
                vtx[n + 3].pnt.x = (pts[(cnt - 1) & i].b.x - pts[(cnt - 1) & i].a.x) * 0.25f + pts[(cnt - 1) & i].a.x;
                vtx[n + 3].pnt.y = (pts[(cnt - 1) & i].b.y - pts[(cnt - 1) & i].a.y) * 0.25f + pts[(cnt - 1) & i].a.y;
                vtx[n + 3].pnt.z = (pts[(cnt - 1) & i].b.z - pts[(cnt - 1) & i].a.z) * 0.25f + pts[(cnt - 1) & i].a.z;
                if (oldcol < 0) {
                    vtx[n].diffuse = -oldcol;
                    vtx[n + 2].diffuse = 0;
                } else {
                    vtx[n].diffuse = oldcol + 0xffffff;
                    vtx[n + 2].diffuse = 0xffffff;
                }
                if (col < 0) {
                    vtx[n + 1].diffuse = -col;
                    vtx[n + 3].diffuse = 0;
                } else {
                    vtx[n + 1].diffuse = col + 0xffffff;
                    vtx[n + 3].diffuse = 0xffffff;
                }
                n += 4;
                vtx[n].pnt = pts[last].b;
                vtx[n + 1].pnt = pts[(cnt - 1) & i].b;
                vtx[n + 2].pnt.x = (pts[last].a.x - pts[last].b.x) * 0.25f + pts[last].b.x;
                vtx[n + 2].pnt.y = (pts[last].a.y - pts[last].b.y) * 0.25f + pts[last].b.y;
                vtx[n + 2].pnt.z = (pts[last].a.z - pts[last].b.z) * 0.25f + pts[last].b.z;
                vtx[n + 3].pnt.x = (pts[(cnt - 1) & i].a.x - pts[(cnt - 1) & i].b.x) * 0.25f + pts[(cnt - 1) & i].b.x;
                vtx[n + 3].pnt.y = (pts[(cnt - 1) & i].a.y - pts[(cnt - 1) & i].b.y) * 0.25f + pts[(cnt - 1) & i].b.y;
                vtx[n + 3].pnt.z = (pts[(cnt - 1) & i].a.z - pts[(cnt - 1) & i].b.z) * 0.25f + pts[(cnt - 1) & i].b.z;
                if (oldcol < 0) {
                    vtx[n].diffuse = 0xffffff - oldcol;
                    vtx[n + 2].diffuse = 0xffffff;
                } else {
                    vtx[n].diffuse = oldcol;
                    vtx[n + 2].diffuse = 0;
                }
                if (col < 0) {
                    vtx[n + 1].diffuse = 0xffffff - col;
                    vtx[n + 3].diffuse = 0xffffff;
                } else {
                    vtx[n + 1].diffuse = col;
                    vtx[n + 3].diffuse = 0;
                }
                n += 4;
                last = ix;
            } else {
                last = ix;
                col = 0;
                first = 1;
            }
        } else {
            last = -1;
        }
    }
    if (n != 0) {
        for (i = 0; i < n - 4; i += 4) {
            NuRndrStrip3d(&vtx[i], NuLightAddMat, NULL, 4);
        }
    }
}

void NuRndrTrail(int head, NURNDRTRAIL *pts, int cnt) {
    NuRndrTrailEx(head, pts, cnt, 0x80);
}

void Unk_00556e20(void) {
}

void RendererClearUpdate(int frames) {
    int i;

    for (i = 0; i < 32; i++) {
        struct RENDERER_CLEAR_RECORD *record = &RendererClearRecords[i];
        if (record->active != 0) {
            record->active -= frames;
            if (record->active <= 0) {
                record->active = 0;
            } else {
                float t = (float)record->active / record->duration;
                float fade;
                record->radius = (record->start_radius - record->end_radius) * t + record->end_radius;
                if (t > 0.75f) {
                    fade = (1.0f - t) * 4.0f;
                } else {
                    fade = t * 1.3333334f;
                }
                record->current_colour = ((unsigned int)((record->colour >> 24) * fade) << 24) + (record->colour & 0xffffff);
            }
        }
    }
}

extern i32 g_unk0330a0ec;

void Unk_00556ef0(void) {
    g_unk0330a0ec = 1;
}

float nurndr_fx_value;

/* Nothing in the game reads these. */
float g_unk00654880 = 64.0f;
float g_unk00654884 = 32.0f;
int g_unk00654888 = 512;
int g_unk0065488c = 512;
int g_unk00654890 = 444;
float g_unk00654894 = 128.0f;
float g_unk00654898 = 32.0f;

float nurndr_fx_cur = -10000.0f;

float nurndr_fx_saved = -10000.0f;

int nurndr_fx_enabled = 1;

unsigned int g_unk03862ec0;

void NuRndrFxSet(float height, unsigned int colour) {
    unsigned int swapped = colour >> 24;
    int packed;

    nurndr_fx_cur = height;
    swapped = (swapped << 8) + (colour & 0xff);
    swapped = (swapped << 8) + ((colour >> 8) & 0xff);
    packed = (swapped << 8) + ((colour >> 16) & 0xff);
    g_unk03862ec0 = packed;
}

void Unk_00556f40(int value) {
    nurndr_fx_enabled = value;
}

void Unk_005570a0(void) {
    NuError("NudxFw_SetScissor");
}

void Unk_005570b0(void) {
    NuError("NudxFw_SetScissor");
}

void Unk_005570c0(void) {
    NuError("setexscissor");
}

i32 Unk_005570d0(void) {
    return 1;
}

i32 Unk_00557410(void) {
    return 0;
}

void NuRndrCross3d(NUVEC *position, float size) {
    NUVTX_TC1 line[2];
    line[0].diffuse = 0xffffffff;
    line[1].diffuse = 0xffffffff;
    line[0].pnt.x = position->x - size;
    line[0].pnt.y = position->y;
    line[0].pnt.z = position->z;
    line[1].pnt.x = position->x + size;
    line[1].pnt.y = position->y;
    line[1].pnt.z = position->z;
    NuRndrLine3d(line, NULL, NULL);
    line[0].pnt.x = position->x;
    line[0].pnt.y = position->y - size;
    line[0].pnt.z = position->z;
    line[1].pnt.x = position->x;
    line[1].pnt.y = position->y + size;
    line[1].pnt.z = position->z;
    NuRndrLine3d(line, NULL, NULL);
    line[0].pnt.x = position->x;
    line[0].pnt.y = position->y;
    line[0].pnt.z = position->z - size;
    line[1].pnt.x = position->x;
    line[1].pnt.y = position->y;
    line[1].pnt.z = position->z + size;
    NuRndrLine3d(line, NULL, NULL);
}

typedef struct PC_SHADOW_QUEUE_RECORD {
    NUVEC position;
    float radius;
    unsigned short opacity;
    short xrot;
    short yrot;
    short zrot;
} PC_SHADOW_QUEUE_RECORD;
extern struct PC_SHADOW_QUEUE_RECORD NuRndrShadPolDat[128];

extern i32 g_unk0330a03c;

void NuRndrGradClear(int flags, unsigned int top, unsigned int bottom, float depth) {
    NUVTX_TLTC1 vtx[4];
    int zwrite;
    int zenable;
    int cull;
    NUVIEWPORT *vp;
    int col0;
    int col1;

    NuRndrClear(flags & ~0x100, 0, 1.0f);
    if (flags & 0x100) {
        zwrite = 0;
        zenable = 0;
        cull = 0;
        vp = NuVpGetCurrentViewport();
        col0 = ((((((int)top >> 24) * 256 + (top & 0xff)) * 256) + ((top >> 8) & 0xff)) * 256) + ((top >> 16) & 0xff);
        col1 = ((((((int)bottom >> 24) * 256 + (bottom & 0xff)) * 256) + ((bottom >> 8) & 0xff)) * 256) + ((bottom >> 16) & 0xff);
        vtx[0].pnt.x = -1.0f;
        vtx[0].pnt.y = -1.0f;
        vtx[0].pnt.z = 1.0f;
        vtx[0].rhw = 1.0f;
        vtx[0].diffuse = col0;
        vtx[1].pnt.x = -1.0f;
        vtx[1].pnt.y = vp->height * 0.0625f + 1.0f;
        vtx[1].pnt.z = 1.0f;
        vtx[1].diffuse = col1;
        vtx[1].rhw = 1.0f;
        vtx[2].pnt.x = vp->width * 0.0625f + 1.0f;
        vtx[2].pnt.y = -1.0f;
        vtx[2].pnt.z = 1.0f;
        vtx[2].rhw = 1.0f;
        vtx[2].diffuse = col0;
        vtx[3].pnt.x = vp->width * 0.0625f + 1.0f;
        vtx[3].pnt.y = vp->height * 0.0625f + 1.0f;
        vtx[3].pnt.z = 1.0f;
        vtx[3].diffuse = col1;
        vtx[3].rhw = 1.0f;
        d3dGetRenderState(14, &zwrite);
        d3dGetRenderState(7, &zenable);
        d3dGetRenderState(0x16, &cull);
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dSetTexture(0, NULL);
        d3dSetRenderState(0x1b, 0);
        d3dSetRenderState(0x89, 0);
        d3dSetRenderState(0x1d, 0);
        d3dSetTextureStageState(0, 1, 2);
        d3dSetTextureStageState(0, 2, 0);
        d3dSetTextureStageState(0, 4, 2);
        d3dSetTextureStageState(0, 5, 0);
        d3dSetTextureStageState(1, 1, 1);
        d3dSetTextureStageState(1, 4, 1);
        d3dSetRenderState(0x34, 0);
        d3dSetRenderState(7, 0);
        d3dSetRenderState(14, 0);
        d3dSetRenderState(0x16, 1);
        PCSetVertexDeclaration(0x13);
        d3dDrawPrimitiveUP(5, 2, vtx, sizeof(NUVTX_TLTC1));
        d3dSetRenderState(14, zwrite);
        d3dSetRenderState(7, zenable);
        d3dSetRenderState(0x16, cull);
    }
}

void NuRndrOverrideShaders(i32 value) {
    g_unk0330a03c = value;
}

extern i32 g_unk0330a038;

void NuRndrClippingStatus(i32 value) {
    g_unk0330a038 = value;
}

void NuRndrRectToTheMetal(float x, float y, float z, float w, float h, float u0, float v0, float u1, float v1, NUCOLOUR32 col) {
    NUVTX_TLTC1 vtx[6];

    vtx[0].pnt.x = x;
    vtx[0].pnt.y = y;
    vtx[0].pnt.z = z;
    vtx[0].rhw = 1.0f;
    vtx[0].diffuse = col;
    vtx[0].tc[0] = u0;
    vtx[0].tc[1] = v0;
    vtx[1].pnt.x = x + w;
    vtx[1].pnt.y = y;
    vtx[1].pnt.z = z;
    vtx[1].rhw = 1.0f;
    vtx[1].diffuse = col;
    vtx[1].tc[0] = u1;
    vtx[1].tc[1] = v0;
    vtx[2].pnt.x = x;
    vtx[2].pnt.y = y + h;
    vtx[2].pnt.z = z;
    vtx[2].rhw = 1.0f;
    vtx[2].diffuse = col;
    vtx[2].tc[0] = u0;
    vtx[2].tc[1] = v1;
    vtx[3].pnt.x = x + w;
    vtx[3].pnt.y = y;
    vtx[3].pnt.z = z;
    vtx[3].rhw = 1.0f;
    vtx[3].diffuse = col;
    vtx[3].tc[0] = u1;
    vtx[3].tc[1] = v0;
    vtx[4].pnt.x = x + w;
    vtx[4].pnt.y = y + h;
    vtx[4].pnt.z = z;
    vtx[4].rhw = 1.0f;
    vtx[4].diffuse = col;
    vtx[4].tc[0] = u1;
    vtx[4].tc[1] = v1;
    vtx[5].pnt.x = x;
    vtx[5].pnt.y = y + h;
    vtx[5].pnt.z = z;
    vtx[5].rhw = 1.0f;
    vtx[5].diffuse = col;
    vtx[5].tc[0] = u0;
    vtx[5].tc[1] = v1;
    PCSetVertexDeclaration(0x13);
    d3dDrawPrimitiveUP(4, 2, vtx, sizeof(NUVTX_TLTC1));
}

void Unk_00557980(void) {
}

/* 0x4b1 geometries and 0x4b0 primitives. */
NUGEOM g_unk03836640[1];

NUGEOMPRIM g_unk03819040[1];

int NuRndrTri3d(NUVTX_TC1 *vtx, int cnt, NUMTX *wm, NUMTL *mtl) {
    NUGEOM *geom;
    NUGEOMPRIM *prim;
    NURNDRITEM *item;
    NUMTX *mtx;
    int i;

    if (cnt < 3) {
        return 0;
    }
    if (nurndr_vtxcount + cnt > 100000) {
        return 0;
    }
    if (nurndr_vtxmax <= 0) {
        return 0;
    }
    geom = &g_unk03836640[nurndr_vtxmax];
    nurndr_vtxmax--;
    prim = &g_unk03819040[nurndr_vtxmax];
    memset(geom, 0, sizeof(*geom));
    memset(prim, 0, sizeof(*prim));
    prim->primtype = 4;
    prim->vtxcount = nurndr_vtxcount;
    prim->primcount = cnt / 3;
    for (i = 0; i < cnt; i++) {
        ((NUVTX_TC1 *)nurndr_vtxbuf)[nurndr_vtxcount] = vtx[i];
        nurndr_vtxcount++;
    }
    geom->vb[0] = (unsigned int)nurndr_vb;
    geom->mtl = mtl;
    geom->vtxtype = 0x59;
    geom->nverts = nurndr_vtxcount;
    geom->prim = prim;
    geom->nvb = 1;
    if (wm != NULL) {
        g_unk00654574--;
        if (g_unk00654574 < 0) {
            NuError("NuRndrGobj : No free matrix slots!");
        }
        mtx = &nurndr_mtx_pool[g_unk00654574];
        *mtx = *wm;
    }
    g_unk00654578--;
    item = &nurndr_items[g_unk00654578];
    item->type = 7;
    if (wm != NULL) {
        item->unknown_1c = mtx;
    } else {
        item->unknown_1c = &g_unk03896740;
    }
    item->unknown_24 = NULL;
    item->unknown_28 = NULL;
    item->unknown_20 = geom;
    item->effect = 10;
    item->unknown_34 = &nurndr_itemdata[g_unk00654578];
    item->unknown_34->alpha = nurndr_alpha;
    item->unknown_34->viewproj = *NuCameraGetVPMtx();
    item->unknown_34->view = *NuCameraGetViewMtx();
    item->unknown_34->projection = *NuCameraGetProjectionMtx();
    item->unknown_34->light_dir[0] = render_state.light_direction[0];
    item->unknown_34->light_dir[1] = render_state.light_direction[1];
    item->unknown_34->light_dir[2] = render_state.light_direction[2];
    item->unknown_34->light_col[0].col = render_state.light_intensity[0];
    item->unknown_34->light_col[0].one = 1.0f;
    item->unknown_34->light_col[1].col = render_state.light_intensity[1];
    item->unknown_34->light_col[1].one = 1.0f;
    item->unknown_34->light_col[2].col = render_state.light_intensity[2];
    item->unknown_34->light_col[2].one = 1.0f;
    item->unknown_34->ambient.col = render_state.ambient_intensity;
    item->unknown_34->ambient.one = 1.0f;
    NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
    item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
    NuMtlAddRndrItem(mtl, item);
    return 1;
}

void NuRndrTriStrip3di(NUVTX_TLTC1 *vtx, int cnt, NUMTX *wm, NUMTL *mtl) {
    int i;

    for (i = 0; i < cnt; i++) {
        NuVecMtxTransform(&vtx[i].pnt, &vtx[i].pnt, wm);
    }
    if (mtl != NULL) {
        NuTexSetMtl(mtl);
        NuMtlSetRenderStates(mtl);
        if ((short)(mtl->tid & 0x8000)) {
            NuTexSetTextureDirect(0, mtl->anim_textures[mtl->tid & 0x7fff]);
        } else {
            NuTexSetStageTexture(0, mtl->tid);
        }
    } else {
        NuTexSetStageTexture(0, 0);
    }
    d3dSetRenderState(15, 0);
    PCSetVertexDeclaration(0x13);
    d3dDrawPrimitiveUP(5, cnt - 2, vtx, sizeof(NUVTX_TLTC1));
}

void NuRndrReleaseVertexBuffer(void) {
    d3dRelease(&nurndr_vb);
}

int NuRndrDebrisTri3d(NUVTX_TC1 *vtx, NUMTL *mtl, NUMTX *wm, VARIPTR *buff, VARIPTR *buffend) {
    NUGEOM *geom;
    NUGEOMPRIM *prim;
    char *dst;
    int size;
    int i;

    NuMtlGet3dDebBuffer(mtl, 10, &geom, &prim, buff, buffend);
    if (geom->unknown_14[0] - geom->nverts < 4) {
        return 0;
    }
    size = NuPCVertexSize(geom->vtxtype);
    dst = (char *)FUN_0057b600(geom, 1) + geom->nverts * size;
    for (i = 0; i < 4; i++) {
        if (wm != NULL) {
            NuVecMtxTransform((NUVEC *)dst, &vtx->pnt, wm);
        } else {
            *(NUVEC *)dst = vtx->pnt;
        }
        ((NUVTX_TLCTC1 *)dst)->diffuse = vtx->diffuse;
        ((NUVTX_TLCTC1 *)dst)->tc[0] = vtx->tc[0];
        ((NUVTX_TLCTC1 *)dst)->tc[1] = vtx->tc[1];
        dst += size;
        vtx++;
    }
    geom->nverts += 4;
    prim->unknown_08++;
    FUN_0057b650(geom, 0);
    return 1;
}

int NuRndrQuad3d(NUVTX_TC1 *vtx, NUMTL *mtl, NUMTX *wm) {
    NUGEOM *geom;
    NUGEOMPRIM *prim;
    char *dst;
    int size;
    int start;
    int i;
    unsigned short *idx;

    NuMtlGet3dBuffer(mtl, 5, &geom, &prim, 0, 0);
    if (geom == NULL) {
        NuError("NuRndrQuad3d : Vertex buffer full!");
    }
    if (prim == NULL) {
        NuError("NuRndrQuad3d : Primitive buffer full!");
    }
    size = NuPCVertexSize(geom->vtxtype);
    dst = (char *)FUN_0057b600(geom, 1);
    if (dst == NULL) {
        NuError("NuRndrQuad3d : Lock VB failed!");
    }
    start = geom->nverts;
    dst += start * size;
    for (i = 0; i < 4; i++) {
        if (wm != NULL) {
            NuVecMtxTransform((NUVEC *)dst, &vtx->pnt, wm);
            NuVecMtxRotate(&((NUVTX_TC1 *)dst)->nrm, &vtx->nrm, wm);
        } else {
            ((NUVTX_TC1 *)dst)->pnt = vtx->pnt;
            ((NUVTX_TC1 *)dst)->nrm = vtx->nrm;
        }
        ((NUVTX_TC1 *)dst)->diffuse = vtx->diffuse;
        ((NUVTX_TC1 *)dst)->tc[0] = vtx->tc[0];
        ((NUVTX_TC1 *)dst)->tc[1] = vtx->tc[1];
        dst += size;
        vtx++;
        geom->nverts++;
    }
    FUN_0057b650(geom, 0);
    idx = (unsigned short *)prim->unknown_0c + (unsigned short)prim->unknown_08;
    *idx++ = start;
    *idx++ = start + 1;
    *idx++ = start + 3;
    *idx++ = start + 1;
    *idx++ = start + 2;
    *idx++ = start + 3;
    prim->unknown_08 += 6;
    return 1;
}

void Unk_00558040(void) {
    NuError("replace this d3dSetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);");
}

void NuCopyRect2di(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, NUMTL *mtl) {
    NuTexGetD3DTexture(mtl->tid);
}

void NuCopyRect2di2(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, NUMTL *mtl) {
    NUVTX_TLTC1 vtx[4];
    float u[2];
    float v[2];

    u[0] = sx * (1.0f / 256.0f);
    u[1] = (sx + sw) * (1.0f / 256.0f);
    v[0] = sy * (1.0f / 512.0f);
    v[1] = (sy + sh) * (1.0f / 512.0f);
    vtx[0].pnt.x = dx;
    vtx[0].pnt.y = dy;
    vtx[0].pnt.z = 0.9999f;
    vtx[0].rhw = 10000.0f;
    vtx[0].diffuse = -1;
    vtx[0].tc[0] = u[0];
    vtx[0].tc[1] = v[0];
    vtx[1].pnt.x = dx + dw;
    vtx[1].pnt.y = dy;
    vtx[1].pnt.z = 0.9999f;
    vtx[1].rhw = 10000.0f;
    vtx[1].diffuse = -1;
    vtx[1].tc[0] = u[1];
    vtx[1].tc[1] = v[0];
    vtx[2].pnt.x = dx;
    vtx[2].pnt.y = dy + dh;
    vtx[2].pnt.z = 0.9999f;
    vtx[2].rhw = 10000.0f;
    vtx[2].diffuse = -1;
    vtx[2].tc[0] = u[0];
    vtx[2].tc[1] = v[1];
    vtx[3].pnt.x = dx + dw;
    vtx[3].pnt.y = dy + dh;
    vtx[3].pnt.z = 0.9999f;
    vtx[3].rhw = 10000.0f;
    vtx[3].diffuse = -1;
    vtx[3].tc[0] = u[1];
    vtx[3].tc[1] = v[1];
    if (mtl != NULL) {
        if ((short)(mtl->tid & 0x8000)) {
            NuTexSetTextureDirect(0, mtl->anim_textures[mtl->tid & 0x7fff]);
        } else {
            NuTexSetStageTexture(0, mtl->tid);
        }
    } else {
        NuTexSetStageTexture(0, 0);
    }
    d3dSetRenderState(0x17, 8);
    d3dSetRenderState(0x1b, 0);
    d3dSetRenderState(15, 0);
    d3dDrawPrimitiveUP(5, 2, vtx, 0x53);
}

void NuRndrShadPolys(NUMTL *material) {
    static NUVTX_TC1 NuRndrShadowVertices[4] = {0};
    int index;
    struct PC_SHADOW_QUEUE_RECORD *record;
    NUVEC position;
    float radius;
    float left;
    float right;
    float front;
    float back;
    unsigned int colour;
    if (NuRndrShadowCnt == 0) {
        return;
    }
    record = NuRndrShadPolDat;
    for (index = 0; index < NuRndrShadowCnt; ++index, ++record) {
        position = record->position;
        colour = (unsigned int)(short)record->opacity << 24;
        radius = record->radius;
        NuRndrShadowVertices[0].diffuse = colour;
        NuRndrShadowVertices[1].diffuse = colour;
        NuRndrShadowVertices[2].diffuse = colour;
        NuRndrShadowVertices[3].diffuse = colour;
        left = position.x - radius;
        NuRndrShadowVertices[0].pnt.x = left;
        NuRndrShadowVertices[0].pnt.y = position.y;
        front = position.z - radius;
        NuRndrShadowVertices[0].pnt.z = front;
        NuRndrShadowVertices[0].tc[0] = 0.0f;
        NuRndrShadowVertices[0].tc[1] = 0.0f;
        right = position.x + radius;
        NuRndrShadowVertices[1].pnt.x = right;
        NuRndrShadowVertices[1].pnt.y = position.y;
        NuRndrShadowVertices[1].pnt.z = front;
        NuRndrShadowVertices[1].tc[0] = 1.0f;
        NuRndrShadowVertices[1].tc[1] = 0.0f;
        NuRndrShadowVertices[2].pnt.x = left;
        NuRndrShadowVertices[2].pnt.y = position.y;
        back = position.z + radius;
        NuRndrShadowVertices[2].pnt.z = back;
        NuRndrShadowVertices[2].tc[0] = 0.0f;
        NuRndrShadowVertices[2].tc[1] = 1.0f;
        NuRndrShadowVertices[3].pnt.x = right;
        NuRndrShadowVertices[3].pnt.y = position.y;
        NuRndrShadowVertices[3].pnt.z = back;
        NuRndrShadowVertices[3].tc[0] = 1.0f;
        NuRndrShadowVertices[3].tc[1] = 1.0f;
        NuRndrStrip3d(NuRndrShadowVertices, material, NULL, 4);
    }
    NuRndrShadowCnt = 0;
}

void Unk_005583a0(void) {
    NuError("NuRndrShadowInit is empty");
}

void NuRndrShadowOnOff(int flag) {
    nurndr_shadowson = flag;
}

void Unk_005583c0(void) {
}

void Unk_005583d0(void) {
}

int g_unk006545b4 = 640;

int g_unk006545b8 = 480;

void DrawStencilShadowQuad(void) {
    d3dSetRenderState(7, 0);
    d3dSetRenderState(0x34, 1);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0x13, 5);
    d3dSetRenderState(0x14, 6);
    d3dSetRenderState(0x39, 1);
    d3dSetRenderState(0x38, 4);
    NuRndrRect2di(0, 0, g_unk006545b4 << 4, g_unk006545b8 << 3, 0x50000000, NULL);
    d3dSetRenderState(0x34, 0);
}

void NuRndrAddShadow(NUVEC *position, float radius, int opacity, int xrot, int yrot, int zrot) {
    if (NuCameraClipTestPoints(position, 1, NULL) == 0 && NuRndrShadowCnt < 128) {
        NuRndrShadPolDat[NuRndrShadowCnt].position = *position;
        NuRndrShadPolDat[NuRndrShadowCnt].radius = radius;
        NuRndrShadPolDat[NuRndrShadowCnt].opacity = opacity;
        NuRndrShadPolDat[NuRndrShadowCnt].xrot = xrot;
        NuRndrShadPolDat[NuRndrShadowCnt].yrot = yrot;
        NuRndrShadPolDat[NuRndrShadowCnt].zrot = zrot;
        NuRndrShadowCnt++;
    }
}

void NuRndrAddShadedPol(NUVEC *pnts, int cnt, unsigned char *oc) {
    NuCameraClipTestPoints(pnts, 1, NULL);
}

void Unk_00558510(void) {
}

void Unk_00558520(void) {
}

void Unk_00558530(void) {
}

void Unk_00558540(void) {
}

void Unk_00558550(void) {
}

void Unk_00558560(void) {
}

void Unk_00558570(void) {
}

void Unk_00558580(void) {
}

void Unk_00558590(void) {
}

i32 Unk_005585a0(void) {
    return 1;
}

i32 Unk_005585b0(void) {
    return 0;
}

void Unk_005585c0(void) {
}

void NuRndrRectUVStream(void *stream, int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, int z) {
    NuRndrRectUV2diZ(x, y, w, h, u0, v0, u1, v1, col, g_unk0330a114, z);
}

int NuRndrStreamAddMtl(void *stream, NUMTL *mtl) {
    g_unk0330a114 = mtl;
    return 0;
}

void Unk_00558630(void) {
}

void Unk_00558640(void) {
}

i32 Unk_00558650(void) {
    return 1;
}

void NuRndrFlush(int endflags) {
    NuMtlRender();
}

int NuRndrGobj(NUGOBJ *gobj, NUMTX *wm) {
    int rv = NuRndrGScnObjClipFlag(gobj, wm, 0);

    if (rv > 1) {
        rv = 1;
    }
    return rv;
}

/* Draws the geometry at once instead of queueing it. */
int NuRndrGobjImmediate(NUGOBJ *gobj, NUMTX *wm, int keepmtl) {
    NURNDRITEM item;
    NUGEOM *geom;

    item.type = 0;
    item.flags = g_unk0330a004;
    item.unknown_0c = nurndr_unk_337a288;
    item.unknown_10 = nurndr_unk_2cb9f18;
    item.unknown_14 = 0;
    item.unknown_1c = wm;
    for (geom = gobj->geom; geom != NULL; geom = geom->next) {
        item.unknown_20 = geom;
        item.unknown_24 = NULL;
        item.unknown_28 = NULL;
        if (keepmtl == 0) {
            item.effect = PCSelectEffect(&item);
            NuTexSetMtl(geom->mtl);
            NuMtlSetRenderStates(geom->mtl);
        }
        NuRndrItem(&item);
    }
    return 0;
}

int NuRndrGobjSkinX(NUGOBJ *gobj, int njoints, NUMTX *wm, void *mtxarg, int flag) {
    NUGEOM *geom;
    NURNDRITEM *item;
    NUMTL *mtl;
    NUVEC centre;
    float dist;

    if (gobj->flags & 2) {
        if (gobj->exdata.lod.centre_at_origin) {
            dist = NuCameraDistSqr((NUVEC *)&wm->_30);
        } else {
            NuVecMtxTransform(&centre, &gobj->cntr, wm);
            dist = NuCameraDistSqr(&centre);
        }
        if (nurndr_force_lod == 0) {
            while ((gobj->flags & 2) && dist < gobj->exdata.lod.dist2) {
                gobj = gobj->next_gobj;
            }
        }
    }
    for (geom = gobj->geom; geom != NULL; geom = geom->next) {
        if (g_unk00654578 != 0) {
            g_unk00654578--;
            item = &nurndr_items[g_unk00654578];
            item->type = 2;
            item->flags = g_unk0330a004;
            if (flag == 1) {
                item->flags = g_unk0330a004 | 1;
            }
            item->unknown_0c = nurndr_unk_337a288;
            item->unknown_10 = nurndr_unk_2cb9f18;
            item->unknown_14 = 1;
            item->unknown_1c = mtxarg;
            item->unknown_20 = geom;
            item->unknown_24 = NULL;
            item->effect = PCSelectEffect(item);
            item->unknown_34 = &nurndr_itemdata[g_unk00654578];
            item->unknown_34->alpha = nurndr_alpha;
            item->unknown_34->viewproj = *NuCameraGetVPMtx();
            item->unknown_34->view = *NuCameraGetViewMtx();
            item->unknown_34->projection = *NuCameraGetProjectionMtx();
            item->unknown_34->light_dir[0] = render_state.light_direction[0];
            item->unknown_34->light_dir[1] = render_state.light_direction[1];
            item->unknown_34->light_dir[2] = render_state.light_direction[2];
            item->unknown_34->light_col[0].col = render_state.light_intensity[0];
            item->unknown_34->light_col[0].one = 1.0f;
            item->unknown_34->light_col[1].col = render_state.light_intensity[1];
            item->unknown_34->light_col[1].one = 1.0f;
            item->unknown_34->light_col[2].col = render_state.light_intensity[2];
            item->unknown_34->light_col[2].one = 1.0f;
            item->unknown_34->ambient.col = render_state.ambient_intensity;
            item->unknown_34->ambient.one = 1.0f;
            NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
            item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
            mtl = nurndr_override_mtl;
            if (mtl != NULL) {
                NuMtlAddRndrItem(mtl, item);
            } else if (nurndr_forced_mtl_table != NULL && geom->mtl->special_id != 0) {
                mtl = nurndr_forced_mtl_table[geom->mtl->special_id];
                if (mtl != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                }
            } else if ((mtl = nurndr_forced_mtl) != NULL) {
                NuMtlAddRndrItem(mtl, item);
            } else {
                NuMtlAddRndrItem(geom->mtl, item);
            }
        } else {
            NuError("NuRndrGobjSkin : No free geom item slots!");
        }
    }
    return flag;
}

int NuRndrGobjSkinX2(NUGOBJ *gobj, int njoints, NUMTX *wm, void *arg28, void *mtxarg, int flag) {
    NUGEOM *geom;
    NURNDRITEM *item;
    NUMTL *mtl;
    NUVEC centre;
    float dist;

    if (gobj->flags & 2) {
        if (gobj->exdata.lod.centre_at_origin) {
            dist = NuCameraDistSqr((NUVEC *)&wm->_30);
        } else {
            NuVecMtxTransform(&centre, &gobj->cntr, wm);
            dist = NuCameraDistSqr(&centre);
        }
        if (nurndr_force_lod == 0) {
            while ((gobj->flags & 2) && dist < gobj->exdata.lod.dist2) {
                gobj = gobj->next_gobj;
            }
        }
    }
    for (geom = gobj->geom; NULL != geom; geom = geom->next) {
        if (g_unk00654578 != 0) {
            g_unk00654578--;
            item = &nurndr_items[g_unk00654578];
            item->type = 3;
            item->flags = g_unk0330a004;
            if (flag == 1) {
                item->flags = g_unk0330a004 | 1;
            }
            item->unknown_0c = nurndr_unk_337a288;
            item->unknown_10 = nurndr_unk_2cb9f18;
            item->unknown_14 = 1;
            item->unknown_28 = arg28;
            item->unknown_1c = mtxarg;
            item->unknown_20 = geom;
            item->unknown_24 = NULL;
            item->effect = PCSelectEffect(item);
            item->unknown_34 = &nurndr_itemdata[g_unk00654578];
            item->unknown_34->alpha = nurndr_alpha;
            item->unknown_34->viewproj = *NuCameraGetVPMtx();
            item->unknown_34->view = *NuCameraGetViewMtx();
            item->unknown_34->projection = *NuCameraGetProjectionMtx();
            item->unknown_34->light_dir[0] = render_state.light_direction[0];
            item->unknown_34->light_dir[1] = render_state.light_direction[1];
            item->unknown_34->light_dir[2] = render_state.light_direction[2];
            item->unknown_34->light_col[0].col = render_state.light_intensity[0];
            item->unknown_34->light_col[0].one = 1.0f;
            item->unknown_34->light_col[1].col = render_state.light_intensity[1];
            item->unknown_34->light_col[1].one = 1.0f;
            item->unknown_34->light_col[2].col = render_state.light_intensity[2];
            item->unknown_34->light_col[2].one = 1.0f;
            item->unknown_34->ambient.col = render_state.ambient_intensity;
            item->unknown_34->ambient.one = 1.0f;
            NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
            item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
            mtl = nurndr_override_mtl;
            if (mtl != NULL) {
                NuMtlAddRndrItem(mtl, item);
            } else if (nurndr_forced_mtl_table != NULL && geom->mtl->special_id != 0) {
                mtl = nurndr_forced_mtl_table[geom->mtl->special_id];
                if (mtl != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                }
            } else if ((mtl = nurndr_forced_mtl) != NULL) {
                NuMtlAddRndrItem(mtl, item);
            } else {
                NuMtlAddRndrItem(geom->mtl, item);
            }
        } else {
            NuError("NuRndrGobjSkin : No free geom item slots!");
        }
    }
    return flag;
}

void NuRndrEndSceneEx(int endflags) {
    NuRndrEndScene();
}

NURNDR_STREAMREC *NuRndrStreamSlotFind(int tag, int slot, int value) {
    NURNDR_STREAMREC *rec;
    int n;

    if (!PCGetGpuRecord()) {
        return NULL;
    }
    if (slot >= 8) {
        return NULL;
    }
    rec = nurndr_slot_recs[slot];
    if (rec == NULL) {
        return NULL;
    }
    if (tag == nurndr_slot_tags[slot]) {
        n = rec->count;
        if (n == 0 || n >= 10) {
            nurndr_slot_recs[slot] = NULL;
        } else if (rec->ent[n].slot == slot) {
            return rec->ent[n].value != value ? NULL : rec;
        }
    }
    return NULL;
}

void Unk_0055b810(void) {
}

void Unk_0055b820(void) {
}

__inline void NuRndrShadowDirCol(NUVEC *lightdir, unsigned int col, float fadedist, float fadefar) {
    curlight = *lightdir;
    curlightcol = ((col >> 1) & 0x7f7f7f) + ((col >> 24) << 25);
    curlightfade = fadedist;
    curlightfadefar = fadefar;
}

int NuRndrBeginScene(int hRT) {
    nurndr_inscene = 1;
    g_unk0330a034 = 0;
    return PCBeginScene(hRT) >= 0;
}

int NuRndrBeginSceneEx(int hRT, int hZB, int use_ho) {
    nurndr_rendertarget = hRT - 1;
    nurndr_inscene = 1;
    g_unk0330a034 = 0;
    return PCBeginScene(hRT) >= 0;
}

int g_unk0330a0d8;

/* Clears the target (flags 0x100), depth (0x200) and stencil (0x1800) buffers; the colour is
 * ABGR, Direct3D's ARGB. Leaves depth and stencil writes on. */
void NuRndrClear(int flags, unsigned int colour, float depth) {
    unsigned int d3dflags;
    int col;

    int a;
    int r;
    int g;
    int b;

    a = (int)colour >> 24;
    r = colour & 0xff;
    g = (colour >> 8) & 0xff;
    b = (colour >> 16) & 0xff;
    d3dflags = 0;
    col = (((((a << 8) + r) << 8) + g) << 8) + b;
    d3dSetRenderState(7, 1);
    d3dSetRenderState(14, 1);
    d3dSetRenderState(0x34, 1);
    if (flags & 0x100) {
        d3dflags = 1;
    }
    if (flags & 0x200) {
        d3dflags |= 2;
    }
    if (flags & 0x1800) {
        d3dflags |= 4;
    }
    if (pc_shadow_map_supported && !NuRndrFxItemsDisabled() && g_unk0330a0d8 != pc_render_flags) {
        d3dSetRenderTarget(0, PCGetBackBuffer());
        g_unk0330a0d8 = pc_render_flags;
    }
    d3dClear(0, NULL, d3dflags, col, depth, 0x60);
    d3dSetRenderState(0x34, 0);
}

/* Draws what was queued and shows the frame. */
int g_unk038987e8;

int NuRndrSwapScreen(int hRT) {
    g_unk038987e8 = 0;
    numtl_fx_nitems = 0;
    d3dBeginScene();
    NuDisplayListSwapBuffersEndFrame();
    RenderBufferSwap();
    NuDisplayListDrawAll();
    NuDisplayListSwapBuffersBeginFrame();
    FUN_00555c90();
    NuRndrQueueReset();
    d3dEndScene();
    PCPresentFrame(hRT, 1);
    return 1;
}

int NuRndrSwapScreenEx(int hRT, void (*fn)(void)) {
    if (fn != NULL) {
        fn();
    }
    return NuRndrSwapScreen(hRT);
}

void NuRndrFogBlack(void) {
    if (!nurndr_fogblack) {
        d3dSetRenderState(0x22, 0); /* D3DRS_FOGCOLOR */
    }
    nurndr_fogblack = 1;
}

void NuRndrFogRestore(void) {
    if (nurndr_fogblack) {
        d3dSetRenderState(0x22, nurndr_fogcolour);
        nurndr_fogblack = 0;
    }
}

int NuRndrFogEnable(int enable) {
    int old = nurndr_fogon;

    nurndr_fogon = enable != 0;
    d3dSetRenderState(0x1c, nurndr_fogon); /* D3DRS_FOGENABLE */
    return old;
}

/* Sets the environment map's matrix (the y axis flipped). */
int NuRndrSetEnvMapMtx(NUMTX *mtx) {
    g_unk0388af00 = *mtx;
    g_unk0388af00._11 *= -1.0f;
    return -1;
}

DEFORMERWEIGHTSARRAY *NuRndrCreateBlendShapeDeformerWeightsArray(int nweights) {
    int size = 0x204 + nweights * 4;
    char *dwa;

    nurndr_dwa_free -= size;
    if (nurndr_dwa_free < 0) {
        NuError("No free blend shape deformer weights");
        return NULL;
    }
    dwa = &nurndr_dwa_pool[nurndr_dwa_free * 0x208];
    memset(dwa, 0, size);
    return (DEFORMERWEIGHTSARRAY *)dwa;
}

DEFORMERWEIGHTSARRAY **NuRndrCreateBlendShapeDWAPointers(int nlayers) {
    nurndr_dwaptr_free -= nlayers;
    if (nurndr_dwa_free < 0) {
        NuError("No free blend shape deformer weights");
        return NULL;
    }
    return &nurndr_dwaptr_pool[nurndr_dwaptr_free];
}

void RendererClearAdd(NUVEC *position, float start_radius, float end_radius, int duration, unsigned int colour, int extra) {
    int i;

    for (i = 0; i < 32; i++) {
        if (RendererClearRecords[i].active == 0) {
            position->y += 0.01f;
            RendererClearRecords[i].position = *position;
            RendererClearRecords[i].start_radius = start_radius;
            RendererClearRecords[i].radius = start_radius;
            RendererClearRecords[i].end_radius = end_radius;
            RendererClearRecords[i].colour = colour;
            RendererClearRecords[i].active = duration;
            RendererClearRecords[i].duration = duration;
            RendererClearRecords[i].current_colour = 0;
            RendererClearRecords[i].extra_bytes = extra * 4;
            return;
        }
    }
}

void NuRndrFxUpdate(int restore) {
    if (nurndr_fx_value != 0.0f) {
        nurndr_fx_cur = nurndr_fx_value;
        g_unk03862ec0 = 0xc04080c0;
    }
    if (restore) {
        nurndr_fx_cur = nurndr_fx_saved;
    } else {
        nurndr_fx_saved = nurndr_fx_cur;
    }
    if (nurndr_fx_cur > -10000.0f && global_camera.mtx._31 - 0.5f < nurndr_fx_cur && nurndr_fx_enabled) {
        NuHazeRender();
    }
}

/* Draws the scene's light effects (the lasers, and the fx update); the original ignores its
 * second argument. */
void NuLgtRenderAll(int paused, NUVEC *pos) {
    NuLgtLaserDraw(paused);
    NuLgtArcLaserDraw(paused);
    NuRndrFxUpdate(paused);
}

int NuRndrBurstObjBegin(NUGOBJ *gobj, nurndrburst_fn *fn) {
    if (nurndr_burst_gobj != NULL) {
        NuError("Attempted to open more than one burst render stream");
    }
    nurndr_burst_gobj = gobj;
    nurndr_burst_mtx_base = nurndr_burst_mtx = nurndr_burst_mtxs;
    nurndr_burst_alpha_base = nurndr_burst_alpha = nurndr_burst_alphas;
    nurndr_burst_fn = fn;
    nurndr_burst_count = 0;
    nurndr_burst_clip = nurndr_burst_clips;
    return 1;
}

int NuRndrBurstObjBeginEx(NUGOBJ *gobj, nurndrburst_fn *fn, NUMTX *mtxs, int *clips) {
    if (nurndr_burst_gobj != NULL) {
        NuError("Attempted to open more than one burst render stream");
    }
    NuError("burstex not supported - for alpha stuff ");
    nurndr_burst_gobj = gobj;
    nurndr_burst_fn = fn;
    nurndr_burst_count = 0;
    nurndr_burst_mtx = mtxs;
    nurndr_burst_mtx_base = mtxs;
    nurndr_burst_alpha = NULL;
    nurndr_burst_alpha_base = NULL;
    nurndr_burst_clip = clips;
    g_unk02c49d48 = clips;
    return 1;
}

__inline void NuRndrCreateVertexBuffer(void) {
    d3dRelease(&nurndr_vb);
    d3dCreateVertexBuffer(360000, 0x208, 0, 0, &nurndr_vb);
}

void NuRndrFlushVerts(void) {
    void *data;

    if (nurndr_vtxcount > 0) {
        d3dVBLock(0, nurndr_vtxcount * 36, &data, 0x2000, nurndr_vb);
        if (data == NULL) {
            NuError("NuRndrTri3d : Lock VB failed!");
        }
        memcpy(data, nurndr_vtxbuf, nurndr_vtxcount * 36);
        d3dVBUnlock(nurndr_vb);
    }
    nurndr_vtxmax = 0x4b0;
    nurndr_vtxcount = 0;
}

int NuSpecialDrawAtAlpha(NUHSPECIAL *Gfx, NUMTX *Mtx, float AlphaF) {
    nurndr_alpha = AlphaF;
    NuSpecialDrawAt(Gfx, Mtx);
    nurndr_alpha = -1.0f;
    return 0;
}

void NuRndrInitPC(void) {
    NUVEC dir;
    NURNDR_REC *rec;

    g_unk0330a00c = FUN_005a60a0();
    g_unk0330a010 = FUN_005a6080();
    NuMtxSetIdentity(&g_unk03896740);
    NuRndrCreateVertexBuffer();
    FUN_005808e0();
    dir.x = 0.0f;
    dir.y = -0.75f;
    dir.z = -0.75f;
    NuRndrShadowDirCol(&dir, 0x202020, 4.0f, 6.0f);
    NuRndrShadowCnt = 0;
    rec = g_unk03830760;
    do {
        rec->first = 0;
        rec++;
    } while ((int)rec < (int)&g_unk03830760[32]);
    nurndr_alpha = -1.0f;
}

#define D3DRS_FOGTABLEMODE 35

void PCFogSetMode(int enable, int mode) {
    NuRndrFogEnable(enable);
    if (enable) {
        if (mode == 1) {
            d3dSetRenderState(D3DRS_FOGTABLEMODE, 1);
        } else {
            d3dSetRenderState(D3DRS_FOGTABLEMODE, 3);
        }
    } else {
        d3dSetRenderState(D3DRS_FOGTABLEMODE, 0);
    }
}

extern int g_unk0369d500;

int NuRndrBurstObjAdd(NUMTX *wm) {
    NUGOBJ *gobj;
    int outcode;

    if (nurndr_burst_gobj != NULL) {
        outcode = NuCameraClipTestExtents(&nurndr_burst_gobj->min, &nurndr_burst_gobj->max, wm, 0.0f, 0);
        if (outcode != 0) {
            if (NULL != nurndr_burst_fn) {
                nurndr_burst_fn(NULL, wm, outcode);
                *nurndr_burst_alpha++ = nurndr_alpha;
            } else {
                *nurndr_burst_alpha++ = 1.0f;
            }
            *nurndr_burst_clip++ = outcode;
            *nurndr_burst_mtx++ = *wm;
            nurndr_burst_count++;
            if (nurndr_burst_count >= nurndr_burst_max) {
                gobj = nurndr_burst_gobj;
                NuRndrBurstObjEnd();
                NuRndrBurstObjBegin(gobj, nurndr_burst_fn);
            }
            return outcode;
        }
    } else {
        NuError("NuRndrBurstObjAdd without NuRndrBurstObjBegin");
    }
    return 0;
}

int g_unk0369d504;

int NuRndrGScnObjClipFlag(NUGOBJ *gobj, NUMTX *wm, int outcode) {
    NUGEOM *geom;
    NUFACEONGEOM *fgeom;
    NUMTL *mtl;
    NURNDRITEM *item;
    NURNDR_STREAMREC *rec;
    NUMTX *mtx;
    int slot;
    int value;
    int clip;
    int rv;
    int idx;
    int n;
    NUVEC centre;
    float dist2;

    if (!pc_app_active && !pc_render_inactive) {
        return 0;
    }
    rv = clip = NuCameraClipTestExtents(&gobj->min, &gobj->max, wm, 0.0f, 0);
    if (g_unk0330a038 != 0) {
        clip = 1;
    } else if (rv == 0) {
        if (fgeom != NULL) {
            NuError("NuRndrGobj : No free geom item slots!");
        }
        goto done;
    }
    if (gobj->flags & 2) {
        if (gobj->exdata.lod.centre_at_origin) {
            dist2 = NuCameraDistSqr((NUVEC *)&wm->_30);
        } else {
            NuVecMtxTransform(&centre, &gobj->cntr, wm);
            dist2 = NuCameraDistSqr(&centre);
        }
        if (nurndr_force_lod == 0) {
            while ((gobj->flags & 2) && dist2 < gobj->exdata.lod.dist2) {
                gobj = gobj->next_gobj;
            }
        }
    }
    if (gobj->geom == NULL && gobj->faceon_geom == NULL) {
        g_unk0369d504++;
    } else {
        g_unk0369d500++;
    }
    g_unk00654574--;
    if (g_unk00654574 < 0) {
        NuError("NuRndrGobj : No free matrix slots!");
    }
    mtx = &nurndr_mtx_pool[g_unk00654574];
    *mtx = *wm;
    for (geom = gobj->geom; geom != NULL; geom = geom->next) {
        if (geom->vbset != NULL) {
            if (g_unk00654578 != 0) {
                rec = NuRndrStreamSlotFind((int)geom, nurndr_blend.slot, nurndr_blend.value);
                if (rec != NULL) {
                    n = rec->count;
                    rec->unknown_04[n] = nurndr_blend.unknown_00;
                    rec->ent[n + 1].slot = nurndr_blend.slot;
                    rec->ent[n + 1].value = nurndr_blend.value;
                    rec->w[n][0] = (float)nurndr_blend.w[0] * (1.0f / 255.0f);
                    rec->w[n][1] = (float)nurndr_blend.w[1] * (1.0f / 255.0f);
                    rec->w[n][2] = (float)nurndr_blend.w[2] * (1.0f / 255.0f);
                    rec->w[n][3] = (float)nurndr_blend.w[3] * (1.0f / 255.0f);
                    rec->mtx[n] = mtx;
                    rec->count++;
                } else {
                    idx = g_unk00654578 - 1;
                    g_unk00654578 = idx;
                    item = &nurndr_items[idx];
                    item->flags = g_unk0330a004;
                    item->type = 8;
                    if (clip == 1) {
                        item->flags = 1;
                    }
                    item->unknown_0c = nurndr_unk_337a288;
                    item->unknown_10 = nurndr_unk_2cb9f18;
                    item->unknown_14 = 1;
                    item->unknown_1c = mtx;
                    item->unknown_20 = geom;
                    item->unknown_24 = NULL;
                    slot = nurndr_blend.slot;
                    rec = (NURNDR_STREAMREC *)((char *)nurndr_streams + nurndr_nstreams * NURNDR_STREAMREC_SIZE);
                    nurndr_nstreams++;
                    if (slot < 8) {
                        nurndr_slot_recs[slot] = rec;
                        rec->count = 0;
                        nurndr_slot_tags[slot] = 0;
                    }
                    item->unknown_28 = rec;
                    if (slot < 8) {
                        nurndr_slot_tags[slot] = (int)geom;
                    }
                    rec->count = 1;
                    ((NURNDR_STREAMREC *)item->unknown_28)->unknown_04[0] = nurndr_blend.unknown_00;
                    value = nurndr_blend.value;
                    ((NURNDR_STREAMREC *)item->unknown_28)->ent[1].slot = slot;
                    ((NURNDR_STREAMREC *)item->unknown_28)->ent[1].value = value;
                    ((NURNDR_STREAMREC *)item->unknown_28)->w[0][0] = (float)nurndr_blend.w[0] * (1.0f / 255.0f);
                    ((NURNDR_STREAMREC *)item->unknown_28)->w[0][1] = (float)nurndr_blend.w[1] * (1.0f / 255.0f);
                    ((NURNDR_STREAMREC *)item->unknown_28)->w[0][2] = (float)nurndr_blend.w[2] * (1.0f / 255.0f);
                    ((NURNDR_STREAMREC *)item->unknown_28)->w[0][3] = (float)nurndr_blend.w[3] * (1.0f / 255.0f);
                    ((NURNDR_STREAMREC *)item->unknown_28)->mtx[0] = mtx;
                    if (geom->vbset->vb[slot] == -1 || geom->vbset->vb[value] == -1) {
                        ((NURNDR_STREAMREC *)item->unknown_28)->ent[1].slot = 0;
                        ((NURNDR_STREAMREC *)item->unknown_28)->ent[1].value = 1;
                    }
                    item->effect = 0x56;
                    item->unknown_34 = &nurndr_itemdata[idx];
                    item->unknown_34->alpha = nurndr_alpha;
                    item->unknown_34->viewproj = *NuCameraGetVPMtx();
                    item->unknown_34->view = *NuCameraGetViewMtx();
                    item->unknown_34->projection = *NuCameraGetProjectionMtx();
                    item->unknown_34->light_dir[0] = render_state.light_direction[0];
                    item->unknown_34->light_dir[1] = render_state.light_direction[1];
                    item->unknown_34->light_dir[2] = render_state.light_direction[2];
                    item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                    item->unknown_34->light_col[0].one = 1.0f;
                    item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                    item->unknown_34->light_col[1].one = 1.0f;
                    item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                    item->unknown_34->light_col[2].one = 1.0f;
                    item->unknown_34->ambient.col = render_state.ambient_intensity;
                    item->unknown_34->ambient.one = 1.0f;
                    NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
                    item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                    NuMtlAddRndrItem(geom->mtl, item);
                }
            } else {
                NuError("NuRndrGobj : No free geom item slots!");
            }
        } else {
            if (g_unk00654578 != 0) {
                g_unk00654578--;
                idx = g_unk00654578;
                item = &nurndr_items[idx];
                item->flags = g_unk0330a004;
                item->type = 0;
                if (clip == 1) {
                    item->flags = 1;
                }
                item->unknown_0c = nurndr_unk_337a288;
                item->unknown_10 = nurndr_unk_2cb9f18;
                item->unknown_14 = 1;
                item->unknown_24 = NULL;
                item->unknown_1c = mtx;
                item->unknown_20 = geom;
                item->unknown_28 = (void *)(int)outcode;
                item->effect = PCSelectEffect(item);
                item->unknown_34 = &nurndr_itemdata[g_unk00654578];
                item->unknown_34->alpha = nurndr_alpha;
                item->unknown_34->viewproj = *NuCameraGetVPMtx();
                item->unknown_34->view = *NuCameraGetViewMtx();
                item->unknown_34->projection = *NuCameraGetProjectionMtx();
                item->unknown_34->light_dir[0] = render_state.light_direction[0];
                item->unknown_34->light_dir[1] = render_state.light_direction[1];
                item->unknown_34->light_dir[2] = render_state.light_direction[2];
                item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                item->unknown_34->light_col[0].one = 1.0f;
                item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                item->unknown_34->light_col[1].one = 1.0f;
                item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                item->unknown_34->light_col[2].one = 1.0f;
                item->unknown_34->ambient.col = render_state.ambient_intensity;
                item->unknown_34->ambient.one = 1.0f;
                NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
                item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                mtl = nurndr_override_mtl;
                if (mtl != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                } else if (!(nurndr_forced_mtl_table == NULL || geom->mtl->special_id == 0)) {
                    mtl = nurndr_forced_mtl_table[geom->mtl->special_id];
                    if (mtl == NULL) {
                        continue;
                    }
                    NuMtlAddRndrItem(mtl, item);
                } else {
                    mtl = nurndr_forced_mtl;
                    if (mtl != NULL) {
                        NuMtlAddRndrItem(mtl, item);
                    } else {
                        NuMtlAddRndrItem(geom->mtl, item);
                    }
                }
            }
        }
    }
    fgeom = (NUFACEONGEOM *)gobj->faceon_geom;
    if (!(fgeom != NULL && g_unk00654578 != 0)) {
        goto done;
    }
    g_unk00654578--;
    idx = g_unk00654578;
    item = &nurndr_items[idx];
    item->unknown_20 = NULL;
    item->unknown_24 = (NURNDRITEMMTLREF *)fgeom;
    item->unknown_14 = 1;
    item->type = 4;
    item->flags = g_unk0330a004;
    if (clip == 1) {
        item->flags = g_unk0330a004 | 1;
    }
    item->unknown_0c = nurndr_unk_337a288;
    item->unknown_10 = nurndr_unk_2cb9f18;
    item->unknown_1c = mtx;
    item->unknown_28 = (void *)(int)outcode;
    item->effect = PCSelectEffect(item);
    item->unknown_34 = &nurndr_itemdata[g_unk00654578];
    item->unknown_34->alpha = nurndr_alpha;
    item->unknown_34->viewproj = *NuCameraGetVPMtx();
    item->unknown_34->view = *NuCameraGetViewMtx();
    item->unknown_34->projection = *NuCameraGetProjectionMtx();
    item->unknown_34->light_dir[0] = render_state.light_direction[0];
    item->unknown_34->light_dir[1] = render_state.light_direction[1];
    item->unknown_34->light_dir[2] = render_state.light_direction[2];
    item->unknown_34->light_col[0].col = render_state.light_intensity[0];
    item->unknown_34->light_col[0].one = 1.0f;
    item->unknown_34->light_col[1].col = render_state.light_intensity[1];
    item->unknown_34->light_col[1].one = 1.0f;
    item->unknown_34->light_col[2].col = render_state.light_intensity[2];
    item->unknown_34->light_col[2].one = 1.0f;
    item->unknown_34->ambient.col = render_state.ambient_intensity;
    item->unknown_34->ambient.one = 1.0f;
    NuRndrGetSpecularMtx(&item->unknown_34->specular, fgeom->mtl);
    item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
    if (nurndr_override_mtl != NULL) {
        NuMtlAddRndrItemEx(nurndr_override_mtl, item);
    } else {
        NuMtlAddRndrItemEx(fgeom->mtl, item);
    }
done:
    return rv;
}

int NuRndrGScnObj(NUGOBJ *gobj, NUMTX *wm) {
    int rv = NuRndrGScnObjClipFlag(gobj, wm, 0);

    if (rv > 1) {
        rv = 1;
    }
    return rv;
}

void NuRndrInitEx(int streambuffersize, VARIPTR *buff, VARIPTR buffend) {
    NuRndrStreamInit(streambuffersize, buff);
    NuRndrInitPC();
}

int g_unk0065d150 = 1;
int g_unk0065d154 = 1;
int PS2_VCNTR_X = 320;
int PS2_VCNTR_Y = 240;

/* 0x1800 matrices. */
NUMTX nurndr_mtx_pool[1];

extern int pc_hw_feature_8; /* pcapi.cpp */

int NuHGobjRndrMtxDwa(NUHGOBJ *hgobj, NUMTX *wm, int nlayers, short *layers, NUMTX *mtx_array, DEFORMERWEIGHTSARRAY **array_dwa,
                      int forceshadow) {
    static int hgobj_enabled = 1;
    int rv;
    NUGOBJ *gobj;
    int i;
    int layer;
    int j;
    NUMTX mtx;
    NUSHADOWDATA *shaddata;
    DEFORMERWEIGHTSARRAY *layer_dwa;
    int outcode;
    int mtx_done;
    int skin_render;
    NUMTX *skin_mtx;
    int clip;

    skin_mtx = NULL;
    mtx_done = 1;
    if (!pc_app_active && !pc_render_inactive) {
        return 0;
    }
    rv = 0;
    if (!hgobj_enabled) {
        return 1;
    }
    if (!forceshadow) {
        outcode = NuCameraClipTestExtents(&hgobj->min, &hgobj->max, wm, 0.0f, 0);
        if (outcode == 0) {
            return 0;
        }
    }
    if (pc_hw_feature_8 && (shaddata = (NUSHADOWDATA *)hgobj->shadow_data) != NULL && !hgobj->shadowoff) {
        for (j = 0; j < hgobj->nshadow_data_pc; j++) {
            if (pc_nshadstore < 0x118 && pc_shadstore_enabled) {
                NuMtxMulVU0(&mtx, &mtx_array[shaddata->joint], wm);
                pc_shadstore[pc_nshadstore].fade = curlightfade;
                pc_shadstore[pc_nshadstore].fadefar = curlightfadefar;
                pc_shadstore[pc_nshadstore].ldir = curlight;
                pc_shadstore[pc_nshadstore].shade = (char)(curlightcol >> 24);
                pc_shadstore[pc_nshadstore].mtx = mtx;
                pc_shadstore[pc_nshadstore].ellipsoids = shaddata->ellipsoids;
                pc_shadstore[pc_nshadstore].cylinders = shaddata->cylinders;
                if (shaddata->nshadow_meshes != 0) {
                    pc_shadstore[pc_nshadstore].shadow_meshes = shaddata->shadow_meshes;
                } else {
                    pc_shadstore[pc_nshadstore].shadow_meshes = NULL;
                }
                pc_shadstore[pc_nshadstore].nellipsoids = shaddata->nellipsoids;
                pc_shadstore[pc_nshadstore].ncylinders = shaddata->ncylinders;
                pc_shadstore[pc_nshadstore].nshadow_meshes = shaddata->nshadow_meshes;
                pc_shadstore[pc_nshadstore].shadowid = (unsigned char)pc_shadstore_id;
                pc_nshadstore++;
                pc_shadstore_id++;
            }
            shaddata++;
        }
    }
    for (i = 0; i < nlayers; i++) {
        if (layers != NULL) {
            layer = layers[i];
            if (layer < 0 || layer >= hgobj->num_layers) {
                continue;
            }
        } else {
            nlayers = 1;
            layer = 0;
        }
        if (array_dwa != NULL) {
            layer_dwa = array_dwa[i];
        } else {
            layer_dwa = NULL;
        }
        if (hgobj->layers[layer].gobjs != NULL) {
            for (j = 0; j < hgobj->num_joints; j++) {
                if (hgobj->layers[layer].gobjs[j] != NULL) {
                    NuMtxMulVU0(&mtx, &mtx_array[j], wm);

                    gobj = (NUGOBJ *)hgobj->layers[layer].gobjs[j];
                    clip = NuRndrGScnObjClipFlag(gobj, &mtx, 0);
                    if (clip > 1) {
                        clip = 1;
                    }
                    rv |= clip;
                }
            }
        }
        if (hgobj->layers[layer].blend_gobjs != NULL) {
            for (j = 0; j < hgobj->num_joints; j++) {
                if (hgobj->layers[layer].blend_gobjs[j] != NULL) {
                    NuMtxMulVU0(&mtx, &mtx_array[j], wm);
                    gobj = (NUGOBJ *)hgobj->layers[layer].blend_gobjs[j];
                    clip = NuRndrGScnObjClipFlag(gobj, &mtx, 0);
                    if (clip > 1) {
                        clip = 1;
                    }
                    rv |= clip;
                }
            }
        }
        skin_render = 0;
        if (hgobj->layers[layer].skin_gobj != NULL) {
            skin_render = 1;
        }
        if (hgobj->layers[layer].blend_skin_gobj != NULL) {
            skin_render |= 2;
        }
        if (skin_render != 0) {
            if (mtx_done) {
                g_unk00654574 -= hgobj->num_joints;
                if (g_unk00654574 < 0) {
                    NuError("NuRndrGobjSkin : No free matrix slots!");
                }
                mtx_done = 0;
                outcode = 1;
                skin_mtx = &nurndr_mtx_pool[g_unk00654574];
                for (j = 0; j < hgobj->num_joints; j++) {
                    NuMtxMul(&mtx, &hgobj->INV_WT[j], &mtx_array[j]);
                    NuMtxMul(&skin_mtx[j], &mtx, wm);
                }
            }
            if (skin_render & 1) {
                rv |= NuRndrGobjSkinX((NUGOBJ *)hgobj->layers[layer].skin_gobj, hgobj->num_joints, wm, skin_mtx, outcode);
            }
            if (skin_render & 2) {
                rv |= NuRndrGobjSkinX2((NUGOBJ *)hgobj->layers[layer].blend_skin_gobj, hgobj->num_joints, wm, layer_dwa, skin_mtx, outcode);
            }
        }
    }
    return rv;
}

void NuRndrEndScene(void) {
    nurndr_inscene = 0;
    NuMtlRender();
    d3dEndScene();
    g_unk00654574 = 0x1800;
    g_unk00654578 = 0x4000;
    g_unk0065457c = 0x2000;
    g_unk00654588 = 1;
    g_unk0330a004 = 0;
    memset(g_unk02b49488, 0, sizeof(g_unk02b49488));
    nurndr_dwa_free = 0xef00;
    nurndr_dwaptr_free = 0x800;
    g_unk006545bc = 0x2000;
    NuRndrResetStreams();
}

int NuHGobjRndr(NUHGOBJ *hgobj, NUMTX *wm, int nlayers, short *layers) {
    static NUMTX mtx_array[256];

    NuHGobjEval(hgobj, 0, NULL, mtx_array);
    return NuHGobjRndrMtxDwa(hgobj, wm, nlayers, layers, mtx_array, NULL, 0);
}

/* Draws the burnout (bloom) effect when it is on and has some intensity; the original
 * ignores the flare. */
void NuBurnoutRender(int paused, float threshold, float intensity, float flare) {
    if (g_unk0369d550 && intensity > 0.0f) {
        NuRndrEndScene();
        NuRndrBloom(threshold, intensity * 0.25f);
        nurndr_inscene = 1;
        g_unk0330a034 = 0;
        PCBeginScene(1);
    }
}

typedef __declspec(align(16)) union pcvu4_s {
    unsigned int u[4];
    float f[4];
} PCVU4;

#define PC_CLIP_OUTCODE(i)                                                                                                                 \
    if (dest[i].z < global_camera.nearclip) {                                                                                              \
        oc[i] |= NUCAMERA_OUT_NEAR;                                                                                                        \
    }                                                                                                                                      \
    if (dest[i].z > farclip) {                                                                                                             \
        oc[i] |= NUCAMERA_OUT_FAR;                                                                                                         \
    }                                                                                                                                      \
    if (dest[i].x < -(dest[i].z * zx)) {                                                                                                   \
        oc[i] |= NUCAMERA_OUT_LEFT;                                                                                                        \
    }                                                                                                                                      \
    if (dest[i].x > dest[i].z * zx) {                                                                                                      \
        oc[i] |= NUCAMERA_OUT_RIGHT;                                                                                                       \
    }                                                                                                                                      \
    if (dest[i].y < -(dest[i].z * zy)) {                                                                                                   \
        oc[i] |= NUCAMERA_OUT_TOP;                                                                                                         \
    }                                                                                                                                      \
    if (dest[i].y > dest[i].z * zy) {                                                                                                      \
        oc[i] |= NUCAMERA_OUT_BOTTOM;                                                                                                      \
    }

/* The specular light the last call set: its direction and intensity. */
static NUVEC specular_dir = {0.0f, 0.0f, 1.0f};

static NUCOLOUR4 specular_intensity = {1.0f, 1.0f, 1.0f, 0.0f};
float g_unk006545a8 = 1.0f;
float g_unk006545ac = 1.0f;
int g_unk006545b0 = 1;

NUVEC camvec = {0.0f, 0.0f, -1.0f};

/* Sets the specular light (either part may be NULL, to keep the last) and builds the
 * specular matrix for the camera: the half vector between the light and the view, as a
 * basis whose spread follows how much the light faces the camera. */
int NuRndrSetSpecularLight(NUVEC *dir, NUCOLOUR4 *intensity) {
    NUVEC cv;
    NUVEC sldir;
    NUMTX md;
    NUVEC lv;
    NUVEC hv;
    float dp;
    float result;
    float u;
    float v;

    if (dir != NULL) {
        specular_dir.x = dir->x;
        specular_dir.y = dir->y;
        specular_dir.z = dir->z;
    }
    if (intensity != NULL) {
        specular_intensity = *intensity;
    }
    NuVecInvMtxRotate(&hv, &specular_dir, &global_camera.mtx);
    NuVecLerp(&hv, &hv, &camvec, 0.5f);
    NuVecMtxRotate(&hv, &hv, &global_camera.mtx);
    NuVecNorm(&hv, &hv);
    NuVecNorm(&lv, &specular_dir);
    cv.x = -global_camera.mtx._20;
    cv.y = -global_camera.mtx._21;
    cv.z = -global_camera.mtx._22;
    dp = NuVecDot(&cv, &lv);
    sldir = hv;
    md = numtx_identity;
    result = NuFsqrt(sldir.x * sldir.x + sldir.z * sldir.z);
    if (result > 1.17549435e-38f) {
        md._01 = 0.0f;
        md._21 = sldir.y;
        md._22 = sldir.z;
        md._00 = sldir.z / result;
        md._10 = sldir.x * sldir.y / result;
        md._20 = -sldir.x;
        md._11 = result;
        md._02 = sldir.x / result;
        result = sldir.y * sldir.z / result;
    } else {
        result = sldir.y;
        md._22 = 0.0f;
        md._11 = 0.0f;
        md._21 = sldir.y;
    }
    md._30 = 0.5f;
    md._12 = -result;
    md._31 = 0.5f;
    if (dp < 0.0f) {
        v = (dp * dp) * (dp * dp);
        v = v * v;
        v = v * v;
        v *= v;
        u = 1.0f - v;
        if (lv.x * md._00 + lv.y * md._10 + lv.z * md._20 >= 0.0f) {
            md._00 = u * md._00 + lv.x * v;
            md._10 = u * md._10 + lv.y * v;
            md._20 = u * md._20 + lv.z * v;
        } else {
            md._00 = u * md._00 - lv.x * v;
            md._10 = u * md._10 - lv.y * v;
            md._20 = u * md._20 - lv.z * v;
        }
        if ((lv.y * md._11 + lv.x * md._01) + lv.z * sldir.y >= 0.0f) {
            md._01 = lv.x * v + u * md._01;
            md._11 = md._11 * u + lv.y * v;
            md._21 = u * sldir.y + lv.z * v;
        } else {
            md._01 = u * md._01 - lv.x * v;
            md._11 = md._11 * u - lv.y * v;
            md._21 = u * sldir.y - lv.z * v;
        }
    }
    NuRndrSetSpecularMtx(&md);
    return 1;
}

/* 0x2000 alphas */
float nurndr_alpha_pool[1];

void NuRndrBurstObjEnd(void) {
    NUGEOM *geom;
    NUFACEONGEOM *fgeom;
    NURNDRITEM *item;
    NUMTX *mtxs;
    float *alphas;
    NUMTX *src_mtxs;
    int i;

    if (nurndr_burst_count != 0) {
        g_unk00654574 -= nurndr_burst_count;
        if (g_unk00654574 < 0) {
            NuError("NuRndrBurstObjEndNoClip : No free matrix slots!");
        }
        mtxs = &nurndr_mtx_pool[g_unk00654574];
        g_unk0065457c -= nurndr_burst_count;
        if (g_unk0065457c < 0) {
            NuError("NuRndrBurstObjEndNoClip : No free float slots!");
        }
        alphas = &nurndr_alpha_pool[g_unk0065457c];
        src_mtxs = nurndr_burst_mtx_base;
        for (i = 0; i < nurndr_burst_count; i++) {
            mtxs[i] = src_mtxs[i];
            alphas[i] = nurndr_burst_alpha_base[i];
        }
        for (geom = nurndr_burst_gobj->geom; geom != NULL; geom = geom->next) {
            if (g_unk00654578 != 0) {
                g_unk00654578--;
                item = &nurndr_items[g_unk00654578];
                item->type = 5;
                item->flags = g_unk0330a004 | 1;
                item->unknown_0c = nurndr_unk_337a288;
                item->unknown_10 = nurndr_unk_2cb9f18;
                item->unknown_14 = 1;
                item->unknown_28 = alphas;
                item->unknown_1c = mtxs;
                item->unknown_20 = geom;
                item->unknown_24 = NULL;
                item->unknown_34 = &nurndr_itemdata[g_unk00654578];
                item->unknown_34->alpha = nurndr_alpha;
                item->unknown_34->viewproj = *NuCameraGetVPMtx();
                item->unknown_34->view = *NuCameraGetViewMtx();
                item->unknown_34->projection = *NuCameraGetProjectionMtx();
                item->unknown_34->light_dir[0] = render_state.light_direction[0];
                item->unknown_34->light_dir[1] = render_state.light_direction[1];
                item->unknown_34->light_dir[2] = render_state.light_direction[2];
                item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                item->unknown_34->light_col[0].one = 1.0f;
                item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                item->unknown_34->light_col[1].one = 1.0f;
                item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                item->unknown_34->light_col[2].one = 1.0f;
                item->unknown_34->ambient.col = render_state.ambient_intensity;
                item->unknown_34->ambient.one = 1.0f;
                NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
                item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                item->effect = PCSelectEffect(item);
                item->unknown_30 = (short)nurndr_burst_count;
                NuMtlAddRndrItem(geom->mtl, item);
            } else {
                NuError("NuRndrBurstObjEndNoClip : No free geom item slots!");
            }
        }
        for (fgeom = (NUFACEONGEOM *)nurndr_burst_gobj->faceon_geom; fgeom != NULL; fgeom = fgeom->next) {
            if (g_unk00654578 != 0) {
                g_unk00654578--;
                item = &nurndr_items[g_unk00654578];
                item->type = 6;
                item->flags = g_unk0330a004 | 1;
                item->unknown_0c = nurndr_unk_337a288;
                item->unknown_10 = nurndr_unk_2cb9f18;
                item->unknown_14 = 1;
                item->unknown_28 = NULL;
                item->unknown_1c = mtxs;
                item->unknown_20 = NULL;
                item->unknown_24 = (NURNDRITEMMTLREF *)fgeom;
                item->unknown_34 = &nurndr_itemdata[g_unk00654578];
                item->unknown_34->alpha = nurndr_alpha;
                item->unknown_34->viewproj = *NuCameraGetVPMtx();
                item->unknown_34->view = *NuCameraGetViewMtx();
                item->unknown_34->projection = *NuCameraGetProjectionMtx();
                item->unknown_34->light_dir[0] = render_state.light_direction[0];
                item->unknown_34->light_dir[1] = render_state.light_direction[1];
                item->unknown_34->light_dir[2] = render_state.light_direction[2];
                item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                item->unknown_34->light_col[0].one = 1.0f;
                item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                item->unknown_34->light_col[1].one = 1.0f;
                item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                item->unknown_34->light_col[2].one = 1.0f;
                item->unknown_34->ambient.col = render_state.ambient_intensity;
                item->unknown_34->ambient.one = 1.0f;
                NuRndrGetSpecularMtx(&item->unknown_34->specular, fgeom->mtl);
                item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                item->effect = 0;
                item->unknown_30 = (short)nurndr_burst_count;
                NuMtlAddRndrItem(fgeom->mtl, item);
            } else {
                NuError("NuRndrBurstObjEndNoClip : No free geom item slots!");
            }
        }
    }
    nurndr_burst_count = 0;
    nurndr_burst_gobj = NULL;
}

/* NuRndrBurstObjEnd without the face-on geometry, also for an empty burst. */
void NuRndrBurstObjEndNoClip(void) {
    NUGEOM *geom;
    NURNDRITEM *item;
    NUMTX *mtxs;
    float *alphas;
    int i;

    g_unk00654574 -= nurndr_burst_count;
    if (g_unk00654574 < 0) {
        NuError("NuRndrBurstObjEndNoClip : No free matrix slots!");
    }
    mtxs = &nurndr_mtx_pool[g_unk00654574];
    g_unk0065457c -= nurndr_burst_count;
    if (g_unk0065457c < 0) {
        NuError("NuRndrBurstObjEndNoClip : No free float slots!");
    }
    alphas = &nurndr_alpha_pool[g_unk0065457c];
    for (i = 0; i < nurndr_burst_count; i++) {
        mtxs[i] = nurndr_burst_mtx_base[i];
        alphas[i] = nurndr_burst_alpha_base[i];
    }
    for (geom = nurndr_burst_gobj->geom; geom != NULL; geom = geom->next) {
        if (g_unk00654578 != 0) {
            g_unk00654578--;
            item = &nurndr_items[g_unk00654578];
            item->type = 5;
            item->flags = g_unk0330a004 | 1;
            item->unknown_0c = nurndr_unk_337a288;
            item->unknown_10 = nurndr_unk_2cb9f18;
            item->unknown_14 = 1;
            item->unknown_28 = alphas;
            item->unknown_1c = mtxs;
            item->unknown_20 = geom;
            item->unknown_24 = NULL;
            item->effect = PCSelectEffect(item);
            item->unknown_30 = (short)nurndr_burst_count;
            item->unknown_34 = &nurndr_itemdata[g_unk00654578];
            item->unknown_34->alpha = nurndr_alpha;
            item->unknown_34->viewproj = *NuCameraGetVPMtx();
            item->unknown_34->view = *NuCameraGetViewMtx();
            item->unknown_34->projection = *NuCameraGetProjectionMtx();
            item->unknown_34->light_dir[0] = render_state.light_direction[0];
            item->unknown_34->light_dir[1] = render_state.light_direction[1];
            item->unknown_34->light_dir[2] = render_state.light_direction[2];
            item->unknown_34->light_col[0].col = render_state.light_intensity[0];
            item->unknown_34->light_col[0].one = 1.0f;
            item->unknown_34->light_col[1].col = render_state.light_intensity[1];
            item->unknown_34->light_col[1].one = 1.0f;
            item->unknown_34->light_col[2].col = render_state.light_intensity[2];
            item->unknown_34->light_col[2].one = 1.0f;
            item->unknown_34->ambient.col = render_state.ambient_intensity;
            item->unknown_34->ambient.one = 1.0f;
            NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
            item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
            NuMtlAddRndrItem(geom->mtl, item);
        } else {
            NuError("NuRndrBurstObjEndNoClip : No free geom item slots!");
        }
    }
    nurndr_burst_count = 0;
    nurndr_burst_gobj = NULL;
}

int NuRndrGobjSkin(NUGOBJ *gobj, int njoints, NUMTX *wm) {
    NUGEOM *geom;
    NURNDRITEM *item;
    NUMTL *mtl;
    NUVEC centre;
    float dist;
    NUMTX *mtxs;
    NUMTX *dst;
    NUMTX *src;
    int i;
    int flag = 2; /* in view: this one does not test the extents as NuRndrGobjSkin2 does */

    if (flag != 0) {
        if (gobj->flags & 2) {
            if (gobj->exdata.lod.centre_at_origin) {
                dist = NuCameraDistSqr((NUVEC *)&wm->_30);
            } else {
                NuVecMtxTransform(&centre, &gobj->cntr, wm);
                dist = NuCameraDistSqr(&centre);
            }
            if (nurndr_force_lod == 0) {
                while ((gobj->flags & 2) && dist < gobj->exdata.lod.dist2) {
                    gobj = gobj->next_gobj;
                }
            }
        }
        g_unk00654574 -= njoints;
        if (g_unk00654574 < 0) {
            NuError("NuRndrGobjSkin : No free matrix slots!");
        }
        mtxs = &nurndr_mtx_pool[g_unk00654574];
        dst = mtxs;
        src = wm;
        for (i = 0; i < njoints; i++) {
            *dst++ = *src++;
        }
        for (geom = gobj->geom; geom != NULL; geom = geom->next) {
            if (g_unk00654578 != 0) {
                g_unk00654578--;
                item = &nurndr_items[g_unk00654578];
                item->type = 2;
                item->flags = g_unk0330a004;
                if (flag == 1) {
                    item->flags = g_unk0330a004 | 1;
                }
                item->unknown_0c = nurndr_unk_337a288;
                item->unknown_10 = nurndr_unk_2cb9f18;
                item->unknown_14 = 1;
                item->unknown_1c = mtxs;
                item->unknown_20 = geom;
                item->unknown_24 = NULL;
                item->effect = PCSelectEffect(item);
                item->unknown_34 = &nurndr_itemdata[g_unk00654578];
                item->unknown_34->alpha = nurndr_alpha;
                item->unknown_34->viewproj = *NuCameraGetVPMtx();
                item->unknown_34->view = *NuCameraGetViewMtx();
                item->unknown_34->projection = *NuCameraGetProjectionMtx();
                item->unknown_34->light_dir[0] = render_state.light_direction[0];
                item->unknown_34->light_dir[1] = render_state.light_direction[1];
                item->unknown_34->light_dir[2] = render_state.light_direction[2];
                item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                item->unknown_34->light_col[0].one = 1.0f;
                item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                item->unknown_34->light_col[1].one = 1.0f;
                item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                item->unknown_34->light_col[2].one = 1.0f;
                item->unknown_34->ambient.col = render_state.ambient_intensity;
                item->unknown_34->ambient.one = 1.0f;
                NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
                item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                mtl = nurndr_override_mtl;
                if (mtl != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                } else if (nurndr_forced_mtl_table != NULL && geom->mtl->special_id != 0) {
                    mtl = nurndr_forced_mtl_table[geom->mtl->special_id];
                    if (mtl != NULL) {
                        NuMtlAddRndrItem(mtl, item);
                    }
                } else if ((mtl = nurndr_forced_mtl) != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                } else {
                    NuMtlAddRndrItem(geom->mtl, item);
                }
            } else {
                NuError("NuRndrGobjSkin : No free geom item slots!");
            }
        }
    }
    return flag;
}

int NuRndrGobjSkin2(NUGOBJ *gobj, int njoints, NUMTX *wm, DEFORMERWEIGHTSARRAY *dwa) {
    NUGEOM *geom;
    NURNDRITEM *item;
    NUMTL *mtl;
    NUMTX *mtxs;
    int flag;
    int i;

    NuCameraClipTestExtents(&gobj->min, &gobj->max, wm, 0.0f, 0);
    flag = NuCameraClipTestExtents(&gobj->min, &gobj->max, wm, 0.0f, 0);
    if (flag != 0) {
        g_unk00654574 -= njoints;
        if (g_unk00654574 < 0) {
            NuError("NuRndrGobjSkin : No free matrix slots!");
        }
        mtxs = &nurndr_mtx_pool[g_unk00654574];
        for (i = 0; i < njoints; i++) {
            mtxs[i] = wm[i];
        }
        for (geom = gobj->geom; geom != NULL; geom = geom->next) {
            if (g_unk00654578 != 0) {
                g_unk00654578--;
                item = &nurndr_items[g_unk00654578];
                item->type = 3;
                item->flags = g_unk0330a004;
                if (flag == 1) {
                    item->flags = g_unk0330a004 | 1;
                }
                item->unknown_0c = nurndr_unk_337a288;
                item->unknown_10 = nurndr_unk_2cb9f18;
                item->unknown_14 = 1;
                item->unknown_28 = dwa;
                item->unknown_1c = mtxs;
                item->unknown_20 = geom;
                item->unknown_24 = NULL;
                item->effect = PCSelectEffect(item);
                item->unknown_34 = &nurndr_itemdata[g_unk00654578];
                item->unknown_34->alpha = nurndr_alpha;
                item->unknown_34->viewproj = *NuCameraGetVPMtx();
                item->unknown_34->view = *NuCameraGetViewMtx();
                item->unknown_34->projection = *NuCameraGetProjectionMtx();
                item->unknown_34->light_dir[0] = render_state.light_direction[0];
                item->unknown_34->light_dir[1] = render_state.light_direction[1];
                item->unknown_34->light_dir[2] = render_state.light_direction[2];
                item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                item->unknown_34->light_col[0].one = 1.0f;
                item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                item->unknown_34->light_col[1].one = 1.0f;
                item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                item->unknown_34->light_col[2].one = 1.0f;
                item->unknown_34->ambient.col = render_state.ambient_intensity;
                item->unknown_34->ambient.one = 1.0f;
                NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
                item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                mtl = nurndr_override_mtl;
                if (mtl != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                } else if (nurndr_forced_mtl_table != NULL && geom->mtl->special_id != 0) {
                    mtl = nurndr_forced_mtl_table[geom->mtl->special_id];
                    if (mtl != NULL) {
                        NuMtlAddRndrItem(mtl, item);
                    }
                } else if ((mtl = nurndr_forced_mtl) != NULL) {
                    NuMtlAddRndrItem(mtl, item);
                } else {
                    NuMtlAddRndrItem(geom->mtl, item);
                }
            } else {
                NuError("NuRndrGobjSkin : No free geom item slots!");
            }
        }
    }
    return flag;
}

/* A node of a tree that NuRndrNode draws. */
typedef struct nurndrnode_s {
    char pad_00[8];
    int type; /* 1: a graphics object, 2, 3: only a matrix, 4: a skinned one */
    char pad_0c[8];
    struct nurndrnode_s *child;
    struct nurndrnode_s *next;
    char pad_1c[4];
    NUGOBJ *gobj;
    char pad_24[4];
    int njoints;
    struct nurndrnode_s **joints;
    NUMTX *joint_mtxs;
    char pad_34[0x60 - 0x34];
    NUMTX mtx_60;
    NUMTX mtx_a0;
} NURNDRNODE;

NUMTX g_unk00ce9c48[1];

int NuRndrNodeWithMtx(NURNDRNODE *node, NUMTX *wm) {
    NUMTX *mtx = wm;
    int i;

    switch (node->type) {
        case 2:
            mtx = &node->mtx_60;
            break;
        case 3:
            mtx = &node->mtx_a0;
            break;
        case 4:
            for (i = 0; i < node->njoints; i++) {
                NuMtxMul(&g_unk00ce9c48[i], &node->joint_mtxs[i], &node->joints[i]->mtx_a0);
            }
            NuRndrGobjSkin(node->gobj, node->njoints, g_unk00ce9c48);
            break;
        case 1:
            NuRndrGScnObjClipFlag(node->gobj, wm, 0);
            break;
    }
    for (node = node->child; node != NULL; node = node->next) {
        NuRndrNodeWithMtx(node, mtx);
    }
    return 1;
}

int NuRndrNode(NURNDRNODE *node) {
    NUMTX mtx;

    NuMtxSetIdentity(&mtx);
    return NuRndrNodeWithMtx(node, &mtx);
}

int NuRndrPanelGobj(NUGOBJ *gobj, NUMTX *wm, DEFORMERWEIGHTSARRAY *dwa) {
    NUVEC min;
    NUVEC max;
    NUGEOM *geom;
    NURNDRITEM *item;
    NUMTX *mtx;
    int flag;

    min = gobj->min;
    max = gobj->max;
    NuVecAdd(&min, &gobj->min, &gobj->exdata.origin);
    NuVecAdd(&max, &gobj->max, &gobj->exdata.origin);
    flag = NuCameraClipTestExtents(&min, &max, wm, 0.0f, 0);
    if (flag != 0) {
        g_unk00654574--;
        if (g_unk00654574 < 0) {
            NuError("NuRndrGobj : No free matrix slots!");
        }
        mtx = &nurndr_mtx_pool[g_unk00654574];
        *mtx = *wm;
        for (geom = gobj->geom; geom != NULL; geom = geom->next) {
            if (g_unk00654578 != 0) {
                g_unk00654578--;
                item = &nurndr_items[g_unk00654578];
                item->type = 0;
                item->flags = g_unk0330a004;
                if (flag == 1) {
                    item->flags = g_unk0330a004 | 1;
                }
                item->unknown_0c = nurndr_unk_337a288;
                item->unknown_10 = nurndr_unk_2cb9f18;
                item->unknown_14 = 1;
                item->unknown_1c = mtx;
                item->unknown_20 = geom;
                item->unknown_24 = NULL;
                item->unknown_28 = dwa;
                item->effect = PCSelectEffect(item);
                item->unknown_34 = &nurndr_itemdata[g_unk00654578];
                item->unknown_34->alpha = nurndr_alpha;
                item->unknown_34->viewproj = *NuCameraGetVPMtx();
                item->unknown_34->view = *NuCameraGetViewMtx();
                item->unknown_34->projection = *NuCameraGetProjectionMtx();
                item->unknown_34->light_dir[0] = render_state.light_direction[0];
                item->unknown_34->light_dir[1] = render_state.light_direction[1];
                item->unknown_34->light_dir[2] = render_state.light_direction[2];
                item->unknown_34->light_col[0].col = render_state.light_intensity[0];
                item->unknown_34->light_col[0].one = 1.0f;
                item->unknown_34->light_col[1].col = render_state.light_intensity[1];
                item->unknown_34->light_col[1].one = 1.0f;
                item->unknown_34->light_col[2].col = render_state.light_intensity[2];
                item->unknown_34->light_col[2].one = 1.0f;
                item->unknown_34->ambient.col = render_state.ambient_intensity;
                item->unknown_34->ambient.one = 1.0f;
                NuRndrGetSpecularMtx(&item->unknown_34->specular, geom->mtl);
                item->unknown_34->unknown_1a8 = NuRndIsReflectionGobj();
                if (nurndr_override_mtl != NULL) {
                    NuMtlAddRndrItem(nurndr_override_mtl, item);
                } else {
                    NuMtlAddRndrItem(geom->mtl, item);
                }
            } else {
                NuError("NuRndrGobj : No free geom item slots!");
            }
        }
    }
    return flag;
}

int NuRndrGScene(NUGSCN *scn, float dt) {
    NUANIMDATA **animdatas;
    NUANIMDATA *animdata;
    NUINSTANIM *instanim;
    NUINSTANCE *inst;
    NUANIMTIME atime;
    NUMTX mtx;
    float ltime;
    int i;

    for (i = 0; i < scn->numinstance; i++) {
        inst = &scn->instances[i];
        instanim = inst->anim;
        if ((inst->flags.visitest & inst->flags.visible) && instanim != NULL) {
            if (scn->instanimdata != NULL && scn->instanimdata[instanim->anim_ix] != NULL) {
                animdatas = &scn->instanimdata[instanim->anim_ix];
                ltime = 1.0f;
                animdata = *animdatas;
                if (*animdatas != NULL && instanim->playing) {
                    instanim->ltime += dt * instanim->tfactor;
                    if (instanim->waiting && instanim->ltime >= instanim->tfirst) {
                        instanim->waiting = 0;
                        instanim->ltime -= instanim->tfirst - 1.0f;
                    }
                    if (!instanim->waiting) {
                        if (instanim->tinterval + animdata->time <= instanim->ltime) {
                            if (instanim->repeating) {
                                if (instanim->oscillate) {
                                    instanim->backwards = !instanim->backwards;
                                }
                            } else {
                                instanim->playing = 0;
                            }
                            instanim->ltime = 1.0f;
                        } else if (instanim->ltime > animdata->time) {
                            ltime = animdata->time;
                        } else {
                            ltime = instanim->ltime;
                        }
                        if (instanim->backwards) {
                            ltime = animdata->time + 1.0f - ltime;
                        }
                    }
                }
                NuAnimDataCalcTime(animdata, ltime, &atime);
                NuAnimCurveSetApplyToMatrix(*animdata->chunks[atime.chunk]->animcurvesets, &atime, &mtx);
                instanim->mtx = mtx;
                NuMtxTranslate(&instanim->mtx, (NUVEC *)&scn->instances[i].mtx._30);
            }
            NuRndrGScnObjClipFlag(scn->gobjs[scn->instances[i].objid], &instanim->mtx, 0);
        }
    }
    return 1;
}

void NuRndrBurstObjEndCntNoClip(int count) {
    nurndr_burst_count = count;
    NuRndrBurstObjEndNoClip();
}

NUMTX g_unk0388af40[1];

NUMTX g_unk03830c40[1];

int NuHGobjRndr2(NUHGOBJ *hgobj, NUMTX *wm, int layer) {
    int i;
    int ix;
    NUMTX *wt;
    NUMTX *T;

    ix = layer - 1;
    for (i = 0; i < hgobj->num_joints; i++) {
        wt = &g_unk0388af40[i];
        T = &hgobj->T[i];
        if (hgobj->joints[i].parent_ix == 0xff) {
            NuMtxMul(wt, T, wm);
        } else {
            NuMtxMul(wt, T, &g_unk0388af40[hgobj->joints[i].parent_ix]);
        }
    }
    if (hgobj->layers[ix].gobjs != NULL) {
        for (i = 0; i < hgobj->num_joints; i++) {
            if (hgobj->layers[ix].gobjs[i] != NULL) {
                NuRndrGScnObjClipFlag((NUGOBJ *)hgobj->layers[ix].gobjs[i], &g_unk0388af40[i], 0);
            }
        }
    }
    if (hgobj->layers[ix].blend_gobjs != NULL) {
        for (i = 0; i < hgobj->num_joints; i++) {
            if (hgobj->layers[ix].blend_gobjs[i] != NULL) {
                NuRndrGScnObjClipFlag((NUGOBJ *)hgobj->layers[ix].blend_gobjs[i], &g_unk0388af40[i], 0);
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        NuMtxMul(&g_unk03830c40[i], &hgobj->INV_WT[i], &g_unk0388af40[i]);
    }
    if (hgobj->layers[ix].skin_gobj != NULL) {
        NuRndrGobjSkin2((NUGOBJ *)hgobj->layers[ix].skin_gobj, hgobj->num_joints, g_unk03830c40, NULL);
    }
    if (hgobj->layers[ix].blend_skin_gobj != NULL) {
        NuRndrGobjSkin2((NUGOBJ *)hgobj->layers[ix].blend_skin_gobj, hgobj->num_joints, g_unk03830c40, NULL);
    }
    return 1;
}

int NuHGobjRndrMtx(NUHGOBJ *hgobj, NUMTX *wm, int nlayers, short *layers, NUMTX *mtx_array) {
    return NuHGobjRndrMtxDwa(hgobj, wm, nlayers, layers, mtx_array, NULL, 0);
}

static NUMTL *nurndr_bloom_mtl;

float nurndr_bloom_rect[4] = {0.0f, 0.0f, 640.0f, 224.0f};

void NuRndrBloom(float threshold, float strength) {
    int alpha;
    unsigned int col;
    float fa;
    float s;
    unsigned int state_zwrite;
    unsigned int state_zenable;
    unsigned int state_stencil;
    NUMTL *mtl;

    s = strength * 0.6f;
    if (!(threshold > 0.0f)) {
        threshold = 0.0f;
    } else if (!(threshold < 1.0f)) {
        threshold = 1.0f;
    }
    fa = (!(s > 0.0f)) ? 0.0f : ((!(s < 1.0f)) ? 1.0f : s);
    fa = fa * 255.0f;
    alpha = (int)fa;
    col = (alpha << 24) | 0xffffff;
    d3dGetRenderState(14, &state_zwrite);
    d3dGetRenderState(7, &state_zenable);
    d3dGetRenderState(0x34, &state_stencil);
    PCRndrBloom(threshold);
    if (nurndr_bloom_mtl == NULL) {
        nurndr_bloom_mtl = NuMtlCreate(1);
        mtl = nurndr_bloom_mtl;
        mtl->tid = (short)pc_bloom_rt[3];
        mtl->attrib.utc = 1;
        mtl->attrib.vtc = 1;
        mtl->attrib.alpha = 2;
        mtl->attrib.zmode = 3;
        mtl->attrib.atst = 1;
        NuMtlUpdate(mtl);
    }
    nurndr_inscene = 1;
    g_unk0330a034 = 0;
    PCBeginScene(1);
    FUN_0054f470(4, 7, nurndr_bloom_mtl);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.03125f, 0.03125f);
    NuRndrAddVtx2d(nurndr_bloom_rect[0], nurndr_bloom_rect[1]);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(1.0f, 1.0f);
    NuRndrAddVtx2d(nurndr_bloom_rect[2] + nurndr_bloom_rect[0], nurndr_bloom_rect[3] + nurndr_bloom_rect[1]);
    NuRndrEnd2d();
    FUN_00580a40();
    NuRndrEndScene();
    d3dSetRenderState(7, state_zenable);
    d3dSetRenderState(14, state_zwrite);
    d3dSetRenderState(0x34, state_stencil);
}
