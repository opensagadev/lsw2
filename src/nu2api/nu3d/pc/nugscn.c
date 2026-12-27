// from matohero src/nu2api/nu3d/pc/nugscn.c
#include "nu2api/nu3d/nugscn.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nucore/nuptrblock.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nu3d/nutexanim.h"

#include <string.h>

typedef struct gsc_load_context_s {
    int memsize;
    VARIPTR memfile;
    VARIPTR *buffer;
    VARIPTR buffend;
    char *gscfile;
} GSC_LOAD_CONTEXT;

void PCFrameLock(void);
void PCFrameUnlock(void);
void d3dRelease(void **obj);
void d3dCreateIndexBuffer(int length, int usage, int format, int pool, void **ib, void *unknown);
void d3dCreateTextureFromMemory(void *data, int size, void **tex);

void NuGobjDestroy(NUGOBJ *gobj);
int NuRndrShadowsEnabled(void);
int NuRndrGetShadowCamera(int index, NUCAMERA *camera);
extern unsigned char g_unk0369d4f8;
extern int g_unk0369d4fc;
extern int g_unk0369d500;
extern NUCAMERA global_camera;

int disable_crossfade = 1;

float g_unk00653a88 = 1.5f;

float g_unk00653a8c = 0.5f;

int g_unk008f881c;

int g_unk008fcba4;

static VARIPTR buffer_start;

static VARIPTR *buffer_freeptr;

static VARIPTR buffer_tmpptr;

static VARIPTR buffer_endptr;

static VARIPTR buffer_tmpstart;

static VARIPTR buffer_tmpend;

static VARIPTR readfile_base;

static GSC_LOAD_CONTEXT gsc_load_context;

static NUGSCN *gscene;

typedef struct nugscfg_s {
    char *name;
    int datasize;
} NUGSCFG;

/* The file stores pointers as offsets from where they are stored (0 for NULL). */
#define FIXUP(p) ((p) != NULL ? (void *)((int)(p) + (int)&(p)) : NULL)

int GScnGobjInView(NUGOBJ *gobj, NUMTX *wm, int unused) {
    NUMTX m;
    NUMTX mtx;
    int outcode;

    if (gobj->next_gobj != NULL && (gobj->flags & 2) == 0) {
        NuMtxSetIdentity(&m);
        m._30 = gobj->exdata.origin.x;
        m._31 = gobj->exdata.origin.y;
        m._32 = gobj->exdata.origin.z;
        NuMtxMul(&mtx, &m, wm);
        outcode = NuCameraClipTestExtents(&gobj->min, &gobj->max, &mtx, 0.0f, 0);
    } else {
        outcode = NuCameraClipTestExtents(&gobj->min, &gobj->max, wm, 0.0f, 0);
    }
    if (outcode > 1) {
        outcode = 1;
    }
    return outcode;
}

void NuGScnShadowReceivers(NUGSCN *scn) {
    NUMTX windmtx;
    NUCAMERA scam;
    NUCAMERA cam;
    NUINSTANCE *i;
    int cnt;

    cam = *NuCameraGetCam();
    if (NuRndrGetShadowCamera(0, &scam) == -1) {
        return;
    }
    NuCameraSet(&scam);
    cnt = scn->numinstance;
    i = scn->instances + cnt;
    for (; cnt != 0; cnt--) {
        i--;
        if (i->flags.visible & (i->flags.visitest || i->flags.novisitest)) {
            if (i->anim != NULL) {
                i->flags.receives_shadows = GScnGobjInView(scn->gobjs[i->objid], &i->anim->mtx, 0);
            } else if ((float)i->windscale == 0.0f) {
                i->flags.receives_shadows = GScnGobjInView(scn->gobjs[i->objid], &i->mtx, 0);
            } else {
                WindShear(&windmtx, &i->mtx, i->windscale, i->windspeed);
                i->flags.receives_shadows = GScnGobjInView(scn->gobjs[i->objid], &windmtx, 0);
            }
        } else {
            i->flags.receives_shadows = 0;
        }
    }
    NuCameraSet(&cam);
}

void NuGSceneProcessCrossFade(NUGSCN *sc) {
    int count;

    if (disable_crossfade != 0) {
        return;
    }
    if (sc->gobjs[0]->colourref == NULL && sc->gobjs[0]->focolourref == NULL) {
        return;
    }
    if (sc->do_crossfade == 0) {
        return;
    }
    count = sc->crossfaderate;
    do {
        if (count > 0) {
            sc->crossfadegobj = sc->crossfadegobj + 1;
            if (sc->crossfadegobj >= sc->numgobj) {
                sc->crossfadegobj = 0;
            }
        } else {
            if (sc->crossfadecref->count == 0) {
                sc->crossfadegobj++;
            }
            if (sc->crossfadegobj >= sc->numgobj) {
                sc->crossfadegobj = 0;
            }
            break;
        }
    } while (sc->crossfadegobj != sc->crossfadefirst);
    if (sc->crossfadegobj == sc->crossfadefirst) {
        sc->do_crossfade = 0;
    }
}

/* Steps the scene's instance animations by dt and sets their matrices (the evaluated
 * matrix, moved by the instance's position), then the cross-fade. */
void NuGScnUpdate(NUGSCN *scn, float dt) {
    NUANIMDATA *animdata;
    float AnimEndTime;
    int cnt;
    NUINSTANCE *i;
    float ltime;
    float dtime;
    NUMTX *prev_eval_mtx;
    NUINSTANIM *instanim;

    instanim = scn->instanimblock;
    ltime = 0.0f;
    prev_eval_mtx = scn->prev_eval_mtx;
    if (scn->instanimdata != NULL) {
        for (cnt = 0; cnt < scn->ninstanims; cnt++, instanim++, prev_eval_mtx++) {
            i = &scn->instances[instanim->instance_ix];
            if ((i->flags.visitest || i->flags.novisitest) && i->flags.visible) {
                animdata = scn->instanimdata[instanim->anim_ix];
                if (animdata != NULL) {
                    AnimEndTime = NuAnimEndFrameOld(animdata);
                    if (instanim->playing) {
                        instanim->ltime += dt * instanim->tfactor;
                        dtime = instanim->ltime;
                        if (instanim->waiting && dtime >= instanim->tfirst) {
                            instanim->waiting = 0;
                            instanim->ltime -= instanim->tfirst - 1.0f;
                        }
                        if (instanim->waiting) {
                            goto eval;
                        }
                        dtime = AnimEndTime + instanim->tinterval;
                        if (instanim->ltime >= dtime) {
                            if (instanim->repeating) {
                                dtime = (instanim->ltime - 1.0f) / (dtime - 1.0f);
                                instanim->ltime -= NuFloor(dtime) * (AnimEndTime + instanim->tinterval - 1.0f);
                                ltime = instanim->ltime;
                            } else {
                                instanim->playing = 0;
                                instanim->ltime = AnimEndTime;
                                ltime = AnimEndTime;
                            }
                        } else if (instanim->ltime > AnimEndTime) {
                            ltime = AnimEndTime;
                        } else if (instanim->ltime < 1.0f) {
                            instanim->ltime = 1.0f;
                            instanim->playing = 0;
                            ltime = 1.0f;
                        } else {
                            ltime = instanim->ltime;
                        }
                        if (instanim->backwards) {
                            ltime = AnimEndTime + 1.0f - ltime;
                        }
                    } else {
                        ltime = instanim->ltime;
                    }
                eval:
                    if (ltime != instanim->prev_eval_time) {
                        NuAnimData2CalcMatrix(animdata, 0, ltime, prev_eval_mtx);
                        instanim->prev_eval_time = ltime;
                    }
                    instanim->mtx = *prev_eval_mtx;
                    instanim->mtx._30 += i->mtx._30;
                    instanim->mtx._31 += i->mtx._31;
                    instanim->mtx._32 += i->mtx._32;
                }
            }
        }
    }
    NuGSceneProcessCrossFade(scn);
}

void NuGScnSetPCParams(float a, float b, int c) {
    g_unk00653a88 = a;
    g_unk00653a8c = b;
    g_unk008f881c = c;
}

void NuGScnReleasePC(NUGSCN *scn) {
    int i;

    PCFrameLock();
    if (scn->vbs != NULL && scn->nvbs != 0) {
        for (i = 0; i < scn->nvbs; i++) {
            d3dRelease(&scn->vbs[i]);
        }
        scn->vbs = NULL;
        scn->nvbs = 0;
    }
    if (scn->ibs != NULL && scn->nibs != 0) {
        for (i = 0; i < scn->nibs; i++) {
            d3dRelease(&scn->ibs[i]);
        }
        scn->ibs = NULL;
        scn->nibs = 0;
    }
    for (i = 0; i < scn->ntextures; i++) {
        d3dRelease(&scn->textures[i]);
    }
    PCFrameUnlock();
}

void NuGScnRemove(NUGSCN *scn) {
    int n;

    if (scn->texanims != NULL) {
        NuTexAnimRemoveList(scn->texanims);
    }
    for (n = 0; n < scn->nummtl; n++) {
        while (scn->mtls[n]->next != NULL) {
            NuMtlDetachMtl(scn->mtls[n]);
        }
        NuMtlDestroy(scn->mtls[n]);
    }
    for (n = 0; n < scn->numtid; n++) {
        NuTexDestroy(scn->tids[n]);
    }
    NuGScnReleasePC(scn);
    switch (scn->owns_gobjs) {
        case 1:
            for (n = 0; n < scn->numgobj; n++) {
                NuGobjDestroy(scn->gobjs[n]);
            }
            break;
    }
}

#define GSCN_MAX(a, b) ((a) > (b) ? (a) : (b))

__inline void *NuGScnBufferAllocAligned(int size, int alignment) {
    void *rv;
    unsigned char *freeptr;

    freeptr = (unsigned char *)((buffer_freeptr->intaddr + alignment - 1) & ~(alignment - 1));
    if (freeptr + size < buffer_tmpptr.u8) {
        rv = freeptr;
        buffer_freeptr->u8 = freeptr + size;
    } else {
        rv = NULL;
    }
    return rv;
}

int NuGScnLoad(VARIPTR *buffer, VARIPTR buffend, char *gscfile) {
    int memsize;
    void *rv;

    buffer->intaddr = (buffer->intaddr + 0xf) & ~0xf;
    buffer_start = *buffer;
    buffer_freeptr = buffer;
    buffer_endptr = buffend;
    if (buffer_tmpstart.voidptr != NULL) {
        buffer_tmpptr = buffer_tmpend;
    } else {
        buffer_tmpptr = buffend;
    }
    rv = NuGScnBufferAllocAligned(0, 0x80);
    readfile_base.voidptr = rv;
    memsize = NuFileLoadBuffer(gscfile, rv, (int)(buffend.intaddr - buffer->intaddr));
    gsc_load_context.memsize = memsize;
    gsc_load_context.gscfile = gscfile;
    gsc_load_context.memfile.voidptr = rv;
    gsc_load_context.buffer = buffer;
    gsc_load_context.buffend = buffend;
    return memsize;
}

/* The block readers below that aren't decompiled yet are placeholders (they use fh so
 * that it is still passed). */

typedef struct nugscntexhdr_s {
    int ntex;
    int size;  /* of the block, skipped at the end */
    int descs; /* offsets from the block's start */
    int data;
    int datasize;
} NUGSCNTEXHDR;

typedef struct nugscntexdesc_s {
    int size;
    int unknown_04[3];
    int offset; /* into the data; a texture runs to the next one's offset */
} NUGSCNTEXDESC;

typedef struct nugscnbufhdr_s {
    int nvbs;
    int nibs;
    int size; /* of the block, skipped at the end */
    int vbdescs;
    int vbdata;
    int unknown_14;
    int ibdescs;
    int ibdata;
    int unknown_20;
} NUGSCNBUFHDR;

typedef struct nugscnbufdesc_s {
    int size;
    int unknown_04;
    int offset; /* into the data */
} NUGSCNBUFDESC;

/* The IDirect3DVertexBuffer9/IDirect3DIndexBuffer9 methods used here. */
typedef struct nugscnbufvtbl_s {
    void *unknown_00[0x2c / 4];
    long(__stdcall *Lock)(void *self, unsigned int offset, unsigned int size, void **data, unsigned int flags);
    long(__stdcall *Unlock)(void *self);
} NUGSCNBUFVTBL;

typedef struct nugscnbufobj_s {
    NUGSCNBUFVTBL *lpVtbl;
} NUGSCNBUFOBJ;

typedef struct nugeomcall_pc_s {
    int unknown_00[8];
    NUGEOM *geom;
    int unknown_24[4];
    void *unknown_34;
} NUGEOMCALLPC;

#define DLSET(geom) ((NUGEOMDLSET *)(geom)->vbset)

void FixDisplayGeomCall(NUGEOMCALLPC *call, NUDISPLAYSCENE *ds) {
    NUGEOM *geom;
    int j;

    call->geom = FIXUP(call->geom);
    call->unknown_34 = FIXUP(call->unknown_34);
    geom = call->geom;
    if (geom != NULL && (geom->pcflags & 1) == 0) {
        geom->next = NULL;
        if (gscene != NULL) {
            geom->mtl = gscene->mtls[geom->mtl_id];
        } else {
            geom->mtl = ds->mtls[geom->mtl_id];
        }
        if (geom->prim != NULL) {
            geom->prim = FIXUP(geom->prim);
        }
        if (geom->vbset != NULL) {
            geom->vbset = FIXUP(geom->vbset);
            DLSET(geom)->unknown_08 = FIXUP(DLSET(geom)->unknown_08);
            DLSET(geom)->unknown_0c = FIXUP(DLSET(geom)->unknown_0c);
            DLSET(geom)->items = FIXUP(DLSET(geom)->items);
            for (j = 0; j < DLSET(geom)->n; j++) {
                if (DLSET(geom)->items[j] != NULL) {
                    DLSET(geom)->items[j] = FIXUP(DLSET(geom)->items[j]);
                }
            }
        }
        geom->pcflags |= 1;
    }
}

void FixGeomCallBuffers(NUGEOMCALLPC *call) {
    NUGEOM *geom;
    unsigned int i;

    geom = call->geom;
    if (geom != NULL) {
        for (i = 0; i < geom->nvb; i++) {
            if (geom->vb[i] < 0x4000 && geom->vb[i] != -1) {
                geom->vb[i] = (unsigned int)gscene->vbs[geom->vb[i]];
            }
        }
        if (geom->ib < 0x4000) {
            geom->ib = (unsigned int)gscene->ibs[geom->ib];
        }
    }
}

void FixDisplayListBuffers(NUDISPLAYSCENE *ds) {
    NUDISPLAYLISTITEM *item;

    for (item = ds->items; item->type != 0x8e; item++) {
        switch (item->type) {
            case 0x82:
                FixGeomCallBuffers(item->next);
                break;
            case 0x8f:

                continue;
        }
    }
}

void FixDisplayScene(NUDISPLAYSCENE *ds, NUMTL **mtls, NUBOUNDS *bounds, NUGSCN *gscene) {
    NUDISPLAYLISTITEM *tag;
    unsigned int i;
    int n;
    NUDISPLAYLIST *dm;
    void *next;

    ds->name = FIXUP(ds->name);
    ds->items = FIXUP(ds->items);
    ds->nclip_items = FIXUP(ds->nclip_items);
    ds->cliptags = FIXUP(ds->cliptags);
    ds->tagoffset = FIXUP(ds->tagoffset);
    ds->mtl_clip = FIXUP(ds->mtl_clip);
    ds->mtl_used[0] = FIXUP(ds->mtl_used[0]);
    ds->mtl_used[1] = FIXUP(ds->mtl_used[1]);
    ds->clip_used[0] = FIXUP(ds->clip_used[0]);
    ds->clip_used[1] = FIXUP(ds->clip_used[1]);
    ds->clip_range = FIXUP(ds->clip_range);
    ds->farclip = FIXUP(ds->farclip);
    ds->local_state = FIXUP(ds->local_state);
    ds->ps = FIXUP(ds->ps);
    ds->visibility_flags = FIXUP(ds->visibility_flags);
    ds->SpecialFlags = FIXUP(ds->SpecialFlags);
    ds->clip_objects = FIXUP(ds->clip_objects);
    for (n = 0; n < ds->nclip_objects; n++) {
        ds->clip_objects[n].items = FIXUP(ds->clip_objects[n].items);
        ds->clip_objects[n].mtls = FIXUP(ds->clip_objects[n].mtls);
    }
    ds->specials = FIXUP(ds->specials);
    for (n = 0; n < ds->nspecials; n++) {
        ds->specials[n].name = FIXUP(ds->specials[n].name);
        ds->specials[n].clip_objects = FIXUP(ds->specials[n].clip_objects);
        ds->specials[n].clip_range = FIXUP(ds->specials[n].clip_range);
    }
    ds->sort_pris = FIXUP(ds->sort_pris);
    for (n = 0; n < ds->nsort_pris; n++) {
        ds->sort_pris[n].items = FIXUP(ds->sort_pris[n].items);
        ds->sort_pris[n].dlist_next = FIXUP(ds->sort_pris[n].dlist_next);
        ds->sort_pris[n].display_scene = FIXUP(ds->sort_pris[n].display_scene);
    }
    ds->mtls = mtls;
    ds->dlist_mtls = FIXUP(ds->dlist_mtls);
    for (i = 0; i < ds->nmtls; i++) {
        ds->dlist_mtls[i] = FIXUP(ds->dlist_mtls[i]);
        dm = ds->dlist_mtls[i];
        dm->dlist = FIXUP(dm->dlist);
        dm->state = FIXUP(dm->state);
        dm->mtl_item = FIXUP(dm->mtl_item);
        dm->dyn_geom = FIXUP(dm->dyn_geom);
        dm->first = FIXUP(dm->first);
        dm->mtl_last = dm->first;
    }
    for (i = 0; i < ds->nmtls; i++) {
        ds->mtls[i]->dlist_mtl = ds->dlist_mtls[i];
    }
    if (bounds != NULL) {
        ds->bounds = *bounds;
    }
    for (tag = ds->items; tag->type != 0x8e; tag++) {
        next = tag->next;
        if (next != NULL) {
            next = (char *)next + (int)tag;
        }
        tag->next = next;
        switch (tag->type) {
            case 0x80:
                NuMtlUpdate(tag->next);
                break;
            case 0x82:
                FixDisplayGeomCall(tag->next, ds);
                break;
            case 0x8f:
                ((NUFACEONGEOM *)tag->next)->faceons = FIXUP(((NUFACEONGEOM *)tag->next)->faceons);
                break;
        }
    }
    NuDisplaySceneAdd(ds);
}

typedef struct nufspecial_s {
    NUMTX mtx;
    int instanceix;
    int nameix;
    unsigned int flags;
    int pad;
} NUFSPECIAL;

#define GSCN_BLOCK_KD(fh) NuPtrBlockRead(fh)
#define GSCN_BLOCK_DYNO(fh) NuPtrBlockRead(fh)
#define GSCN_BLOCK_UNREAD(fh, kind) NuPtrBlockRead(fh)

typedef unsigned int bh_uintptr_t;

void FixGeomBuffers(void) {
    int i;
    NUGEOM *geom;
    unsigned int j;
    int k;
    NUGEOMPRIM *prim;

    for (i = 0; i < gscene->numgobj; i++) {
        geom = gscene->gobjs[i]->geom;
        if (geom != NULL) {
            do {
                for (j = 0; j < geom->nvb; j++) {
                    if (geom->vb[j] != -1) {
                        geom->vb[j] = (bh_uintptr_t)gscene->vbs[geom->vb[j]];
                    }
                }
                geom->ib = (bh_uintptr_t)gscene->ibs[geom->ib];
                if (geom->vbset != NULL) {
                    if (geom->vbset->vb_24 != -1) {
                        geom->vbset->vb_24 = (bh_uintptr_t)gscene->vbs[geom->vbset->vb_24];
                    }
                    for (k = 0; k < geom->vbset->n; k++) {
                        if (geom->vbset->vb[k] != -1) {
                            geom->vbset->vb[k] = (bh_uintptr_t)gscene->vbs[geom->vbset->vb[k]];
                        }
                    }
                    if (geom->vbset->vb_28 != -1) {
                        geom->vbset->vb_28 = (bh_uintptr_t)gscene->vbs[geom->vbset->vb_28];
                    }
                }
                for (prim = geom->prim; prim != NULL; prim = prim->next) {
                }
                geom = geom->next;
            } while (geom != NULL);
        }
    }
}

/* Loads the ".nup" file of the given name, if it is a "NU20" file. */
NUGSCN *NuGScnRead(VARIPTR *buffer, VARIPTR buffend, char *gscfile) {
    char name[500];
    char *ext;
    NUFILE fh;
    int ok;

    strcpy(name, gscfile);
    ext = NuStrRChr(name, '.');
    if (ext != NULL) {
        ext++;
        *ext++ = 'n';
        *ext++ = 'u';
        *ext = 'p';
    }
    ok = 0;
    fh = NuFileOpen(name, NUFILE_READ);
    if (fh == 0) {
        return NULL;
    }
    if (NuFileOpenSize(fh) >= 4 && NuFileReadInt(fh) == 0x3032554e) { /* "NU20" */
        ok = 1;
    }
    NuFileClose(fh);
    if (ok == 0 || NuGScnLoad(buffer, buffend, name) == 0) {
        return NULL;
    }
    return NuGScnLoadFix();
}

void NuGScnRndr3(NUGSCN *scn) {
    NUMTX windmtx;
    NUINSTANCE *i;
    int cnt;
    int curdrawdist;
    float origclipdist;
    float clipdist;
    NUMTX *mtx;
    int shadows;
    short n;
    NUGOBJ *gobj;

    if (g_unk0369d4f8 & 1) {
        return;
    }
    shadows = NuRndrShadowsEnabled();
    if (shadows != 0) {
        NuGScnShadowReceivers(scn);
    }
    cnt = scn->numinstance;
    i = scn->instances + cnt;
    g_unk0369d4fc = cnt;
    g_unk0369d500 = 0;
    origclipdist = global_camera.cfarclip;
    curdrawdist = 0;
    for (; cnt != 0; cnt--) {
        i--;
        if (i->flags.visible & (i->flags.visitest || i->flags.novisitest)) {
            if (shadows == 0) {
                i->flags.receives_shadows = 0;
            } else if (i->flags.receives_shadows) {
                NuRndrStartShadowReceiveRender();
            }
            mtx = (NUMTX *)i->anim;
            if (curdrawdist != i->drawdist) {
                if (i->drawdist == 0) {
                    global_camera.cfarclip = origclipdist;
                } else {
                    clipdist = (float)i->drawdist * 0.0625f;
                    if (clipdist < origclipdist || g_unk008fcba4 == 0) {
                        global_camera.cfarclip = clipdist;
                    } else {
                        global_camera.cfarclip = origclipdist;
                    }
                }
                NuCameraSet(&global_camera);
                curdrawdist = i->drawdist;
            }
            if (mtx == NULL) {
                if ((float)i->windscale == 0.0f) {
                    mtx = &i->mtx;
                } else {
                    WindShear(&windmtx, &i->mtx, i->windscale, i->windspeed);
                    mtx = &windmtx;
                }
            }
            n = i->objid;
            i->flags.onscreen = 0;
            do {
                gobj = scn->gobjs[n++];
                i->flags.onscreen |= NuRndrGScnObj(gobj, mtx);
            } while (gobj->flags & 0x20);
            if (i->flags.receives_shadows) {
                NuRndrEndShadowReceiveRender();
            }
        }
    }
    if (curdrawdist != 0) {
        global_camera.cfarclip = origclipdist;
        NuCameraSet(&global_camera);
    }
}
