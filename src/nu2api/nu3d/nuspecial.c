// from bonkle src/nu2api.bionicleps2/nu3d/nuspecial.c and saga-pc src/nu2api/nu3d_includes.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nuspecial.h"

#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/nustring.h"

#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nuvec.h"

int nuspecial_const_alpha_enabled = 0;
int nuspecial_const_tint_enabled = 0;
int nuspecial_draw_state = 0;
int nuspecial_vertex_noffsets = 0;
float *nuspecial_vertex_offsets = NULL;
NUVERTEXSTATES *nuspecial_vertex_states = NULL;
float nuspecial_const_alpha = 1.0f;
NUCOLOUR3 nuspecial_const_tint = {1.0f, 1.0f, 1.0f};
int nuspecial_clip_state = -1;

static int NuSpecialFindDisplay(NUGSCN *scene, NUHSPECIAL *special, char *name) {
    NUSPECIALOBJECT *sob;
    int n;
    if (scene == NULL) {
        return 0;
    }
    sob = scene->display_list->specials;
    for (n = 0; n < scene->display_list->nspecials; sob++, n++) {
        NuError("Obj %d) <%s>", n, sob->name);
        if (NuStrICmp(name, sob->name) == 0) {
            special->scene = scene;
            special->special = NULL;
            special->special_obj = sob;
            return 1;
        }
    }
    special->scene = NULL;
    special->special = NULL;
    special->special_obj = NULL;
    return 0;
}

int NuSpecialFind(NUGSCN *scene, NUHSPECIAL *special, char *name, int ErrMsg) {
    NUSPECIAL *sp;
    int n;
    if (scene == NULL || name == NULL) {
        special->scene = NULL;
        special->special = NULL;
        special->special_obj = NULL;
        return 0;
    }
    if (scene->display_list != NULL) {
        return NuSpecialFindDisplay(scene, special, name);
    }
    sp = scene->specials;
    for (n = 0; n < scene->numspecial; sp++, n++) {
        NuError("Obj %d) <%s>", n, sp->name);
        if (NuStrICmp(name, sp->name) == 0) {
            special->scene = scene;
            special->special = sp;
            special->special_obj = NULL;
            return 1;
        }
    }
    if (ErrMsg) {
        NuError("NuSpecialFind: Unable to find special object <%s>", name);
    }
    special->scene = NULL;
    special->special = NULL;
    special->special_obj = NULL;
    return 0;
}

static int NuSpecialFindMultiWCDisplay(NUGSCN *scene, NUHSPECIAL *special, char (*WCName)[20], char *name, int maxcnt) {
    NUSPECIALOBJECT *sob;
    int n;
    int cnt = 0;
    sob = scene->display_list->specials;
    for (n = 0; n < scene->display_list->nspecials; sob++, n++) {
        int differs;
        if (WCName != NULL) {
            differs = NuStrICmpWC(name, sob->name, *WCName);
        } else {
            differs = NuStrICmpWC(name, sob->name, NULL);
        }
        if (differs == 0) {
            if (special != NULL) {
                special->scene = scene;
                special->special_obj = sob;
                special->special = NULL;
                special++;
            }
            if (WCName != NULL) {
                WCName++;
            }
            if (++cnt >= maxcnt) {
                return cnt;
            }
        }
    }
    if (cnt == 0) {
        NuError("NuSpecialFind: Unable to find special object <%s>", name);
    }
    return cnt;
}

int NuSpecialFindMultiWC(NUGSCN *scene, NUHSPECIAL *special, char (*WCName)[20], char *name, int maxcnt, int ErrMsg) {
    NUSPECIAL *sp;
    NUSPECIALOBJECT *sob = NULL;
    int n;
    int cnt;
    if (scene != NULL) {
        if (scene->display_list != NULL) {
            return NuSpecialFindMultiWCDisplay(scene, special, WCName, name, maxcnt);
        }
        sp = scene->specials;
        cnt = 0;
        for (n = 0; n < scene->numspecial; sp++, sob++, n++) {
            int differs;
            if (WCName != NULL) {
                differs = NuStrICmpWC(name, sp->name, *WCName);
            } else {
                differs = NuStrICmpWC(name, sp->name, NULL);
            }
            if (differs == 0) {
                if (special != NULL) {
                    special->scene = scene;
                    special->special = sp;
                    special->special_obj = scene->display_list != NULL ? sob : NULL;
                    special++;
                }
                if (WCName != NULL) {
                    WCName++;
                }
                if (++cnt >= maxcnt) {
                    return cnt;
                }
            }
        }
        if (cnt == 0) {
            if (ErrMsg) {
                NuError("NuSpecialFind: Unable to find special object <%s>", name);
            }
        }
        return cnt;
    }
    NuError("NuSpecialFindMulti scene is NULL");
    return 0;
}

static int NuSpecialFindMultiDisplay(NUGSCN *scene, NUHSPECIAL *special, char *name, int maxcnt) {
    NUSPECIALOBJECT *sob;
    int n;
    int cnt = 0;
    sob = scene->display_list->specials;
    for (n = 0; n < scene->display_list->nspecials; sob++, n++) {
        if (NuStrIStr(sob->name, name) != NULL) {
            special->scene = scene;
            special->special_obj = sob;
            special->special = NULL;
            special++;
            if (++cnt >= maxcnt) {
                return cnt;
            }
        }
    }
    if (cnt == 0) {
        NuError("NuSpecialFind: Unable to find special object <%s>", name);
    }
    return cnt;
}

int NuSpecialFindMulti(NUGSCN *scene, NUHSPECIAL *special, char *name, int maxcnt, int ErrMsg) {
    NUSPECIAL *sp;
    NUSPECIALOBJECT *sob = NULL;
    int n;
    int cnt;
    if (scene != NULL) {
        if (scene->display_list != NULL) {
            return NuSpecialFindMultiDisplay(scene, special, name, maxcnt);
        }
        sp = scene->specials;
        cnt = 0;
        for (n = 0; n < scene->numspecial; sp++, sob++, n++) {
            if (NuStrIStr(sp->name, name) != NULL) {
                special->scene = scene;
                special->special = sp;
                special->special_obj = scene->display_list != NULL ? sob : NULL;
                special++;
                if (++cnt >= maxcnt) {
                    return cnt;
                }
            }
        }
        if (cnt == 0) {
            if (ErrMsg) {
                NuError("NuSpecialFind: Unable to find special object <%s>", name);
            }
        }
        return cnt;
    }
    NuError("NuSpecialFindMulti scene is NULL");
    return 0;
}

int NuSpecialTestAnim(NUHSPECIAL *sph) {
    if (sph->special_obj != NULL) {
        if (sph->special_obj->anim != (NUINSTANIM *)-1 && sph->special_obj->anim != NULL) {
            return 1;
        }
    } else if (sph->special != NULL) {
        if (sph->special->instance->anim != NULL) {
            return 1;
        }
    }
    return 0;
}

NUVEC *NuSpecialGetPos(NUHSPECIAL *sph) {
    if (sph->special_obj != NULL) {
        return (NUVEC *)&sph->special_obj->mtx._30;
    } else if (sph->special != NULL) {
        return (NUVEC *)&sph->special->mtx._30;
    } else {
        return NULL;
    }
}

NUVEC *NuSpecialGetDrawPos(NUHSPECIAL *sph) {
    if (sph->special_obj) {
        if (sph->special_obj->anim != (NUINSTANIM *)-1 && sph->special_obj->anim) {
            return (NUVEC *)&sph->special_obj->anim->mtx._30;
        }
        return (NUVEC *)&sph->special_obj->draw_mtx._30;
    }
    if (sph->special) {
        if (sph->special->instance->anim) {
            return (NUVEC *)&sph->special->instance->anim->mtx._30;
        }
        return (NUVEC *)&sph->special->instance->mtx._30;
    }
    return 0;
}

NUMTX *NuSpecialGetMtx(NUHSPECIAL *sph) {
    if (sph->special_obj) {
        return &sph->special_obj->mtx;
    }
    return &sph->special->mtx;
}

void NuSpecialSetMtx(NUHSPECIAL *sph, NUMTX *mtx) {
    if (sph->special_obj != NULL) {
        sph->special_obj->mtx = *mtx;
    } else {
        sph->special->mtx = *mtx;
    }
}

char *NuSpecialGetName(NUHSPECIAL *sph) {
    if (!sph) {
        return 0;
    }
    if (sph->special_obj) {
        return sph->special_obj->name;
    }
    if (sph->special) {
        return sph->special->name;
    }
    return 0;
}

void NuSpecialVertexStates(NUVERTEXSTATES *states) {
    nuspecial_vertex_states = states;
    render_state.state.global_id++;
    render_state.state.vertexgroups_id++;
}

void NuSpecialVertexOffsets(int noffsets, float *offsets) {
    nuspecial_vertex_offsets = offsets;
    nuspecial_vertex_noffsets = noffsets;
    render_state.state.global_id++;
    render_state.state.reflection_id++;
}

int NuSpecialDrawAt(NUHSPECIAL *special, NUMTX *transform) {
    if (special && special->scene) {
        if (special->special && special->special->instance) {
            return NuRndrGScnObj(special->scene->gobjs[special->special->instance->objid], transform);
        }
        if (special->special_obj) {
            return NuDisplayListRndrSpecial(special, transform, 0, 0, 0);
        }
    }
    return 0;
}

void NuSpecialBurstDrawAt(NUHSPECIAL *special, int ntransform, NUMTX *transform, int clipped) {
    NUGOBJ *gobj;
    int i;
    if (special != NULL && special->scene != NULL) {
        if (special->special != NULL && special->special->instance != NULL) {
            gobj = special->scene->gobjs[special->special->instance->objid];
            for (i = 0; i < ntransform; i++) {
                NuRndrGScnObj(gobj, &transform[i]);
            }
        } else if (special->special_obj != NULL) {
            NuDisplayListBurstRndrSpecial(special, ntransform, transform, clipped);
        }
    }
}

int NuSpecialDrawSmoothSkin(NUHSPECIAL *special, NUMTX *skin_mtx, NUMTX *clip_mtx) {
    if (special->scene == NULL) {
        return 0;
    }
    if (special->special_obj == NULL) {
        return 0;
    }
    return NuDisplayListRndrSpecial(special, clip_mtx, 2, skin_mtx, 0);
}

int NuSpecialDrawSmoothSkinDwa(NUHSPECIAL *special, NUMTX *skin_mtx, NUMTX *clip_mtx, DEFORMERWEIGHTSARRAY *dwa) {
    if (special->scene == NULL) {
        return 0;
    }
    if (special->special_obj == NULL) {
        return 0;
    }
    return NuDisplayListRndrSpecial(special, clip_mtx, 2, skin_mtx, dwa);
}

int NuSpecialDrawWith(NUHSPECIAL *special, NUMTX *mtx) {
    NUMTX m;
    if (special->scene == NULL) {
        return 0;
    }
    if (special->special_obj != NULL) {
        NuMtxMul(&m, &special->special_obj->mtx, mtx);
        return NuDisplayListRndrSpecial(special, &m, 0, NULL, NULL);
    }
    NuMtxMul(&m, &special->special->mtx, mtx);
    return NuRndrGScnObj(special->scene->gobjs[special->special->instance->objid], &m);
}

int NuSpecialExistsFn(NUHSPECIAL *Obj) {
    if (Obj && (Obj->special || Obj->special_obj)) {
        return 1;
    }
    return 0;
}

void NuSpecialMtlMap(int nmtls, NUMTL **mtls) {
    if (!nmtls) {
        nurndr_forced_mtl_table = 0;
        nuspecial_draw_state &= ~4;
    } else {
        nurndr_forced_mtl_table = mtls;
        nurndr_nforced_mtls = nmtls;
        nuspecial_draw_state |= 4;
    }
}

void NuSpecialForceMtl(NUMTL *mtl) {
    if (mtl != NULL) {
        nuspecial_draw_state |= 8;
        nurndr_forced_mtl = mtl;
    } else {
        nuspecial_draw_state &= ~8;
        nurndr_forced_mtl = NULL;
    }
}

void NuSpecialMtl(NUMTL *mtl) {
    nurndr_forced_mtl = mtl;
}

void NuSpecialConstAlpha(int enabled, float alpha) {
    if (enabled) {
        nuspecial_const_alpha_enabled = enabled;
        nuspecial_const_alpha = alpha;
        nuspecial_draw_state |= 1;
    } else {
        nuspecial_const_alpha_enabled = 0;
        nuspecial_draw_state &= ~1;
    }
}

void NuSpecialConstTint(int enabled, NUCOLOUR3 *tint) {
    if (enabled) {
        nuspecial_const_tint_enabled = enabled;
        nuspecial_const_tint = *tint;
        nuspecial_draw_state |= 2;
    } else {
        nuspecial_const_tint_enabled = 0;
        nuspecial_draw_state &= ~2;
    }
}

void NuSpecialSetVisibility(NUHSPECIAL *spec, int visibility) {
    NUSPECIALOBJECT *sobj;
    if (spec == NULL || spec->scene == NULL) {
        return;
    }
    if (spec->special != NULL) {
        if (spec->special->instance != NULL) {
            spec->special->instance->flags.visible = visibility;
        }
        if (visibility) {
            spec->special->flags |= 0x200;
        } else {
            spec->special->flags &= ~0x200;
        }
        return;
    }
    sobj = spec->special_obj;
    if (sobj == NULL) {
        return;
    }
    if (visibility) {
        sobj->flags |= 2;
        sobj->flags |= 0x200;
        if (spec->scene->display_list->scene_specials) {
            spec->scene->display_list->visibility_flags[sobj->instance_ix] |= 1;
        }
    } else {
        spec->special_obj->flags &= ~2;
        spec->special_obj->flags &= ~0x200;
        if (spec->scene->display_list->scene_specials) {
            spec->scene->display_list->visibility_flags[sobj->instance_ix] &= ~1;
        }
    }
}

void NuSpecialSetCollision(NUHSPECIAL *spec, int collision) {
    if (spec && spec->scene) {
        if (spec->special) {
            if (collision) {
                spec->special->flags |= 0x200;
            } else {
                spec->special->flags &= ~0x200;
            }
        } else if (spec->special_obj) {
            if (collision) {
                spec->special_obj->flags |= 0x200;
            } else {
                spec->special_obj->flags &= ~0x200;
            }
        }
    }
}

int NuSpecialGetCollision(NUHSPECIAL *spec) {
    if (spec && spec->scene) {
        if (spec->special) {
            return spec->special->flags & 0x200;
        }
        if (spec->special_obj) {
            return spec->special_obj->flags & 0x200;
        }
    }
    return 0;
}

int NuSpecialGetVisibilityFn(NUHSPECIAL *spec) {
    if (spec->scene != NULL) {
        if (spec->special != NULL) {
            return spec->special->instance->flags.visible;
        }
        if (spec->special_obj != NULL) {
            return (spec->special_obj->flags >> 1) & 1;
        }
    }
    return 0;
}

void NuSpecialSetNoVisiTest(NUHSPECIAL *spec, int novisitest) {
    if (spec->scene) {
        if (spec->special) {
            spec->special->instance->flags.novisitest = novisitest;
        } else if (spec->special_obj) {
            if (novisitest) {
                spec->special_obj->flags |= 0x80;
            } else {
                spec->special_obj->flags &= ~0x80;
            }
        }
    }
}

int NuSpecialGetNoVisiTestFn(NUHSPECIAL *spec) {
    if (spec->scene) {
        if (spec->special) {
            return spec->special->instance->flags.novisitest;
        }
        if (spec->special_obj) {
            return spec->special_obj->flags & 0x80;
        }
    }
    return 0;
}

void NuSpecialSetOnScreen(NUHSPECIAL *spec, int onscreen) {
    if (spec->scene) {
        if (spec->special) {
            spec->special->instance->flags.onscreen = onscreen;
        } else if (spec->special_obj) {
            if (onscreen) {
                spec->special_obj->flags |= 4;
            } else {
                spec->special_obj->flags &= ~4;
            }
        }
    }
}

int NuSpecialGetOnScreenFn(NUHSPECIAL *spec) {
    if (spec->scene) {
        if (spec->special) {
            return spec->special->instance->flags.onscreen;
        }
        if (spec->special_obj) {
            return 1;
        }
    }
    return 1;
}

void NuSpecialSetRenderPlane(NUHSPECIAL *special, int newplane) {
    if (special->special) {
        NuGobjSetRenderPlane(special->scene->gobjs[special->special->instance->objid], newplane);
    }
}

int NuSpecialGetNumSpecials(NUGSCN *gscene) {
    if (gscene->numspecial != 0) {
        return gscene->numspecial;
    }
    if (gscene->display_list != NULL && gscene->display_list->nspecials != 0) {
        return gscene->display_list->nspecials;
    }
    return 0;
}

int NuSpecialGetFirst(NUGSCN *gscene, NUHSPECIAL *special, int ErrMsg) {
    if (gscene->specials) {
        special->scene = gscene;
        special->special = gscene->specials;
        special->special_obj = 0;
        return 1;
    }
    if (gscene->display_list->nspecials) {
        special->scene = gscene;
        special->special = 0;
        special->special_obj = gscene->display_list->specials;
        return 1;
    }
    if (ErrMsg) {
        NuError("NuSpecialGetFirst: Scene contains no special objects");
    }
    special->scene = 0;
    special->special = 0;
    special->special_obj = 0;
    return 0;
}

void NuSpecialGetNext(NUHSPECIAL *special) {
    if (special->special) {
        special->special++;
    } else if (special->special_obj) {
        special->special_obj++;
    }
}

void NuSpecialSetAlphaTest(NUHSPECIAL *special, int date, int datm) {
    if (special->special) {
        NuGobjSetDestAlphTest(special->scene->gobjs[special->special->instance->objid], date, datm);
    }
}

int NuSpecialGetInstanceix(NUHSPECIAL *special) {
    int i;
    if (special->special) {
        for (i = 0; i < special->scene->numinstance; i++) {
            if (&special->scene->instances[i] == special->special->instance) {
                return i;
            }
        }
    } else if (special->special_obj) {
        return special->special_obj->instance_ix;
    }
    return -1;
}

int NuSpecialNumMtls(NUHSPECIAL *special) {
    NUGOBJ *gobj;
    NUGEOM *g;
    int n = 0;
    int j;
    if (special->special != NULL) {
        gobj = special->scene->gobjs[special->special->instance->objid];
        while (gobj->next_gobj != NULL) {
            gobj = gobj->next_gobj;
        }
        for (g = gobj->geom; g != NULL; g = g->next) {
            n++;
        }
        return n;
    }
    if (special->special_obj != NULL) {
        j = 0;
        while (special->special_obj->clip_range[j] != 0.0f) {
            j++;
        }
        return special->special_obj->clip_objects[j].nclip_items;
    }
    return 0;
}

NUMTL *NuSpecialGetMtl(NUHSPECIAL *special, int i) {
    NUGOBJ *gobj;
    NUGEOM *g;
    int j;
    if (special->special != NULL) {
        gobj = special->scene->gobjs[special->special->instance->objid];
        while (gobj->next_gobj != NULL) {
            gobj = gobj->next_gobj;
        }
        g = gobj->geom;
        while (i != 0) {
            if (g == NULL) {
                return NULL;
            }
            g = g->next;
            i--;
        }
        return g->mtl;
    }
    if (special->special_obj != NULL) {
        j = 0;
        while (special->special_obj->clip_range[j] != 0.0f) {
            j++;
        }
        return special->scene->display_list->mtls[special->special_obj->clip_objects[j].mtls[i]];
    }
    return NULL;
}

void NuSpecialGetBounds(NUHSPECIAL *special, NUVEC *min, NUVEC *max) {
    NUGOBJ *gobj;
    if (special->special) {
        gobj = special->scene->gobjs[special->special->instance->objid];
        while (gobj->next_gobj) {
            gobj = gobj->next_gobj;
        }
        *min = gobj->min;
        *max = gobj->max;
    } else if (special->special_obj) {
        *min = *(NUVEC *)&special->special_obj->min;
        *max = *(NUVEC *)&special->special_obj->max;
    }
}

void NuSpecialSetBounds(NUHSPECIAL *special, NUVEC *min, NUVEC *max) {
    NUGOBJ *gobj;
    if (special->special) {
        for (gobj = special->scene->gobjs[special->special->instance->objid]; gobj; gobj = gobj->next_gobj) {
            gobj->min = *min;
            gobj->max = *max;
        }
    } else {
        *(NUVEC *)&special->special_obj->min = *min;
        *(NUVEC *)&special->special_obj->max = *max;
    }
}

void NuSpecialGetRadius(NUHSPECIAL *special, NUVEC *cntr, float *radius) {
    if (special->special) {
        *radius = special->scene->gobjs[special->special->instance->objid]->cntr_r;
        *cntr = special->scene->gobjs[special->special->instance->objid]->cntr;
    } else {
        *cntr = *(NUVEC *)&special->special_obj->sphere;
        *radius = special->special_obj->sphere.w;
    }
}

float NuSpecialGetOriginRadius(NUHSPECIAL *special) {
    if (special->special) {
        return special->scene->gobjs[special->special->instance->objid]->r;
    }
    return NuVecMag((NUVEC *)&special->special_obj->sphere) + special->special_obj->sphere.w;
}

NUMTX *NuSpecialGetDrawMtx(NUHSPECIAL *special) {
    if (special->special) {
        if (special->special->instance->anim) {
            return &special->special->instance->anim->mtx;
        }
        return &special->special->instance->mtx;
    }
    if (special->special_obj) {
        if (special->special_obj->anim != (NUINSTANIM *)-1 && special->special_obj->anim) {
            return &special->special_obj->anim->mtx;
        }
        return &special->special_obj->draw_mtx;
    }
    return 0;
}

void NuSpecialSetDrawMtx(NUHSPECIAL *special, NUMTX *mtx) {
    if (special != NULL && special->scene != NULL) {
        if (special->special != NULL) {
            special->special->instance->mtx = *mtx;
        } else {
            special->special_obj->draw_mtx = *mtx;
            if (special->scene->display_list->scene_specials) {
                NuDisplayListUpdateSpecial(special);
                special->special_obj->flags |= 0x400;
            }
        }
    }
}

void NuSpecialSetDrawPos(NUHSPECIAL *special, NUVEC *pos) {
    if (special != NULL && special->scene != NULL) {
        if (special->special != NULL) {
            special->special->instance->mtx._30 = pos->x;
            special->special->instance->mtx._31 = pos->y;
            special->special->instance->mtx._32 = pos->z;
        } else {
            special->special_obj->draw_mtx._30 = pos->x;
            special->special_obj->draw_mtx._31 = pos->y;
            special->special_obj->draw_mtx._32 = pos->z;
            if (special->scene->display_list->scene_specials) {
                NuDisplayListUpdateSpecial(special);
                special->special_obj->flags |= 0x400;
            }
        }
    }
}

void NuSpecialUpdate(NUHSPECIAL *special) {
}

NUMTX *NuSpecialGetInstanceMtx(NUHSPECIAL *special) {
    if (special->special) {
        return &special->special->instance->mtx;
    }
    if (special->special_obj) {
        return &special->special_obj->draw_mtx;
    }
    return 0;
}

void NuSpecialSetInstanceMtx(NUHSPECIAL *special, NUMTX *mtx) {
    if (special && special->scene && special->special) {
        special->special->instance->mtx = *mtx;
    }
}

int NuSpecialClipTestExtents(NUHSPECIAL *special, NUMTX *wm) {
    if (special->special != NULL) {
        return NuCameraClipTestExtents(&special->scene->gobjs[special->special->instance->objid]->min,
                                       &special->scene->gobjs[special->special->instance->objid]->max, wm, 0.0f, 0);
    }
    return NuCameraClipTestExtents((NUVEC *)&special->special_obj->min, (NUVEC *)&special->special_obj->max, wm, 0.0f, 0);
}

NUINSTANIM *NuSpecialGetInstAnim(NUHSPECIAL *special) {
    if (special->special != NULL) {
        return special->special->instance->anim;
    }
    if (special->special_obj != NULL && special->special_obj->anim != (NUINSTANIM *)-1 && special->special_obj->anim != NULL) {
        return special->special_obj->anim;
    }
    return NULL;
}

int NuSpecialCompare(NUHSPECIAL *special1, NUHSPECIAL *special2) {
    if (special1->special && special1->special == special2->special) {
        return 1;
    }
    if (special1->special_obj && special1->special_obj == special2->special_obj) {
        return 1;
    }
    return 0;
}

void NuSpecialClear(NUHSPECIAL *special) {
    special->scene = NULL;
    special->special = NULL;
    special->special_obj = NULL;
}

NUVERTEXSTATES *NuVertexStatesCreate(VARIPTR *buff, int ngroups) {
    NUVERTEXSTATES *states;
    int bytes;
    int qwc;
    int i;
    states = (NUVERTEXSTATES *)((buff->intaddr + 3) & ~3);
    buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(NUVERTEXSTATES);
    states->ngroups = ngroups;
    qwc = ngroups / 16;
    if (ngroups % 16 != 0) {
        qwc++;
    }
    states->qwc = qwc;
    states->states = (char *)((buff->intaddr + 15) & ~15);
    bytes = qwc * 16;
    buff->intaddr = ((buff->intaddr + 15) & ~15) + bytes;
    for (i = 0; i < bytes; i++) {
        states->states[i] = 0;
    }
    return states;
}

void NuVertexStatesSetGroupState(NUVERTEXSTATES *states, int group, char state) {
    states->states[group] = state;
}

int NuSpecialSetClipping(int enabled, int outcode) {
    int last = nuspecial_clip_state;
    if (!enabled) {
        nuspecial_clip_state = -1;
    } else {
        nuspecial_clip_state = outcode;
    }
    return last;
}

void Unk_0054a6e0(void) {
}

void Unk_0054a6f0(void) {
}

void Unk_0054a700(void) {
}
