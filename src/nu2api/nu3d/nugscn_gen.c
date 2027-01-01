// from matohero src/nu2api/nu3d/nugscn_gen.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nugscn.h"

#include "nu2api/nucore/nufile.h"

static unsigned char g_unk03388124;

static int g_unk0338811c;

static int g_unk03388120;

void FUN_005743b0(unsigned char value) {
    g_unk03388124 = value;
}

/* Instance animations of a scene with a display list: each special's anim holds an index
 * into the block (-1 for none) until here. */
void ReadInstAnimBlockDlist(NUFILE fh, NUGSCN *gscene) {
    int n;
    int animix;
    NUDISPLAYSCENE *ds;
    NUINSTANIM *instanim;

    ds = gscene->display_list;
    gscene->ninstanims = NuFileReadInt(fh);
    NuFileReadInt(fh);
    instanim = gscene->instanimblock = NuMemFileAddr(fh);
    if (instanim != NULL) {
        for (n = 0; n < ds->nspecials; n++) {
            animix = (int)ds->specials[n].anim;
            if (animix != -1) {
                ds->specials[n].anim = &instanim[animix];
                ds->specials[n].anim->mtx = ds->specials[n].mtx;
                ds->specials[n].anim->instance_ix = n;
            } else {
                ds->specials[n].anim = NULL;
            }
        }
    }
    if (gscene->ninstanims != 0) {
        gscene->prev_eval_mtx = NuGScnBufferAllocAligned(gscene->ninstanims * sizeof(NUMTX), 16);
    }
}

void ReadInstanceIDs(NUFILE fh, NUGSCN *gscene) {
    gscene->numinstanceixs = NuFileReadInt(fh);
    NuFileReadInt(fh);
    gscene->instanceixs = NuMemFileAddr(fh);
}

/* Instance animations of a scene without a display list. Version 0 files hand them out
 * in instance order to the instances with a (non-NULL) anim; later ones name each
 * animation's instance. */
void ReadInstAnimBlock(NUFILE fh, NUGSCN *gscene) {
    int n;
    int version;
    NUINSTANIM *instanim;

    gscene->ninstanims = NuFileReadInt(fh);
    version = NuFileReadInt(fh);
    gscene->instanimblock = NuMemFileAddr(fh);
    if (version == 0) {
        instanim = gscene->instanimblock;
        if (instanim != NULL) {
            for (n = 0; n < gscene->numinstance; n++) {
                if (gscene->instances[n].anim != NULL) {
                    gscene->instances[n].anim = instanim;
                    gscene->instances[n].anim->mtx = gscene->instances[n].mtx;
                    instanim++;
                    gscene->instances[n].anim->instance_ix = n;
                }
            }
        }
    } else if (gscene->instanimblock != NULL) {
        for (n = 0; n < gscene->ninstanims; n++) {
            instanim = &gscene->instanimblock[n];
            gscene->instances[instanim->instance_ix].anim = instanim;
            instanim->mtx = gscene->instances[instanim->instance_ix].mtx;
        }
    }
    if (gscene->ninstanims != 0) {
        gscene->prev_eval_mtx = NuGScnBufferAllocAligned(gscene->ninstanims * sizeof(NUMTX), 16);
    }
}

int NuGScnNumSpecials(NUGSCN *gsc) {
    if (gsc->display_list != NULL) {
        return gsc->display_list->nspecials;
    }
    return gsc->numspecial;
}

void NuGScnGetSpecial(NUHSPECIAL *spec, NUGSCN *gsc, int i) {
    if (gsc->display_list != NULL) {
        spec->scene = gsc;
        spec->special = NULL;
        spec->special_obj = &gsc->display_list->specials[i];
    } else {
        spec->scene = gsc;
        spec->special = &gsc->specials[i];
        spec->special_obj = NULL;
    }
}

int NuGScnFixupTID(NUGSCN *gsc, int tid) {
    if (tid == -1) {
        return 0;
    }
    return gsc->tids[tid];
}

unsigned char NuGScnMtlLayerMask(NUGSCN *gsc, unsigned char mask) {
    gsc->display_list->mtl_layer_mask = mask;
    return gsc->display_list->mtl_layer_mask;
}

void FUN_00574670(int value) {
    g_unk0338811c = value;
}

void FUN_00574680(int value) {
    g_unk03388120 = value;
}

void Unk_00574690(void) {
}

void Unk_005746a0(void) {
}
