#ifndef NUSPECIAL_H
#define NUSPECIAL_H

#include "nu2api/nu3d/numtl.h"

struct nuvertexstates {
    unsigned char ngroups;
    unsigned char qwc;
    unsigned char nstates;
    char *states;
};

typedef struct nuvertexstates NUVERTEXSTATES;

#ifdef __cplusplus
extern "C" {
#endif

    extern int nuspecial_draw_state;
    extern int nuspecial_const_alpha_enabled;
    extern float nuspecial_const_alpha;
    extern int nuspecial_const_tint_enabled;
    extern NUCOLOUR3 nuspecial_const_tint;
    extern int nuspecial_clip_state;

    int NuSpecialFind(NUGSCN *scene, NUHSPECIAL *special, char *name, int ErrMsg);
    int NuSpecialFindMultiWC(NUGSCN *scene, NUHSPECIAL *special, char (*WCName)[20], char *name, int maxcnt, int ErrMsg);
    int NuSpecialFindMulti(NUGSCN *scene, NUHSPECIAL *special, char *name, int maxcnt, int ErrMsg);
    int NuSpecialTestAnim(NUHSPECIAL *sph);
    NUVEC *NuSpecialGetPos(NUHSPECIAL *sph);
    NUVEC *NuSpecialGetDrawPos(NUHSPECIAL *sph);
    void NuSpecialUpdate(NUHSPECIAL *special);
    NUMTX *NuSpecialGetMtx(NUHSPECIAL *sph);
    void NuSpecialSetMtx(NUHSPECIAL *sph, NUMTX *mtx);
    char *NuSpecialGetName(NUHSPECIAL *sph);
    void NuSpecialVertexStates(NUVERTEXSTATES *states);
    void NuSpecialVertexOffsets(int noffsets, float *offsets);
    int NuSpecialDrawAt(NUHSPECIAL *special, NUMTX *transform);
    void NuSpecialBurstDrawAt(NUHSPECIAL *special, int ntransform, NUMTX *transform, int clipped);
    int NuSpecialDrawSmoothSkin(NUHSPECIAL *special, NUMTX *skin_mtx, NUMTX *clip_mtx);
    int NuSpecialDrawSmoothSkinDwa(NUHSPECIAL *special, NUMTX *skin_mtx, NUMTX *clip_mtx, DEFORMERWEIGHTSARRAY *dwa);
    int NuSpecialDrawWith(NUHSPECIAL *special, NUMTX *mtx);
    int NuSpecialExistsFn(NUHSPECIAL *special);
    void NuSpecialMtlMap(int nmtls, NUMTL **mtls);
    void NuSpecialForceMtl(NUMTL *mtl);
    void NuSpecialMtl(NUMTL *mtl);
    void NuSpecialConstAlpha(int enabled, float alpha);
    void NuSpecialConstTint(int enabled, NUCOLOUR3 *tint);
    void NuSpecialSetVisibility(NUHSPECIAL *spec, int visibility);
    void NuSpecialSetCollision(NUHSPECIAL *spec, int collision);
    int NuSpecialGetCollision(NUHSPECIAL *spec);
    int NuSpecialGetVisibilityFn(NUHSPECIAL *spec);
    void NuSpecialSetNoVisiTest(NUHSPECIAL *spec, int novisitest);
    int NuSpecialGetNoVisiTestFn(NUHSPECIAL *spec);
    void NuSpecialSetOnScreen(NUHSPECIAL *spec, int onscreen);
    int NuSpecialGetOnScreenFn(NUHSPECIAL *spec);
    void NuSpecialSetRenderPlane(NUHSPECIAL *special, int newplane);
    int NuSpecialGetNumSpecials(NUGSCN *gscene);
    int NuSpecialGetFirst(NUGSCN *gscene, NUHSPECIAL *special, int ErrMsg);
    void NuSpecialGetNext(NUHSPECIAL *special);
    void NuSpecialSetAlphaTest(NUHSPECIAL *special, int date, int datm);
    int NuSpecialGetInstanceix(NUHSPECIAL *special);
    int NuSpecialNumMtls(NUHSPECIAL *special);
    NUMTL *NuSpecialGetMtl(NUHSPECIAL *special, int i);
    void NuSpecialGetBounds(NUHSPECIAL *special, NUVEC *min, NUVEC *max);
    void NuSpecialSetBounds(NUHSPECIAL *special, NUVEC *min, NUVEC *max);
    void NuSpecialGetRadius(NUHSPECIAL *special, NUVEC *cntr, float *radius);
    float NuSpecialGetOriginRadius(NUHSPECIAL *special);
    NUMTX *NuSpecialGetDrawMtx(NUHSPECIAL *special);
    void NuSpecialSetDrawMtx(NUHSPECIAL *special, NUMTX *mtx);
    void NuSpecialSetDrawPos(NUHSPECIAL *special, NUVEC *pos);
    NUMTX *NuSpecialGetInstanceMtx(NUHSPECIAL *special);
    void NuSpecialSetInstanceMtx(NUHSPECIAL *special, NUMTX *mtx);
    int NuSpecialClipTestExtents(NUHSPECIAL *special, NUMTX *wm);
    NUINSTANIM *NuSpecialGetInstAnim(NUHSPECIAL *special);
    int NuSpecialCompare(NUHSPECIAL *special1, NUHSPECIAL *special2);
    void NuSpecialClear(NUHSPECIAL *special);
    NUVERTEXSTATES *NuVertexStatesCreate(VARIPTR *buff, int ngroups);
    void NuVertexStatesSetGroupState(NUVERTEXSTATES *states, int group, char state);
    int NuSpecialSetClipping(int enabled, int outcode);

#ifdef __cplusplus
}
#endif

#endif
