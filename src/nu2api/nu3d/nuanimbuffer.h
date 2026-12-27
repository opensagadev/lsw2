#ifndef NUANIMBUFFER_H
#define NUANIMBUFFER_H

#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuhgobj.h"

/* A joint's evaluated channels. */
typedef struct nujoint_s {
    NUVEC t;
    NUVEC r;
    NUVEC s;
} NUJOINT;

/* Per-joint results of an animation evaluation, and each joint's curve set flags. */
typedef struct nuanimbuff_s {
    int njoints;
    int max_joints;
    NUJOINT *joints;
    char *CurveSetFlags;
} NUANIMBUFF;

typedef void (*NUANIMBUFFEVALUATECB)();

typedef void nuhgobjevalanimblendrootfn(NUMTX *m, void *rootdata, NUVEC *t1, NUVEC *t2, NUVEC *loc_off, float blend);

/* NuHGobjEval.c */
extern int ddmaxjoints;
void NuHGobjEvalX(NUHGOBJ *hgobj, NUMTX *xmtx, i16 *xid, i16 xcnt, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn, void *rootdata);
void NuHGobjEvalAnim2Root_3(NUHGOBJ *hgobj, ANI3_ANIMHEADER *animdata, float time, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array,
                            nuhgobjevalanimblendrootfn *rootfn, void *rootdata);
void NuHGobjEvalAnim2Root(NUHGOBJ *hgobj, NUANIMDATA2 *animdata, float time, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array,
                          nuhgobjevalanimblendrootfn *rootfn, void *rootdata);
void NuHGobjEvalAnim2X_3(NUHGOBJ *hgobj, NUMTX *xmtx, i16 *xid, i16 xcnt, ANI3_ANIMHEADER *animdata, float time, NUMTX *mtx_array,
                         nuhgobjevalanimblendrootfn *rootfn, void *rootdata);
void NuHGobjEvalAnim2X(NUHGOBJ *hgobj, NUMTX *xmtx, i16 *xid, i16 xcnt, NUANIMDATA2 *animdata, float time, NUMTX *mtx_array,
                       nuhgobjevalanimblendrootfn *rootfn, void *rootdata);
void NuHGobjEvalAnimBlend2(NUHGOBJ *hgobj, NUANIMDATA2 *animdata1, float time1, NUANIMDATA2 *animdata2, float time2, float blend,
                           int njanims, NUJOINTANIM *janim, NUMTX *mtx_array);
void NuHGobjEvalAnimBlend2Root(NUHGOBJ *hgobj, NUANIMDATA2 *animdata1, float time1, NUANIMDATA2 *animdata2, float time2, float blend,
                               int njanims, NUJOINTANIM *janim, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn, void *rootdata);
void NuHGobjEvalAnimBlend2Root_3(NUHGOBJ *hgobj, ANI3_ANIMHEADER *animdata1, float time1, ANI3_ANIMHEADER *animdata2, float time2,
                                 float blend, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn,
                                 void *rootdata);
void NuHGobjEvalAnimBlend(NUHGOBJ *hgobj, NUANIMDATA *animdata1, float time1, NUANIMDATA *animdata2, float time2, float blend, int njanims,
                          NUJOINTANIM *janim, NUMTX *mtx_array);
void FUN_0056aad0(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, ANI3_ANIMHEADER *animdata1, ANI3_ANIMHEADER *animdata2,
                  nuhgobjevalanimblendrootfn *rootfn, NUVEC *loc_off, void *rootdata, NUVEC *trans1, NUVEC *trans2, float blend);
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwa(int nlayers, i16 *layers, NUANIMDATA *vtxanim, float vtxtime);
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwaBlend(int nlayers, i16 *layers, NUANIMDATA *vtxanim1, float vtxtime1, NUANIMDATA *vtxanim2,
                                           float vtxtime2, float blend);
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwa2(int nlayers, i16 *layers, NUANIMDATA2 *vtxanim, float vtxtime);
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwaBlend2(int nlayers, i16 *layers, NUANIMDATA2 *vtxanim1, float vtxtime1, NUANIMDATA2 *vtxanim2,
                                            float vtxtime2, float blend);

void NuAnimBuffProceduralAnimation(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, int njanims, NUJOINTANIM *janim);
int findrange(NUHGOBJ *hgobj, int start);
void NuAnimBuffAccumulate_3(NUANIMBUFF *anim_buff2, ANI3_ANIMHEADER *animdata, float time, int clear, float blend, int start_joint,
                            NUHGOBJ *hgobj, NUVEC *trans1);
void NuAnimBuffEvaluateCallback(NUANIMBUFFEVALUATECB fn, void **data, int *joints);
float *NuAnimCurveExtractAllNodeCurves_3(ANI3_ANIMHEADER *animdata, int NodeNum, float current_frame, signed char *CurveFilter);
void NuAnimCurve2SetApplyToMatrix_3(ANI3_ANIMHEADER *animdata, int NodeNum, float current_frame, NUMTX *Mat);
void NuAnimBuffEvaluate_3(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, ANI3_ANIMHEADER *animdata, ANI3_ANIMHEADER *animdata2,
                          nuhgobjevalanimblendrootfn *rootfn, NUVEC *loc_off, void *rootdata);
void NuAnimBuffEvaluateX_3(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, ANI3_ANIMHEADER *animdata, ANI3_ANIMHEADER *animdata2,
                           nuhgobjevalanimblendrootfn *rootfn, NUVEC *loc_off, void *rootdata, NUMTX *xmtx, i16 *xid, i16 xcnt,
                           NUVEC *lptrans1, NUVEC *lptrans2, float blend);

int ANI_SimpleAni3PlayerV4Joint(ANI3_ANIMHEADER *AHdr, float Frame, NUANIMBUFF *AnimBuf, int NumJoints, int StartJoint);
int ANI_SimpleAni3PlayerV4Joint_Blend(ANI3_ANIMHEADER *AHdr, float Frame, NUANIMBUFF *AnimBuf, float ABlend, int NumJoints, int StartJoint,
                                      NUVEC *Trans1);

#endif
