// from matohero src/nu2api/nu3d/NuHGobjEval.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nuanimbuffer.h"

#include "nu2api/nu3d/nuanim.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

#include <string.h>

int ddmaxjoints;

void Unk_005678b0(void) {
}

static __inline void FUN_005678c0(NUVEC *v) {
    v->x = v->y = v->z = 0.0f;
}

/* Builds each joint's world matrix from its rest pose T, with the procedural offsets in
 * janim applied. */
void NuHGobjEval(NUHGOBJ *hgobj, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array) {
    NUJOINTANIM *janim_array[256];
    unsigned char i;
    if (njanims != 0) {
        memset(janim_array, 0, hgobj->num_joints * sizeof(janim_array[0]));
        for (i = 0; i < njanims; i++) {
            if (janim[i].joint_id < hgobj->num_joint_ixs) {
                unsigned char joint = hgobj->joint_ixs[janim[i].joint_id];
                if (joint != 0xff) {
                    janim_array[joint] = &janim[i];
                }
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        NUMTX *WT = mtx_array + i;
        NUMTX *T;
        NUMTX LOCAL_T;
        NUMTX offset_mtx;
        NUJOINTANIM *offset = njanims != 0 ? janim_array[i] : NULL;
        if (offset != NULL) {
            NUANGVEC rf;
            float ang;
            T = hgobj->T + i;
            ang = offset->rx * 10430.378f;
            LOCAL_T = *T;
            T = &LOCAL_T;
            rf.x = (int)ang;
            ang = offset->ry * 10430.378f;
            rf.y = (int)ang;
            ang = offset->rz * 10430.378f;
            rf.z = (int)ang;
            NuMtxSetRotateXYZVU0(&offset_mtx, &rf);
            NuMtxTranslate(&offset_mtx, (NUVEC *)&offset->tx);
            NuMtxMulVU0(T, &offset_mtx, T);
        } else {
            T = &hgobj->T[i];
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            *WT = *T;
        } else {
            NuMtxMulVU0(WT, T, &mtx_array[hgobj->joints[i].parent_ix]);
        }
    }
}

/* As NuHGobjEval, with the matrices in xmtx applied to the joints listed in xid, and
 * the root callback called for the root joint. */
void NuHGobjEvalX(NUHGOBJ *hgobj, NUMTX *xmtx, short *xid, short xcnt, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn,
                  void *rootdata) {
    unsigned char i;
    NUMTX *WT;
    NUMTX *T;
    NUMTX *xmtx_array[256];
    NUMTX temp;
    NUMTX LOCAL_T;

    if (xcnt) {
        memset(xmtx_array, 0, hgobj->num_joints * sizeof(NUMTX *));
        for (i = 0; i < xcnt; i++) {
            if (xid[i] < hgobj->num_joint_ixs && hgobj->joint_ixs[xid[i]] != 0xff) {
                xmtx_array[hgobj->joint_ixs[xid[i]]] = xmtx + i;
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = mtx_array + i;
        if (xmtx != NULL && xmtx_array[i] != NULL && xcnt != 0) {
            T = hgobj->T + i;
            LOCAL_T = *T;
            T = &LOCAL_T;
            NuMtxMulVU0(T, xmtx_array[i], T);
        } else {
            T = hgobj->T + i;
        }
        if (i == 0 && rootfn != NULL) {
            temp = *T;
            T = &temp;
            rootfn(T, rootdata, NULL, NULL, NULL, 0.0f);
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            *WT = *T;
        } else {
            NuMtxMulVU0(WT, T, mtx_array + hgobj->joints[i].parent_ix);
        }
    }
}

/* The 'ANI4'/'ANI5' case of NuHGobjEvalAnim2Root, through the animation buffer. */

void Unk_00567bf0(void) {
    NuError("Function 'NuHGobjEvalAnim' No Longer supported!");
}

void NuHGobjEvalAnim2Root_3(NUHGOBJ *hgobj, ANI3_ANIMHEADER *animdata, float time, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array,
                            nuhgobjevalanimblendrootfn *rootfn, void *rootdata) {
    NUVEC loc_off;

    FUN_005678c0(&loc_off);
    NuAnimBuffAccumulate_3(NULL, animdata, time, 1, 0.0f, 0, hgobj, NULL);
    if (njanims) {
        NuAnimBuffProceduralAnimation(NULL, hgobj, njanims, janim);
    }
    NuAnimBuffEvaluate_3(NULL, hgobj, mtx_array, animdata, NULL, rootfn, &loc_off, rootdata);
}

/* Evaluates version 2 animation data at time into the joint matrices, with the
 * procedural offsets in janim; the root callback gets the root's matrix, its translation
 * and locator offset. */
void NuHGobjEvalAnim2Root(NUHGOBJ *hgobj, NUANIMDATA2 *animdata, float time, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array,
                          nuhgobjevalanimblendrootfn *rootfn, void *rootdata) {
    NUJOINTANIM *janim_array[256];
    unsigned char i;
    NUMTX *WT;
    NUMTX LOCAL_T;
    NUVEC loc_off;
    NUVEC trans1;
    NUANIMTIME atime;
    NUJOINTANIM *offset;
    NUVEC scale_array[256];
    NUANIMCURVE2 *curves;
    char *curveflags;
    int curvesetflags;

    if (*(int *)&animdata->_endframe >= 'ANI4' && *(int *)&animdata->_endframe <= 'ANI5') {
        NuHGobjEvalAnim2Root_3(hgobj, (ANI3_ANIMHEADER *)animdata, time, njanims, janim, mtx_array, rootfn, rootdata);
        return;
    }
    if (hgobj->num_joints > ddmaxjoints) {
        ddmaxjoints = hgobj->num_joints;
    }
    scale_array[255].x = 1.0f;
    scale_array[255].y = 1.0f;
    scale_array[255].z = 1.0f;
    NuAnimData2CalcTime(animdata, time, &atime);
    if (njanims) {
        memset(janim_array, 0, hgobj->num_joints * sizeof(NUJOINTANIM *));
        for (i = 0; i < njanims; i++) {
            if (janim[i].joint_id < hgobj->num_joint_ixs && hgobj->joint_ixs[janim[i].joint_id] != 0xff) {
                janim_array[hgobj->joint_ixs[janim[i].joint_id]] = &janim[i];
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = mtx_array + i;
        if (i >= animdata->_nnodes) {
            *WT = numtx_identity;
            continue;
        }
        offset = njanims ? janim_array[i] : NULL;
        curves = &animdata->curves[i * animdata->ncurves];
        curveflags = &animdata->curveflags[animdata->ncurves * i];
        curvesetflags = animdata->curvesetflags[i];
        if (i == 0) {
            NuAnimCurve2SetApplyToJointTransLoc(curves, curveflags, curvesetflags, &atime, hgobj->joints + i, scale_array + i,
                                                scale_array + hgobj->joints[i].parent_ix, &LOCAL_T, offset, &trans1, &loc_off);
        } else {
            NuAnimCurve2SetApplyToJoint(curves, curveflags, curvesetflags, &atime, hgobj->joints + i, scale_array + i,
                                        scale_array + hgobj->joints[i].parent_ix, &LOCAL_T, offset);
        }
        if (i == 0 && rootfn != NULL) {
            rootfn(&LOCAL_T, rootdata, &trans1, NULL, &loc_off, 0.0f);
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            if (curvesetflags & 0x40) {
                scale_array[i].x = 1.0f;
                scale_array[i].y = 1.0f;
                scale_array[i].z = 1.0f;
            }
            *WT = LOCAL_T;
        } else {
            NuMtxMulVU0(WT, &LOCAL_T, mtx_array + hgobj->joints[i].parent_ix);
        }
    }
}

/* The 'ANI4'/'ANI5' case of NuHGobjEvalAnim2X, through the animation buffer. */
void NuHGobjEvalAnim2X_3(NUHGOBJ *hgobj, NUMTX *xmtx, short *xid, short xcnt, ANI3_ANIMHEADER *animdata, float time, NUMTX *mtx_array,
                         nuhgobjevalanimblendrootfn *rootfn, void *rootdata) {
    NUVEC trans1;

    NuAnimBuffAccumulate_3(NULL, animdata, time, 1, 0.0f, 0, hgobj, &trans1);
    NuAnimBuffEvaluateX_3(NULL, hgobj, mtx_array, animdata, NULL, rootfn, NULL, rootdata, xmtx, xid, xcnt, &trans1, NULL, 0.0f);
}

/* As NuHGobjEvalAnim2Root, with the matrices in xmtx applied to the joints listed in
 * xid (and no procedural offsets). */
void NuHGobjEvalAnim2X(NUHGOBJ *hgobj, NUMTX *xmtx, short *xid, short xcnt, NUANIMDATA2 *animdata, float time, NUMTX *mtx_array,
                       nuhgobjevalanimblendrootfn *rootfn, void *rootdata) {
    unsigned char i;
    NUMTX *WT;
    NUMTX LOCAL_T;
    NUANIMTIME atime;
    NUMTX *xmtx_array[256];
    NUVEC scale_array[256];
    NUANIMCURVE2 *curves;
    char *curveflags;
    int curvesetflags;

    if (*(int *)&animdata->_endframe >= 'ANI4' && *(int *)&animdata->_endframe <= 'ANI5') {
        NuHGobjEvalAnim2X_3(hgobj, xmtx, xid, xcnt, (ANI3_ANIMHEADER *)animdata, time, mtx_array, rootfn, rootdata);
        return;
    }
    if (hgobj->num_joints > ddmaxjoints) {
        ddmaxjoints = hgobj->num_joints;
    }
    scale_array[255].x = 1.0f;
    scale_array[255].y = 1.0f;
    scale_array[255].z = 1.0f;
    NuAnimData2CalcTime(animdata, time, &atime);
    if (xcnt) {
        memset(xmtx_array, 0, hgobj->num_joints * sizeof(NUMTX *));
        for (i = 0; i < xcnt; i++) {
            if (xid[i] < hgobj->num_joint_ixs && hgobj->joint_ixs[xid[i]] != 0xff) {
                xmtx_array[hgobj->joint_ixs[xid[i]]] = xmtx + i;
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = mtx_array + i;
        if (i >= animdata->_nnodes) {
            *WT = numtx_identity;
            continue;
        }
        curves = animdata->curves + animdata->ncurves * i;
        curveflags = animdata->curveflags + animdata->ncurves * i;
        curvesetflags = animdata->curvesetflags[i];
        NuAnimCurve2SetApplyToJoint(curves, curveflags, curvesetflags, &atime, hgobj->joints + i, scale_array + i,
                                    scale_array + hgobj->joints[i].parent_ix, &LOCAL_T, NULL);
        if (i == 0 && rootfn != NULL) {
            rootfn(&LOCAL_T, rootdata, NULL, NULL, NULL, 0.0f);
        }
        if (xmtx != NULL && xmtx_array[i] != NULL && xcnt != 0) {
            NuMtxMulVU0(&LOCAL_T, xmtx_array[i], &LOCAL_T);
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            if (curvesetflags & 0x40) {
                scale_array[i].x = 1.0f;
                scale_array[i].y = 1.0f;
                scale_array[i].z = 1.0f;
            }
            *WT = LOCAL_T;
        } else {
            NuMtxMulVU0(WT, &LOCAL_T, mtx_array + hgobj->joints[i].parent_ix);
        }
    }
}

DEFORMERWEIGHTSARRAY **NuHGobjEvalDwa(int nlayers, short *layers, NUANIMDATA *vtxanim, float vtxtime) {
    DEFORMERWEIGHTSARRAY **array_dwa;
    DEFORMERWEIGHTSARRAY *dwa;
    NUANIMTIME atimeblendanim;
    NUANIMCURVESET *set;
    int i;
    int j;
    int blend_cnt;
    int layer;

    array_dwa = NULL;
    if (vtxanim != NULL && nlayers != 0) {
        NuAnimDataCalcTime(vtxanim, vtxtime, &atimeblendanim);
        if (layers == NULL) {
            nlayers = 1;
        }
        array_dwa = NuRndrCreateBlendShapeDWAPointers(nlayers);
        memset(array_dwa, 0, (nlayers * sizeof(DEFORMERWEIGHTSARRAY *) + 15) >> 4);
        if (array_dwa != NULL) {
            for (i = 0; i < nlayers; i++) {
                if (layers != NULL) {
                    layer = layers[i];
                    if (layer < 0) {
                        continue;
                    }
                    if (layer >= vtxanim->chunks[atimeblendanim.chunk]->numnodes) {
                        array_dwa[i] = NuRndrCreateBlendShapeDeformerWeightsArray(0);
                        continue;
                    }
                } else {
                    layer = 0;
                }
                if (vtxanim->chunks[atimeblendanim.chunk]->animcurvesets[layer] != NULL) {
                    blend_cnt = vtxanim->chunks[atimeblendanim.chunk]->animcurvesets[layer]->ncurves;
                } else {
                    array_dwa[i] = NuRndrCreateBlendShapeDeformerWeightsArray(0);
                    continue;
                }
                dwa = NuRndrCreateBlendShapeDeformerWeightsArray(blend_cnt);
                array_dwa[i] = dwa;
                if (dwa != NULL) {
                    for (j = 0; j < blend_cnt; j++) {
                        set = vtxanim->chunks[atimeblendanim.chunk]->animcurvesets[layer];
                        if (set->set[j] != NULL) {
                            dwa->blend_factors[j] = NuAnimCurveCalcVal2(set->set[j], &atimeblendanim);
                        } else {
                            dwa->blend_factors[j] = set->constants[j];
                        }
                    }
                }
            }
        }
    }
    return array_dwa;
}

/* Blend weights per layer from a version 2 animation's curves at vtxtime: one array per
 * layer, a layer's curve values (or constants) as its blend factors. Returns NULL when
 * there is no animation. */
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwa2(int nlayers, short *layers, NUANIMDATA2 *vtxanim, float vtxtime) {
    DEFORMERWEIGHTSARRAY **array_dwa;
    DEFORMERWEIGHTSARRAY *dwa;
    NUANIMTIME atimeblendanim;
    int i;
    int j;
    float val;
    int blend_cnt;
    int layer;
    int size;
    NUANIMCURVE2 *curves;
    char *curveflags;

    array_dwa = NULL;
    if (vtxanim != NULL && nlayers != 0) {
        NuAnimData2CalcTime(vtxanim, vtxtime, &atimeblendanim);
        if (layers == NULL) {
            nlayers = 1;
        }
        array_dwa = NuRndrCreateBlendShapeDWAPointers(nlayers);
        size = (nlayers * sizeof(DEFORMERWEIGHTSARRAY *) + 15) >> 4;
        memset(array_dwa, 0, size);
        if (array_dwa != NULL) {
            for (i = 0; i < nlayers; i++) {
                if (layers != NULL) {
                    layer = layers[i];
                    if (layer < 0) {
                        continue;
                    }
                    if (layer >= NuAnimNumNodes(vtxanim)) {
                        array_dwa[i] = NuRndrCreateBlendShapeDeformerWeightsArray(0);
                        continue;
                    }
                } else {
                    layer = 0;
                }
                blend_cnt = vtxanim->ncurves;
                dwa = NuRndrCreateBlendShapeDeformerWeightsArray(blend_cnt);
                array_dwa[i] = dwa;
                curves = vtxanim->curves + vtxanim->ncurves * layer;
                curveflags = vtxanim->curveflags + vtxanim->ncurves * layer;
                if (dwa != NULL) {
                    for (j = 0; j < blend_cnt; j++) {
                        if (curveflags[j] == 0) {
                            val = curves[j].data.constant;
                        } else {
                            val = NuAnimCurve2CalcValEx(&curves[j], &atimeblendanim, curveflags[j]);
                        }
                        dwa->blend_factors[j] = val;
                    }
                }
            }
        }
    }
    return array_dwa;
}

DEFORMERWEIGHTSARRAY **NuHGobjEvalDwaBlend(int nlayers, short *layers, NUANIMDATA *vtxanim1, float vtxtime1, NUANIMDATA *vtxanim2,
                                           float vtxtime2, float blend) {
    DEFORMERWEIGHTSARRAY **array_dwa;
    DEFORMERWEIGHTSARRAY *dwa;
    NUANIMTIME atimeblendanim1;
    NUANIMTIME atimeblendanim2;
    NUANIMCURVESET *set;
    int i;
    int j;
    int blend_cnt;
    float val1;
    float val2;
    int ncurves1;
    int ncurves2;
    int layer;

    array_dwa = NULL;
    if ((vtxanim1 != NULL || vtxanim2 != NULL) && nlayers != 0) {
        if (vtxanim1 != NULL) {
            NuAnimDataCalcTime(vtxanim1, vtxtime1, &atimeblendanim1);
        }
        if (vtxanim2 != NULL) {
            NuAnimDataCalcTime(vtxanim2, vtxtime2, &atimeblendanim2);
        }
        if (layers == NULL) {
            nlayers = 1;
        }
        array_dwa = NuRndrCreateBlendShapeDWAPointers(nlayers);
        memset(array_dwa, 0, (nlayers * sizeof(DEFORMERWEIGHTSARRAY *) + 15) >> 4);
        if (array_dwa != NULL) {
            for (i = 0; i < nlayers; i++) {
                if (layers != NULL) {
                    layer = layers[i];
                    if (layer < 0) {
                        continue;
                    }
                } else {
                    layer = 0;
                }
                if (vtxanim1 != NULL && layer < vtxanim1->chunks[atimeblendanim1.chunk]->numnodes &&
                    vtxanim1->chunks[atimeblendanim1.chunk]->animcurvesets[layer] != NULL) {
                    ncurves1 = vtxanim1->chunks[atimeblendanim1.chunk]->animcurvesets[layer]->ncurves;
                } else {
                    ncurves1 = 0;
                }
                if (vtxanim2 != NULL && layer < vtxanim2->chunks[atimeblendanim2.chunk]->numnodes &&
                    vtxanim2->chunks[atimeblendanim2.chunk]->animcurvesets[layer] != NULL) {
                    ncurves2 = vtxanim2->chunks[atimeblendanim2.chunk]->animcurvesets[layer]->ncurves;
                } else {
                    ncurves2 = 0;
                }
                blend_cnt = ncurves1 > ncurves2 ? ncurves1 : ncurves2;
                dwa = NuRndrCreateBlendShapeDeformerWeightsArray(blend_cnt);
                array_dwa[i] = dwa;
                if (dwa != NULL) {
                    for (j = 0; j < blend_cnt; j++) {
                        if (j < ncurves1) {
                            set = vtxanim1->chunks[atimeblendanim1.chunk]->animcurvesets[layer];
                            if (set->set[j] != NULL) {
                                val1 = NuAnimCurveCalcVal2(set->set[j], &atimeblendanim1);
                            } else {
                                val1 = set->constants[j];
                            }
                        } else {
                            val1 = 0.0f;
                        }
                        if (j < ncurves2) {
                            set = vtxanim2->chunks[atimeblendanim2.chunk]->animcurvesets[layer];
                            if (set->set[j] != NULL) {
                                val2 = NuAnimCurveCalcVal2(set->set[j], &atimeblendanim2);
                            } else {
                                val2 = set->constants[j];
                            }
                        } else {
                            val2 = 0.0f;
                        }
                        dwa->blend_factors[j] = val1 * (1.0f - blend) + val2 * blend;
                    }
                }
            }
        }
    }
    return array_dwa;
}

/* As NuHGobjEvalDwa2, blending the weights of two animations (vtxanim1 by 1 - blend,
 * vtxanim2 by blend); a layer is as long as the longer of the two. */
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwaBlend2(int nlayers, short *layers, NUANIMDATA2 *vtxanim1, float vtxtime1, NUANIMDATA2 *vtxanim2,
                                            float vtxtime2, float blend) {
    DEFORMERWEIGHTSARRAY **array_dwa;
    DEFORMERWEIGHTSARRAY *dwa;
    NUANIMTIME atimeblendanim1;
    NUANIMTIME atimeblendanim2;
    int i;
    int j;
    int blend_cnt;
    float val1;
    float val2;
    int ncurves1;
    int ncurves2;
    int layer;
    int size;
    NUANIMCURVE2 *curves1;
    NUANIMCURVE2 *curves2;
    char *curveflags1;
    char *curveflags2;

    array_dwa = NULL;
    curves1 = NULL;
    curves2 = NULL;
    curveflags1 = NULL;
    curveflags2 = NULL;
    if ((vtxanim1 != NULL || vtxanim2 != NULL) && nlayers != 0) {
        if (vtxanim1 != NULL) {
            NuAnimData2CalcTime(vtxanim1, vtxtime1, &atimeblendanim1);
        }
        if (vtxanim2 != NULL) {
            NuAnimData2CalcTime(vtxanim2, vtxtime2, &atimeblendanim2);
        }
        if (layers == NULL) {
            nlayers = 1;
        }
        array_dwa = NuRndrCreateBlendShapeDWAPointers(nlayers);
        size = (nlayers * sizeof(DEFORMERWEIGHTSARRAY *) + 15) >> 4;
        memset(array_dwa, 0, size);
        if (array_dwa != NULL) {
            for (i = 0; i < nlayers; i++) {
                if (layers != NULL) {
                    layer = layers[i];
                    if (layer < 0) {
                        continue;
                    }
                } else {
                    layer = 0;
                }
                if (vtxanim1 != NULL && layer < NuAnimNumNodes(vtxanim1)) {
                    ncurves1 = vtxanim1->ncurves;
                    curves1 = vtxanim1->curves + vtxanim1->ncurves * layer;
                    curveflags1 = vtxanim1->curveflags + vtxanim1->ncurves * layer;
                } else {
                    ncurves1 = 0;
                }
                if (vtxanim2 != NULL && layer < NuAnimNumNodes(vtxanim2)) {
                    ncurves2 = vtxanim2->ncurves;
                    curves2 = vtxanim2->curves + vtxanim2->ncurves * layer;
                    curveflags2 = vtxanim2->curveflags + vtxanim2->ncurves * layer;
                } else {
                    ncurves2 = 0;
                }
                blend_cnt = ncurves1 > ncurves2 ? ncurves1 : ncurves2;
                dwa = NuRndrCreateBlendShapeDeformerWeightsArray(blend_cnt);
                array_dwa[i] = dwa;
                if (dwa != NULL) {
                    for (j = 0; j < blend_cnt; j++) {
                        if (j < ncurves1) {
                            if (curveflags1[j] == 0) {
                                val1 = curves1[j].data.constant;
                            } else {
                                val1 = NuAnimCurve2CalcValEx(&curves1[j], &atimeblendanim1, curveflags1[j]);
                            }
                        } else {
                            val1 = 0.0f;
                        }
                        if (j < ncurves2) {
                            if (curveflags2[j] == 0) {
                                val2 = curves2[j].data.constant;
                            } else {
                                val2 = NuAnimCurve2CalcValEx(&curves2[j], &atimeblendanim2, curveflags2[j]);
                            }
                        } else {
                            val2 = 0.0f;
                        }
                        dwa->blend_factors[j] = val1 * (1.0f - blend) + val2 * blend;
                    }
                }
            }
        }
    }
    return array_dwa;
}

/* As NuHGobjEvalAnim2, blending two version 1 animations. */
void NuHGobjEvalAnimBlend(NUHGOBJ *hgobj, NUANIMDATA *animdata1, float time1, NUANIMDATA *animdata2, float time2, float blend, int njanims,
                          NUJOINTANIM *janim, NUMTX *mtx_array) {
    unsigned char i;
    NUMTX *WT;
    NUMTX *T;
    NUJOINTANIM *offset;
    NUANIMDATACHUNK *chunk1;
    NUANIMDATACHUNK *chunk2;
    NUANIMTIME atime1;
    NUANIMTIME atime2;
    NUMTX LOCAL_T;
    NUJOINTANIM *janim_array[256];
    NUVEC scale_array[256];

    if (hgobj->num_joints > ddmaxjoints) {
        ddmaxjoints = hgobj->num_joints;
    }
    scale_array[255].x = 1.0f;
    scale_array[255].y = 1.0f;
    scale_array[255].z = 1.0f;
    NuAnimDataCalcTime(animdata1, time1, &atime1);
    chunk1 = animdata1->chunks[atime1.chunk];
    NuAnimDataCalcTime(animdata2, time2, &atime2);
    chunk2 = animdata2->chunks[atime2.chunk];
    if (njanims) {
        memset(janim_array, 0, hgobj->num_joints * sizeof(NUJOINTANIM *));
        for (i = 0; i < njanims; i++) {
            if (janim[i].joint_id < hgobj->num_joint_ixs && hgobj->joint_ixs[janim[i].joint_id] != 0xff) {
                janim_array[hgobj->joint_ixs[janim[i].joint_id]] = &janim[i];
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = mtx_array + i;
        offset = njanims ? janim_array[i] : NULL;
        if (chunk1->animcurvesets[i] != NULL && chunk2->animcurvesets[i] != NULL) {
            NuAnimCurveSetApplyBlendToJoint2(chunk1->animcurvesets[i], &atime1, chunk2->animcurvesets[i], &atime2, blend, &hgobj->joints[i],
                                             &scale_array[i], &scale_array[hgobj->joints[i].parent_ix], &LOCAL_T, offset);
            T = &LOCAL_T;
        } else {
            T = hgobj->T + i;
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            *WT = *T;
        } else {
            NuMtxMulVU0(WT, T, mtx_array + hgobj->joints[i].parent_ix);
        }
    }
}

/* As NuHGobjEvalAnimBlend2Root, for version 3 animations, by way of the animation buffer. */
void NuHGobjEvalAnimBlend2Root_3(NUHGOBJ *hgobj, ANI3_ANIMHEADER *animdata1, float time1, ANI3_ANIMHEADER *animdata2, float time2,
                                 float blend, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn,
                                 void *rootdata) {
    NUVEC loc_off;
    NUVEC trans2;
    NUVEC trans1;

    FUN_005678c0(&loc_off);
    NuAnimBuffAccumulate_3(NULL, animdata1, time1, 1, 0.0f, 0, hgobj, &trans1);
    NuAnimBuffAccumulate_3(NULL, animdata2, time2, 0, blend, 0, hgobj, &trans2);
    if (njanims) {
        NuAnimBuffProceduralAnimation(NULL, hgobj, njanims, janim);
    }
    FUN_0056aad0(NULL, hgobj, mtx_array, animdata1, animdata2, rootfn, &loc_off, rootdata, &trans1, &trans2, blend);
}

/* Blends two version 2 animations; the root callback is called for the root joint. */
void NuHGobjEvalAnimBlend2Root(NUHGOBJ *hgobj, NUANIMDATA2 *animdata1, float time1, NUANIMDATA2 *animdata2, float time2, float blend,
                               int njanims, NUJOINTANIM *janim, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn, void *rootdata) {
    NUJOINTANIM *janim_array[256];
    unsigned char i;
    NUMTX *WT;
    NUMTX LOCAL_T;
    NUVEC loc_off;
    NUVEC trans1;
    NUVEC trans2;
    NUANIMTIME atime1;
    NUANIMTIME atime2;
    NUJOINTANIM *offset;
    NUVEC scale_array[256];
    NUANIMCURVE2 *curves1;
    char *curveflags1;
    int curvesetflags1;
    NUANIMCURVE2 *curves2;
    char *curveflags2;
    int curvesetflags2;

    if (*(int *)&animdata1->_endframe >= 'ANI4' && *(int *)&animdata1->_endframe <= 'ANI5') {
        NuHGobjEvalAnimBlend2Root_3(hgobj, (ANI3_ANIMHEADER *)animdata1, time1, (ANI3_ANIMHEADER *)animdata2, time2, blend, njanims, janim,
                                    mtx_array, rootfn, rootdata);
        return;
    }
    if (hgobj->num_joints > ddmaxjoints) {
        ddmaxjoints = hgobj->num_joints;
    }
    scale_array[255].x = 1.0f;
    scale_array[255].y = 1.0f;
    scale_array[255].z = 1.0f;
    NuAnimData2CalcTime(animdata1, time1, &atime1);
    NuAnimData2CalcTime(animdata2, time2, &atime2);
    if (njanims) {
        memset(janim_array, 0, hgobj->num_joints * sizeof(NUJOINTANIM *));
        for (i = 0; i < njanims; i++) {
            if (janim[i].joint_id < hgobj->num_joint_ixs && hgobj->joint_ixs[janim[i].joint_id] != 0xff) {
                janim_array[hgobj->joint_ixs[janim[i].joint_id]] = &janim[i];
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = mtx_array + i;
        if (i >= animdata1->_nnodes || i >= animdata2->_nnodes) {
            *WT = numtx_identity;
            continue;
        }
        offset = njanims ? janim_array[i] : NULL;
        curves1 = &animdata1->curves[i * animdata1->ncurves];
        curveflags1 = &animdata1->curveflags[animdata1->ncurves * i];
        curvesetflags1 = animdata1->curvesetflags[i];
        curves2 = &animdata2->curves[i * animdata2->ncurves];
        curveflags2 = &animdata2->curveflags[animdata2->ncurves * i];
        curvesetflags2 = animdata2->curvesetflags[i];
        if (i == 0) {
            NuAnimCurve2SetApplyBlendToJoint2TransLoc(
                curves1, curveflags1, curvesetflags1, &atime1, curves2, curveflags2, curvesetflags2, &atime2, blend, hgobj->joints + i,
                scale_array + i, scale_array + hgobj->joints[i].parent_ix, &LOCAL_T, offset, &trans1, &trans2, &loc_off);
        } else {
            NuAnimCurve2SetApplyBlendToJoint2(curves1, curveflags1, curvesetflags1, &atime1, curves2, curveflags2, curvesetflags2, &atime2,
                                              blend, hgobj->joints + i, scale_array + i, scale_array + hgobj->joints[i].parent_ix, &LOCAL_T,
                                              offset);
        }
        if (i == 0 && rootfn != NULL) {
            rootfn(&LOCAL_T, rootdata, &trans1, &trans2, &loc_off, blend);
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            if (curvesetflags1 & 0x40) {
                scale_array[i].x = 1.0f;
                scale_array[i].y = 1.0f;
                scale_array[i].z = 1.0f;
            }
            *WT = LOCAL_T;
        } else {
            NuMtxMulVU0(WT, &LOCAL_T, mtx_array + hgobj->joints[i].parent_ix);
        }
    }
}

/* NuHGobjEvalAnim2Root without a root callback. */
void NuHGobjEvalAnim2(NUHGOBJ *hgobj, NUANIMDATA2 *animdata, float time, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array) {
    NuHGobjEvalAnim2Root(hgobj, animdata, time, njanims, janim, mtx_array, NULL, NULL);
}

/* NuHGobjEvalAnimBlend2Root without a root callback. */
void NuHGobjEvalAnimBlend2(NUHGOBJ *hgobj, NUANIMDATA2 *animdata1, float time1, NUANIMDATA2 *animdata2, float time2, float blend,
                           int njanims, NUJOINTANIM *janim, NUMTX *mtx_array) {
    NuHGobjEvalAnimBlend2Root(hgobj, animdata1, time1, animdata2, time2, blend, njanims, janim, mtx_array, NULL, NULL);
}

/* The 'ANI4'/'ANI5' case of NuHGobjEvalAnimBlend2X, through the animation buffer. */
void NuHGobjEvalAnimBlend2X_3(NUHGOBJ *hgobj, NUMTX *xmtx, short *xid, short xcnt, NUANIMDATA2 *animdata1, float time1,
                              NUANIMDATA2 *animdata2, float time2, float blend, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn,
                              void *rootdata) {
    NUVEC trans1;
    NUVEC trans2;

    NuAnimBuffAccumulate_3(NULL, (ANI3_ANIMHEADER *)animdata1, time1, 1, 0.0f, 0, hgobj, &trans1);
    NuAnimBuffAccumulate_3(NULL, (ANI3_ANIMHEADER *)animdata2, time2, 0, blend, 0, hgobj, &trans2);
    NuAnimBuffEvaluateX_3(NULL, hgobj, mtx_array, (ANI3_ANIMHEADER *)animdata1, (ANI3_ANIMHEADER *)animdata2, rootfn, NULL, rootdata, xmtx,
                          xid, xcnt, &trans1, &trans2, blend);
}

/* As NuHGobjEvalAnimBlend2Root, with the matrices in xmtx applied to the joints listed in
 * xid (and no procedural offsets). */
void NuHGobjEvalAnimBlend2X(NUHGOBJ *hgobj, NUMTX *xmtx, short *xid, short xcnt, NUANIMDATA2 *animdata1, float time1,
                            NUANIMDATA2 *animdata2, float time2, float blend, NUMTX *mtx_array, nuhgobjevalanimblendrootfn *rootfn,
                            void *rootdata) {
    unsigned char i;
    NUMTX *WT;
    NUMTX LOCAL_T;
    NUANIMTIME atime1;
    NUANIMTIME atime2;
    NUMTX *xmtx_array[256];
    NUVEC scale_array[256];
    NUANIMCURVE2 *curves1;
    char *curveflags1;
    int curvesetflags1;
    NUANIMCURVE2 *curves2;
    char *curveflags2;
    int curvesetflags2;

    if (*(int *)&animdata1->_endframe >= 'ANI4' && *(int *)&animdata1->_endframe <= 'ANI5') {
        NuHGobjEvalAnimBlend2X_3(hgobj, xmtx, xid, xcnt, animdata1, time1, animdata2, time2, blend, mtx_array, rootfn, rootdata);
        return;
    }
    if (hgobj->num_joints > ddmaxjoints) {
        ddmaxjoints = hgobj->num_joints;
    }
    scale_array[255].x = 1.0f;
    scale_array[255].y = 1.0f;
    scale_array[255].z = 1.0f;
    NuAnimData2CalcTime(animdata1, time1, &atime1);
    NuAnimData2CalcTime(animdata2, time2, &atime2);
    if (xcnt) {
        memset(xmtx_array, 0, hgobj->num_joints * sizeof(NUMTX *));
        for (i = 0; i < xcnt; i++) {
            if (xid[i] < hgobj->num_joint_ixs && hgobj->joint_ixs[xid[i]] != 0xff) {
                xmtx_array[hgobj->joint_ixs[xid[i]]] = xmtx + i;
            }
        }
    }
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = mtx_array + i;
        if (i >= animdata1->_nnodes || i >= animdata2->_nnodes) {
            *WT = numtx_identity;
            continue;
        }
        curves1 = animdata1->curves + animdata1->ncurves * i;
        curveflags1 = animdata1->curveflags + animdata1->ncurves * i;
        curvesetflags1 = animdata1->curvesetflags[i];
        curves2 = animdata2->curves + animdata2->ncurves * i;
        curveflags2 = animdata2->curveflags + animdata2->ncurves * i;
        curvesetflags2 = animdata2->curvesetflags[i];
        NuAnimCurve2SetApplyBlendToJoint2(curves1, curveflags1, curvesetflags1, &atime1, curves2, curveflags2, curvesetflags2, &atime2,
                                          blend, hgobj->joints + i, scale_array + i, scale_array + hgobj->joints[i].parent_ix, &LOCAL_T,
                                          NULL);
        if (i == 0 && rootfn != NULL) {
            rootfn(&LOCAL_T, rootdata, NULL, NULL, NULL, blend);
        }
        if (xmtx != NULL && xmtx_array[i] != NULL && xcnt != 0) {
            NuMtxMulVU0(&LOCAL_T, xmtx_array[i], &LOCAL_T);
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            if (curvesetflags1 & 0x40) {
                scale_array[i].x = 1.0f;
                scale_array[i].y = 1.0f;
                scale_array[i].z = 1.0f;
            }
            *WT = LOCAL_T;
        } else {
            NuMtxMulVU0(WT, &LOCAL_T, mtx_array + hgobj->joints[i].parent_ix);
        }
    }
}
