// from matohero src/nu2api/nu3d/nudlist.c
#include "nu2api/nu3d/nudlist.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nuhtml.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nuthread.h"
#include "nu2api/nu3d/nurndr.h"

#include <stdio.h>
#include <float.h>
#include <string.h>

#define NUDLIST_TERMINATE 0x84
#define NUDLISTITEM_END 4

NUDISPLAYLISTMANAGER global_dlist_manager;

static int items_per_mtl = 8;

static int dyn_geom_pos = 6;

static int next_pos = 7;

int nudlist_debug_level = 2;

static NUDISPLAYLISTITEM g_unk03388130;

static int nospecials;

static int capture_dlist;

/* Starts a scene's frame: clears the used-material and used-clip-object bits of the
 * buffer being filled, and rewinds every material list. force_reset also marks all clip
 * objects of the other buffer used and restarts the lists on buffer 0. */
static void DisplayListBeforeFrame(NUDISPLAYSCENE *ds, int force_reset) {
    unsigned int i;
    int nbytes;
    int nblocks;
    NUDISPLAYLIST *dlist_mtl;

    if (!force_reset && !ds->dynamic_used_this_frame && !ds->scene_used_this_frame) {
        return;
    }
    if (ds->nmtls != 0) {
        NuMemSet128(ds->mtl_used[ds->buffer], 0, (ds->nmtls + 7) / 128 + 1);
    }
    if (ds->nclip_objects != 0) {
        nbytes = (ds->nclip_objects + 7) / 8 * 2;
        nblocks = nbytes / 16 + 1;
        NuMemSet128(ds->clip_used[ds->buffer], 0, nblocks);
        if (force_reset) {
            NuMemSet128(ds->clip_used[!ds->buffer], 0xff, nblocks);
        }
    }
    for (i = 0; i < ds->nmtls; i++) {
        dlist_mtl = ds->dlist_mtls[i];
        dlist_mtl->mtl_last = dlist_mtl->first;
        if (force_reset) {
            dlist_mtl->scene_buffer = 0;
        } else {
            dlist_mtl->scene_buffer = !dlist_mtl->scene_buffer;
        }
        dlist_mtl->scene_next = dlist_mtl->scene_first[dlist_mtl->scene_buffer];
        RndrStateClear(dlist_mtl->state);
    }
    ds->dynamic_used_this_frame = 0;
    ds->scene_used_this_frame = 0;
    ds->sorted_this_frame = 0;
}

void NuDisplayListCreate(NUDISPLAYSCENE *dlist, VARIPTR *buff, VARIPTR buffend, int nitems, int nmtls, int nclip_objects, int nbounds,
                         int nsort_pris, int nspecials, int alloc_mtls) {
    int nbytes;
    int i;
    unsigned int j;
    NUDISPLAYLIST *dmtl;
    NUMTL *mtl;
    NUDISPLAYLISTITEM *firsts;
    NUDISPLAYLISTITEM *item;

    buff->intaddr = (buff->intaddr + 15) & ~15;
    dlist->nitems = nitems;
    dlist->items = (NUDISPLAYLISTITEM *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nitems * sizeof(NUDISPLAYLISTITEM);
    dlist->nmtls = nmtls;
    buff->intaddr = (buff->intaddr + 15) & ~15;
    dlist->mtls = (NUMTL **)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nmtls * sizeof(NUMTL *);
    dlist->dlist_mtls = (NUDISPLAYLIST **)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nmtls * sizeof(NUDISPLAYLIST *);
    memset(dlist->mtls, 0, nmtls * sizeof(NUMTL *));
    memset(dlist->dlist_mtls, 0, nmtls * sizeof(NUDISPLAYLIST *));
    if (alloc_mtls) {
        mtl = (NUMTL *)((buff->intaddr + 15) & ~15);
        buff->intaddr = ((buff->intaddr + 15) & ~15) + nmtls * sizeof(NUMTL);
        for (i = 0; i < nmtls; i++) {
            dlist->mtls[i] = mtl++;
        }
    }
    dmtl = (NUDISPLAYLIST *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nmtls * sizeof(NUDISPLAYLIST);
    memset(dmtl, 0, nmtls * sizeof(NUDISPLAYLIST));
    firsts = (NUDISPLAYLISTITEM *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nmtls * sizeof(NUDISPLAYLISTITEM);
    memset(firsts, 0, nmtls * sizeof(NUDISPLAYLISTITEM));
    for (i = 0; i < nmtls; i++) {
        dlist->dlist_mtls[i] = dmtl;
        dmtl->state = (NURNDRSTATE *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(NURNDRSTATE);
        dmtl->first = &firsts[i];
        RndrStateClear(dmtl->state);
        dmtl++;
    }
    dlist->local_state = NULL;
    for (j = 0; j < dlist->nmtls; j++) {
        item = dlist->dlist_mtls[j]->first;
        item->type = 0x8d;
        item->next = NULL;
        item->id = 1;
    }
    nbytes = ((nmtls + 7) / 8 / 16 + 1) * 16;
    dlist->mtl_used[0] = (unsigned char *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nbytes;
    dlist->mtl_used[1] = (unsigned char *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + nbytes;
    dlist->nsort_pris = nsort_pris;
    dlist->sort_pris = (NUSORTPRI *)buff->voidptr;
    buff->intaddr += nsort_pris * sizeof(NUSORTPRI);
    memset(dlist->sort_pris, 0, nsort_pris * sizeof(NUSORTPRI));
    for (i = 0; i < nsort_pris; i++) {
        dlist->sort_pris[i].display_scene = dlist;
        dlist->sort_pris[i].nmtls = 0;
        dlist->sort_pris[i].mtl_first = 0;
    }
    DisplayListCreatePS(dlist, buff, buffend);
    DisplayListBeforeFrame(dlist, 1);
}

static __inline void DisplayListAddSortPri(NUSORTPRI *pri) {
    NUSORTPRI *plast;
    NUSORTPRI *p;

    plast = NULL;
    p = global_dlist_manager.sort_list;
    if (global_dlist_manager.sort_list == NULL) {
        global_dlist_manager.sort_list = pri;
        pri->sys_next = NULL;
    } else {
        while (p != NULL && p->sort_pri < pri->sort_pri) {
            plast = p;
            p = p->sys_next;
        }
        if (plast == NULL) {
            pri->sys_next = global_dlist_manager.sort_list;
            global_dlist_manager.sort_list = pri;
        } else {
            pri->sys_next = p;
            plast->sys_next = pri;
        }
    }
    global_dlist_manager.nsort_pris++;
}

static __inline void DisplayListRemoveSortPri(NUSORTPRI *pri) {
    NUSORTPRI *plast;
    NUSORTPRI *p;

    plast = NULL;
    p = global_dlist_manager.sort_list;
    while (p != pri) {
        plast = p;
        p = p->sys_next;
    }
    if (plast == NULL) {
        global_dlist_manager.sort_list = p->sys_next;
    } else {
        plast->sys_next = p->sys_next;
    }
    global_dlist_manager.nsort_pris--;
}

NUDISPLAYLISTITEM *NuDisplayListCreateMtlDlist(NUDISPLAYLISTITEM *item, NUMTL *mtl, VARIPTR *buff, VARIPTR buffend) {
    item = buff->item;
    buff->intaddr += 8 * sizeof(NUDISPLAYLISTITEM);
    item[0].type = 0x85;
    item[0].next = &item[items_per_mtl - 1];
    item[0].id = 1;
    NuDisplayListAddClut(&item[1], mtl->tid);
    NuDisplayListAddTexture(&item[2], mtl->tid);
    NuDisplayListAddMaterialState(&item[3], mtl);
    NuDisplayListAddMicrocode(&item[4], mtl);
    NuDisplayListAddLightState(&item[5], mtl);
    item[6].next = &item[items_per_mtl - 1];
    item[6].type = 0x8b;
    item[6].id = 1;
    item[7].type = 0x84;
    item[7].next = NULL;
    item[7].id = 4;
    return item;
}

void PCDisplayListCriticalSectionEnter(void) {
    NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
}

void PCDisplayListCriticalSectionLeave(void) {
    NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
}

void NuDisplayListCreateMtl(NUMTL *mtl) {
    NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
    if (global_dlist_manager.nnew_materials == 64) {
        return;
    }
    global_dlist_manager.new_materials[global_dlist_manager.nnew_materials++] = mtl;
    NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
}

void NuDisplayListDestroyMtl(NUMTL *mtl) {
    unsigned int i;
    int index;

    NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
    if (mtl->dlist_mtl == NULL) {
        NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
        return;
    }
    index = -1;
    for (i = 0; i < global_dlist_manager.dyn_mtl_dlist.nmtls; i++) {
        if (global_dlist_manager.dyn_mtl_dlist.mtls[i] == mtl) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
        return;
    }
    if (global_dlist_manager.ndel_materials == 64) {
        NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
        return;
    }
    global_dlist_manager.del_materials[global_dlist_manager.ndel_materials++] = mtl;
    NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
}

/* Links a material's state items into a list, unless it is the list's current material. */
void NuDisplayListLinkMtl(NUDISPLAYLIST *dlist, NUMTL *mtl) {
    NUDISPLAYLISTITEM *item;
    VARIPTR *buff;

    if (mtl == dlist->state->mtl) {
        return;
    }
    display_list_buffer->intaddr = (display_list_buffer->intaddr + 0xf) & ~0xf;
    buff = display_list_buffer;
    dlist->mtl_last->next = buff->voidptr;
    if (mtl->tid > 0 && mtl->tid != dlist->state->tid) {
        item = buff->item;
        buff->item = item + 6;
        item->type = 0x87;
        item->next = NULL;
        item->id = 0;
        item++;
        item->type = 0x87;
        item->next = NULL;
        item->id = 0;
        item++;
        dlist->state->tid = mtl->tid;
    } else {
        item = buff->item;
        buff->item = item + 4;
    }
    item->type = 0x80;
    item->next = mtl;
    item->id = 3;
    item++;
    item->type = 0x87;
    item->next = NULL;
    item->id = 0;
    item++;
    item->type = 0x87;
    item->next = NULL;
    item->id = 0;
    item++;
    item->next = NULL;
    item->type = 0x8d;
    item->id = 1;
    dlist->mtl_last = item;
    dlist->state->mtl = mtl;
}

void DisplayListFindFirstMtls(NUDISPLAYSCENE *ds) {
    int i;
    int j;
    int nmtls;
    NUMTL *mtl;

    nmtls = 0;
    for (i = 0; i < ds->nsort_pris; i++) {
        nmtls += ds->sort_pris[i].nmtls;
    }
    for (i = 0; i < ds->nsort_pris; i++) {
        if (ds->sort_pris[i].nmtls == 0) {
            continue;
        }
        for (j = 0; j < nmtls; j++) {
            mtl = ds->mtls[j];
            if ((mtl->renderplane << 17) + mtl->sort_pri == ds->sort_pris[i].sort_pri) {
                ds->sort_pris[i].mtl_first = j;
                break;
            }
        }
    }
}

static __inline void DisplayListDelDynamicMtl(NUMTL *mtl) {
    NUDISPLAYLISTMANAGER *dlm;
    NUDISPLAYSCENE *dlist;
    int sp;
    int j;
    int sort_pri;
    int idx;
    NUDISPLAYLISTITEM *item;
    NUDISPLAYLISTITEM *prev;
    NUDISPLAYLIST *lost;

    dlm = &global_dlist_manager;
    dlist = &dlm->dyn_mtl_dlist;
    if (mtl->dlist_mtl == NULL) {
        return;
    }
    idx = -1;
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (dlist->mtls[j] == mtl) {
            idx = j;
            break;
        }
    }
    if (idx == -1) {
        return;
    }
    dlm->material_used[idx]--;
    if (dlm->material_used[idx] > 0) {
        return;
    }
    sort_pri = (mtl->renderplane << 17) + mtl->sort_pri;
    sp = -1;
    for (j = 0; j < dlist->nsort_pris; j++) {
        if (dlist->sort_pris[j].sort_pri == sort_pri) {
            sp = j;
        }
    }
    item = mtl->dlist_mtl->mtl_item;
    if (dlist->sort_pris[sp].items == item) {
        dlist->sort_pris[sp].items = item[next_pos].next;
        item[next_pos].id = 4;
        item[next_pos].next = NULL;
        item[next_pos].type = 0x84;
    } else {
        for (j = 0; j < dlist->sort_pris[sp].nmtls; j++) {
            prev = dlist->mtls[dlist->sort_pris[sp].mtl_first + j]->dlist_mtl->mtl_item;
            if (prev[next_pos].next == item) {
                prev[next_pos].next = item[next_pos].next;
                item[next_pos].id = 4;
                item[next_pos].next = NULL;
                item[next_pos].type = 0x84;
                break;
            }
        }
    }
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (dlm->mtl_buffers_used[j] && item == (NUDISPLAYLISTITEM *)(dlm->mtlbuff.intaddr + j * 0x80)) {
            dlm->mtl_buffers_used[j] = 0;
            break;
        }
    }
    dlist->sort_pris[sp].nmtls--;
    if (dlist->sort_pris[sp].nmtls == 0) {
        DisplayListRemoveSortPri(&dlist->sort_pris[sp]);
        for (j = sp; j < dlist->nsort_pris - 1; j++) {
            /* Only the first 16 bytes move up: the sort key, the items and the global
             * links (four dword moves in the original). */
            memcpy(&dlist->sort_pris[j], &dlist->sort_pris[j + 1], 16);
        }
        dlist->nsort_pris--;
    }
    lost = dlist->dlist_mtls[idx];
    for (j = idx; j < (int)dlist->nmtls - 1; j++) {
        dlist->mtls[j] = dlist->mtls[j + 1];
        dlist->dlist_mtls[j] = dlist->dlist_mtls[j + 1];
        dlm->material_used[j] = dlm->material_used[j + 1];
    }
    dlist->dlist_mtls[(int)dlist->nmtls - 1] = lost;
    dlm->material_used[(int)dlist->nmtls - 1] = 0;
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (dlm->material_used[j]) {
            dlist->mtls[j]->dlist_mtl->mtl_id = j;
        }
    }
    DisplayListFindFirstMtls(dlist);
    mtl->dlist_mtl = NULL;
}

static __inline void DisplayListAddDynamicMtl(NUMTL *mtl) {
    NUDISPLAYLISTMANAGER *dlm;
    NUDISPLAYSCENE *dlist;
    int sp;
    int j;
    int sort_pri;
    int idx;
    int buffidx;
    int insert;
    NUDISPLAYLIST *last;
    VARIPTR mtlbuff;
    int sort_pri2;
    NUDISPLAYLISTITEM *item;
    NUDISPLAYLISTITEM *prev;
    NUDISPLAYLISTITEM *next;

    dlm = &global_dlist_manager;
    dlist = &dlm->dyn_mtl_dlist;
    idx = -1;
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (dlist->mtls[j] == mtl) {
            idx = j;
            break;
        }
    }
    if (idx != -1) {
        dlm->material_used[idx]++;
        return;
    }
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (!dlm->material_used[j]) {
            idx = j;
            break;
        }
    }
    if (idx == -1) {
        return;
    }
    buffidx = -1;
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (!dlm->mtl_buffers_used[j]) {
            dlm->mtl_buffers_used[j] = 1;
            buffidx = j;
            break;
        }
    }
    sort_pri = (mtl->renderplane << 17) + mtl->sort_pri;
    sp = -1;
    for (j = 0; j < dlist->nsort_pris; j++) {
        if (dlist->sort_pris[j].sort_pri == sort_pri) {
            sp = j;
        }
    }
    insert = -1;
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (dlm->material_used[j]) {
            sort_pri2 = (dlist->mtls[j]->renderplane << 17) + dlist->mtls[j]->sort_pri;
            if (sort_pri <= sort_pri2) {
                insert = j;
                break;
            }
        }
    }
    if (insert == -1) {
        insert = idx;
    }
    last = dlist->dlist_mtls[(int)dlist->nmtls - 1];
    for (j = (int)dlist->nmtls - 2; j >= insert; j--) {
        dlist->mtls[j + 1] = dlist->mtls[j];
        dlist->dlist_mtls[j + 1] = dlist->dlist_mtls[j];
        dlm->material_used[j + 1] = dlm->material_used[j];
    }
    dlist->dlist_mtls[insert] = last;
    dlm->material_used[insert] = 0;
    for (j = 0; j < (int)dlist->nmtls; j++) {
        if (dlm->material_used[j]) {
            dlist->mtls[j]->dlist_mtl->mtl_id = j;
        }
    }
    dlm->material_used[insert] = 1;
    mtl->dlist_mtl = dlist->dlist_mtls[insert];
    item = mtl->dlist_mtl->mtl_item;
    mtlbuff.intaddr = dlm->mtlbuff.intaddr + buffidx * 0x80;
    item = NuDisplayListCreateMtlDlist(item, mtl, &mtlbuff, dlm->mtlbuffend);
    dlist->mtls[insert] = mtl;
    mtl->dlist_mtl->mtl_item = item;
    mtl->dlist_mtl->dyn_geom = &item[dyn_geom_pos];
    mtl->dlist_mtl->dlist = dlist;
    mtl->dlist_mtl->mtl_id = insert;
    if (sp != -1) {
        if (insert != 0 && (dlist->mtls[insert - 1]->renderplane << 17) + dlist->mtls[insert - 1]->sort_pri == sort_pri) {
            prev = dlist->mtls[insert - 1]->dlist_mtl->mtl_item;
            next = prev[next_pos].next;
            item[next_pos].type = 0x8d;
            item[next_pos].next = next;
            item[next_pos].id = 1;
            prev[next_pos].next = item;
        } else {
            next = dlist->sort_pris[sp].items;
            item[next_pos].type = 0x8d;
            item[next_pos].next = next;
            item[next_pos].id = 1;
            dlist->sort_pris[sp].items = item;
        }
    } else {
        sp = dlist->nsort_pris;
        dlist->sort_pris[sp].sort_pri = sort_pri;
        dlist->sort_pris[sp].items = item;
        dlist->sort_pris[sp].mtl = dlm->temp_mtl;
        dlist->sort_pris[sp].nmtls = 0;
        DisplayListAddSortPri(&dlist->sort_pris[sp]);
        dlist->nsort_pris++;
    }
    dlist->sort_pris[sp].nmtls++;
    DisplayListFindFirstMtls(dlist);
}

/* Brings the dynamic material scene up to date with the materials released and added
 * since the last frame. Effective match: some `sort_pris[sp]` addresses come out as
 * index + base instead of base + index. */
static void DisplayListLinkDynamicMtls(void) {
    int i;

    if (global_dlist_manager.nnew_materials == 0 && global_dlist_manager.ndel_materials == 0) {
        return;
    }
    for (i = 0; i < global_dlist_manager.ndel_materials; i++) {
        DisplayListDelDynamicMtl(global_dlist_manager.del_materials[i]);
    }
    global_dlist_manager.ndel_materials = 0;
    for (i = 0; i < global_dlist_manager.nnew_materials; i++) {
        DisplayListAddDynamicMtl(global_dlist_manager.new_materials[i]);
    }
    global_dlist_manager.nnew_materials = 0;
}

void NuDisplayListStreamAlloc(VARIPTR *cursor, int arg2, int count) {
    int index;

    global_dlist_manager.maxfx = count;
    global_dlist_manager.fx_used = cursor->u8;
    cursor->intaddr += count;
    global_dlist_manager.fx_sort_pris = (NUSORTPRI *)((cursor->intaddr + 3U) & ~3U);
    cursor->intaddr = ((cursor->intaddr + 3U) & ~3U) + count * 36;
    global_dlist_manager.fx_items = (NUDISPLAYLISTITEM *)((cursor->intaddr + 0xfU) & ~0xfU);
    cursor->intaddr = ((cursor->intaddr + 0xfU) & ~0xfU) + count * 32;
    for (index = 0; index < count; index++) {
        NUDISPLAYLISTITEM *item;
        global_dlist_manager.fx_used[index] = 0;
        item = &global_dlist_manager.fx_items[index * 2 + 1];
        item->type = NUDLIST_TERMINATE;
        item->next = NULL;
        item->id = NUDLISTITEM_END;
    }
}

/* Takes a free effect slot and links it into the draw order by plane and priority.
 * Returns its number from 1, or 0 when all are used. */
int fun_005debb0(int value, int sort_pri, int plane) {
    int key;
    int index;
    int i;
    NUDISPLAYLISTITEM *item;

    key = (plane << 17) + sort_pri;
    index = -1;
    for (i = 0; i < global_dlist_manager.maxfx; i++) {
        if (global_dlist_manager.fx_used[i] == 0) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        return 0;
    }
    item = &global_dlist_manager.fx_items[index * 2];
    global_dlist_manager.fx_used[index] = 1;
    global_dlist_manager.fx_sort_pris[index].display_scene = NULL;
    global_dlist_manager.fx_sort_pris[index].sort_pri = key;
    global_dlist_manager.fx_sort_pris[index].items = item;
    global_dlist_manager.fx_sort_pris[index].mtl = NULL;
    global_dlist_manager.fx_sort_pris[index].nmtls = 0;
    DisplayListAddSortPri(&global_dlist_manager.fx_sort_pris[index]);
    FUN_0056d860(item, value);
    return index + 1;
}

void fun_005dec60(int handle) {
    handle--;
    global_dlist_manager.fx_used[handle] = 0;
    DisplayListRemoveSortPri(&global_dlist_manager.fx_sort_pris[handle]);
    FUN_0056d870(&global_dlist_manager.fx_items[handle * 2]);
}

void fun_005deca0(int handle, int value, float scale, int flags) {
    fun_00603950(&global_dlist_manager.fx_items[(handle - 1) * 2], value, scale, flags);
}

/* Collects the sort priorities used this frame into a new render scene. An instanced
 * scene's lists are copied, so that it can be drawn again with other instances. Returns
 * the render scene's number, or -1 when there is nothing to draw. */
int NuDisplayListAddRenderScene(void) {
    VARIPTR *buff;
    NUDISPLAYLISTRENDERSCENE *scene;
    NUSORTPRI *pri;
    NUSORTPRI *copy;
    NUDISPLAYLIST *dlist;
    int nsort_pris;
    int nitems;
    int i;

    nsort_pris = 0;
    display_list_buffer->intaddr = (display_list_buffer->intaddr + 0xf) & ~0xf;
    buff = display_list_buffer;
    scene = buff->voidptr;
    buff->intaddr += global_dlist_manager.nsort_pris * 4 + 4;
    for (pri = global_dlist_manager.sort_list; pri != NULL; pri = pri->sys_next) {
        if (pri->display_scene != NULL && pri->display_scene->scene_supports_instancing) {
            if (pri->display_scene->dynamic_used_this_frame) {
                copy = (NUSORTPRI *)((buff->intaddr + 3) & ~3);
                buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(NUSORTPRI);
                copy->sort_pri = pri->sort_pri;
                copy->items = buff->item;
                copy->display_scene = pri->display_scene;
                copy->nmtls = pri->nmtls;
                copy->mtl_first = pri->mtl_first;
                nitems = 0;
                for (i = 0; i < pri->nmtls; i++) {
                    dlist = pri->display_scene->dlist_mtls[i + pri->mtl_first];
                    if (dlist->mtl_last != dlist->first) {
                        if (dlist->mtl_item[1].type == 0x80) {
                            copy->items[nitems] = dlist->mtl_item[1];
                        } else {
                            copy->items[nitems] = dlist->mtl_item[3];
                        }
                        nitems++;
                        copy->items[nitems] = *dlist->first;
                        nitems++;
                        dlist->mtl_last->next = &copy->items[nitems];
                        dlist->mtl_last = dlist->first;
                        RndrStateClear(dlist->state);
                    }
                }
                copy->items[nitems].id = NUDLISTITEM_END;
                copy->items[nitems].next = NULL;
                copy->items[nitems].type = NUDLIST_TERMINATE;
                buff->intaddr += nitems * sizeof(NUDISPLAYLISTITEM) + sizeof(NUDISPLAYLISTITEM);
                scene->sort_pris[nsort_pris++] = copy;
                copy->rendered_this_frame = 1;
            }
        } else if (!pri->rendered_this_frame && (pri->display_scene == NULL || pri->display_scene->dynamic_used_this_frame ||
                                                 pri->display_scene->scene_used_this_frame)) {
            scene->sort_pris[nsort_pris++] = pri;
            pri->rendered_this_frame = 1;
        }
    }
    if (nsort_pris == 0) {
        return -1;
    }
    scene->nsort_pris = nsort_pris;
    global_dlist_manager.render_scenes[global_dlist_manager.nrender_scenes] = scene;
    global_dlist_manager.nrender_scenes++;
    return global_dlist_manager.nrender_scenes - 1;
}

/* Opens dlist.htm for this frame's lists if a capture was asked for. */
__inline void NuDisplayListCaptureBegin(void) {
    if (capture_dlist != 0) {
        nudlist_debug_level = capture_dlist - 1;
        capture_dlist = 0;
        do_capture = 1;
        capture_fh = NuFileOpen("dlist.htm", NUFILE_WRITE);
        NuHtmlBegin(capture_fh);
        NuHtmlWrite("<body bgcolor=#C0C0C0>");
    }
}

__inline void NuDisplayListHtmlEnd(void) {
    if (do_capture) {
        NuHtmlBanner();
        NuHtmlEnd();
        NuFileClose(capture_fh);
        do_capture = 0;
    }
}

/* Registers a scene's display list for drawing. */
void NuDisplaySceneAdd(NUDISPLAYSCENE *ds) {
    int i;

    NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
    global_dlist_manager.dlists[global_dlist_manager.ndisplay_lists++] = ds;
    DisplayListBeforeFrame(ds, 1);
    for (i = 0; i < ds->nsort_pris; i++) {
        if (numtl_renderplane != 0) {
            ds->sort_pris[i].sort_pri += numtl_renderplane << 17;
        }
        DisplayListAddSortPri(&ds->sort_pris[i]);
    }
    ds->scene_supports_instancing = 0;
    ds->is_a_clone = 0;
    ds->mtl_anims = NULL;
    NuDisplaySceneAddPS(ds);
    NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
}

void NuDisplaySceneDestroy(NUDISPLAYSCENE *ds) {
    NUDISPLAYLISTMANAGER *dlm;
    int i;
    int nremoved;
    int found;
    NUMTLANIMSET *set;

    dlm = &global_dlist_manager;
    nremoved = 0;
    found = 0;
    if (ds != NULL) {
        NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
        NuDisplaySceneDestroyPS(ds);
        for (i = 0; i < dlm->ndisplay_lists; i++) {
            if (dlm->dlists[i] == ds) {
                found = 1;
                break;
            }
        }
        if (!found) {
            for (;;) {
            }
        }
        for (i = 0; i < ds->nsort_pris; i++) {
            DisplayListRemoveSortPri(&ds->sort_pris[i]);
        }
        if (ds->mtl_anims != NULL) {
            if (global_dlist_manager.mtlanim_list == ds->mtl_anims) {
                global_dlist_manager.mtlanim_list = ds->mtl_anims->next;
            } else {
                set = global_dlist_manager.mtlanim_list;
                while (set->next != ds->mtl_anims) {
                    set = set->next;
                }
                set->next = set->next->next;
            }
        }
        for (i = 0; i < dlm->ndisplay_lists; i++) {
            dlm->dlists[i - nremoved] = dlm->dlists[i];
            if (dlm->dlists[i] == ds) {
                nremoved++;
            }
        }
        if (nremoved != 0) {
            dlm->ndisplay_lists--;
        }
        NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
    }
}

/* The special's box from its eight turned corners; NuDisplayListUpdateSpecial works it out from the extents instead. */
void xxxNuDisplayListUpdateSpecial(NUHSPECIAL *hspec) {
    NUDISPLAYSCENE *ds;
    NUSPECIALOBJECT *spec;
    NUMTX mtx;
    NUVEC4 corners[8];
    NUVEC4 maximum;
    NUVEC4 minimum;
    _VUVEC centre;
    _VUVEC extents;

    ds = hspec->scene->display_list;
    spec = hspec->special_obj;
    mtx = *NuSpecialGetDrawMtx(hspec);
    corners[0].x = spec->min.x;
    corners[0].y = spec->min.y;
    corners[0].z = spec->min.z;
    corners[1].x = spec->max.x;
    corners[1].y = spec->max.y;
    corners[1].z = spec->max.z;
    corners[2].x = spec->min.x;
    corners[2].y = spec->min.y;
    corners[2].z = spec->max.z;
    corners[3].x = spec->max.x;
    corners[3].y = spec->max.y;
    corners[3].z = spec->min.z;
    corners[4].x = spec->min.x;
    corners[4].y = spec->max.y;
    corners[4].z = spec->min.z;
    corners[5].x = spec->min.x;
    corners[5].y = spec->max.y;
    corners[5].z = spec->max.z;
    corners[6].x = spec->max.x;
    corners[6].y = spec->min.y;
    corners[6].z = spec->min.z;
    corners[7].x = spec->max.x;
    corners[7].y = spec->min.y;
    corners[7].z = spec->max.z;
    NuVecMtxTransform((NUVEC *)&corners[0], (NUVEC *)&corners[0], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[1], (NUVEC *)&corners[1], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[2], (NUVEC *)&corners[2], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[3], (NUVEC *)&corners[3], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[4], (NUVEC *)&corners[4], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[5], (NUVEC *)&corners[5], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[6], (NUVEC *)&corners[6], &mtx);
    NuVecMtxTransform((NUVEC *)&corners[7], (NUVEC *)&corners[7], &mtx);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&corners[0], (NUVEC *)&corners[1]);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&minimum, (NUVEC *)&corners[2]);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&minimum, (NUVEC *)&corners[3]);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&minimum, (NUVEC *)&corners[4]);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&minimum, (NUVEC *)&corners[5]);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&minimum, (NUVEC *)&corners[6]);
    NuVecMin((NUVEC *)&minimum, (NUVEC *)&minimum, (NUVEC *)&corners[7]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&corners[0], (NUVEC *)&corners[1]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&maximum, (NUVEC *)&corners[2]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&maximum, (NUVEC *)&corners[3]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&maximum, (NUVEC *)&corners[4]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&maximum, (NUVEC *)&corners[5]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&maximum, (NUVEC *)&corners[6]);
    NuVecMax((NUVEC *)&maximum, (NUVEC *)&maximum, (NUVEC *)&corners[7]);
    if (ds->bounds_version) {
        centre.v.x = minimum.x + maximum.x;
        centre.v.y = minimum.y + maximum.y;
        centre.v.z = minimum.z + maximum.z;
        centre.v.x *= 0.5f;
        centre.v.y *= 0.5f;
        centre.v.z *= 0.5f;
        extents.v.x = maximum.x - minimum.x;
        extents.v.y = maximum.y - minimum.y;
        extents.v.z = maximum.z - minimum.z;
        extents.v.x *= 0.5f;
        extents.v.y *= 0.5f;
        extents.v.z *= 0.5f;
        centre.f[3] = NuFsqrt(extents.v.y + extents.v.x + extents.v.z);
        ds->bounds.boxes[spec->instance_ix * 2] = centre.v4;
        ds->bounds.boxes[spec->instance_ix * 2 + 1] = extents.v4;
    } else {
        ds->bounds.boxes[spec->instance_ix * 2] = minimum;
        ds->bounds.boxes[spec->instance_ix * 2 + 1] = maximum;
    }
    DisplayListUpdateSpecialTransformPS(hspec, &mtx);
}

void NuDisplayListUpdateSpecial(NUHSPECIAL *hspec) {
    _VUMTX mtx_a;
    NUSPECIALOBJECT *spec;
    NUDISPLAYSCENE *ds;
    _VUVEC centre;
    _VUVEC extents;
    _VUMTX FabsTransform;
    float result;
    _VUVEC wmin;
    _VUVEC wmax;
    float x;
    float y;
    float a11;
    float a12;
    float a21;
    float a22;

    ds = hspec->scene->display_list;
    spec = hspec->special_obj;
    mtx_a.m = *NuSpecialGetDrawMtx(hspec);
    extents.v.x = spec->max.x - spec->min.x;
    extents.v.y = spec->max.y - spec->min.y;
    extents.v.z = spec->max.z - spec->min.z;
    extents.v.x *= 0.5f;
    extents.v.y *= 0.5f;
    extents.v.z *= 0.5f;
    centre.v.x = spec->min.x + spec->max.x;
    centre.v.y = spec->min.y + spec->max.y;
    centre.v.z = spec->min.z + spec->max.z;
    centre.v.x *= 0.5f;
    centre.v.y *= 0.5f;
    centre.v.z *= 0.5f;
    FabsTransform.m._00 = NuFabs(mtx_a.m._00);
    FabsTransform.m._01 = NuFabs(mtx_a.m._01);
    FabsTransform.m._02 = NuFabs(mtx_a.m._02);
    FabsTransform.m._10 = NuFabs(mtx_a.m._10);
    a11 = NuFabs(mtx_a.m._11);
    a12 = NuFabs(mtx_a.m._12);
    FabsTransform.m._20 = NuFabs(mtx_a.m._20);
    a21 = NuFabs(mtx_a.m._21);
    a22 = NuFabs(mtx_a.m._22);
    x = FabsTransform.m._00 * extents.v.x + FabsTransform.m._10 * extents.v.y + FabsTransform.m._20 * extents.v.z;

    y = (FabsTransform.m._01 * extents.v.x + a21 * extents.v.z) + a11 * extents.v.y;
    extents.v.z = (FabsTransform.m._02 * extents.v.x + a22 * extents.v.z) + a12 * extents.v.y;
    extents.v.x = x;
    extents.v.y = y;
    NuVecMtxTransform(&centre.v, &centre.v, &mtx_a.m);
    result = NuFsqrt(extents.v.x + extents.v.y + extents.v.z);
    centre.f[3] = result;
    if (ds->bounds_version) {
        ds->bounds.boxes[spec->instance_ix * 2] = centre.v4;
        ds->bounds.boxes[spec->instance_ix * 2 + 1] = extents.v4;
    } else {
        wmax.v.x = centre.v.x + extents.v.x;
        wmax.v.y = centre.v.y + extents.v.y;
        wmax.v.z = centre.v.z + extents.v.z;
        wmin.v.x = centre.v.x - extents.v.x;
        wmin.v.y = centre.v.y - extents.v.y;
        wmin.v.z = centre.v.z - extents.v.z;
        ds->bounds.boxes[spec->instance_ix * 2] = wmin.v4;
        ds->bounds.boxes[spec->instance_ix * 2 + 1] = wmax.v4;
    }
    DisplayListUpdateSpecialTransformPS(hspec, &mtx_a);
}

static void DisplayListClipUpdate(NUDISPLAYSCENE *ds) {
    unsigned int *buffer[2];
    int c;
    int i;
    int j;
    int k;
    int cidx;
    int outcode;
    unsigned short *nclip_items;
    int *clip_obj_items;
    unsigned char clipbuffer;
    int ntests;
    NUDISPLAYLISTITEM *item;

    buffer[0] = (unsigned int *)ds->clip_used[ds->buffer];
    nclip_items = ds->nclip_items;
    buffer[1] = (unsigned int *)ds->clip_used[!ds->buffer];
    cidx = 0;
    ntests = (ds->nclip_objects + 15) / 16;
    for (i = 0; i < ntests; i++) {
        if (buffer[0][i] == buffer[1][i]) {
            cidx += 16;
            continue;
        }
        for (k = 0; k < 4; k++) {
            clipbuffer = ((unsigned char *)&buffer[0][i])[k];
            for (c = 0; c < 8; c += 2) {
                clip_obj_items = ds->clip_objects[cidx].items;
                outcode = (clipbuffer >> c) & 3;
                if (outcode == 0) {
                    for (j = 0; j < nclip_items[cidx]; j++) {
                        item = &ds->items[clip_obj_items[j]];
                        item->id = 0;
                        (item - 1)->id = 0;
                    }
                } else if (outcode == 1) {
                    for (j = 0; j < nclip_items[cidx]; j++) {
                        item = &ds->items[clip_obj_items[j]];
                        item->id = 3;
                        (item - 1)->id = 3;
                    }
                } else {
                    for (j = 0; j < nclip_items[cidx]; j++) {
                        item = &ds->items[clip_obj_items[j]];
                        item->id = 3;
                        (item - 1)->id = 3;
                    }
                }
                cidx++;
                if (cidx >= ds->nclip_objects) {
                    return;
                }
            }
        }
    }
}

/* Flips every scene to its other buffer for the new frame. */
void NuDisplayListSwapBuffersBeginFrame(void) {
    int j;
    NUDISPLAYLISTMANAGER *dlm;
    NUDISPLAYSCENE *ds;
    NUSORTPRI *sp;

    dlm = &global_dlist_manager;
    NuThreadCriticalSectionBegin(dlm->loading_critical_section);
    dlm->dyn_mtl_dlist.buffer = !dlm->dyn_mtl_dlist.buffer;
    DisplayListBeforeFrame(&dlm->dyn_mtl_dlist, 0);
    for (j = 0; j < dlm->ndisplay_lists; j++) {
        ds = dlm->dlists[j];
        ds->buffer = !ds->buffer;
        DisplayListBeforeFrame(ds, 0);
        if (ds->gscene != NULL) {
            ds->gscene->multirender_current = 0;
        }
    }
    dlm->nrender_scenes = 0;
    for (sp = dlm->sort_list; sp != NULL; sp = sp->sys_next) {
        sp->rendered_this_frame = 0;
    }
    RndrStateResetSharedGlobalState();
    NuThreadCriticalSectionEnd(dlm->loading_critical_section);
}

/* Marks every scene that was drawn this frame as sorted (the dynamic scene: when a
 * material was added). */
void NuDisplayListFlagScenes(void) {
    NUDISPLAYLISTMANAGER *dlm;
    NUDISPLAYSCENE *ds;
    int i;

    dlm = &global_dlist_manager;
    NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
    for (i = 0; i < dlm->ndisplay_lists; i++) {
        ds = dlm->dlists[i];
        if (ds->dynamic_used_this_frame || ds->scene_used_this_frame) {
            ds->sorted_this_frame = 1;
        }
    }
    if (global_dlist_manager.dyn_mtl_dlist.dynamic_used_this_frame) {
        global_dlist_manager.dyn_mtl_dlist.sorted_this_frame = 1;
    }
    NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
}

/* Appends an item that calls (or uses) call_addr to a list's slots reserved by
 * NuDisplayListLinkItems. */
static __inline NUDISPLAYLISTITEM *NuDisplayListAddItem(NUDISPLAYLIST *dl, unsigned char type, void *call_addr) {
    dl->add_item->type = type;
    dl->add_item->id = 3;
    dl->add_item->next = call_addr;
    return dl->add_item++;
}

extern i32 g_unk0065b934;

void Unk_005796a0(i32 value) {
    g_unk0065b934 = value;
}

int NuDisplayListRndrSpecial(NUHSPECIAL *special, NUMTX *mtx, int skinned, NUMTX *skin_mtx, DEFORMERWEIGHTSARRAY *blend_vals) {
    NUSPECIALOBJECT *sob;
    VARIPTR *buff;
    NUDISPLAYLISTITEM *item;
    int outcode;
    NUCLIPOBJECT *clip_obj;
    NUDISPLAYSCENE *ds;
    unsigned int i;
    NUMTL *scene_mtl;
    NUDISPLAYLIST *dlist;
    NUMTX windmtx;
    void *geom_tx;
    NUVEC centre;
    float dist;
    void *geom;
    void *next;

    if (nospecials) {
        return 0;
    }
    if (special == NULL) {
        return 0;
    }
    sob = special->special_obj;
    if (special->special_obj->wind_scale != 0) {
        WindShear(&windmtx, mtx, sob->wind_scale, sob->wind_speed);
        mtx = &windmtx;
    }
    if (nuspecial_clip_state == -1) {
        outcode = NuCameraClipTestExtents((NUVEC *)&sob->min, (NUVEC *)&sob->max, mtx, 0.0f, 0);
    } else {
        outcode = nuspecial_clip_state;
    }
    if (outcode == 0) {
        return 0;
    }
    if (sob->clip_range[0] != 0.0f) {
        if (nurndr_force_lod != 0) {
            for (i = 0; sob->clip_range[i] != 0.0f && i != nurndr_force_lod; i++) {
            }
            clip_obj = &sob->clip_objects[i];
        } else {
            NuVecAdd(&centre, (NUVEC *)&sob->min, (NUVEC *)&sob->max);
            NuVecScale(&centre, &centre, 0.5f);
            NuVecMtxTransform(&centre, &centre, mtx);
            dist = NuCameraDistSqr(&centre);
            if (dist < 0.0f) {
                dist = 0.0f;
            }
            for (i = 0; dist < sob->clip_range[i]; i++) {
            }
            clip_obj = &sob->clip_objects[i];
        }
    } else {
        clip_obj = sob->clip_objects;
    }
    ds = special->scene->display_list;
    geom_tx = NULL;
    for (i = 0; i < clip_obj->nclip_items; i++) {
        scene_mtl = ds->mtls[clip_obj->mtls[i]];
        if (nurndr_forced_mtl != NULL || nurndr_forced_mtl_table != NULL) {
            if (nurndr_forced_mtl_table != NULL) {
                if (scene_mtl->special_id != 0) {
                    if (nurndr_forced_mtl_table[scene_mtl->special_id] != NULL) {
                        scene_mtl = nurndr_forced_mtl_table[scene_mtl->special_id];
                    }
                } else if (nurndr_forced_mtl != NULL) {
                    scene_mtl = nurndr_forced_mtl;
                }
            } else if (nurndr_forced_mtl != NULL) {
                scene_mtl = nurndr_forced_mtl;
            }
        }
        if (NuRndr_shadowLight != NULL) {
            dlist = &NuRndr_shadowLight->geometryDList;
            dlist->dlist = ds;
            NuDisplayListLinkItems(dlist, 1);
            NuDisplayListAddItem(dlist, 0x80, scene_mtl);
        } else {
            dlist = scene_mtl->dlist_mtl;
            dlist->dlist->dynamic_used_this_frame = 1;
            dlist->dlist->mtl_used[dlist->dlist->buffer][dlist->mtl_id / 8] |= 1 << (dlist->mtl_id % 8);
            RndrStateSetConstAlphaTint(nuspecial_const_alpha_enabled, nuspecial_const_tint_enabled, nuspecial_const_alpha,
                                       &nuspecial_const_tint, scene_mtl);
            DisplayListUpdateRenderState(dlist, &render_state);
        }
        if (ds->items[clip_obj->items[i]].type != 0x8f) {
            if (!skinned) {
                buff = NuDisplayListLinkItems(dlist, 2);
                next = ds->items[clip_obj->items[i]].next;
                geom_tx = DLIST_CREATE_GEOM_TRANSFORM_PS(buff, mtx, dlist->dlist->mtls[dlist->mtl_id], next, geom_tx);
                NuDisplayListAddItem(dlist, 0x8c, geom_tx);
                NuDisplayListAddItem(dlist, 0x82, next);
            } else {
                display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
                item = display_list_buffer->item;
                buff = NuDisplayListLinkItems(dlist, 3);
                next = ds->items[clip_obj->items[i]].next;
                geom_tx = DLIST_CREATE_GEOM_TRANSFORM_PS(buff, mtx, dlist->dlist->mtls[dlist->mtl_id], next, geom_tx);
                NuDisplayListAddItem(dlist, 0x8c, geom_tx);
                NuDisplayListAddItem(dlist, 0x99, DisplayListCreateSkinTransformPS(buff, skin_mtx, blend_vals, next, &geom, item + 2));
                NuDisplayListAddItem(dlist, 0x98, geom);
            }
        } else {
            buff = NuDisplayListLinkItems(dlist, 2);
            NuDisplayListAddItem(dlist, 0x90, DisplayListCreateFaceonTransformPS(buff, mtx, dlist->dlist->mtls[dlist->mtl_id]));
            next = ds->items[clip_obj->items[i]].next;
            NuDisplayListAddItem(dlist, 0x8f, NuDisplayListPrepareFaceonPS(buff, next, mtx));
        }
    }
    RndrStateSetConstAlphaTint(0, 0, 0.0f, NULL, NULL);
    return outcode;
}

void DisplayListPrintItem(NUDISPLAYLISTITEM *item, int id, int nfilter, int *filter, NUFILE fh) {
    int i;
    int do_write;
    char buffer1[256];
    char buffer2[256];

    buffer2[0] = '\0';
    if (fh) {
        if (item->id == 0) {
            sprintf(buffer2, "<font color = \"#00a000\">");
        } else {
            sprintf(buffer2, "<font color = \"#0000a0\">");
        }
    }

    sprintf(buffer1, "%d: ", id);
    NuStrCat(buffer2, buffer1);
    switch (item->type) {
        case 0x87:

            sprintf(buffer1, "DUMMY            ");
            break;
        case 0x80:

            sprintf(buffer1, "MTL              ");
            break;
        case 0x81:

            sprintf(buffer1, "TXTRLOAD         ");
            break;
        case 0x82:

            sprintf(buffer1, "GEOMCALL         ");
            break;
        case 0x93:

            sprintf(buffer1, "GEOMCALL2D       ");
            break;
        case 0x97:

            sprintf(buffer1, "LINECALL2D       ");
            break;
        case 0x9f:

            sprintf(buffer1, "LINEBUFFER       ");
            break;
        case 0x8f:

            sprintf(buffer1, "FACEON           ");
            break;
        case 0x83:

            sprintf(buffer1, "MTXLOAD          ");
            break;
        case 0x90:

            sprintf(buffer1, "FACEON_TRANSFORM ");
            break;
        case 0x84:

            sprintf(buffer1, "TERMINATE        ");
            break;
        case 0x85:

            sprintf(buffer1, "MTL_CLIP         ");
            break;
        case 0x86:

            sprintf(buffer1, "CLUT             ");
            break;
        case 0x88:

            sprintf(buffer1, "DLIST            ");
            break;
        case 0x8c:

            sprintf(buffer1, "TRANSFORM_REF    ");
            break;
        case 0x8d:

            sprintf(buffer1, "NEXT             ");
            break;
        case 0x8b:

            sprintf(buffer1, "DYNAMIC GEOMETRY ");
            break;
        case 0x94:

            sprintf(buffer1, "LIGHTS           ");
            break;
        case 0x9a:

            sprintf(buffer1, "CAMERA           ");
            break;
        case 0x95:

            sprintf(buffer1, "DEBUG GEOMCALL   ");
            break;
        case 0x9b:

            sprintf(buffer1, "FX SCREEN COPY   ");
            break;
        case 0x9c:

            sprintf(buffer1, "FX SUN FLARE     ");
            break;
        case 0x9d:

            sprintf(buffer1, "FX SCREEN FILTER ");
            break;
        case 0x9e:

            sprintf(buffer1, "FX SPEED BLUR    ");
            break;
        case 0xa0:

            sprintf(buffer1, "GEOM CLIPPED     ");
            break;
        case 0x8e:

            sprintf(buffer1, "END ITEM         ");
            break;
        default:
            if (DisplayListPrintItemPS(item, buffer1)) {
                sprintf(buffer1, "ERROR: Unknown item.");
            }
            break;
    }
    NuStrCat(buffer2, buffer1);

    sprintf(buffer1, "(%x)", (unsigned int)item->next);
    NuStrCat(buffer2, buffer1);
    if (nfilter == 0) {
        do_write = 1;
    } else {
        do_write = 0;
        for (i = 0; i < nfilter; i++) {
            if (filter[i] == item->type) {
                do_write = 1;
                break;
            }
        }
    }
    if (nudlist_debug_level >= 1 && do_write && fh) {
        NuHtmlWrite(buffer2);

        NuHtmlWrite("</br>\n");
        if (item->id == 0) {
            NuHtmlWrite("<font color = \"#000000\">");
        }
    }
    if (fh) {
        NuDisplayListDebugToFile(item, fh);
    }
}

/* Dumps a run of items up to its END ITEM (or TERMINATE with flags 2), following jumps
 * with flags 1. */
static void DisplayListPrintItems(NUDISPLAYLISTITEM *item, int flags, int nfilter, int *filter, NUFILE fh) {
    int type;
    int id;

    id = 0;
    if (item == NULL) {
        return;
    }
    type = ((char)flags & 2) ? 0x84 : 0x8e;
    do {
        DisplayListPrintItem(item, id, nfilter, filter, fh);
        if ((flags & 1) && item->id - 1 == 0) {
            item = item->next;
        } else {
            item++;
        }
        id++;
    } while (type != item->type);
    DisplayListPrintItem(item, id, nfilter, filter, fh);
}

void NuDisplaySceneHtmlDump(NUDISPLAYSCENE *ds, int flags, int nfilter, int *filter) {
    int i;

    if (ds != NULL) {
        if ((flags & 3) != 0) {
            for (i = 0; i < ds->nsort_pris; i++) {
                DisplayListPrintItems(ds->sort_pris[i].items, flags | 2, nfilter, filter, 0);
            }
        } else {
            DisplayListPrintItems(ds->items, flags, nfilter, filter, 0);
        }
    }
}

void NuDisplayListHtmlItems(NUDISPLAYLISTITEM *item, NUFILE fh) {
    NuHtmlWrite("<font face=courier new>\n");
    DisplayListPrintItems(item, 3, 0, NULL, fh);
}

__inline void NuDisplaySortHtmlHeading(NUSORTPRI *pri) {
    if (do_capture != 0) {
        if (pri->display_scene != NULL && pri->display_scene->name != NULL) {
            NuHtmlHeading1("Display Scene : %s (sort: %d)", pri->display_scene->name, pri->sort_pri);
        } else {
            NuHtmlHeading1("Display Scene : UNKNOWN (sort: %d)", pri->sort_pri);
        }
        NuHtmlWrite("<font face=courier new>\n");
        DisplayListPrintItems(pri->items, 3, 0, NULL, capture_fh);
    }
}

void NuDisplayListResetMaterialCursor(NUDISPLAYLIST *dlist) {
    RndrStateClear(dlist->state);
    dlist->mtl_last = dlist->first;
}

/* Runs every material list and marks every clip object used. */
void fun_005e0b60(NUDISPLAYSCENE *ds) {
    int i;

    for (i = 0; i < (int)ds->nmtls; i++) {
        ds->dlist_mtls[i]->mtl_item->id = 0;
    }
    for (i = 0; i < ds->nclip_objects; i++) {
        ds->clip_used[ds->buffer][i >> 2] |= 1 << ((i % 4) * 2);
    }
}

/* Skips (id 1) or runs (id 0) each material's list by its used bit, for the bytes that
 * changed since the other buffer. */
static void DisplayListMaterialClipUpdate(NUDISPLAYSCENE *ds) {
    unsigned char *buffer[2];
    unsigned char usedbuffer;
    int i;
    int k;
    int c;
    NUDISPLAYLIST **dlist_mtls;
    int mtl_used;
    int ntests;

    if (ds->mtls[0] == NULL) {
        return;
    }
    dlist_mtls = ds->dlist_mtls;
    buffer[0] = ds->mtl_used[ds->buffer];
    buffer[1] = ds->mtl_used[!ds->buffer];
    ntests = (ds->nmtls + 7) >> 3;
    k = 0;
    for (i = 0; i < ntests; i++) {
        usedbuffer = buffer[0][i];
        if (usedbuffer == buffer[1][i]) {
            k += 8;
            continue;
        }
        for (c = 0; c < 8; c++) {
            mtl_used = (usedbuffer >> c) & 1;
            if (mtl_used) {
                dlist_mtls[k]->mtl_item->id = 0;
            } else {
                dlist_mtls[k]->mtl_item->id = 1;
            }
            k++;
            if (k >= (int)ds->nmtls) {
                return;
            }
        }
    }
}

/* Links each used material list for drawing: the dynamic geometry first, then the
 * scene items of the buffer being drawn, back to the material's end; updates the render
 * states in sort order and drops materials on hidden layers. */
static void DisplayListFixMaterials(void) {
    NUDISPLAYLISTMANAGER *dlm;
    NUSORTPRI *sp;
    int j;
    NURNDRSTATE state;
    NUGLOBALRNDRSTATE *rolling_state;
    NUDISPLAYSCENE *ds;
    NUDISPLAYLIST *dlist_mtl;
    NUMTL *mtl;

    dlm = &global_dlist_manager;
    rolling_state = NULL;
    RndrStateClear(&state);
    for (sp = dlm->sort_list; sp != NULL; sp = sp->sys_next) {
        ds = sp->display_scene;
        if (ds == NULL) {
            RndrStateUpdateFx(&state, sp->items);
            continue;
        }
        if (!ds->dynamic_used_this_frame && !ds->scene_used_this_frame) {
            continue;
        }
        for (j = 0; j < sp->nmtls; j++) {
            dlist_mtl = ds->dlist_mtls[sp->mtl_first + j];
            if (dlist_mtl->mtl_item->id != 0) {
                continue;
            }
            mtl = ds->mtls[sp->mtl_first + j];
            if (ds->local_state != NULL && ds->scene_used_this_frame) {
                if (dlist_mtl->mtl_last != dlist_mtl->first) {
                    DisplayListUpdateRenderState(dlist_mtl, ds->local_state);
                    rolling_state = ds->local_state;
                } else if (rolling_state != ds->local_state) {
                    DisplayListUpdateRenderState(dlist_mtl, ds->local_state);
                    rolling_state = ds->local_state;
                }
            } else {
                rolling_state = NULL;
            }
            if (dlist_mtl->mtl_last != dlist_mtl->first) {
                *dlist_mtl->dyn_geom = *dlist_mtl->first;
                if (!ds->scene_used_this_frame) {
                    dlist_mtl->mtl_last->next = dlist_mtl->mtl_item->next;
                    dlist_mtl->mtl_last = dlist_mtl->first;
                } else {
                    if (dlist_mtl->scene_first[dlist_mtl->scene_buffer] != dlist_mtl->scene_next) {
                        dlist_mtl->mtl_last->next = dlist_mtl->scene_first[dlist_mtl->scene_buffer];
                        dlist_mtl->scene_next->type = 0x8d;
                        dlist_mtl->scene_next->id = 1;
                        dlist_mtl->scene_next->next = dlist_mtl->dyn_geom + 1;
                    }
                    dlist_mtl->mtl_last = dlist_mtl->first;
                }
            } else if (dlist_mtl->scene_first[dlist_mtl->scene_buffer] != dlist_mtl->scene_next) {
                dlist_mtl->dyn_geom->next = dlist_mtl->scene_first[dlist_mtl->scene_buffer];
                dlist_mtl->scene_next->type = 0x8d;
                dlist_mtl->scene_next->id = 1;
                dlist_mtl->scene_next->next = dlist_mtl->dyn_geom + 1;
            } else {
                dlist_mtl->dyn_geom->next = dlist_mtl->dyn_geom + 1;
            }
            RndrStateUpdate(&state, mtl, dlist_mtl->mtl_item);
            if (ds->mtl_layer_mask && (ds->mtl_layer_mask & mtl->attrib.mtl_layers)) {
                dlist_mtl->mtl_item->id = 1;
                ds->mtl_used[ds->buffer][dlist_mtl->mtl_id / 8] &= ~(1 << (dlist_mtl->mtl_id % 8));
            }
        }
    }
    for (j = 0; j < dlm->ndisplay_lists; j++) {
        if (dlm->dlists[j]->local_state != NULL) {
            RndrStateResetGlobalState(dlm->dlists[j]->local_state);
        }
    }
}

void NuDisplaySceneResetClipRanges(NUDISPLAYSCENE *ds) {
    int i;

    for (i = 0; i < ds->nclip_objects; i++) {
        if (ds->clip_range[i] != 0.0f) {
            ds->clip_range[i] = FLT_MAX;
        }
        ds->farclip[i] = FLT_MAX;
    }
}

/* Runs a display list: id 0 steps to the next item, 1 jumps, 3 calls the handler for
 * the item's type with its data, 4 ends. */
void NuDisplayListExecute(NUDISPLAYLISTITEM *item, NUDISPLAYLISTITEMFN *fntable) {
    int bContinue;
    NUDISPLAYLISTITEMFN pFunc;

    bContinue = 1;
    while (bContinue) {
        switch (item->id) {
            case 3:
                pFunc = fntable[item->type - 0x80];
                if (pFunc != NULL) {
                    pFunc(item->next);
                }
            case 0:
                item++;
                break;
            case 1:
                item = item->next;
                break;
            case 4:
                bContinue = 0;
                break;
        }
    }
}

/* The dynamic material scene: 64 material lists for geometry added at run time, then the
 * manager's material bookkeeping, its material buffer and the 2D list. */
void DisplayListCreateDynMtlList(VARIPTR *buff, VARIPTR buffend) {
    NUDISPLAYSCENE *dlist;
    NUDISPLAYLIST *rs;
    int nmaterials;
    int i;

    static char *name = "Dynamic Material Display Scene";
    NUDISPLAYLISTITEM *item;

    dlist = &global_dlist_manager.dyn_mtl_dlist;
    nmaterials = 64;
    NuDisplayListCreate(dlist, buff, buffend, nmaterials * items_per_mtl, nmaterials, 0, 0, 64, 0, 0);
    dlist->nsort_pris = 0;
    dlist->name = name;
    for (i = 0; i < nmaterials; i++) {
        dlist->dlist_mtls[i]->mtl_item = &dlist->items[i * items_per_mtl];
        dlist->dlist_mtls[i]->dyn_geom = &dlist->items[i * items_per_mtl + dyn_geom_pos];
        dlist->dlist_mtls[i]->dlist = dlist;
        dlist->dlist_mtls[i]->mtl_id = i;
    }
    buff->intaddr = (buff->intaddr + 15) & ~15;
    global_dlist_manager.nnew_materials = 0;
    global_dlist_manager.new_materials = (NUMTL **)buff->voidptr;
    buff->intaddr += 0x100;
    global_dlist_manager.ndel_materials = 0;
    global_dlist_manager.del_materials = (NUMTL **)buff->voidptr;
    buff->intaddr += 0x100;
    global_dlist_manager.material_used = buff->u8;
    buff->intaddr += 0x40;
    global_dlist_manager.mtl_buffers_used = buff->u8;
    buff->intaddr += 0x40;
    memset(global_dlist_manager.material_used, 0, 0x40);
    memset(global_dlist_manager.mtl_buffers_used, 0, 0x40);
    global_dlist_manager.mtlbuff.intaddr = (buff->intaddr + 15) & ~15;
    buff->intaddr = ((buff->intaddr + 15) & ~15) + 0x2000;
    global_dlist_manager.mtlbuffend = *buff;
    rs = &global_dlist_manager.dlist_2d;
    item = rs->first;
    item->next = NULL;
    item->type = 0x8d;
    item->id = 1;
    rs->mtl_last = rs->first;
    rs->state = (NURNDRSTATE *)((buff->intaddr + 3) & ~3);
    buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(NURNDRSTATE);
    RndrStateClear(rs->state);
    rs->mtl_last = rs->first;
    dlist->scene_supports_instancing = 0;
}

void NuDisplayListDrawRenderScene(int scene_id) {
    NUDISPLAYLISTMANAGER *dlm;
    int j;
    int nsort_pris;
    NUSORTPRI *sp;

    dlm = &global_dlist_manager;
    NuThreadCriticalSectionBegin(dlm->loading_critical_section);
    nsort_pris = dlm->render_scenes[scene_id]->nsort_pris;
    for (j = 0; j < nsort_pris; j++) {
        sp = dlm->render_scenes[scene_id]->sort_pris[j];
        NuDisplaySortHtmlHeading(sp);
        DisplayListExecutePS(sp->items);
    }
    NuThreadCriticalSectionEnd(dlm->loading_critical_section);
}

/* Draws the 2D list, which hangs in front of the scenes, and empties it. */
void NuDisplayListDraw2D(void) {
    NUDISPLAYLISTITEM *last;

    NuThreadCriticalSectionBegin(global_dlist_manager.loading_critical_section);
    last = global_dlist_manager.dlist_2d.mtl_last;
    if (last != global_dlist_manager.dlist_2d.first) {
        last->type = NUDLIST_TERMINATE;
        last->next = NULL;
        last->id = NUDLISTITEM_END;
        g_unk03388130 = *global_dlist_manager.dlist_2d.first;
        DisplayListExecutePS(&g_unk03388130);
        global_dlist_manager.dlist_2d.mtl_last = global_dlist_manager.dlist_2d.first;
    }
    RndrStateClear(global_dlist_manager.dlist_2d.state);
    global_dlist_manager.dlist_2d.mtl_last = global_dlist_manager.dlist_2d.first;
    NuThreadCriticalSectionEnd(global_dlist_manager.loading_critical_section);
}

/* Draws every render scene; a set capture_dlist dumps this frame's lists to dlist.htm. */
void NuDisplayListDrawAll(void) {
    int i;

    NuDisplayListCaptureBegin();
    if (global_dlist_manager.nrender_scenes == 0) {
        NuDisplayListAddRenderScene();
    }
    for (i = 0; i < global_dlist_manager.nrender_scenes; i++) {
        NuDisplayListDrawRenderScene(i);
    }
    NuDisplayListDraw2D();
    NuDisplayListHtmlEnd();
}

/* Finishes the frame's lists: links the dynamic materials, updates the clip and
 * material states of the scenes used this frame, and fixes up the material chains. */
void NuDisplayListSwapBuffersEndFrame(void) {
    int j;
    NUDISPLAYLISTMANAGER *dlm;
    NUDISPLAYSCENE *ds;

    dlm = &global_dlist_manager;

    _NuTimeBarSlotBegin(-1, 2, "DLIST_FIXUP");
    NuThreadCriticalSectionBegin(dlm->loading_critical_section);
    DisplayListLinkDynamicMtls();
    DisplayListSwapBuffersPS();
    DisplayListMaterialClipUpdate(&dlm->dyn_mtl_dlist);
    for (j = 0; j < dlm->ndisplay_lists; j++) {
        ds = dlm->dlists[j];
        if (ds->scene_used_this_frame) {
            DisplayListClipUpdate(ds);
        }
        if (ds->dynamic_used_this_frame || ds->scene_used_this_frame) {
            DisplayListMaterialClipUpdate(ds);
        }
    }
    DisplayListFixMaterials();
    NuThreadCriticalSectionEnd(dlm->loading_critical_section);
    _NuTimeBarSlotEnd(-1, 2);
}
