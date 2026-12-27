// from matohero src/nu2api/nu3d/pc/numtl.c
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

void NuMtlAddFxItem(NUMTL *mtl, NURNDRITEM *item) {
    if (numtl_fx_nitems != 1000 && !NuRndrFxItemsDisabled()) {
        fx_items[numtl_fx_nitems].item = item;
        fx_items[numtl_fx_nitems].mtl = mtl;
        numtl_fx_nitems++;
    }
}

void NuMtlAdd(NUMTL *mtl) {
    mtl->next = NULL;
    NuMtlInsert(mtl, 0);
}

void NuMtlAddEx(NUMTL *mtl, int renderplane) {
    mtl->next = NULL;
    mtl->fb_mask = mtl->attrib.fill ? 0 : 0xff000000;
    NuMtlInsert(mtl, renderplane);
}

void NuMtlRenderListAdd(NUMTLRENDERITEM *item) {
    NUMTL *mtl;
    int pri;

    mtl = item->mtl;
    pri = mtl->sort_pri + 1;
    if (pri >= NUMTL_SORTPRIS) {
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

void NuMtlDetachMtl(NUMTL *host) {
    host->next = host->next->next;
}

/* Sets the render plane new materials go to; returns the old one. */
int NuMtlSetCurrentRenderPlane(int renderplane) {
    int rv;

    rv = numtl_renderplane;
    numtl_renderplane = renderplane;
    return rv;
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
    }
}

NUMTL *NuMtlCreate(int cnt) {
    return NuMtlCreateEx(cnt, numtl_renderplane);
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
    }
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
