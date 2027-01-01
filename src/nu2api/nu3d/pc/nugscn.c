// from matohero src/nu2api/nu3d/pc/nugscn.c
#include "nu2api/nu3d/nulightparam.h"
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

#include <math.h>
#include <string.h>
#include <windows.h>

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
void d3dCreateCubeTextureFromMemory(void *data, int size, void **tex);
void d3dCreateIndexBuffer(int length, int usage, int format, int pool, void **ib, void *unknown);
void d3dCreateTextureFromMemory(void *data, int size, void **tex);

void NuGobjDestroy(NUGOBJ *gobj);
int NuRndrShadowsEnabled(void);
int NuRndrGetShadowCamera(int index, NUCAMERA *camera);
extern unsigned char g_unk0369d4f8;
extern int g_unk0369d4fc;
extern int g_unk0369d500;
extern NUCAMERA global_camera;

/* Nothing in the game reads these two. */
float g_unk00653a34 = 1.0f;
float g_unk00653a38 = 1.0f;

int disable_crossfade = 1;

float g_unk00653a88 = 1.5f;
/* Nothing in the game reads it. */
int g_unk00653ac4 = 1;

float g_unk00653a8c = 0.5f;

int g_unk008f881c;

extern int g_unk008fcba4;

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

static NUGSCFG *nugscn_cfg;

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

int Unk_0054a900(int unknown0, int unknown1, int value) {
    return value;
}

/* Starts a cross fade of the scene at the given rate. */
void FUN_0054a910(NUGSCN *sc, i16 crossfade, i16 rate) {
    if (crossfade != sc->crossfade) {
        sc->crossfade = crossfade;
        sc->crossfaderate = rate;
        sc->crossfadefirst = sc->crossfadegobj;
        sc->do_crossfade = 1;
    }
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

void NuGScnSetCfg(NUGSCFG *cfg) {
    nugscn_cfg = cfg;
}

void Unk_0054ac10(void) {
}

void Unk_0054ac20(void) {
    NuError("Reading Animated texture set...");
    NuError("ReadNuIFFTexAnimSet is no longer valid.");
}

void NuGSceneSetCrossFadeAlpha(NUGSCN *sc, int use_alpha, int alpha, int darken) {
    if (use_alpha != 0) {
        if (alpha != sc->crossfade_alpha || darken != sc->crossfade_darken) {
            sc->crossfadefirst = sc->crossfadegobj;
            sc->do_crossfade = 1;
        }
    }
    sc->crossfade_alpha = alpha;
    sc->use_crossfade_alpha = use_alpha;
    sc->crossfade_darken = darken;
}

void NuGScnRndr3mtx(NUGSCN *scn, NUMTX *m) {
    NUMTX windmtx;
    NUMTX mtx;
    NUINSTANCE *i;
    int cnt;
    short n;
    NUGOBJ *gobj;

    cnt = scn->numinstance;
    i = scn->instances + cnt;
    for (; cnt != 0; cnt--) {
        i--;
        if (i->flags.visible & (i->flags.visitest || i->flags.novisitest)) {
            if (i->anim != NULL) {
                NuMtxMul(&mtx, &i->anim->mtx, m);
            } else if (i->windscale == 0.0f) {
                NuMtxMul(&mtx, &i->mtx, m);
            } else {
                WindShear(&windmtx, &i->mtx, i->windscale, i->windspeed);
                NuMtxMul(&mtx, &windmtx, m);
            }
            n = i->objid;
            i->flags.onscreen = 0;
            do {
                gobj = scn->gobjs[n++];
                i->flags.onscreen |= NuRndrGScnObj(gobj, &mtx);
            } while (gobj->flags & 0x20);
        }
    }
    if (scn->display_list != NULL) {
        NuDisplaySceneRndr(scn->display_list);
    }
}

void NuGScnSetPCParams(float a, float b, int c) {
    g_unk00653a88 = a;
    g_unk00653a8c = b;
    g_unk008f881c = c;
}

static int gamma_add;

static unsigned char gamma_table[256];

void GammaCorrect(unsigned char *col) {
    int r;
    int g;
    int b;

    if (col[0] == 0 && col[1] == 0 && col[2] == 0) {
        r = gamma_table[0];
        g = gamma_table[0];
        b = gamma_table[0];
    } else {
        r = gamma_table[col[0]] + gamma_add;
        g = gamma_table[col[1]] + gamma_add;
        b = gamma_table[col[2]] + gamma_add;
    }
    if (r > 255) {
        r = 255;
    }
    if (g > 255) {
        g = 255;
    }
    if (b > 255) {
        b = 255;
    }
    if (r < 0) {
        r = 0;
    }
    if (g < 0) {
        g = 0;
    }
    if (b < 0) {
        b = 0;
    }
    col[0] = r;
    col[1] = g;
    col[2] = b;
}

void GenerateGammaTable(float gamma, float scale) {
    int i;
    float f;
    float v;

    f = scale * 255.0f / pow(255.0, gamma);
    for (i = 0; i < 256; i++) {
        v = pow(i, gamma) * f;
        if (v > 255.0f) {
            v = 255.0f;
        }
        gamma_table[i] = v;
    }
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

void Unk_0054afd0(void) {
}

void Unk_0054afe0(void) {
}

void NuGSceneDestroyResources(NUGSCN *scn) {
    int n;

    NuGScnReleasePC(scn);
    switch (scn->owns_gobjs) {
        case 1:
            for (n = 0; n < scn->numgobj; n++) {
                NuGobjDestroy(scn->gobjs[n]);
            }
            break;
        default:
            NuError("Unknown GScene format");
            break;
    }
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
    NuError("Removed %d scene materials", scn->nummtl);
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

static __inline float GScnSqr(float f) {
    float result;

    result = f * f;
    return result;
}

/* the centre of a gobj and its radii, from the origin and from the centre */
#define GSCN_CALC_BOUNDS(gobj)                                                                                                             \
    {                                                                                                                                      \
        gobj->cntr.x = (gobj->min.x + gobj->max.x) * 0.5f;                                                                                 \
        gobj->cntr.y = (gobj->min.y + gobj->max.y) * 0.5f;                                                                                 \
        gobj->cntr.z = (gobj->max.z + gobj->min.z) * 0.5f;                                                                                 \
        {                                                                                                                                  \
            float x2;                                                                                                                      \
            float y2;                                                                                                                      \
            float z2;                                                                                                                      \
            float X2;                                                                                                                      \
            float Y2;                                                                                                                      \
            float Z2;                                                                                                                      \
            z2 = GScnSqr(gobj->min.z);                                                                                                     \
            y2 = GScnSqr(gobj->min.y);                                                                                                     \
            x2 = GScnSqr(gobj->min.x);                                                                                                     \
            gobj->r2 = x2 + y2 + z2;                                                                                                       \
            X2 = GScnSqr(gobj->max.x);                                                                                                     \
            gobj->r2 = GSCN_MAX(gobj->r2, X2 + y2 + z2);                                                                                   \
            Y2 = GScnSqr(gobj->max.y);                                                                                                     \
            gobj->r2 = GSCN_MAX(gobj->r2, Y2 + x2 + z2);                                                                                   \
            gobj->r2 = GSCN_MAX(gobj->r2, Y2 + X2 + z2);                                                                                   \
            Z2 = GScnSqr(gobj->max.z);                                                                                                     \
            gobj->r2 = GSCN_MAX(gobj->r2, Z2 + x2 + y2);                                                                                   \
            gobj->r2 = GSCN_MAX(gobj->r2, Z2 + X2 + y2);                                                                                   \
            gobj->r2 = GSCN_MAX(gobj->r2, Z2 + Y2 + x2);                                                                                   \
            gobj->r2 = GSCN_MAX(gobj->r2, Z2 + Y2 + X2);                                                                                   \
            gobj->r = NuFsqrt(gobj->r2);                                                                                                   \
        }                                                                                                                                  \
        {                                                                                                                                  \
            float x2;                                                                                                                      \
            float y2;                                                                                                                      \
            float z2;                                                                                                                      \
            float X2;                                                                                                                      \
            float Y2;                                                                                                                      \
            float Z2;                                                                                                                      \
            z2 = GScnSqr(gobj->min.z - gobj->cntr.z);                                                                                      \
            y2 = GScnSqr(gobj->min.y - gobj->cntr.y);                                                                                      \
            x2 = GScnSqr(gobj->min.x - gobj->cntr.x);                                                                                      \
            gobj->cntr_r2 = x2 + y2 + z2;                                                                                                  \
            X2 = GScnSqr(gobj->max.x - gobj->cntr.x);                                                                                      \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, X2 + y2 + z2);                                                                         \
            Y2 = GScnSqr(gobj->max.y - gobj->cntr.y);                                                                                      \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, (Y2 + z2) + x2);                                                                       \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, (Y2 + z2) + X2);                                                                       \
            Z2 = GScnSqr(gobj->max.z - gobj->cntr.z);                                                                                      \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, Z2 + x2 + y2);                                                                         \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, Z2 + X2 + y2);                                                                         \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, Z2 + Y2 + x2);                                                                         \
            gobj->cntr_r2 = GSCN_MAX(gobj->cntr_r2, Z2 + Y2 + X2);                                                                         \
            gobj->cntr_r = NuFsqrt(gobj->cntr_r2);                                                                                         \
        }                                                                                                                                  \
    }

static int already_got_texanimset;

static void ReEvalLevelOfDetail(NUGOBJ *gobj) {
    NUGOBJ *prev_gobj;

    prev_gobj = NULL;
    NuEquivTollerance(0.1f);
    if (gobj == NULL) {
        return;
    }
    GSCN_CALC_BOUNDS(gobj);
    do {
        if (prev_gobj != NULL) {
            gobj->cntr = prev_gobj->cntr;
            gobj->r2 = prev_gobj->r2;
            gobj->r = prev_gobj->r;
            gobj->cntr_r2 = prev_gobj->cntr_r2;
            gobj->cntr_r = prev_gobj->cntr_r;
            gobj->exdata.lod.centre_at_origin = prev_gobj->exdata.lod.centre_at_origin;
        } else if (NuEquiv(gobj->cntr.x, 0.0f) && NuEquiv(gobj->cntr.y, 0.0f) && NuEquiv(gobj->cntr.z, 0.0f)) {
            gobj->exdata.lod.centre_at_origin = 1;
        } else {
            gobj->exdata.lod.centre_at_origin = 0;
        }
        gobj->exdata.lod.dist2 = GScnSqr(gobj->exdata.lod.dist = gobj->cntr_r + gobj->exdata.lod.dist);
        prev_gobj = gobj;
        gobj = gobj->next_gobj;
    } while (gobj != NULL);
}

void NuGScnSetTmpWkspc(VARIPTR start, VARIPTR end) {
    buffer_tmpstart = start;
    buffer_tmpend = end;
}

static void FUN_0054b4f0(void) {
    if (buffer_tmpstart.voidptr != NULL) {
        buffer_tmpptr = buffer_tmpend;
    } else {
        buffer_tmpptr = buffer_endptr;
    }
}

static void *FUN_0054b520(int size, int alignment) {
    if (buffer_tmpstart.u8 != NULL) {
        if (buffer_tmpptr.u8 > buffer_tmpstart.u8 + size + alignment) {
            buffer_tmpptr.intaddr = (buffer_tmpptr.intaddr - size) & ~(alignment - 1);
            return buffer_tmpptr.voidptr;
        }
    } else {
        if (buffer_tmpptr.u8 > buffer_freeptr->u8 + size + alignment) {
            buffer_tmpptr.intaddr = (buffer_tmpptr.intaddr - size) & ~(alignment - 1);
            return buffer_tmpptr.voidptr;
        }
    }
    NuError("Temp buffer underrun");
    return NULL;
}

void *NuGScnBufferAllocAligned(int size, int alignment) {
    void *rv;
    unsigned char *freeptr;

    freeptr = (unsigned char *)((buffer_freeptr->intaddr + alignment - 1) & ~(alignment - 1));
    if (freeptr + size < buffer_tmpptr.u8) {
        rv = freeptr;
        buffer_freeptr->u8 = freeptr + size;
    } else {
        NuError("NuGScnBufferAllocAligned failed, scene buffer overrun. ");
        rv = NULL;
    }
    return rv;
}

static void *FUN_0054b5a0(int alignment) {
    return (void *)((buffer_freeptr->intaddr + alignment - 1) & ~(alignment - 1));
}

static void FUN_0054b5c0(VARIPTR *buffer, VARIPTR buffend) {
    buffer_start = *buffer;
    buffer_freeptr = buffer;
    buffer_endptr = buffend;
    if (buffer_tmpstart.voidptr != NULL) {
        buffer_tmpptr = buffer_tmpend;
    } else {
        buffer_tmpptr = buffend;
    }
}

int NuGScnLoad(VARIPTR *buffer, VARIPTR buffend, char *gscfile) {
    int memsize;
    void *rv;

    buffer->intaddr = (buffer->intaddr + 0xf) & ~0xf;
    FUN_0054b5c0(buffer, buffend);
    rv = NuGScnBufferAllocAligned(0, 0x80);
    readfile_base.voidptr = rv;
    memsize = NuFileLoadBuffer(gscfile, rv, (int)(buffend.intaddr - buffer->intaddr));
    if (memsize <= 0) {
        NuError("GSC File too large, \"%s\" ", gscfile);
    }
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

/* The name of a block type, for the message below. */
static char *GScnBlockName(int blk) {
    switch (blk) {
        case 0x32545354: /* "TST2" */
            return "TEXSET2";
        case 0x30545354: /* "TST0" */
            return "TEXSET";
        case 0x3430534d: /* "MS04" */
            return "MTLSET4";
        case 0x3330534d: /* "MS03" */
            return "MTLSET3";
        case 0x3230534d: /* "MS02" */
            return "MTLSET2";
        case 0x3030534d: /* "MS00" */
            return "MTLSET";
        case 0x304a424f: /* "OBJ0" */
            return "OBJSET";
        case 0x54534e49: /* "INST" */
            return "INSTSET";
        case 0x4c42544e: /* "NTBL" */
            return "NAMETABLE";
        case 0x43455053: /* "SPEC" */
            return "SPECIALSET";
        case 0x30545353: /* "SST0" */
            return "SPLINESET";
        case 0x4c424149: /* "IABL" */
            return "INSTANIMBLOCK";
        case 0x42494c41: /* "ALIB" */
            return "ANIMLIB";
        case 0x33414c41: /* "ALA3" */
            return "ANIMLIBANI3";
        case 0x44494e49: /* "INID" */
            return "INSTIDS";
        case 0x30534154: /* "TAS0" */
            return "TEXANIMSET";
        case 0x32534154: /* "TAS2" */
            return "TEXANIMSET2";
        case 0x42494256: /* "VBIB" */
            return "VBIBSET";
        case 0x54524f50: /* "PORT" */
            return "PORTALSET";
        case 0x53444e42: /* "BNDS" */
            return "BOUNDS";
    }
    return "unknown";
}

static void GScnBlockMessage(int tod, int blk) {
    NuError("Tod %d Block Type = %s", tod, GScnBlockName(blk));
}

int FUN_0054b690(void) {
    return FUN_00596f20();
}

void Unk_0054b6a0(void) {
}

void ReadTextureSet(NUFILE fh) {
    unsigned char *base;
    NUGSCNTEXHDR hdr;
    NUGSCNTEXDESC *desc;
    unsigned char *data;
    int i;

    base = NuMemFileAddr(fh);
    NuFileRead(fh, &hdr, sizeof(NUGSCNTEXHDR));
    desc = (NUGSCNTEXDESC *)(base + hdr.descs);
    data = base + hdr.data;
    gscene->tids = NULL;
    gscene->numtid = 0;
    gscene->textures = (void **)desc;
    gscene->ntextures = hdr.ntex;
    if (hdr.ntex > 0) {
        for (i = 0; i < hdr.ntex - 1; i++) {
            PCFrameLock();
            gscene->textures[i] = NULL;
            if (desc[i].size < 0) {
                desc[i].size = -desc[i].size;
                d3dCreateCubeTextureFromMemory(data + desc[i].offset, desc[i + 1].offset - desc[i].offset, &gscene->textures[i]);
                gscene->textures[i + 1] = NULL;
                gscene->textures[i + 2] = NULL;
                gscene->textures[i + 3] = NULL;
                gscene->textures[i + 4] = NULL;
                gscene->textures[i + 5] = NULL;
                i += 5;
            } else {
                d3dCreateTextureFromMemory(data + desc[i].offset, desc[i + 1].offset - desc[i].offset, &gscene->textures[i]);
            }
            PCFrameUnlock();
            Sleep(1);
        }
        PCFrameLock();
        gscene->textures[i] = NULL;
        if (desc[i].size < 0) {
            desc[i].size = -desc[i].size;
            d3dCreateCubeTextureFromMemory(data + desc[i].offset, hdr.datasize - desc[i].offset, &gscene->textures[i]);
        } else {
            d3dCreateTextureFromMemory(data + desc[i].offset, hdr.datasize - desc[i].offset, &gscene->textures[i]);
        }
        PCFrameUnlock();
        Sleep(1);
    } else {
        gscene->textures = NULL;
    }
    NuMemFileSeek(fh, hdr.size, 1);
    for (i = 0; i < gscene->nummtl; i++) {
        gscene->mtls[i]->anim_textures = gscene->textures;
    }
}

/* The gobjs, their geometry and bounds; consecutive gobjs flagged as levels of detail
 * are chained and share their combined box. */
static void ReadObjSet(NUFILE fh) {
    int cnt;
    int i;
    int j;
    int ngeom;
    NUGEOM *geom;
    NUGEOM *prev_geom;
    NUFACEONGEOM *fgeom;
    NUFACEONGEOM *prev_fgeom;
    NUGOBJ *gobj;
    NUGOBJ *low_gobj;
    NUVEC zero;
    int flags;
    NUGEOMPRIM *prim;
    int size;

    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    cnt = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->gobjs = NuGScnBufferAllocAligned(cnt * sizeof(NUGOBJ *), 4);
    memset(gscene->gobjs, 0, cnt * sizeof(NUGOBJ *));
    gscene->numgobj = cnt;
    for (i = 0; cnt > i; i++) {
        flags = NuFileReadInt(fh);
        NuFileReadInt(fh);
        NuFileReadInt(fh);
        NuFileReadInt(fh);
        gobj = NuGScnBufferAllocAligned(sizeof(NUGOBJ), 4);
        gscene->gobjs[i] = gobj;
        memset(gobj, 0, sizeof(NUGOBJ));
        gobj->flags = flags;
        gobj->type = NuFileReadInt(fh);
        switch (gobj->type) {
            case 1:
            case 2:
                gobj->exdata.origin = zero;
                ngeom = NuFileReadInt(fh);
                if (gobj->flags & 2) {
                    gobj->exdata.lod.dist = NuFileReadFloat(fh);
                    gobj->exdata.lod.dist2 = NuFileReadFloat(fh);
                } else {
                    NuFileReadInt(fh);
                    NuFileReadInt(fh);
                }
                prev_fgeom = NULL;
                for (j = 0; j < ngeom; j++) {
                    fgeom = NuMemFileAddr(fh);
                    NuMemFileSeek(fh, sizeof(NUFACEONGEOM), 1);
                    if (j == 0) {
                        gobj->faceon_geom = fgeom;
                    }
                    if (prev_fgeom != NULL) {
                        prev_fgeom->next = fgeom;
                    }
                    fgeom->next = NULL;
                    fgeom->mtl = gscene->mtls[fgeom->mtl_id];
                    fgeom->faceons = NuMemFileAddr(fh);
                    NuMemFileSeek(fh, fgeom->nfaceons * 0x18, 1);
                    prev_fgeom = fgeom;
                }
                break;
            case 0:
                ngeom = NuFileReadInt(fh);
                NuFileRead(fh, &gobj->exdata, sizeof(gobj->exdata));
                NuFileReadInt(fh);
                NuFileReadInt(fh);
                NuFileReadInt(fh);
                prev_geom = NULL;
                for (j = 0; j < ngeom; j++) {
                    geom = NuMemFileAddr(fh);
                    NuMemFileSeek(fh, 0x98, 1);
                    if (j == 0) {
                        gobj->geom = geom;
                    }
                    if (prev_geom != NULL) {
                        prev_geom->next = geom;
                    }
                    geom->next = NULL;
                    geom->mtl = gscene->mtls[geom->mtl_id];
                    if (geom->prim != NULL) {
                        geom->prim = NuMemFileAddr(fh);
                        NuMemFileSeek(fh, sizeof(NUGEOMPRIM), 1);
                        prim = geom->prim;
                        prim->unknown_0c = 1;
                        while (prim->next != NULL) {
                            prim->next = NuMemFileAddr(fh);
                            prim->next->unknown_0c = 1;
                            NuMemFileSeek(fh, sizeof(NUGEOMPRIM), 1);
                            prim = prim->next;
                        }
                    }
                    if (geom->vbset != NULL) {
                        size = NuFileReadInt(fh);
                        geom->vbset = FIXUP(geom->vbset);
                        NuMemFileSeek(fh, size - 4, 1);
                    }
                    prev_geom = geom;
                }
                break;
            default:
                NuError("Unknown geom type");
                break;
        }
        NuFileRead(fh, &gobj->min, sizeof(NUVEC));
        NuFileRead(fh, &gobj->max, sizeof(NUVEC));
        NuFileReadInt(fh);
        NuFileReadInt(fh);
        GSCN_CALC_BOUNDS(gobj);
    }
    low_gobj = NULL;
    i = 0;
    if (i < cnt - 1) {
        do {
            gobj = gscene->gobjs[i];
            if (low_gobj != NULL && low_gobj != gobj) {
                if (gobj->max.x > low_gobj->max.x) {
                    low_gobj->max.x = gobj->max.x;
                }
                if (gobj->max.y > low_gobj->max.y) {
                    low_gobj->max.y = gobj->max.y;
                }
                if (gobj->max.z > low_gobj->max.z) {
                    low_gobj->max.z = gobj->max.z;
                }
                if (gobj->min.x < low_gobj->min.x) {
                    low_gobj->min.x = gobj->min.x;
                }
                if (gobj->min.y < low_gobj->min.y) {
                    low_gobj->min.y = gobj->min.y;
                }
                if (gobj->min.z < low_gobj->min.z) {
                    low_gobj->min.z = gobj->min.z;
                }
            }
            if (gobj->flags & 2) {
                gobj->next_gobj = gscene->gobjs[i + 1];
                if (low_gobj == NULL) {
                    low_gobj = gobj;
                }
            } else {
                if (low_gobj != NULL) {
                    ReEvalLevelOfDetail(low_gobj);
                }
                low_gobj = NULL;
            }
            i++;
        } while (i < cnt - 1);
    }
    if (low_gobj != NULL) {
        ReEvalLevelOfDetail(low_gobj);
    }
}

void ReadVertexBuffers(NUFILE fh) {
    NUGSCNBUFDESC *ibdesc;
    unsigned char *base;
    NUGSCNBUFDESC *vbdesc;
    NUGSCNBUFHDR hdr;
    unsigned char *vbdata;
    unsigned char *ibdata;
    void *vblock;
    void *iblock;
    int i;

    base = NuMemFileAddr(fh);
    NuFileRead(fh, &hdr, sizeof(NUGSCNBUFHDR));
    vbdesc = (NUGSCNBUFDESC *)(base + hdr.vbdescs);
    ibdesc = (NUGSCNBUFDESC *)(base + hdr.ibdescs);
    vbdata = base + hdr.vbdata;
    ibdata = base + hdr.ibdata;
    gscene->nvbs = hdr.nvbs;
    gscene->vbs = hdr.nvbs != 0 ? NuGScnBufferAllocAligned(hdr.nvbs * sizeof(void *), 4) : NULL;
    for (i = 0; i < hdr.nvbs; i++) {
        PCFrameLock();
        if (vbdesc[i].size != 0) {
            d3dCreateVertexBuffer(vbdesc[i].size, 0, 0, 1, &gscene->vbs[i]);
            ((NUGSCNBUFOBJ *)gscene->vbs[i])->lpVtbl->Lock(gscene->vbs[i], 0, 0, &vblock, 0);
            memcpy(vblock, vbdata + vbdesc[i].offset, vbdesc[i].size);
            ((NUGSCNBUFOBJ *)gscene->vbs[i])->lpVtbl->Unlock(gscene->vbs[i]);
        } else {
            NuError("Empty VB allocation");
        }
        PCFrameUnlock();
        Sleep(1);
    }
    gscene->nibs = hdr.nibs;
    gscene->ibs = hdr.nibs != 0 ? NuGScnBufferAllocAligned(hdr.nibs * sizeof(void *), 4) : NULL;
    for (i = 0; i < hdr.nibs; i++) {
        PCFrameLock();
        if (ibdesc[i].size != 0) {
            d3dCreateIndexBuffer(ibdesc[i].size, 0, 0x65, 1, &gscene->ibs[i], NULL); /* D3DFMT_INDEX16 */
            ((NUGSCNBUFOBJ *)gscene->ibs[i])->lpVtbl->Lock(gscene->ibs[i], 0, 0, &iblock, 0);
            memcpy(iblock, ibdata + ibdesc[i].offset, ibdesc[i].size);
            ((NUGSCNBUFOBJ *)gscene->ibs[i])->lpVtbl->Unlock(gscene->ibs[i]);
        } else {
            NuError("Empty IB allocation");
        }
        PCFrameUnlock();
        Sleep(1);
    }
    NuMemFileSeek(fh, hdr.size, 1);
}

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

void NuPCDisplayListFixUpFaceon(void *geom) {
    NUFACEONGEOM *g;

    g = geom;
    g->faceons = g->faceons != NULL ? (NUFACEON *)((char *)&g->faceons + (int)g->faceons) : NULL;
}

void Unk_0054c440(void) {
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
        if (((int)tag & 3) != 0) {
            NuError("Misaligned item.");
        }
        next = FUN_005764f0(tag);
        if (next != NULL) {
            next = (char *)next + (int)tag;
        }
        FUN_0056d4b0(tag, next);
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

typedef unsigned int bh_uintptr_t;

static void ReadDisplayScene(NUFILE fh) {
    NuError("Reading Display Scene ...");
    gscene->display_list = NuMemFileAddr(fh);
    FixDisplayScene(gscene->display_list, gscene->mtls, &gscene->bounds, gscene);
}

static void FUN_0054c8b0(NUFILE fh) {
    int cnt;
    int i;

    cnt = NuFileReadInt(fh);
    NuFileReadInt(fh);
    if (cnt > 0) {
        gscene->unknown_68 = NuGScnBufferAllocAligned(cnt * sizeof(void *), 4);
        for (i = 0; i < cnt; i++) {
            gscene->unknown_68[i] = NuMemFileAddr(fh);
            NuMemFileSeek(fh, 0x28, 1);
        }
    }
}

static void FUN_0054c920(NUFILE fh) {
    int cnt;
    int i;

    cnt = NuFileReadInt(fh);
    NuFileReadInt(fh);
    if (cnt > 0) {
        gscene->unknown_60 = NuGScnBufferAllocAligned(cnt * sizeof(void *), 4);
        for (i = 0; i < cnt; i++) {
            gscene->unknown_60[i] = NuMemFileAddr(fh);
            NuMemFileSeek(fh, 0x14, 1);
        }
    }
}

static void ReadMaterialSet(NUFILE fh) {
    unsigned char fxid;
    int cnt;
    int i;

    cnt = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->mtls = NuGScnBufferAllocAligned(cnt * sizeof(NUMTL *), 4);
    gscene->nummtl = cnt;
    for (i = 0; i < cnt; i++) {
        gscene->mtls[i] = NuMemFileAddr(fh);
        NuMemFileSeek(fh, 0xb4, 1);
    }
    for (i = 0; i < cnt; i++) {
        if ((int)gscene->mtls[i]->next != -1) {
            gscene->mtls[i]->next = gscene->mtls[(int)gscene->mtls[i]->next - 1];
            fxid = gscene->mtls[i]->fxid;
            if (fxid != 0x98 && fxid != 0x95 && fxid != 0x87 && fxid != 0x86 && fxid != 0x9b && fxid != 0x89 && fxid != 0x99 &&
                fxid != 0x9a && fxid != 0x9c) {
                gscene->mtls[i]->fxid = gscene->mtls[i]->next->fxid;
            }
        } else {
            gscene->mtls[i]->next = NULL;
        }
        if (gscene->mtls[i]->fxid == 0x82) {
            gscene->mtls[i]->attrib.alpha = 0;
            gscene->mtls[i]->attrib.lighting = 2;
        }
    }
    for (i = 0; i < gscene->nummtl; i++) {
        if (gscene->mtls[i]->attrib.alpha == 11) {
            gscene->mtls[i]->attrib.alpha = 0;
        }
        if (gscene->mtls[i]->tid == -1) {
            gscene->mtls[i]->tid = 0;
            gscene->mtls[i]->unknown_24 = 0;
            gscene->mtls[i]->unknown_25 = 0;
        } else {
            gscene->mtls[i]->tid |= 0x8000;
        }
        NuMtlInsert(gscene->mtls[i], 0);
    }
    NuError("Scene %s Num Live Lit Materials: %d", gsc_load_context.gscfile, gscene->nummtl);
}

static void ReadBinaryNames(NUFILE fh) {
    int i;

    gscene->nbinary = NuFileReadInt(fh);
    gscene->binary_names = NuMemFileAddr(fh);
    for (i = 0; i < gscene->nbinary; i++) {
        gscene->binary_names[i] = gscene->nametable + NuFileReadInt(fh);
    }
    gscene->binary_blocks = NuMemFileAddr(fh);
    NuMemFileSeek(fh, gscene->nbinary * 4, 1);
    gscene->nbinary = 0;
}

static void ReadBinaryBlock(NUFILE fh) {
    gscene->binary_blocks[gscene->nbinary] = NuMemFileAddr(fh);
    gscene->nbinary++;
}

static void ReadInstanceSet(NUFILE fh) {
    int i;

    gscene->numinstance = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->instances = NuMemFileAddr(fh);
    NuMemFileSeek(fh, gscene->numinstance * sizeof(NUINSTANCE), 1);
    for (i = 0; i < gscene->numinstance; i++) {
        gscene->instances[i].flags.visitest = 1;
    }
}

static void ReadTexAnimSet(NUFILE fh) {
    unsigned int start;

    static int i;
    short *base;
    NUTEXANIM *tex;
    NUTEXANIM *src;
    VARIPTR buff_after;
    NUTEXANIMPROG *prog;
    int j;

    if (already_got_texanimset == 0) {
        already_got_texanimset = 1;
        NuError("Reading Animated texture set...");
        gscene->numtexanims = NuFileReadInt(fh);
        NuFileReadInt(fh);
        gscene->texanims = NuMemFileAddr(fh);
        NuMemFileSeek(fh, gscene->numtexanims * sizeof(NUTEXANIM), 1);
        NuFileReadInt(fh);
        base = NuMemFileAddr(fh);
        for (i = 0; i < gscene->numtexanims; i++) {
            tex = &gscene->texanims[i];
            src = &gscene->texanims[i];
            tex->tids = base + (int)src->tids;
            tex->succ = NULL;
            tex->prev = NULL;
            for (j = 0; j < tex->numtids; j++) {
                tex->tids[j] |= 0x8000;
            }

            tex->ntaname = src->ntaname + (int)gscene->nametable;
            tex->scriptname = src->scriptname + (int)gscene->nametable;
            tex->mtl = gscene->mtls[(int)src->mtl];
            tex->dynalloc = 0;
            prog = NuTexAnimProgFind(tex->scriptname);
            buff_after.voidptr = FUN_0054b5a0(0x10);
            start = buff_after.intaddr;
            tex->env = NuTexAnimEnvCreate(&buff_after, tex->mtl, tex->tids, prog);
            NuGScnBufferAllocAligned((int)(buff_after.intaddr - start), 0x10);
        }
        for (i = 0; i < gscene->numtexanims - 1; i++) {
            gscene->texanims[i].succ = &gscene->texanims[i + 1];
            gscene->texanims[i + 1].prev = &gscene->texanims[i];
        }
        NuTexAnimAddList(gscene->texanims);
    } else {
        NuError("More than one texanimset - ignoring");
    }
}

static void ReadTexAnimSet2(NUFILE fh) {
    static int i;
    short *base;
    NUTEXANIM *tex;
    NUTEXANIM *src;
    VARIPTR buff_after;
    unsigned int start;
    NUTEXANIMPROG *prog;
    int j;

    NuError("Reading Animated texture set...");
    NuFileReadInt(fh);
    gscene->numtexanims = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->texanims = NuMemFileAddr(fh);
    NuMemFileSeek(fh, gscene->numtexanims * sizeof(NUTEXANIM), 1);
    NuFileReadInt(fh);
    base = NuMemFileAddr(fh);
    {
        for (i = 0; i < gscene->numtexanims; i++) {
            tex = &gscene->texanims[i];
            src = &gscene->texanims[i];
            tex->tids = base + (int)src->tids;
            tex->succ = NULL;
            tex->prev = NULL;
            for (j = 0; j < tex->numtids; j++) {
                tex->tids[j] |= 0x8000;
            }

            tex->ntaname = src->ntaname + (int)gscene->nametable;
            tex->scriptname = src->scriptname + (int)gscene->nametable;
            tex->mtl = gscene->mtls[(int)src->mtl];
            tex->dynalloc = 0;
            prog = NuTexAnimProgFind(tex->scriptname);
            buff_after.voidptr = FUN_0054b5a0(0x10);
            start = buff_after.intaddr;
            tex->env = NuTexAnimEnvCreate(&buff_after, tex->mtl, tex->tids, prog);
            NuGScnBufferAllocAligned((int)(buff_after.intaddr - start), 0x10);
        }
        for (i = 0; i < gscene->numtexanims - 1; i++) {
            gscene->texanims[i].succ = &gscene->texanims[i + 1];
            gscene->texanims[i + 1].prev = &gscene->texanims[i];
        }
        NuTexAnimAddList(gscene->texanims);
    }
}

static void ReadAnimationLibraryANI3(NUFILE fh) {
    int i;
    NUANIMDATA *animdata;

    gscene->ninstanimdata = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->instanimdata = NuMemFileAddr(fh);
    for (i = 0; i < gscene->ninstanimdata; i++) {
        gscene->instanimdata[i] =
            gscene->instanimdata[i] != NULL ? (NUANIMDATA *)((int)gscene->instanimdata[i] + (int)gscene->instanimdata + i * 4) : NULL;
        animdata = gscene->instanimdata[i];
        if (animdata != NULL) {
            ANI_FixUpAddrs((ANI3_ANIMHEADER *)animdata, (int)animdata);
        }
    }
}

static void ReadAnimationLibrary(NUFILE fh) {
    int i;
    int j;
    int k;
    int l;
    NUANIMDATA ***animlib;
    NUANIMDATA *animdata;
    NUANIMDATACHUNK *chunk;
    NUANIMCURVESET *curveset;
    NUANIMCURVE *curve;

    gscene->ninstanimdata = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->instanimdata = NuMemFileAddr(fh);
    animlib = &gscene->instanimdata;
    for (i = 0; i < gscene->ninstanimdata; i++) {
        (*animlib)[i] = FIXUP((*animlib)[i]);
        animdata = (*animlib)[i];
        if (animdata != NULL) {
            animdata->chunks = FIXUP(animdata->chunks);
            for (j = 0; j < animdata->nchunks; j++) {
                animdata->chunks[j] = FIXUP(animdata->chunks[j]);
                chunk = animdata->chunks[j];
                chunk->animcurvesets = FIXUP(chunk->animcurvesets);
                for (k = 0; k < chunk->numnodes; k++) {
                    chunk->animcurvesets[k] = FIXUP(chunk->animcurvesets[k]);
                    curveset = chunk->animcurvesets[k];
                    curveset->constants = FIXUP(curveset->constants);
                    curveset->set = FIXUP(curveset->set);
                    for (l = 0; l < curveset->ncurves; l++) {
                        if (curveset->set[l] != NULL) {
                            curveset->set[l] = FIXUP(curveset->set[l]);
                            curve = curveset->set[l];
                            curve->animkeys = FIXUP(curve->animkeys);
                        }
                    }
                }
            }
        }
    }
}

/* What number the messages compared with is unknown: the check has no code. */
#define PORTAL_VERSION 1

static void ReadPortalSet(NUFILE fh) {
    int i;
    NUPORTALINFO *p;
    NUROOM *r;

    NuError("Reading Portal set...");
    p = &gscene->portalinfo;
    gscene->visibility.portalsys = p;
    p->version = NuFileReadInt(fh);
    if (p->version < PORTAL_VERSION) {
        NuError("Portal data out of date, re-export with latest exporter.");
    } else if (p->version > PORTAL_VERSION) {
        NuError("Portal code out of date, update code.");
    }
    p->nportals = NuFileReadShort(fh);
    p->nrooms = NuFileReadShort(fh);
    p->ninstances = NuFileReadShort(fh);
    p->nplanes = NuFileReadShort(fh);
    p->npoints = NuFileReadShort(fh);
    p->nportal_index = NuFileReadShort(fh);
    p->max_depth = 0x100;
    p->instances = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->ninstances * sizeof(short), 1);
    p->planes = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->nplanes * sizeof(NUVEC4), 1);
    p->portal_index = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->nportal_index * sizeof(short), 1);
    p->points = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->npoints * sizeof(NUVEC), 1);
    p->rooms = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->nrooms * sizeof(NUROOM), 1);
    p->portals = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->nportals * sizeof(NUROOM), 1); /* sic: a NUPORTAL is 0x20 bytes */
    for (i = 0; i < p->nportals; i++) {
        p->portals[i].points = &p->points[(int)p->portals[i].points];
    }
    for (i = 0; i < p->nrooms; i++) {
        r = &p->rooms[i];
        r->instances = &p->instances[(int)r->instances];
        r->plane_eqns = &p->planes[(int)r->plane_eqns];
        r->portals = &p->portal_index[(int)r->portals];
    }
}

static void ReadBounds(NUFILE fh) {
    NUBOUNDS *s;

    NuError("Reading Bounds set...");
    s = &gscene->bounds;
    NuFileReadInt(fh);
    s->nspheres = NuFileReadInt(fh);
    s->nbounds = s->nspheres;
    NuFileReadInt(fh);
    NuFileReadInt(fh);
    s->spheres = NuMemFileAddr(fh);
    NuMemFileSeek(fh, s->nspheres * sizeof(NUVEC4), 1);
    s->boxes = NuMemFileAddr(fh);
    NuMemFileSeek(fh, s->nbounds * (2 * sizeof(NUVEC4)), 1);
}

static void ReadPrelightSet(NUFILE fh) {
    NUPRELIGHTINFO *p;
    unsigned int i;

    NuError("Reading Live Prelighting set...");
    p = &gscene->prelight_info;
    p->nvtx = NuFileReadInt(fh);
    p->ngobjs = NuFileReadInt(fh);
    NuFileReadInt(fh);
    NuFileReadInt(fh);
    if (p->nvtx != 0) {
        p->vtx = NuMemFileAddr(fh);
        NuMemFileSeek(fh, p->nvtx * 0x20, 1);
    }
    if (p->ngobjs != 0) {
        p->gobjvtxindex = NuMemFileAddr(fh);
        NuMemFileSeek(fh, p->ngobjs * sizeof(unsigned int), 1);
    }
    NuFileReadInt(fh);
    p->nlight_sets = NuFileReadInt(fh);
    NuFileReadInt(fh);
    NuFileReadInt(fh);
    for (i = 0; i < p->nlight_sets; i++) {
        p->nlights[i] = NuFileReadInt(fh);
        NuFileReadInt(fh);
        NuFileReadInt(fh);
        NuFileReadInt(fh);
        p->lights[i] = NuMemFileAddr(fh);
        NuMemFileSeek(fh, p->nlights[i] * sizeof(NUPRELIGHT), 1);
    }
    p->nmtls = NuFileReadInt(fh);
    NuFileReadInt(fh);
    NuFileReadInt(fh);
    NuFileReadInt(fh);
    p->mtls = NuMemFileAddr(fh);
    NuMemFileSeek(fh, p->nmtls * 0x70, 1);
    p->gamma = NuFileReadFloat(fh);
    p->brightness = NuFileReadFloat(fh);
    p->ambient = NuFileReadFloat(fh);
}

static void ReadNameTable(NUFILE fh) {
    int size;

    size = NuFileReadInt(fh);
    gscene->nametable = NuMemFileAddr(fh);
    NuMemFileSeek(fh, size, 1);
}

static void ReadSpecialSet(NUFILE fh) {
    NUFSPECIAL *fsp;
    NUSPECIAL *sp;
    int n;

    gscene->numspecial = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->specials = NuMemFileAddr(fh);
    fsp = NuMemFileAddr(fh);
    NuMemFileSeek(fh, gscene->numspecial * sizeof(NUFSPECIAL), 1);
    sp = gscene->specials;
    for (n = 0; n < gscene->numspecial; n++) {
        sp->mtx = gscene->instances[fsp->instanceix].mtx;
        sp->instance = &gscene->instances[fsp->instanceix];
        sp->name = gscene->nametable + fsp->nameix;
        sp++;
        fsp++;
    }
}

/* The point size of the named spline: from the configuration, or a NUVEC. */
int FindSplinePtSize(char *name) {
    NUGSCFG *cfg;

    if (nugscn_cfg != NULL) {
        for (cfg = nugscn_cfg; cfg->name != NULL; cfg++) {
            if (strstr(name, cfg->name) != NULL) {
                return cfg->datasize;
            }
        }
    }
    return sizeof(NUVEC);
}

static void ReadSplineSet(NUFILE fh) {
    int n;
    int m;
    int datasize;
    VARIPTR ptr;
    VARIPTR dptr;

    gscene->numsplines = NuFileReadInt(fh);
    datasize = NuFileReadInt(fh);
    gscene->splines = NuGScnBufferAllocAligned(gscene->numsplines * sizeof(NUGSPLINE), 4);
    ptr.voidptr = FUN_0054b520(datasize, 4);
    NuFileRead(fh, ptr.voidptr, datasize);
    for (n = 0; n < gscene->numsplines; n++) {
        gscene->splines[n].len = *ptr.s16;
        ptr.s32++;
        gscene->splines[n].name = gscene->nametable + *ptr.s32;
        ptr.s32++;
        gscene->splines[n].ptsize = FindSplinePtSize(gscene->splines[n].name);
        gscene->splines[n].pts = NuGScnBufferAllocAligned(gscene->splines[n].ptsize * gscene->splines[n].len, 4);
        dptr.voidptr = gscene->splines[n].pts;
        for (m = 0; m < gscene->splines[n].len; m++) {
            *(NUVEC *)dptr.voidptr = *(NUVEC *)ptr.voidptr;
            dptr.u8 += gscene->splines[n].ptsize;
            ptr.u8 += sizeof(NUVEC);
        }
    }
    FUN_0054b4f0();
}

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

NUGSCN *NuGScnLoadFix(void) {
    NUFILE memfh;
    int blk;
    int memsize;
    VARIPTR memfile;
    VARIPTR *buffer;
    int is_display_scene;

    is_display_scene = 0;
    gscene = NULL;
    already_got_texanimset = 0;
    FUN_00596f10();
    memsize = gsc_load_context.memsize;
    buffer = gsc_load_context.buffer;
    if (memsize > 0) {
        memfile.voidptr = NuGScnBufferAllocAligned(memsize, 0x10);
        gscene = NuGScnBufferAllocAligned(sizeof(NUGSCN), 4);
        if (gscene != NULL) {
            memset(gscene, 0, sizeof(NUGSCN));
            gscene->owns_gobjs = 2;
            memfh = NuMemFileOpen(memfile.voidptr, memsize, NUFILE_READ);
            if (memfh != 0) {
                NuFileBeginBlkRead(memfh, 0x3032554e); /* "NU20" */
                NuFileReadInt(memfh);
                NuFileReadInt(memfh);
                while ((blk = NuFileBeginBlkRead(memfh, 0)) != 0) {
                    GScnBlockMessage(0, blk);
                    switch (blk) {
                        case 0x32545354: /* "TST2" */
                            ReadTextureSet(memfh);
                            break;
                        case 0x30545354: /* "TST0" */
                            ReadTextureSet(memfh);
                            break;
                        case 0x3030534d: /* "MS00" */
                        case 0x3230534d: /* "MS02" */
                            ReadMaterialSet(memfh);
                            break;
                        case 0x304a424f: /* "OBJ0" */
                            ReadObjSet(memfh);
                            break;
                        case 0x42494256: /* "VBIB" */
                            ReadVertexBuffers(memfh);
                            break;
                        case 0x50534944: /* "DISP" */
                            is_display_scene = 1;
                            ReadDisplayScene(memfh);
                            break;
                        case 0x54534e49: /* "INST" */
                            ReadInstanceSet(memfh);
                            break;
                        case 0x4c42544e: /* "NTBL" */
                            // Exact, but this spelling is a guess: two calls that the compiler merges
                            if (memfh != 0) {
                                ReadNameTable(memfh);
                            } else {
                                ReadNameTable(memfh);
                            }
                            break;
                        case 0x43455053: /* "SPEC" */
                            ReadSpecialSet(memfh);
                            break;
                        case 0x30545353: /* "SST0" */
                            ReadSplineSet(memfh);
                            break;
                        case 0x4c424149: /* "IABL" */
                            if (is_display_scene == 0) {
                                ReadInstAnimBlock(memfh, gscene);
                            } else {
                                ReadInstAnimBlockDlist(memfh, gscene);
                            }
                            break;
                        case 0x42494c41: /* "ALIB" */
                            ReadAnimationLibrary(memfh);
                            break;
                        case 0x33414c41: /* "ALA3" */
                            ReadAnimationLibraryANI3(memfh);
                            break;
                        case 0x44494e49: /* "INID" */
                            ReadInstanceIDs(memfh, gscene);
                            break;
                        case 0x30534154: /* "TAS0" */
                            ReadTexAnimSet(memfh);
                            break;
                        case 0x32534154: /* "TAS2" */
                            ReadTexAnimSet2(memfh);
                            break;
                        case 0x54524f50:
                            ReadPortalSet(memfh);
                            break;
                        case 0x53444e42: /* "BNDS" */
                            ReadBounds(memfh);
                            break;
                        case 0x54474c50: /* "PLGT" */
                            ReadPrelightSet(memfh);
                            break;
                        case 0x484e4942: /* "BINH" */
                            ReadBinaryNames(memfh);
                            break;
                        case 0x304e4942: /* "BIN0" */
                            ReadBinaryBlock(memfh);
                            break;
                        case 0x45455254: /* "TREE" */
                            gscene->visibility.octree = NuPtrBlockRead(memfh);
                            break;
                        case 0x54584f42: /* "BOXT" */
                            gscene->visibility.boxtree = NuPtrBlockRead(memfh);
                            break;
                        case 0x554c434f: /* "OCLU" */
                            gscene->visibility.occlusion = NuPtrBlockRead(memfh);
                            break;
                        case 0x50534241: /* "ABSP" */
                            gscene->KdTerrainBlock = NuPtrBlockRead(memfh);
                            break;
                        case 0x54444b4e: /* "NKDT" */
                            gscene->TerrainKd = NuPtrBlockRead(memfh);
                            break;
                        case 0x4f4e5944: /* "DYNO" */
                            gscene->DynoBlock = NuPtrBlockRead(memfh);
                            break;
                        case 0x324f4e44: /* "DNO2" */
                            gscene->DynoBlock2 = NuPtrBlockRead(memfh);
                            break;
                        case 0x44584154: /* "TAXD" */
                            FUN_0054c8b0(memfh);
                            break;
                        case 0x444e4154: /* "TAND" */
                            FUN_0054c920(memfh);
                            break;
                    }
                    NuFileEndBlkRead(memfh);
                }
                NuFileEndBlkRead(memfh);
                NuMemFileClose(memfh);
            }
            buffer->intaddr = (buffer->intaddr + 0xf) & ~0xf;
        }
    }
    FixGeomBuffers();
    if (gscene->display_list != NULL) {
        FixDisplayListBuffers(gscene->display_list);
        gscene->display_list->gscene = gscene;
    }
    return gscene;
}

int FUN_0054ddb0(char *name) {
    NUFILE fh;
    int ok;
    int version;

    ok = 0;
    fh = NuFileOpen(name, NUFILE_READ);
    if (fh != 0) {
        if (NuFileOpenSize(fh) >= 4) {
            version = NuFileReadInt(fh);
            if (version == 0x3032554e) { /* "NU20" */
                ok = 1;
            } else if (version < 0x3032554e) {
                NuError("GSC File out of date - need newer \"%s\" file", name);
            } else {
                NuError("Loader out of date - need newer 3D");
            }
        }
        NuFileClose(fh);
    }
    return ok;
}

NUGSCN *NuGScnRead_NU20(VARIPTR *buffer, VARIPTR buffend, char *gscfile) {
    if (NuGScnLoad(buffer, buffend, gscfile) != 0) {
        return NuGScnLoadFix();
    }
    return NULL;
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

NUGSCN *NuGScnReadForMultiRender(VARIPTR *buffer, VARIPTR buffend, char *gscfile, int max_rendercount) {
    return NuGScnRead(buffer, buffend, gscfile);
}

void Unk_0054df40(void) {
}

void Unk_0054df50(void) {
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

void NuGScnRndr(NUGSCN *scn) {
    NuGScnRndr3(scn);
}
