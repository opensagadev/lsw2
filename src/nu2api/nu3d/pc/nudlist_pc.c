// from matohero src/nu2api/nu3d/pc/nudlist_pc.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nudlist.h"

#include "nu2api/nucore/nuthread.h"
#include "nu2api/nucore/numem.h"

#include <string.h>

VARIPTR *display_list_buffer;

VARIPTR display_list_buffer_end;

VARIPTR render_buffer;

VARIPTR render_buffer_end;

void Nu360DLMtlCallback(void *data);
void Nu360DLGeom2DCallback(void *data);
void Nu360DLGeomCallback(void *data);
void Nu360DLTransformCallback(void *data);
void Nu360DLCameraCallback(void *data);
void Nu360DLLightsCallback(void *data);
void Nu360DLSkinMtxCallback(void *data);
void Nu360DLKonstCallback(void *data);
void Nu360DLDebrisCallback(void *data);

NUDISPLAYLISTITEMFN DisplayListFnTable[40] = {
    Nu360DLMtlCallback,
    NULL,
    Nu360DLGeomCallback,
    Nu360DLTransformCallback,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    Nu360DLGeomCallback,
    Nu360DLTransformCallback,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    Nu360DLGeom2DCallback,
    Nu360DLLightsCallback,
    NULL,
    NULL,
    NULL,
    Nu360DLGeomCallback,
    Nu360DLSkinMtxCallback,
    Nu360DLCameraCallback,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    Nu360DLKonstCallback,
    NULL,
    Nu360DLDebrisCallback,
};

void Unk_0056d5e0(void) {
}

i32 Unk_0056d5f0(void) {
    return 0;
}

void Unk_0056d660(void) {
}

i32 Unk_0056d780(void) {
    return 0;
}

i32 Unk_0056d790(void) {
    return 0;
}

i32 Unk_0056d820(void) {
    return 0;
}

i32 Unk_0056d830(void) {
    return 0;
}

void Unk_0056d840(void) {
}

void Unk_0056d850(void) {
}

void Unk_0056d860(void) {
}

void Unk_0056d870(void) {
}

void Unk_0056d880(void) {
}

void Unk_0056d890(void) {
}

void Unk_0056d8a0(void) {
}

i32 Unk_0056d8b0(void) {
    return 0;
}

void NuDisplaySceneAddPS(NUDISPLAYSCENE *ds) {
    int i;
    NUDISPLAYLISTITEM *item;

    for (i = 0; i < ds->nitems; i++) {
        item = &ds->items[i];
        if (item->type == 0x82) {
            item->type = 0x82;
        }
    }
}

void DisplayListExecutePS(NUDISPLAYLISTITEM *item) {
    NuDisplayListExecute(item, DisplayListFnTable);
}

void NuDisplayListInit(VARIPTR *buff, VARIPTR buffend) {
    global_dlist_manager.dlist_2d.first = &global_dlist_manager.dlist_2d_first;
    DisplayListCreateDynMtlList(buff, buffend);
    FUN_0056d470();
    global_dlist_manager.loading_critical_section = NuThreadCreateCriticalSection();
}

void NuDisplayListAddClut(NUDISPLAYLISTITEM *item, int tid) {
    NuDisplayListSetItem(item, 0x87, 0, NULL);
}

void NuDisplayListAddTexture(NUDISPLAYLISTITEM *item, int tid) {
    NuDisplayListSetItem(item, 0x87, 0, NULL);
}

void NuDisplayListAddMaterialState(NUDISPLAYLISTITEM *item, NUMTL *mtl) {
    NuDisplayListSetItem(item, 0x80, 3, mtl);
}

void NuDisplayListAddMicrocode(NUDISPLAYLISTITEM *item, NUMTL *mtl) {
    NuDisplayListSetItem(item, 0x87, 0, NULL);
}

void NuDisplayListAddLightState(NUDISPLAYLISTITEM *item, NUMTL *mtl) {
    NuDisplayListSetItem(item, 0x87, 0, NULL);
}

/* Appends a call item and a jump back to the dynamic geometry to a material's list.
 * Without a call address the data follows in the buffer, which is returned. */
VARIPTR *NuDisplayListLinkItem(NUDISPLAYLIST *dl, unsigned char type, void *call_addr) {
    VARIPTR *buff;

    buff = FUN_0056d490();
    dl->mtl_last->next = buff->item;
    buff->item->type = type;
    buff->item->id = 3;
    if (call_addr != NULL) {
        buff->item->next = call_addr;
    } else {
        buff->item->next = buff->item + 2;
    }
    buff->item[1].type = 0x8d;
    buff->item[1].id = 1;
    buff->item[1].next = dl->dyn_geom + 1;
    dl->mtl_last = buff->item + 1;
    buff->intaddr = buff->intaddr + 0x20;
    return call_addr != NULL ? NULL : buff;
}

/* Appends room for n items to a material's list, then a jump back to the dynamic
 * geometry. */
VARIPTR *NuDisplayListLinkItems(NUDISPLAYLIST *dlist, int n) {
    VARIPTR *buff;

    buff = FUN_0056d490();
    dlist->mtl_last->next = buff->item;
    dlist->add_item = buff->item;
    buff->item += n;
    buff->item->type = 0x8d;
    buff->item->id = 1;
    buff->item->next = dlist->dyn_geom + 1;
    dlist->mtl_last = buff->item;
    buff->intaddr += 0x10;
    return buff;
}

void *DisplayListCreateRigidSkinTransformPS(VARIPTR *buff, NUMTX *mtx) {
    NUMTX *rv;

    buff->intaddr = (buff->intaddr + 3) & ~3;
    rv = buff->mtx44;
    *rv = *mtx;
    buff->intaddr += sizeof(NUMTX);
    return rv;
}

/* Copies the matrices a skinned geometry uses (its index list at +8, ended by 0xff, at
 * most 8) after a count, and returns where they start. The bytes are read as
 * skingeom[mtxix + 8]: MSVC turns that into a pointer and recomputes the index from it,
 * as the original does (a pointer local for the list compiled differently). */
void *DisplayListCreateSkinTransformPS(VARIPTR *buff, NUMTX *mtx, DEFORMERWEIGHTSARRAY *blend, void *skingeom, void **geom,
                                       void *return_item) {
    VARIPTR skhdr;
    int mtxix;
    VARIPTR start;

    start = *buff;
    *geom = skingeom;
    skhdr = *buff;
    buff->intaddr += 4;
    *skhdr.s32 = 0;
    for (mtxix = 0; ((unsigned char *)skingeom)[mtxix + 8] != 0xff && mtxix < 8; mtxix++) {
        *buff->mtx44 = mtx[((unsigned char *)skingeom)[mtxix + 8]];
        buff->intaddr += sizeof(NUMTX);
        (*skhdr.s32)++;
    }
    return start.voidptr;
}

void NuDisplaySceneDestroyPS(NUDISPLAYSCENE *ds) {
}

int NuPlatformUsesDisplayListsPS(void) {
    return 0;
}

void NuDisplaySceneClonePS(NUDISPLAYSCENE *ds, NUDISPLAYSCENE *clone, VARIPTR *buff) {
    int *word;

    clone->ps = NULL;
    if (ds->ps != NULL) {
        word = (int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(*word);
        *word = *(int *)ds->ps;
        clone->ps = word;
    }
}

void DisplayListUpdateSpecialTransformPS(NUHSPECIAL *special, NUMTX *mtx) {
    NuError("Not yet implemented.");
}

void Nu360DLMtlCallback(void *data) {
}

void Nu360DLGeom2DCallback(void *data) {
}

void Nu360DLGeomCallback(void *data) {
}

void Nu360DLTransformCallback(void *data) {
}

void Nu360DLCameraCallback(void *data) {
}

void Nu360DLLightsCallback(void *data) {
}

void Nu360DLSkinMtxCallback(void *data) {
}

void Nu360DLKonstCallback(void *data) {
}

void Nu360DLDebrisCallback(void *data) {
}
