// from matohero src/nu2api/nu3d/pc/nurndr.c
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nurndr2d.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuvport.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nu3d/nurndrstencil.h"

#include <string.h>

void NuRndrBloom(float threshold, float strength);
int NuRndrQueueGobj(NUGOBJ *gobj, int njoints, NUMTX *wm, void *mtxarg, int flag);
int NuRndrQueueGobjEx(NUGOBJ *gobj, int njoints, NUMTX *wm, void *arg28, void *mtxarg, int flag);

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
void PCRndrDrawItemSimple(NURNDRITEM *item);
void PCRndrDrawItemMorph(NURNDRITEM *item);
extern int shader_model;
extern void *pc_target_half_surface;
extern unsigned char g_unk0369d4f8;

NUVEC curlight;

unsigned int curlightcol;

float curlightfade;

float curlightfadefar;

float nurndr_alpha = -1.0f;

int g_unk02b49488[256];

static int g_unk00654574 = 0x1800;

int g_unk00654578 = 0x4000;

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

int nurndr_vtxcount;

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

static int *nurndr_burst_clip;

static int *g_unk02c49d48;

extern NURNDRITEM nurndr_items[1];

extern int nurndr_unk_337a288;

extern int nurndr_unk_2cb9f18;

/*H nu2api/nuwin32/d3dCalls.h*/
int PCSelectEffect(struct nurndritem_s *item);

extern NURNDRITEMGEOM nurndr_itemdata[1];

extern NUMTL *nurndr_override_mtl;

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

void PCFogSetColour(unsigned int colour) {
    nurndr_fogcolour = colour & 0xffffff;
    d3dSetRenderState(D3DRS_FOGCOLOR, colour);
    nurndr_fogblack = 0;
}

#define D3DRS_FOGSTART 36
#define D3DRS_FOGEND 37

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

i32 Unk_005562a0(void) {
    return 1;
}

f32 Unk_005562b0(void) {
    return 0.0f;
}

i32 Unk_00556480(void) {
    return -1;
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
}

void Unk_005570b0(void) {
}

void Unk_005570c0(void) {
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

void Unk_00557780(i32 value) {
    g_unk0330a03c = value;
}

extern i32 g_unk0330a038;

void Unk_00557790(i32 value) {
    g_unk0330a038 = value;
}

void Unk_00557980(void) {
}

void NuRndrReleaseVertexBuffer(void) {
    d3dRelease(&nurndr_vb);
}

void Unk_00558040(void) {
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
}

void NuRndrShadowOnOff(int flag) {
    nurndr_shadowson = flag;
}

void Unk_005583c0(void) {
}

void Unk_005583d0(void) {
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

extern NUMTL *g_unk0330a114;

void NuRndrRectUVStream(void *stream, int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, int z) {
    NuRndrRectUV2diZ(x, y, w, h, u0, v0, u1, v1, col, g_unk0330a114, z);
}

void Unk_00558630(void) {
}

void Unk_00558640(void) {
}

i32 Unk_00558650(void) {
    return 1;
}

int NuRndrQueueGobj(NUGOBJ *gobj, int njoints, NUMTX *wm, void *mtxarg, int flag) {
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
        }
    }
    return flag;
}

int NuRndrQueueGobjEx(NUGOBJ *gobj, int njoints, NUMTX *wm, void *arg28, void *mtxarg, int flag) {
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
    display_list_buffer = &render_buffer;
    display_list_buffer_end = render_buffer_end;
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
        return NULL;
    }
    dwa = &nurndr_dwa_pool[nurndr_dwa_free * 0x208];
    memset(dwa, 0, size);
    return (DEFORMERWEIGHTSARRAY *)dwa;
}

DEFORMERWEIGHTSARRAY **NuRndrCreateBlendShapeDWAPointers(int nlayers) {
    nurndr_dwaptr_free -= nlayers;
    if (nurndr_dwa_free < 0) {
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
        FUN_00580210();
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
    nurndr_burst_gobj = gobj;
    nurndr_burst_mtx_base = nurndr_burst_mtx = nurndr_burst_mtxs;
    nurndr_burst_alpha_base = nurndr_burst_alpha = nurndr_burst_alphas;
    nurndr_burst_fn = fn;
    nurndr_burst_count = 0;
    nurndr_burst_clip = nurndr_burst_clips;
    return 1;
}

int NuRndrBurstObjBeginEx(NUGOBJ *gobj, nurndrburst_fn *fn, NUMTX *mtxs, int *clips) {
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
extern NUMTX nurndr_mtx_pool[1];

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
    }
    return 0;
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

int pc_shadstore_enabled = 1;

int pc_shadstore_id;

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
                mtx_done = 0;
                outcode = 1;
                skin_mtx = &nurndr_mtx_pool[g_unk00654574];
                for (j = 0; j < hgobj->num_joints; j++) {
                    NuMtxMul(&mtx, &hgobj->INV_WT[j], &mtx_array[j]);
                    NuMtxMul(&skin_mtx[j], &mtx, wm);
                }
            }
            if (skin_render & 1) {
                rv |= NuRndrQueueGobj((NUGOBJ *)hgobj->layers[layer].skin_gobj, hgobj->num_joints, wm, skin_mtx, outcode);
            }
            if (skin_render & 2) {
                rv |=
                    NuRndrQueueGobjEx((NUGOBJ *)hgobj->layers[layer].blend_skin_gobj, hgobj->num_joints, wm, layer_dwa, skin_mtx, outcode);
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
