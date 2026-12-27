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
#include <string.h>

NUDISPLAYLISTMANAGER global_dlist_manager;

static int items_per_mtl = 8;

static int dyn_geom_pos = 6;

static int next_pos = 7;

int nudlist_debug_level = 2;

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

#include "nu2api/nucore/nutypes.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nugscn.h"
#define NUDLIST_TERMINATE 0x84
#define NUDLISTITEM_END 4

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

void fun_00603950(NUDISPLAYLISTITEM *item, int value, float scale, int flags);

void fun_005deca0(int handle, int value, float scale, int flags) {
    fun_00603950(&global_dlist_manager.fx_items[(handle - 1) * 2], value, scale, flags);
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
