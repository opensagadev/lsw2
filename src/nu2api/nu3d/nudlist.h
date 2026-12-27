#ifndef NUDLIST_H
#define NUDLIST_H

#include "nu2api/nucore/nufile.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nurndr.h"

/* Display lists: the scenes' material lists, sorted by priority and drawn each frame. */

/* The sort priorities drawn together; the pointers follow the count. */
typedef struct nudisplaylistrenderscene_s {
    int nsort_pris;
    NUSORTPRI *sort_pris[1];
} NUDISPLAYLISTRENDERSCENE;

/* A scene's material animations, linked into the display lists' global list. */
typedef struct numtlanimset_s {
    int unknown_00[3];
    struct numtlanimset_s *next;
} NUMTLANIMSET;

typedef struct nudisplaylistmanager_s {
    int ndisplay_lists;
    NUDISPLAYSCENE *dlists[256];
    NUDISPLAYSCENE dyn_mtl_dlist;
    int nnew_materials;
    NUMTL **new_materials;
    int ndel_materials;
    NUMTL **del_materials;
    unsigned char *material_used;
    NUMTL *temp_mtl;
    VARIPTR mtlbuff;
    VARIPTR mtlbuffend;
    unsigned char *mtl_buffers_used;
    NUDISPLAYLIST dlist_2d;
    NUDISPLAYLISTITEM dlist_2d_first;
    NUDISPLAYLIST *current_dlist;
    int nsort_pris;
    NUSORTPRI *sort_list;
    NUDISPLAYLISTRENDERSCENE *render_scenes[8];
    int nrender_scenes;
    int maxfx;
    char *fx_used;
    NUSORTPRI *fx_sort_pris;
    NUDISPLAYLISTITEM *fx_items;
    int loading_critical_section;
    NUMTLANIMSET *mtlanim_list;
} NUDISPLAYLISTMANAGER;

extern NUDISPLAYLISTMANAGER global_dlist_manager;
extern int nudlist_debug_level;
extern int do_capture;
extern NUFILE capture_fh;
extern VARIPTR *display_list_buffer;
extern VARIPTR display_list_buffer_end;
extern VARIPTR render_buffer;
extern VARIPTR render_buffer_end;
void RenderBufferSwap(void);

void NuDisplayListCreate(NUDISPLAYSCENE *dlist, VARIPTR *buff, VARIPTR buffend, int nitems, int nmtls, int nclip_objects, int nbounds,
                         int nsort_pris, int nspecials, int alloc_mtls);
void NuDisplaySceneAdd(NUDISPLAYSCENE *ds);
void NuDisplayListSwapBuffersBeginFrame(void);
void NuDisplayListExecute(NUDISPLAYLISTITEM *item, NUDISPLAYLISTITEMFN *fntable);
void DisplayListPrintItem(NUDISPLAYLISTITEM *item, int id, int nfilter, int *filter, NUFILE fh);
void NuDisplayListDrawRenderScene(int scene_id);
void NuDisplayListDrawAll(void);
NUDISPLAYLISTITEM *NuDisplayListCreateMtlDlist(NUDISPLAYLISTITEM *item, NUMTL *mtl, VARIPTR *buff, VARIPTR buffend);
void NuDisplayListSwapBuffersEndFrame(void);

int NuDisplayListAddRenderScene(void);

void DisplayListFindFirstMtls(NUDISPLAYSCENE *ds);
void DisplayListCreateDynMtlList(VARIPTR *buff, VARIPTR buffend);

/* nutimebar.c */
void _NuTimeBarSlotBegin(int tbh, int slotix, char *txt);
int _NuTimeBarSlotEnd(int tbh, int slotix);

void NuDisplayListDestroyMtl(NUMTL *mtl);
void NuDisplayListCreateMtl(NUMTL *mtl);

void NuDisplaySceneAddPS(NUDISPLAYSCENE *ds);
void NuDisplaySceneDestroyPS(NUDISPLAYSCENE *ds);
void NuDisplaySceneClonePS(NUDISPLAYSCENE *ds, NUDISPLAYSCENE *clone, VARIPTR *buff);
void DisplayListCreatePS(NUDISPLAYSCENE *ds, VARIPTR *buff, VARIPTR buffend);
void FUN_0056d860(NUDISPLAYLISTITEM *item, int value);
void FUN_0056d870(NUDISPLAYLISTITEM *item);
void fun_00603950(NUDISPLAYLISTITEM *item, int value, float scale, int flags);
void DisplayListExecutePS(NUDISPLAYLISTITEM *item);
void NuDisplayListInit(VARIPTR *buff, VARIPTR buffend);
void NuDisplayListAddClut(NUDISPLAYLISTITEM *item, int tid);
void NuDisplayListAddMaterialState(NUDISPLAYLISTITEM *item, NUMTL *mtl);
VARIPTR *NuDisplayListLinkItem(NUDISPLAYLIST *dl, unsigned char type, void *call_addr);
VARIPTR *NuDisplayListLinkItems(NUDISPLAYLIST *dlist, int n);
void *DisplayListCreateRigidSkinTransformPS(VARIPTR *buff, NUMTX *mtx);
void *DisplayListCreateSkinTransformPS(VARIPTR *buff, NUMTX *mtx, DEFORMERWEIGHTSARRAY *blend, void *skingeom, void **geom,
                                       void *return_item);

void NuDisplayListAddTexture(NUDISPLAYLISTITEM *item, int tid);
void NuDisplayListAddMicrocode(NUDISPLAYLISTITEM *item, NUMTL *mtl);
void NuDisplayListAddLightState(NUDISPLAYLISTITEM *item, NUMTL *mtl);

void DisplayListUpdateRenderState(NUDISPLAYLIST *dlist, NUGLOBALRNDRSTATE *local_state);

/* On PC the same code as the rigid-skin one, called with more arguments. */
#define DLIST_CREATE_GEOM_TRANSFORM_PS ((void *(*)(VARIPTR *, NUMTX *, NUMTL *, void *, void *))DisplayListCreateRigidSkinTransformPS)
void NuDisplaySceneRndr(NUDISPLAYSCENE *scene);

#endif
