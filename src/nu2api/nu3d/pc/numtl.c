// from matohero src/nu2api/nu3d/pc/numtl.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/numtl.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/gamelib/listman.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/numath/nutrig.h"

#include <string.h>

extern int pc_app_active;
extern int g_unk0369d550;
extern int pc_render_flags;
void PCFrameLock(void);
void PCFrameUnlock(void);
void Unk_00571a50();
void Unk_00571ab0();
void Unk_00571ac0();
void Unk_00571b80();

/* A material's shader description (kept as ints in NUMTL, see numtl.h). */
#define MTLDESC(mtl) ((NUSHADERMTLDESC *)(mtl)->desc)

#define NUMTL_STORE 1800
#define NUMTL_RENDERPLANES 24
#define NUMTL_SORTPRIS 257

typedef struct numtlrenderitem_s {
    struct numtlrenderitem_s *next;
    NURNDRITEM *item;
    float dist;
    NUMTL *mtl;
} NUMTLRENDERITEM;

static NUMTL *smlist[NUMTL_RENDERPLANES];

static int initialised;

int numtl_renderplane;

NUMTL *numtl_defaultmtl3d;

NUMTL *numtl_defaultmtl2d;

NUMTL *numtl_defaultmtl2dblend;

/* Sine and cosine of a time in turns through NuTrigTable (65536 units a turn). */
#define ANIM_SIN(x) NuTrigTable[((int)((x) * 65536.0f) >> 1) & 0x7fff]
#define ANIM_COS(x) NuTrigTable[((0x4000 - (int)((x) * -65536.0f)) >> 1) & 0x7fff]

/* The render lists: first and last entry for each render plane and sort priority (the
 * sort priority clamped to -1..255, offset by one). */
static NUMTLRENDERITEM *rlist_head[NUMTL_RENDERPLANES][NUMTL_SORTPRIS];

static NUMTLRENDERITEM *rlist_tail[NUMTL_RENDERPLANES][NUMTL_SORTPRIS];

int numtl_rlist_nfree = 3000;

typedef struct numtldebugtext_s {
    int x;
    int y;
    int colour;
    int colour2;
    int unknown_10;
    int scale;
    char text[64];
    int font;
} NUMTLDEBUGTEXT;

static NUMTLRENDERITEM rlist_pool[3000];

static NUMTLRENDERITEM fx_items[1000];

int numtl_fx_nitems;

typedef struct numtlcapture_s {
    struct numtlcapture_s *next;
    NURNDRITEM *item;
    NUMTL *mtl;
    int tag;
} NUMTLCAPTURE;

static int debug_ntext;

static NUMTLDEBUGTEXT debug_text[1]; /* size unknown */

static int mtl_animation_mask = 0xffffff;

static float mtl_animation_speed_scale = 1.0f;

static int mtl_cull_option;

static int mtl_force_zenable;

/* Nothing in the game reads these. */
int g_unk00655150 = -1;
int g_unk00655164[2] = {-1, -1};
int g_unk0065516c = 1;

static int mtl_forced_zenable = 1;

static int mtl_force_zwrite;

static int mtl_forced_zwrite = 1;

static int mtl_force_zfunc;

static int mtl_forced_zfunc = 4; /* D3DCMP_LESSEQUAL */

int numtl_atst;

int numtl_aref;

int numtl_afail;

/* Whether materials with the top bit of context set get their own passes (never
 * cleared). */
static int mtl_context_passes = 1;

static NUMTL mtl_store[NUMTL_STORE];

static int smtime[NUMTL_RENDERPLANES];

static int numtl_count;

static int numtl_nmtls;

static int mtl_allocmax;

static float mtl_animation_time;

static int mtl_animation_reset = 1;

static int g_unk0338239c;

static int g_unk0338242c;

static int unknown_348c8b0[NUMTL_RENDERPLANES];

static int g_unk00654fd4 = 0x400;
int g_unk00654fd8 = 1;
int g_unk00654fdc = 1;
int g_unk00654fe0 = 1;
int PS2_VREZ_W = 640;
int PS2_VREZ_H = 224;
int PS2_SREZ_W = 4096;
int PS2_SREZ_H = 4096;
int g_unk00654ff4[10] = {255, 255, 1024, 1039, 1536, 1664, 1664, 1792, 1920, 2048};

int g_unk0338240c;

static int g_unk03382394;

static int g_unk03382398;

static int g_unk0338244c;

static int g_unk00655064 = 1;

int numtl_shadowblend[4];

float numtl_shadowblend_params[4];

static NUMTL *g_unk037fd4f0;

static NUMTL g_unk037fd360;

static NUMTLCAPTURE capture[1000];

static int capture_count;

static unsigned char render_plane_order[NUMTL_RENDERPLANES];

static unsigned char render_plane_ix[NUMTL_RENDERPLANES];

static int unknown_348c89c;

static int unknown_348c8a0;

static int unknown_348c894;

static int unknown_348c898;

void Unk_00560000(void) {
}

void Unk_00560010(void) {
}

void Unk_00560020(void) {
}

int NuColour3To32x(NUCOLOUR3 *col) {
    int c;
    unsigned char r;
    unsigned char g;
    unsigned char b;

    if (col->r < 0.0f) {
        r = 0;
    } else if (col->r > 1.0f) {
        r = 255;
    } else {
        r = (unsigned char)(col->r * 255.0f);
    }
    if (col->g < 0.0f) {
        g = 0;
    } else if (col->g > 1.0f) {
        g = 255;
    } else {
        g = (unsigned char)(col->g * 255.0f);
    }
    if (col->b < 0.0f) {
        b = 0;
    } else if (col->b > 1.0f) {
        b = 255;
    } else {
        b = (unsigned char)(col->b * 255.0f);
    }
    c = (((0xffffff00 | b) << 8 | g) << 8) | r;
    GammaCorrect((unsigned char *)&c);
    return c;
}

void NuMtlClearOt(int first, int last) {
    for (; first < last; first++) {
        rlist_head[0][first] = NULL;
    }
}

int NuMtlGetEmptyMatPoolSlot(void) {
    int ix;

    for (ix = 0; ix < NUMTL_STORE; ix++) {
        if (!mtl_store[ix].used) {
            if (ix > mtl_allocmax) {
                mtl_allocmax = ix;
            }
            return ix;
        }
    }
    NuError("Too many materials taken from matpool");
    return NUMTL_STORE;
}

void FUN_00560170(NUMTL *dst, NUMTL *src) {
    memcpy(&dst->attrib, &src->attrib, 0x68);
}

int NuMtlNum(void) {
    return numtl_count;
}

NUMTL **NuMtlGetSMList(void) {
    return smlist;
}

NUMTL *NuMtlGet(int n) {
    NUMTL *rv;
    NUMTL *mtl;

    rv = NULL;
    mtl = (NUMTL *)smlist;
    if (n < numtl_count) {
        for (; n > 0; n--) {
            mtl = mtl->snext;
        }
        rv = mtl;
    }
    return rv;
}

int NuMtlWrite(NUFILE fh, NUMTL *mtl) {
    NuError("mtlsize=%d", sizeof(NUMTL));
    NuFileWrite(fh, mtl, sizeof(NUMTL));
    return sizeof(NUMTL);
}

/* Puts a material into a render plane's list, before the first one with a higher sort
 * priority and texture. */
void NuMtlInsert(NUMTL *sm, int renderplane) {
    NUMTL *list;
    NUMTL *last;
    int sid;
    int lsid;

    list = smlist[renderplane];
    last = NULL;
    sm->renderplane = renderplane;
    sm->snext = NULL;
    sm->slast = NULL;
    sid = (sm->sort_pri << 16) + (sm->tid & 0x7fff);
    if (list != NULL) {
        do {
            lsid = (list->sort_pri << 16) + (list->tid & 0x7fff);
            if (lsid >= sid) {
                break;
            }
            last = list;
            list = list->snext;
        } while (list != NULL);
        if (last != NULL) {
            sm->slast = last;
            sm->snext = last->snext;
            last->snext = sm;
            goto linked;
        }
    }
    sm->snext = smlist[renderplane];
    smlist[renderplane] = sm;
linked:
    if (sm->snext != NULL) {
        sm->snext->slast = sm;
    }
}

/* Takes a material out of its render plane's list. */
void NuMtlRemove(NUMTL *mtl) {
    int i;

    if (mtl->slast != NULL) {
        mtl->slast->snext = mtl->snext;
        if (mtl->snext != NULL) {
            mtl->snext->slast = mtl->slast;
        }
    } else {
        for (i = 0; i < NUMTL_RENDERPLANES; i++) {
            if (smlist[i] == mtl) {
                smlist[i] = smlist[i]->snext;
                if (smlist[i] != NULL) {
                    smlist[i]->slast = NULL;
                }
            }
        }
    }
}

void NuMtlUpdatePS(NUMTL *mtl) {
    NuMtlRemove(mtl);
}

void Unk_00560370(void) {
}

void NuMtlSetZModeLockStatus(int status) {
    g_unk00655064 = status;
}

void NuMtlSetZModeLock(int lock) {
    g_unk0338239c = lock;
}

void NuMtlSetAlphaTestLock(int lock) {
    g_unk03382394 = lock;
}

void NuMtlSetAlphaBlendLock(int lock) {
    g_unk03382398 = lock;
}

void NuMtlSetStencilRender(int mode) {
    g_unk0338242c = mode;
}

void NuMtlAddFxItem(NUMTL *mtl, NURNDRITEM *item) {
    if (numtl_fx_nitems != 1000 && !NuRndrFxItemsDisabled()) {
        fx_items[numtl_fx_nitems].item = item;
        fx_items[numtl_fx_nitems].mtl = mtl;
        numtl_fx_nitems++;
    } else {
        NuError("no more bloom items can be added. max reached");
    }
}

void NuMtlAddShadowItem(NUMTL *mtl, NURNDRITEM *item) {
    item->next = (NURNDRITEM *)mtl->unknown_14[0];
    mtl->unknown_14[0] = (int)item;
}

void NuMtlAdd(NUMTL *mtl) {
    mtl->next = NULL;
    NuMtlInsert(mtl, 0);
}

void NuMtlAddEx(NUMTL *mtl, int renderplane) {
    mtl->next = NULL;
    if (mtl->attrib.fill) {
        mtl->fb_mask = 0;
    } else {
        mtl->fb_mask = 0xff000000;
    }
    NuMtlInsert(mtl, renderplane);
}

void NuMtlRenderListAdd(NUMTLRENDERITEM *item) {
    NUMTL *mtl;
    int pri;

    mtl = item->mtl;
    pri = mtl->sort_pri + 1;
    if (pri >= NUMTL_SORTPRIS) {
        NuError("OT overflow");
        pri = NUMTL_SORTPRIS - 1;
    } else if (pri < 0) {
        pri = 0;
    }
    if (rlist_head[mtl->renderplane][pri] != NULL) {
        rlist_tail[mtl->renderplane][pri]->next = item;
    } else {
        rlist_head[mtl->renderplane][pri] = item;
    }
    rlist_tail[mtl->renderplane][pri] = item;
    item->next = NULL;
}

void NuMtlGet2dBuffer(void) {
    NuError("needs investigating");
}

void NuMtlGet3dBuffer(NUMTL *mtl, int primtype, NUGEOM **geom, NUGEOMPRIM **prim, VARIPTR *buff, VARIPTR *buffend) {
    NuError("needs investigating");
}

void NuMtlGet3dStripBuffer(void) {
    NuError("needs investigating");
}

void NuMtlGet3dShadowBuffer(void) {
    NuError("needs investigating");
}

void NuMtlGet3dDebBuffer(NUMTL *mtl, int primtype, NUGEOM **geom, NUGEOMPRIM **prim, VARIPTR *buff, VARIPTR *buffend) {
    NuError("needs investigating");
}

void NuMtlGet3dDebBuffer2(void) {
    NuError("needs investigating");
}

void NuRndrChangeRenderOrder(int order) {
    g_unk0338244c = order;
}

typedef struct numtlanalysis_s {
    int nmtls;
    int unknown_04;
    int tids[1500];
    int ntids;
    int untextured;
    int nalpha1;
    int nalpha0;
    int nalpha2;
    int nalpha3;
    int blended;
    int blended_untextured;
} NUMTLANALYSIS;

void MaterialListAnalysis(NUMTL *unused) {
    NUMTLANALYSIS a;
    NUMTL *mtl;
    int rp;
    int tid;
    int i;
    int found;

    memset(&a, 0, sizeof(a));
    for (rp = 0; rp < NUMTL_RENDERPLANES; rp++) {
        for (mtl = smlist[rp]; mtl != NULL; mtl = mtl->snext) {
            a.nmtls++;
            if ((i16)(mtl->tid & 0x8000)) {
                tid = mtl->tid & 0x7fff;
            } else {
                tid = mtl->tid;
            }
            found = 0;
            for (i = 0; i < a.ntids; i++) {
                if (a.tids[i] == tid) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                a.tids[a.ntids] = tid;
                a.ntids++;
            }
            if (tid == 0) {
                a.untextured++;
            } else {
                if (mtl->attrib.utc == 0) {
                    a.nalpha0++;
                }
                if (mtl->attrib.utc == 1) {
                    a.nalpha1++;
                }
                if (mtl->attrib.utc == 2) {
                    a.nalpha2++;
                }
                if (mtl->attrib.utc == 3) {
                    a.nalpha3++;
                }
            }
            if (mtl->attrib.alpha) {
                a.blended++;
            }
            if (tid == 0 && mtl->attrib.alpha) {
                a.blended_untextured++;
            }
        }
    }
}

static void NuMtlRenderDebugText(int renderplane) {
    NUMTLDEBUGTEXT *t;
    int i;

    if (renderplane == 16) {
        for (i = 0; i < debug_ntext; i++) {
            t = &debug_text[i];
            Unk_00571ab0(t->font);
            Unk_00571ac0(t->colour, t->colour2);
            Unk_00571a50(t->scale);
            Unk_00571b80(t->x << 4, t->y << 3, t->unknown_10, t->text);
        }
        debug_ntext = 0;
    }
}

void NuMtlAddTextItem(NUMTLDEBUGTEXT *text) {
    debug_text[debug_ntext++] = *text;
}

static void FUN_00560730(void) {
    memset(unknown_348c8b0, 0, sizeof(unknown_348c8b0));
    memset(rlist_head, 0, sizeof(rlist_head));
    g_unk00654fd4 = 0x400;
    numtl_rlist_nfree = 3000;
    g_unk0338240c = 0;
}

void NuMtlSetZOveride_ZBuffer(int override, int enable) {
    mtl_force_zenable = override;
    mtl_forced_zenable = enable;
}

void NuMtlSetZOveride_ZWrite(int override, int enable) {
    mtl_force_zwrite = override;
    mtl_forced_zwrite = enable;
}

void NuMtlSetZOveride_ZFunc(int override, int func) {
    mtl_force_zfunc = override;
    mtl_forced_zfunc = func;
}

void NuMtlAnimate(float timestep) {
    NUMTL *mtl;
    int rp;

    mtl_animation_time += timestep;
    for (rp = 0; rp < NUMTL_RENDERPLANES; rp++) {
        for (mtl = smlist[rp]; mtl != NULL; mtl = mtl->snext) {
            switch (mtl->uanmmode) {
                case 1:
                    mtl->uoffset = mtl->du;
                    break;
                case 2:
                    mtl->du += timestep * mtl->su;
                    mtl->uoffset = mtl->du = mtl->du - NuFloor(mtl->du);
                    break;
                case 3:
                    mtl->uoffset = ANIM_SIN(mtl_animation_time * mtl->su) * mtl->du;
                    break;
                case 4:
                    mtl->uoffset = ANIM_COS(mtl_animation_time * mtl->su) * mtl->du;
                    break;
                default:
                    mtl->uoffset = mtl->du = 0.0f;
                    break;
            }
            switch (mtl->vanmmode) {
                case 1:
                    mtl->voffset = mtl->dv;
                    break;
                case 2:
                    mtl->dv += timestep * mtl->sv;
                    mtl->voffset = mtl->dv = mtl->dv - NuFloor(mtl->dv);
                    break;
                case 3:
                    mtl->voffset = ANIM_SIN(mtl_animation_time * mtl->sv) * mtl->dv;
                    break;
                case 4:
                    mtl->voffset = ANIM_COS(mtl_animation_time * mtl->sv) * mtl->dv;
                    break;
                default:
                    mtl->voffset = mtl->dv = 0.0f;
                    break;
            }
        }
    }
    mtl_animation_reset = 0;
}

void NuMtlAnimateSetMask(int mask) {
    mtl_animation_mask = mask;
}

void NuMtlAnimateSetSpeedScale(float scale) {
    mtl_animation_speed_scale = scale;
}

static int mtl_ignore_effects_geom;

void NuMtlIgnoreEffectsGeom(int ignore) {
    mtl_ignore_effects_geom = ignore;
}

void NuMtlAppendMtl(NUMTL *host, NUMTL *mtl) {
    if (host != NULL) {
        while (host->next != NULL) {
            host = host->next;
        }
        host->next = mtl;
    }
}

void NuMtlDetachMtl(NUMTL *host) {
    host->next = host->next->next;
}

/* Sets the render plane new materials go to; returns the old one. */
int NuMtlSetCurrentRenderPlane(int renderplane) {
    int rv;

    rv = numtl_renderplane;
    if (renderplane < 0 || renderplane >= NUMTL_RENDERPLANES) {
        NuError("NuMtlSetCurrentRenderPlane out of range");
    }
    numtl_renderplane = renderplane;
    return rv;
}

int NuMtlGetSysBuffSize(int cnt) {
    return cnt * sizeof(NUMTL);
}

void NuMtlSetRenderPlane(NUMTL *mtl, int renderplane) {
    mtl->renderplane = renderplane;
    NuMtlInsert(mtl, mtl->renderplane);
}

void NuMtlSetRenderPlaneOrder(int renderplane, int order) {
    int ix;
    int i;

    if (order >= NUMTL_RENDERPLANES) {
        NuError("neworder of %d exceeds maximum renderplane position of %d", order, NUMTL_RENDERPLANES);
    }
    ix = render_plane_ix[renderplane];
    if (order > ix) {
        for (i = ix; i != order; i++) {
            render_plane_order[i] = render_plane_order[i + 1];
            render_plane_ix[render_plane_order[i]] = i;
        }
        render_plane_order[i] = renderplane;
        render_plane_ix[renderplane] = i;
    } else if (order < ix) {
        for (i = ix; i != order; i--) {
            render_plane_order[i] = render_plane_order[i - 1];
            render_plane_ix[render_plane_order[i]] = i;
        }
        render_plane_order[i] = renderplane;
        render_plane_ix[renderplane] = i;
    }
}

void NuMtlSetDecal(NUMTL *mtl, int l, int k) {
    mtl->unknown_24 = l;
    mtl->unknown_25 = k;
    if (mtl->tid != 0) {
        FUN_00563750(mtl->tid, l, k);
    }
}

static int NuMtlReadEventDefault(NUMTL *mtl) {
    NuError("error");
    return 0;
}

void NuMtlSetAlphaTest(NUMTL *mtl) {
    if (mtl->attrib.atst != 1) {
        d3dSetRenderState(15, 1); /* D3DRS_ALPHATESTENABLE */
        if (mtl->attrib.atst == 1) {
            d3dSetRenderState(25, 8); /* D3DRS_ALPHAFUNC, D3DCMP_ALWAYS */
        } else if (mtl->attrib.atst == 0) {
            d3dSetRenderState(25, 1);
        } else if (mtl->attrib.atst == 3) {
            d3dSetRenderState(25, 4);
        } else if (mtl->attrib.atst == 4) {
            d3dSetRenderState(25, 3);
        } else if (mtl->attrib.atst == 5) {
            d3dSetRenderState(25, 7);
        } else if (mtl->attrib.atst == 6) {
            d3dSetRenderState(25, 5);
        } else if (mtl->attrib.atst == 7) {
            d3dSetRenderState(25, 6);
        } else if (mtl->attrib.atst == 2) {
            d3dSetRenderState(25, 2);
        } else {
            NuError("mtl->attrib.atst has invalid flag");
        }
        d3dSetRenderState(24, mtl->attrib.aref * 2); /* D3DRS_ALPHAREF */
    } else {
        d3dSetRenderState(15, 0);
    }
}

void NuMtlSetAlphaFail(NUMTL *mtl) {
    if (mtl->attrib.atst == 1) {
        return;
    }
    if (mtl->attrib.atst == 0) {
        d3dSetRenderState(25, 8);
    } else if (mtl->attrib.atst == 3) {
        d3dSetRenderState(25, 5);
    } else if (mtl->attrib.atst == 4) {
        d3dSetRenderState(25, 6);
    } else if (mtl->attrib.atst == 5) {
        d3dSetRenderState(25, 2);
    } else if (mtl->attrib.atst == 6) {
        d3dSetRenderState(25, 4);
    } else if (mtl->attrib.atst == 7) {
        d3dSetRenderState(25, 3);
    } else if (mtl->attrib.atst == 2) {
        d3dSetRenderState(25, 7);
    }
    if (mtl->attrib.afail == 0) {
        d3dSetRenderState(168, 0); /* D3DRS_COLORWRITEENABLE */
        d3dSetRenderState(14, 0);  /* D3DRS_ZWRITEENABLE */
    } else if (mtl->attrib.afail == 1) {
        d3dSetRenderState(14, 0);
    } else if (mtl->attrib.afail == 2) {
        d3dSetRenderState(168, 0);
        d3dSetRenderState(14, 1);
    } else if (mtl->attrib.afail == 3) {
        d3dSetRenderState(168, 7);
        d3dSetRenderState(14, 0);
    } else {
        NuError("mtl->attrib.afail has invalid flag");
    }
}

void NuMtlSetShadowBlend(NUMTL *mtl, int *blend, float *params) {
    mtl->fxid = 0xe3;
    numtl_shadowblend[0] = blend[0];
    numtl_shadowblend_params[0] = params[0];
    numtl_shadowblend[1] = blend[1];
    numtl_shadowblend_params[1] = params[1];
    numtl_shadowblend[2] = blend[2];
    numtl_shadowblend_params[2] = params[2];
    numtl_shadowblend[3] = blend[3];
    numtl_shadowblend_params[3] = params[3];
}

void NuRndrSetCullDebug(int enable) {
    mtl_cull_option = enable;
}

int NuRndrGetCullDebug(void) {
    return mtl_cull_option;
}

int NuMtlSpecialSetUV(NUHSPECIAL *special, float u, float v) {
    NUGEOM *geom;
    int cnt;

    if (special->scene == NULL) {
        return 0;
    }
    geom = special->scene->gobjs[special->special->instance->objid]->geom;
    for (cnt = 1; geom != NULL; cnt++) {
        if (geom->mtl->uanmmode == 1) {
            geom->mtl->du = u;
        }
        if (geom->mtl->vanmmode == 1) {
            geom->mtl->dv = v;
        }
        geom = geom->next;
    }
    return cnt;
}

void NuMtlChecklist(int renderplane, NUMTL *check) {
    NUMTL *mtl;

    for (mtl = smlist[renderplane]; mtl != NULL; mtl = mtl->snext) {
    }
}

int NuMtlGetOverrideState(void) {
    return mtl_context_passes;
}

void NuMtlSetOverrideState(int state) {
    mtl_context_passes = state;
}

NUMTL *NuMtlCreateEx(int cnt, int renderplane) {
    NUMTL *sm;
    NUMTL *prev;
    int i;

    sm = NULL;
    prev = NULL;
    for (i = 0; i < cnt; i++) {
        sm = &mtl_store[NuMtlGetEmptyMatPoolSlot()];
        memset(sm, 0, sizeof(NUMTL));
        sm->used = 1;
        sm->alpha = 1.0f;
        sm->attrib.filter = 2;
        sm->attrib.atst = 5;
        sm->attrib.aref = 127;
        sm->attrib.afail = 3;
        NuMtlInsert(sm, renderplane);
        sm->next = prev;
        prev = sm;
        numtl_count++;
        numtl_nmtls++;
    }
    return sm;
}

void Unk_00560e30(void) {
}

void Unk_00560e40(void) {
}

void NuMtlSetUVOffsetPS(NUMTL *mtl, float u, float v) {
}

void NuMtlSetShaderDescPS(NUMTL *mtl, NUSHADERMTLDESC *desc) {
}

NUMTL *NuMtlCreate(int cnt) {
    return NuMtlCreateEx(cnt, numtl_renderplane);
}

void NuMtlDestroy(NUMTL *mtl) {
    NUMTLGEOMREF *ref;

    if (mtl->tid != 0) {
        NuTexUnRef(mtl->tid);
    }
    if (mtl->unknown_08 != NULL) {
        NuPCGeomRelease(mtl->unknown_08->geom);
    }
    if (mtl->unknown_0c != NULL) {
        NuPCGeomRelease(mtl->unknown_0c->geom);
    }
    for (ref = mtl->unknown_10; ref != NULL; ref = ref->next) {
        NuPCGeomRelease(ref->geom);
    }
    NuMtlRemove(mtl);
    mtl->used = 0;
    numtl_nmtls--;
    numtl_count--;
}

typedef struct numtlfileattrib_s {
    unsigned int alpha : 2;
    unsigned int filter : 2;
    unsigned int fx : 2;
    unsigned int utc : 2;
    unsigned int vtc : 2;
    unsigned int cull : 2;
    unsigned int zmode : 2;
    unsigned int lighting : 2;
    unsigned int colour : 1;
    unsigned int fill : 1;
    unsigned int atst : 3;
    unsigned int aref : 8;
    unsigned int afail : 2;
    unsigned int uvmode : 1;
} NUMTLFILEATTRIB;

typedef struct numtlfile_s {
    NUMTL *next;
    NUMTLFILEATTRIB attrib;
    NUCOLOUR3 ambient;
    NUCOLOUR3 diffuse;
    float power;
    int unknown_24;
    float unknown_28;
    float unknown_2c;
    int unknown_30;
    float alpha;
    i16 tid;
    i16 pad_3a;
    i16 sort_pri;
    unsigned char fxid;
    unsigned char special_id;
    i16 K;
    unsigned char L;
    unsigned char uanmmode : 4;
    unsigned char vanmmode : 4;
    float du;
    float dv;
    float su;
    float sv;
} NUMTLFILE;

NUMTL *NuMtlRead(NUFILE fh) {
    NUMTLFILE m;
    NUMTL *mtl;

    mtl = NuMtlCreate(1);
    NuError("mtlsize=%d", sizeof(NUMTL));
    NuFileRead(fh, &m, sizeof(m));
    mtl->next = m.next;
    mtl->ambient = m.ambient;
    mtl->diffuse = m.diffuse;
    mtl->power = m.power;
    mtl->unknown_64 = m.unknown_24;
    mtl->unknown_68 = m.unknown_28;
    mtl->unknown_6c = m.unknown_2c;
    mtl->alpha = m.alpha;
    mtl->tid = m.tid;
    mtl->sort_pri = m.sort_pri;
    mtl->K += m.K;
    mtl->L += m.L;
    mtl->uanmmode = m.uanmmode;
    mtl->vanmmode = m.vanmmode;
    mtl->du = m.du;
    mtl->dv = m.dv;
    mtl->su = m.su;
    mtl->sv = m.sv;
    mtl->fxid = m.fxid;
    mtl->special_id = m.special_id;
    mtl->attrib.alpha = m.attrib.alpha;
    mtl->attrib.filter = m.attrib.filter;
    mtl->attrib.fx = m.attrib.fx;
    mtl->attrib.utc = m.attrib.utc;
    mtl->attrib.vtc = m.attrib.vtc;
    mtl->attrib.cull = m.attrib.cull;
    mtl->attrib.zmode = m.attrib.zmode;
    mtl->attrib.lighting = m.attrib.lighting;
    mtl->attrib.colour = m.attrib.colour;
    mtl->attrib.fill = 0;
    mtl->attrib.atst = m.attrib.atst;
    mtl->attrib.aref = m.attrib.aref;
    mtl->attrib.afail = m.attrib.afail;
    mtl->attrib.uvmode = m.attrib.uvmode;
    mtl->attrib.ot = 0;
    mtl->attrib.shade = 0;
    mtl->attrib.date = 0;
    mtl->attrib.datm = 0;
    mtl->power = m.power;
    mtl->unknown_64 = m.unknown_24;
    mtl->unknown_68 = m.unknown_28;
    mtl->unknown_6c = m.unknown_2c;
    mtl->next = m.next;
    return mtl;
}

NUMTL *oldNuMtlRead(NUFILE fh) {
    NUMTL *mtl;

    mtl = NuMtlCreate(1);
    g_unk037fd4f0 = mtl;
    NuFileRead(fh, mtl, sizeof(NUMTL));
    g_unk037fd360 = *mtl;
    return mtl;
}

void NuMtlUpdate(NUMTL *mtl) {
    NuMtlRemove(mtl);
    NuMtlInsert(mtl, mtl->renderplane);
}

typedef struct numtldupe_s {
    struct numtldupe_s *next;
    NUMTL *mtl;
} NUMTLDUPE;

int NuMtlDupeGobjs(NUMTLDUPE *list, NUMTL *store, NUMTL **first, NUMTL **second) {
    int i = 0;
    int n;

    n = 1;
    for (; list != NULL; list = list->next) {
        store[i] = *list->mtl;
        store[i + 1] = *list->mtl;
        NuMtlAddEx(&store[i], store[i].renderplane);
        NuMtlAddEx(&store[i + 1], store[i + 1].renderplane);
        first[n] = &store[i];
        second[n] = &store[i + 1];
        list->mtl->special_id = n;
        n++;
        i += 2;
    }
    return n;
}

void NuMtlAddRndrItem(NUMTL *mtl, NURNDRITEM *item) {
    NUMTLRENDERITEM *entry;
    NUMTLCAPTURE *c;
    int sorted;

    if (item->unknown_20 != NULL && item->unknown_20->mtl != mtl && item->unknown_34 != NULL) {
        item->unknown_34->mtl = mtl;
    } else {
        item->unknown_34->mtl = NULL;
    }
    if (g_unk0369d550 && mtl->fxid == 0x90) {
        NuMtlAddFxItem(mtl, item);
    }
    if (g_unk0338242c) {
        c = &capture[capture_count];
        c->item = item;
        c->mtl = mtl;
        c->tag = g_unk0338242c;
        if (capture_count) {
            capture[capture_count - 1].next = c;
        }
        capture_count++;
    } else {
        sorted = !(mtl->attrib.alpha == 0 && !(item->flags & 2) && mtl->fxid != 0x82);
        if (sorted) {
            if (numtl_rlist_nfree) {
                numtl_rlist_nfree--;
                entry = &rlist_pool[numtl_rlist_nfree];
                entry->item = item;
                entry->mtl = mtl;
                entry->dist = NuRndrItemDistance(item);
                NuMtlRenderListAdd(entry);
            } else {
                NuError("OT overflow");
            }
        } else {
            item->next = mtl->rs;
            mtl->rs = item;
        }
    }
}

void NuMtlAddRndrItemEx(NUMTL *mtl, NURNDRITEM *item) {
    NUMTLRENDERITEM *entry;

    if (numtl_rlist_nfree) {
        item->unknown_18 = mtl->unknown_24;
        item->unknown_1a = mtl->unknown_25;
        numtl_rlist_nfree--;
        entry = &rlist_pool[numtl_rlist_nfree];
        entry->item = item;
        entry->mtl = mtl;
        entry->dist = NuRndrItemDistance(item);
        NuMtlRenderListAdd(entry);
    } else {
        NuError("Out of room for face-ons in the list");
    }
}

void NuMtlSetRenderStates(NUMTL *mtl) {
    if (mtl == NULL) {
        d3dSetRenderState(27, 0); /* D3DRS_ALPHABLENDENABLE */
        d3dSetRenderState(15, 0); /* D3DRS_ALPHATESTENABLE */
        d3dSetRenderState(7, 1);  /* D3DRS_ZENABLE */
        d3dSetRenderState(14, 1); /* D3DRS_ZWRITEENABLE */
        d3dSetRenderState(23, 4); /* D3DRS_ZFUNC, D3DCMP_LESSEQUAL */
        return;
    }
    /* D3DRS_SRCBLEND (19), D3DRS_DESTBLEND (20) and D3DRS_BLENDOP (171) */
    if (mtl->attrib.alpha == 0) {
        d3dSetRenderState(27, 0);
        d3dSetRenderState(19, 2); /* D3DBLEND_ONE */
        d3dSetRenderState(20, 1); /* D3DBLEND_ZERO */
        NuRndrFogRestore();
    } else if (mtl->attrib.alpha == 1) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1); /* D3DBLENDOP_ADD */
        d3dSetRenderState(19, 5);  /* D3DBLEND_SRCALPHA */
        d3dSetRenderState(20, 6);  /* D3DBLEND_INVSRCALPHA */
        NuRndrFogRestore();
    } else if (mtl->attrib.alpha == 2) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 5);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 3) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 3); /* D3DBLENDOP_REVSUBTRACT */
        d3dSetRenderState(19, 5);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 6) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 9); /* D3DBLEND_DESTCOLOR */
        d3dSetRenderState(20, 5);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 5) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 3);
        d3dSetRenderState(19, 1);
        d3dSetRenderState(20, 6);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 4) {
        d3dSetRenderState(27, 1);
        d3dSetRenderState(171, 1);
        d3dSetRenderState(19, 5);
        d3dSetRenderState(20, 2);
        NuRndrFogBlack();
    } else if (mtl->attrib.alpha == 10) {
        d3dSetRenderState(27, 0);
        d3dSetRenderState(19, 2);
        d3dSetRenderState(20, 1);
        NuRndrFogRestore();
    } else if (mtl->attrib.alpha == 7) {
        // Exact, but this spelling is a guess: two modes that set nothing
    } else if (mtl->attrib.alpha == 8) {
    }
    d3dSetRenderState(15, 0);
    /* D3DRS_CULLMODE (22): D3DCULL_NONE, CW, CCW */
    if (mtl_cull_option) {
        if (mtl->attrib.cull != 2 && (pc_render_flags & 8)) {
            if (mtl->attrib.cull == 1) {
                d3dSetRenderState(22, 2);
            } else {
                d3dSetRenderState(22, 3);
            }
        } else {
            d3dSetRenderState(22, 1);
        }
    } else if (mtl->attrib.cull == 0) {
        d3dSetRenderState(22, 3);
    } else if (mtl->attrib.cull == 1) {
        d3dSetRenderState(22, 2);
    } else {
        d3dSetRenderState(22, 1);
    }
    if (mtl->attrib.zmode == 0) {
        d3dSetRenderState(7, 1);
        d3dSetRenderState(14, 1);
        d3dSetRenderState(23, 4);
    } else if (mtl->attrib.zmode == 1) {
        d3dSetRenderState(7, 1);
        d3dSetRenderState(14, 0);
        d3dSetRenderState(23, 4);
    } else if (mtl->attrib.zmode == 2) {
        d3dSetRenderState(7, 1);
        d3dSetRenderState(14, 1);
        d3dSetRenderState(23, 8); /* D3DCMP_ALWAYS */
    } else if (mtl->attrib.zmode == 3) {
        d3dSetRenderState(7, 0);
        d3dSetRenderState(14, 0);
        d3dSetRenderState(23, 8);
    } else {
        NuError("Unhandled material state found");
    }
    if (mtl_force_zenable) {
        d3dSetRenderState(7, mtl_forced_zenable);
    }
    if (mtl_force_zwrite) {
        d3dSetRenderState(14, mtl_forced_zwrite);
    }
    if (mtl_force_zfunc) {
        d3dSetRenderState(23, mtl_forced_zfunc);
    }
    numtl_atst = mtl->attrib.atst;
    numtl_aref = mtl->attrib.aref * 2;
    numtl_afail = mtl->attrib.afail;
}

void NuMtlSet(NUMTL *mtl, void *item) {
    NuTexSetMtl(mtl);
    NuMtlSetRenderStates(mtl);
}

static int (*NuMtlReadEvent)(NUMTL *mtl) = NuMtlReadEventDefault;

void *NuMtlReadEventSetHandler(int (*handler)(NUMTL *mtl)) {
    void *old;

    old = NuMtlReadEvent;
    NuMtlReadEvent = handler;
    if (handler == NULL) {
        NuMtlReadEvent = NuMtlReadEventDefault;
    }
    return old;
}

void NuMtlRenderSorted(int first, int last) {
    NUMTLRENDERITEM *item;
    int saved;
    int saved2;
    int special;
    int pass;
    int i;

    for (i = first; i <= last; i++) {
        for (item = rlist_head[0][i]; item != NULL; item = item->next) {
            special = item->item->effect == 0x53 || item->item->effect == 0x52;
            if (special || item->item->effect == 5 || item->item->effect == 8 || item->item->effect == 6 || item->item->effect == 7 ||
                item->item->effect == 0x50 || item->item->effect == 0x51 || item->item->effect == 0x54) {
                if (item->item->unknown_20->mtl->next != NULL) {
                    if (!special) {
                        FUN_0056f810(0.1f, 0.7f, item->mtl->next);
                    }
                    NuTexSetMtl(item->mtl->next);
                    NuMtlSetRenderStates(item->mtl->next);
                } else {
                    if (!special) {
                        FUN_0056f810(0.1f, 0.7f, item->mtl);
                    }
                    NuTexSetMtl(item->mtl);
                    NuMtlSetRenderStates(item->mtl);
                }
                d3dGetRenderState(14, &saved);
                d3dSetRenderState(14, 0);
                NuRndrItem(item->item);
                d3dSetRenderState(14, saved);
                continue;
            }
            if (mtl_context_passes && (item->mtl->context & 0x80)) {
                pass = item->mtl->context & 3;
            } else {
                pass = -1;
            }
            if (pass == 0) {
                NuMtlSetRenderStates(item->mtl);
                NuTexSetMtl(item->mtl);
                d3dSetRenderState(15, 0);      /* D3DRS_ALPHATESTENABLE */
                d3dGetRenderState(14, &saved); /* D3DRS_ZWRITEENABLE */
                d3dSetRenderState(14, (item->mtl->context & 4) != 0);
                NuRndrItem(item->item);
                d3dSetRenderState(14, saved);
                continue;
            }
            if (pass == 1) {
                NuMtlSetRenderStates(item->mtl);
                NuTexSetMtl(item->mtl);
                NuMtlSetAlphaTest(item->mtl);
                d3dSetRenderState(24, item->mtl->attrib.aref); /* D3DRS_ALPHAREF */
                d3dGetRenderState(14, &saved);
                d3dSetRenderState(14, 1);
                NuRndrItem(item->item);
                d3dSetRenderState(14, saved);
                continue;
            }
            NuMtlSetRenderStates(item->mtl);
            NuTexSetMtl(item->mtl);
            if (item->mtl->attrib.atst != 1 && item->item->type != 4) {
                NuMtlSetAlphaTest(item->mtl);
            }
            if (item->mtl->attrib.alpha == 10) {
                if (item->mtl->attrib.atst == 1) {
                    d3dSetRenderState(15, 1);
                    d3dSetRenderState(25, 7); /* D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL */
                    d3dSetRenderState(24, 0x80);
                }
                d3dGetRenderState(14, &saved);
                d3dSetRenderState(14, 1);
                NuRndrItem(item->item);
                d3dSetRenderState(14, saved);
            } else {
                NuRndrItem(item->item);
                if (item->mtl->attrib.atst != 1 && item->item->type != 4) {
                    d3dGetRenderState(168, &saved); /* D3DRS_COLORWRITEENABLE */
                    d3dGetRenderState(14, &saved2);
                    NuMtlSetAlphaFail(item->mtl);
                    NuRndrItem(item->item);
                    d3dSetRenderState(168, saved);
                    d3dSetRenderState(14, saved2);
                }
            }
        }
    }
    /* Filler: this test makes the function exact; nothing shows what the original had here. The loop checks its range itself. */
    if (last > 0 || first < last) {
        for (; first < last; first++) {
            rlist_head[0][first] = NULL;
        }
    }
}

NUMTL *NuMtlCreateBuff(int cnt, VARIPTR *buff, VARIPTR buffend) {
    NUMTL *mtl;

    mtl = (NUMTL *)((buff->intaddr + 0xf) & ~0xf);
    buff->intaddr = ((buff->intaddr + 0xf) & ~0xf) + sizeof(NUMTL);
    memset(mtl, 0, sizeof(NUMTL));
    mtl->intalloc = 0;
    mtl->attrib.afail = 3;
    mtl->attrib.shade = 1;
    mtl->attrib.fill = 0;
    mtl->alpha = 1.0f;
    mtl->K = -90;
    mtl->L = 0;
    mtl->du = 0.0f;
    mtl->dv = 0.0f;
    mtl->su = 0.0f;
    mtl->sv = 0.0f;
    mtl->sort_pri = 0x7fff;
    mtl->attrib.filter = 1;
    mtl->attrib.atst = 5;
    mtl->attrib.aref = 127;
    mtl->fb_mask = 0xff000000;
    mtl->fxid = 0;
    mtl->special_id = 0;
    mtl->next = NULL;
    NuMtlInsert(mtl, 0);
    return mtl;
}

typedef struct numtlvariant_s {
    NUMTL *mtl;
    NUMTL *forced;
    int shader;
} NUMTLVARIANT;

void NuMtlCreateDefault(void) {
    numtl_defaultmtl3d = NuMtlCreateEx(1, numtl_renderplane);
    numtl_defaultmtl3d->diffuse.r = 1.0f;
    numtl_defaultmtl3d->diffuse.g = 1.0f;
    numtl_defaultmtl3d->diffuse.b = 1.0f;
    numtl_defaultmtl3d->attrib.zmode = 0;
    numtl_defaultmtl3d->alpha = 1.0f;
    numtl_defaultmtl3d->attrib.alpha = 0;
    numtl_defaultmtl3d->K = -100;
    numtl_defaultmtl3d->L = 0;
    numtl_defaultmtl2d = NuMtlCreateEx(1, numtl_renderplane);
    numtl_defaultmtl2d->diffuse.r = 0.0f;
    numtl_defaultmtl2d->diffuse.g = 0.0f;
    numtl_defaultmtl2d->diffuse.b = 0.0f;
    numtl_defaultmtl2d->attrib.cull = 2;
    numtl_defaultmtl2d->attrib.zmode = 1;
    numtl_defaultmtl2d->alpha = 1.0f;
    numtl_defaultmtl2d->attrib.alpha = 0;
    numtl_defaultmtl3d->K = -100;
    numtl_defaultmtl3d->L = 0;
    numtl_defaultmtl2dblend = NuMtlCreateEx(1, numtl_renderplane);
    numtl_defaultmtl2dblend->diffuse.r = 0.0f;
    numtl_defaultmtl2dblend->diffuse.g = 0.0f;
    numtl_defaultmtl2dblend->diffuse.b = 0.0f;
    numtl_defaultmtl2dblend->attrib.cull = 2;
    numtl_defaultmtl2dblend->attrib.zmode = 3;
    numtl_defaultmtl2dblend->alpha = 1.0f;
    numtl_defaultmtl2dblend->attrib.alpha = 1;
    numtl_defaultmtl2dblend->K = -100;
    numtl_defaultmtl2dblend->L = 0;
}

/* Destroys every material in the render plane lists. */
void NuMtlRelease(void) {
    NUMTL *next;
    NUMTL *sm;
    int n;

    for (n = 0; n < NUMTL_RENDERPLANES; n++) {
        sm = smlist[n];
        smlist[n] = NULL;
        while (sm != NULL) {
            next = sm->snext;
            NuMtlDestroy(sm);
            sm = next;
        }
    }
}

void NuMtlClose(void) {
    if (initialised) {
        NuMtlRelease();
        initialised = 0;
    }
}

void FUN_00561db0(void) {
    int i;

    if (numtl_fx_nitems > 0) {
        for (i = 0; i < numtl_fx_nitems; i++) {
            NuTexSetMtl(fx_items[i].mtl);
            NuMtlSetRenderStates(fx_items[i].mtl);
            NuRndrItem(fx_items[i].item);
        }
    }
}

void NuMtlRenderItems(int renderplane) {
    NUMTL *mtl;
    NURNDRITEM *item;

    d3dSetRenderState(15, 0);
    d3dSetRenderState(7, 1);
    d3dSetRenderState(14, 1);
    for (mtl = smlist[renderplane]; mtl != NULL; mtl = mtl->snext) {
        item = mtl->rs;
        if (item != NULL) {
            if (item->effect == 5 || item->effect == 8 || item->effect == 6 || item->effect == 7 || item->effect == 0x50 ||
                item->effect == 0x51 || item->effect == 0x52 || item->effect == 0x53 || item->effect == 0x54) {
                if (item->unknown_20->mtl->next != NULL) {
                    FUN_0056f810(0.1f, 0.7f, item->unknown_20->mtl->next);
                    NuTexSetMtl(item->unknown_20->mtl->next);
                    NuMtlSetRenderStates(item->unknown_20->mtl->next);
                } else {
                    FUN_0056f810(0.1f, 0.7f, item->unknown_20->mtl);
                    NuTexSetMtl(item->unknown_20->mtl);
                    NuMtlSetRenderStates(item->unknown_20->mtl);
                }
            } else {
                NuTexSetMtl(mtl);
                NuMtlSetRenderStates(mtl);
            }
            for (; item != NULL; item = item->next) {
                NuRndrItem(item);
            }
            mtl->rs = NULL;
        }
    }
}

void NuMtlInit(void) {
    int n;
    int i;

    if (initialised) {
        NuMtlRelease();
    }
    memset(mtl_store, 0, sizeof(mtl_store));
    n = 0;
    numtl_nmtls = 0;
    for (i = 0; i < NUMTL_RENDERPLANES; i++) {
        smlist[i] = NULL;
        smtime[i] = 0;
    }
    for (; n < NUMTL_RENDERPLANES; n++) {
        render_plane_order[n] = n;
        render_plane_ix[n] = n;
    }
    initialised = 1;
    unknown_348c89c = 0;
    unknown_348c8a0 = 0;
    NuMtlCreateDefault();
    memset(rlist_head, 0, sizeof(rlist_head));
    unknown_348c894 = 0;
    unknown_348c898 = 0;
}

void FUN_005620b0(void) {
    NuMtlInit();
}

void NuMtlRender(void) {
    int fog;
    int rp;
    int i;

    for (i = 0; i < 8; i++) {
        d3dSetSamplerState(i, 1, 3); /* D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP */
        d3dSetSamplerState(i, 2, 3); /* D3DSAMP_ADDRESSV */
        d3dSetSamplerState(i, 5, 2); /* D3DSAMP_MAGFILTER, D3DTEXF_LINEAR */
        d3dSetSamplerState(i, 6, 2); /* D3DSAMP_MINFILTER */
        d3dSetSamplerState(i, 7, 2); /* D3DSAMP_MIPFILTER */
    }
    NuRndrFlushVerts();
    for (rp = 0; rp < 16; rp++) {
        NuMtlRenderItems(rp);
        NuMtlRenderSorted(rp * NUMTL_SORTPRIS, rp * NUMTL_SORTPRIS + NUMTL_SORTPRIS - 1);
        NuMtlRenderDebugText(rp);
    }
    fog = NuRndrFogEnable(0);
    PCFrameLock();
    NuRndrQueueDraw();
    NuRndrStencilShadows();
    NuRndrFogEnable(fog);
    NuRndrFlushPrims();
    fog = NuRndrFogEnable(0);
    FUN_00581240();
    NuRndrQueueDrawScreen();
    PCFrameUnlock();
    NuRndrFogEnable(fog);
    FUN_00560730();
}

void FUN_005621b0(void) {
    NuMtlInit();
}

void Unk_005621c0(void) {
}

void Unk_005621d0(void) {
}

void Unk_005621e0(void) {
}

void FUN_005621f0(void) {
}

void FUN_00562200(void) {
    NuError("is not expected");
}
