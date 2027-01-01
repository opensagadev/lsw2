// from matohero src/nu2api/nu3d/nuanimbuffer.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nuanimbuffer.h"

#include "nu2api/nu3d/nuanim.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

#include <string.h>

static NUANIMBUFF *globalbuffer;

static NUANIMBUFFEVALUATECB AnimBuffEvalCB;

static void **AnimBuffEvalData;

static int *AnimBuffEvalJoint;

void Unk_00569410(void) {
}

static __inline void FUN_00569420(NUVEC *v) {
    v->x = v->y = v->z = 0.0f;
}

static __inline void NuMtxCopyInl(NUMTX *dst, NUMTX *src) {
    dst->_00 = src->_00;
    dst->_01 = src->_01;
    dst->_02 = src->_02;
    dst->_03 = src->_03;
    dst->_10 = src->_10;
    dst->_11 = src->_11;
    dst->_12 = src->_12;
    dst->_13 = src->_13;
    dst->_20 = src->_20;
    dst->_21 = src->_21;
    dst->_22 = src->_22;
    dst->_23 = src->_23;
    dst->_30 = src->_30;
    dst->_31 = src->_31;
    dst->_32 = src->_32;
    dst->_33 = src->_33;
}

static __inline void NuVecMulInl(NUVEC *dst, NUVEC *a, NUVEC *b) {
    dst->x = a->x * b->x;
    dst->y = a->y * b->y;
    dst->z = a->z * b->z;
}

/* Adds each joint animation's offsets to its joint in the buffer (the global one if
 * anim_buff2 is NULL). Rotations are rounded through NUANG, within the offset's limits
 * where its flags ask. */
void NuAnimBuffProceduralAnimation(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, int njanims, NUJOINTANIM *janim) {
    int i;
    int cindex;
    NUANGVEC rf;
    NUJOINT *joint;
    unsigned char procanim_flags;
    NUANIMBUFF *anim_buff;

    anim_buff = anim_buff2 != NULL ? anim_buff2 : globalbuffer;
    for (i = 0; i < njanims; i++) {
        if (janim[i].joint_id >= hgobj->num_joint_ixs) {
            continue;
        }
        cindex = hgobj->joint_ixs[janim[i].joint_id];
        if (cindex == 0xff) {
            continue;
        }
        joint = &anim_buff->joints[cindex];
        procanim_flags = janim[i].flags;
        if (procanim_flags & NUJOINTANIM_ROTATE) {
            joint->r.x += janim[i].rx;
            joint->r.y += janim[i].ry;
            joint->r.z += janim[i].rz;
            rf.x = joint->r.x * 10430.378f;
            rf.y = joint->r.y * 10430.378f;
            rf.z = joint->r.z * 10430.378f;
            if (procanim_flags & NUJOINTANIM_APPLY_X_ROTATE_LIMITS) {
                rf.x &= 0xffff;
                if (rf.x >= 0x8000) {
                    rf.x -= 0x10000;
                }
                if (rf.x > janim[i].max_rx) {
                    rf.x = janim[i].max_rx;
                } else if (rf.x < janim[i].min_rx) {
                    rf.x = janim[i].min_rx;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Y_ROTATE_LIMITS) {
                rf.y &= 0xffff;
                if (rf.y >= 0x8000) {
                    rf.y -= 0x10000;
                }
                if (rf.y > janim[i].max_ry) {
                    rf.y = janim[i].max_ry;
                } else if (rf.y < janim[i].min_ry) {
                    rf.y = janim[i].min_ry;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Z_ROTATE_LIMITS) {
                rf.z &= 0xffff;
                if (rf.z >= 0x8000) {
                    rf.z -= 0x10000;
                }
                if (rf.z > janim[i].max_rz) {
                    rf.z = janim[i].max_rz;
                } else if (rf.z < janim[i].min_rz) {
                    rf.z = janim[i].min_rz;
                }
            }
            joint->r.x = rf.x * 9.58738019e-05f;
            joint->r.y = rf.y * 9.58738019e-05f;
            joint->r.z = rf.z * 9.58738019e-05f;
        }
        if (procanim_flags & NUJOINTANIM_SCALE) {
            joint->s.x += janim[i].sx;
            joint->s.y += janim[i].sy;
            joint->s.z += janim[i].sz;
        }
        if (procanim_flags & NUJOINTANIM_TRANSLATE) {
            joint->t.x += janim[i].tx;
            joint->t.y += janim[i].ty;
            joint->t.z += janim[i].tz;
        }
    }
}

void Unk_005696d0(void) {
    NuError("Function 'NuHGobjEvalAnimBlend2Root_buff' No Longer supported!");
}

/* Gives every joint of the buffer the same channels. */
void Setbuffer(NUVEC *t, NUVEC *r, NUVEC *s, NUANIMBUFF *buff) {
    NUANIMBUFF *anim_buff;
    NUJOINT *jt;
    int a;

    anim_buff = buff != NULL ? buff : globalbuffer;
    jt = anim_buff->joints;
    for (a = 0; a < anim_buff->njoints; a++) {
        jt->r = *r;
        jt->s = *s;
        jt->t = *t;
        jt++;
    }
}

void Unk_00569760(void) {
    NuError("Function 'NuHGobjEvalAnim2Rootx' No Longer supported!");
}

void Unk_00569770(void) {
}

/* The last joint of the subtree starting at start: joints follow their parents, so
 * the subtree ends before the next joint sharing start's parent. */
int findrange(NUHGOBJ *hgobj, int start) {
    int numjoints;
    int firstparent;
    int s;

    numjoints = hgobj->num_joints;
    firstparent = hgobj->joints[start].parent_ix;
    for (s = start + 1; s < numjoints; s++) {
        if (hgobj->joints[s].parent_ix == firstparent) {
            return s - 1;
        }
    }
    return s - 1;
}

/* Evaluates an 'ANI3' animation into the buffer for every joint, or for start_joint's
 * subtree: replacing the buffer (trans1 gets the root translation, mirrored in z) or
 * blending into it. */
void NuAnimBuffAccumulate_3(NUANIMBUFF *anim_buff2, ANI3_ANIMHEADER *animdata, float time, int clear, float blend, int start_joint,
                            NUHGOBJ *hgobj, NUVEC *trans1) {
    NUANIMBUFF *anim_buff;
    int ed;

    anim_buff = anim_buff2;
    if (anim_buff == NULL) {
        anim_buff = globalbuffer;
    }
    anim_buff->njoints = hgobj->num_joints;
    if (start_joint != 0) {
        ed = findrange(hgobj, start_joint) + 1;
    } else {
        ed = hgobj->num_joints;
    }
    if (clear) {
        ANI_SimpleAni3PlayerV4Joint(animdata, time - 1.0f, anim_buff, ed - start_joint, start_joint);
        if (trans1 != NULL) {
            trans1->x = anim_buff->joints->t.x;
            trans1->y = anim_buff->joints->t.y;
            trans1->z = -anim_buff->joints->t.z;
        }
    } else {
        ANI_SimpleAni3PlayerV4Joint_Blend(animdata, time - 1.0f, anim_buff, blend, ed - start_joint, start_joint, trans1);
    }
}

/* Evaluates a version 2 animation into the buffer, for every joint or for start_joint's
 * subtree; joints beyond the animation's nodes get no rotation or translation and scale 1. */
void NuAnimBuffAccumulate_clear(NUANIMBUFF *anim_buff, NUANIMDATA2 *animdata, float time, float blend, int start_joint, NUHGOBJ *hgobj) {
    NUANIMCURVE2 *animcurveset;
    char *curveflags;
    char curvesetflags;
    int i;
    int ed;
    NUANIMTIME atime;
    NUJOINT *ajoint;
    NUVEC jr;
    NUVEC js;
    NUVEC jt;
    int last;

    NuAnimData2CalcTime(animdata, time, &atime);
    if (start_joint != 0) {
        ed = findrange(hgobj, start_joint) + 1;
    } else {
        ed = hgobj->num_joints;
    }
    last = ed;
    if (ed > animdata->_nnodes) {
        ed = animdata->_nnodes;
    }
    for (i = start_joint; i < ed; i++) {
        animcurveset = &animdata->curves[i * animdata->ncurves];
        curveflags = &animdata->curveflags[i * animdata->ncurves];
        curvesetflags = animdata->curvesetflags[i];
        ajoint = &anim_buff->joints[i];
        if (curvesetflags & 1) {
            jr.x = curveflags[3] == 0 ? animcurveset[3].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[3], &atime, curveflags[3]));
            jr.y = curveflags[4] == 0 ? animcurveset[4].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[4], &atime, curveflags[4]));
            jr.z = curveflags[5] == 0 ? animcurveset[5].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[5], &atime, curveflags[5]));
        } else {
            jr.x = 0.0f;
            jr.y = 0.0f;
            jr.z = 0.0f;
        }
        if (curvesetflags & 8) {
            js.x = curveflags[6] == 0 ? animcurveset[6].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[6], &atime, curveflags[6]));
            js.y = curveflags[7] == 0 ? animcurveset[7].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[7], &atime, curveflags[7]));
            js.z = curveflags[8] == 0 ? animcurveset[8].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[8], &atime, curveflags[8]));
        } else {
            js.x = 1.0f;
            js.y = 1.0f;
            js.z = 1.0f;
        }
        jt.x = curveflags[0] == 0 ? animcurveset[0].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[0], &atime, curveflags[0]));
        jt.y = curveflags[1] == 0 ? animcurveset[1].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[1], &atime, curveflags[1]));
        jt.z = curveflags[2] == 0 ? animcurveset[2].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[2], &atime, curveflags[2]));
        ajoint->s = js;
        ajoint->t = jt;
        ajoint->r = jr;
    }
    jr.x = 0.0f;
    jr.y = 0.0f;
    jr.z = 0.0f;
    js.x = 1.0f;
    js.y = 1.0f;
    js.z = 1.0f;
    jt.x = 0.0f;
    jt.y = 0.0f;
    jt.z = 0.0f;
    for (i = ed; i < last; i++) {
        ajoint = &anim_buff->joints[i];
        ajoint->s = js;
        ajoint->t = jt;
        ajoint->r = jr;
    }
    anim_buff->njoints = hgobj->num_joints;
}

/* Blends a version 2 animation into the buffer, for every joint or for start_joint's subtree. */
void NuAnimBuffAccumulate_merge(NUANIMBUFF *anim_buff, NUANIMDATA2 *animdata, float time, float blend, int start_joint, NUHGOBJ *hgobj) {
    NUANIMCURVE2 *animcurveset;
    char *curveflags;
    char curvesetflags;
    int i;
    int ed;
    NUANIMTIME atime;
    NUJOINT *ajoint;
    NUVEC jr;
    NUVEC js;
    NUVEC jt;
    float iblend;
    NUVEC br;

    iblend = 1.0f - blend;
    NuAnimData2CalcTime(animdata, time, &atime);
    if (start_joint != 0) {
        ed = findrange(hgobj, start_joint) + 1;
    } else {
        ed = hgobj->num_joints;
    }
    if (ed > animdata->_nnodes) {
        ed = animdata->_nnodes;
    }
    for (i = start_joint; i < ed; i++) {
        animcurveset = &animdata->curves[i * animdata->ncurves];
        curveflags = &animdata->curveflags[i * animdata->ncurves];
        curvesetflags = animdata->curvesetflags[i];
        ajoint = &anim_buff->joints[i];
        if (curvesetflags & 1) {
            jr.x = curveflags[3] == 0 ? animcurveset[3].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[3], &atime, curveflags[3]));
            jr.y = curveflags[4] == 0 ? animcurveset[4].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[4], &atime, curveflags[4]));
            jr.z = curveflags[5] == 0 ? animcurveset[5].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[5], &atime, curveflags[5]));
        } else {
            jr.x = 0.0f;
            jr.y = 0.0f;
            jr.z = 0.0f;
        }
        if (curvesetflags & 8) {
            js.x = curveflags[6] == 0 ? animcurveset[6].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[6], &atime, curveflags[6]));
            js.y = curveflags[7] == 0 ? animcurveset[7].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[7], &atime, curveflags[7]));
            js.z = curveflags[8] == 0 ? animcurveset[8].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[8], &atime, curveflags[8]));
        } else {
            js.x = 1.0f;
            js.y = 1.0f;
            js.z = 1.0f;
        }
        jt.x = curveflags[0] == 0 ? animcurveset[0].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[0], &atime, curveflags[0]));
        jt.y = curveflags[1] == 0 ? animcurveset[1].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[1], &atime, curveflags[1]));
        jt.z = curveflags[2] == 0 ? animcurveset[2].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[2], &atime, curveflags[2]));
        ajoint->s.x += ((js.x - ajoint->s.x) * blend);
        ajoint->s.y += ((js.y - ajoint->s.y) * blend);
        ajoint->s.z += ((js.z - ajoint->s.z) * blend);
        ajoint->t.x += ((jt.x - ajoint->t.x) * blend);
        ajoint->t.y += ((jt.y - ajoint->t.y) * blend);
        ajoint->t.z += ((jt.z - ajoint->t.z) * blend);
        br = ajoint->r;
        br.x -= (br.x - jr.x > 3.1415927f) * 6.2831855f;
        jr.x -= (jr.x - br.x > 3.1415927f) * 6.2831855f;
        br.y -= (br.y - jr.y > 3.1415927f) * 6.2831855f;
        jr.y -= (jr.y - br.y > 3.1415927f) * 6.2831855f;
        br.z -= (br.z - jr.z > 3.1415927f) * 6.2831855f;
        jr.z -= (jr.z - br.z > 3.1415927f) * 6.2831855f;
        ajoint->r.x = br.x * iblend + jr.x * blend;
        ajoint->r.y = br.y * iblend + jr.y * blend;
        ajoint->r.z = br.z * iblend + jr.z * blend;
    }
    anim_buff->njoints = hgobj->num_joints;
}

/* Evaluates an animation of any version into the buffer (the global one if anim_buff2 is
 * NULL), replacing it or blending into it. */
void NuAnimBuffAccumulate(NUANIMBUFF *anim_buff2, NUANIMDATA2 *animdata, float time, int clear, float blend, int start_joint,
                          NUHGOBJ *hgobj) {
    NUANIMBUFF *anim_buff;

    if (animdata != NULL && *(int *)&animdata->_endframe >= 'ANI4' && *(int *)&animdata->_endframe <= 'ANI5') {
        NuAnimBuffAccumulate_3(anim_buff2, (ANI3_ANIMHEADER *)animdata, time, clear, blend, start_joint, hgobj, NULL);
        return;
    }
    anim_buff = anim_buff2;
    if (anim_buff == NULL) {
        anim_buff = globalbuffer;
    }
    if (clear) {
        NuAnimBuffAccumulate_clear(anim_buff, animdata, time, blend, start_joint, hgobj);
    } else {
        NuAnimBuffAccumulate_merge(anim_buff, animdata, time, blend, start_joint, hgobj);
    }
}

/* NuAnimBuffAccumulate_clear and _merge in one, for version 2 animations. */
void NuAnimBuffAccumulate2(NUANIMBUFF *anim_buff2, NUANIMDATA2 *animdata, float time, int clear, float blend, int start_joint,
                           NUHGOBJ *hgobj) {
    NUANIMCURVE2 *animcurveset;
    char *curveflags;
    char curvesetflags;
    int i;
    int ed;
    NUANIMTIME atime;
    NUJOINT *ajoint;
    NUVEC jr;
    NUVEC js;
    NUVEC jt;
    float iblend;
    NUVEC br;
    NUANIMBUFF *anim_buff;

    iblend = 1.0f - blend;
    anim_buff = anim_buff2 != NULL ? anim_buff2 : globalbuffer;
    NuAnimData2CalcTime(animdata, time, &atime);
    if (start_joint != 0) {
        ed = findrange(hgobj, start_joint) + 1;
    } else {
        ed = hgobj->num_joints;
    }
    for (i = start_joint; i < ed; i++) {
        if (i >= animdata->_nnodes) {
            jr.x = 0.0f;
            jr.y = 0.0f;
            jr.z = 0.0f;
            js.x = 1.0f;
            js.y = 1.0f;
            js.z = 1.0f;
            jt.x = 0.0f;
            jt.y = 0.0f;
            jt.z = 0.0f;
        } else {
            animcurveset = &animdata->curves[i * animdata->ncurves];
            curveflags = &animdata->curveflags[i * animdata->ncurves];
            curvesetflags = animdata->curvesetflags[i];
            ajoint = &anim_buff->joints[i];
            if (curvesetflags & 1) {
                jr.x =
                    curveflags[3] == 0 ? animcurveset[3].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[3], &atime, curveflags[3]));
                jr.y =
                    curveflags[4] == 0 ? animcurveset[4].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[4], &atime, curveflags[4]));
                jr.z =
                    curveflags[5] == 0 ? animcurveset[5].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[5], &atime, curveflags[5]));
            } else {
                jr.x = 0.0f;
                jr.y = 0.0f;
                jr.z = 0.0f;
            }
            if (curvesetflags & 8) {
                js.x =
                    curveflags[6] == 0 ? animcurveset[6].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[6], &atime, curveflags[6]));
                js.y =
                    curveflags[7] == 0 ? animcurveset[7].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[7], &atime, curveflags[7]));
                js.z =
                    curveflags[8] == 0 ? animcurveset[8].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[8], &atime, curveflags[8]));
            } else {
                js.x = 1.0f;
                js.y = 1.0f;
                js.z = 1.0f;
            }
            jt.x = curveflags[0] == 0 ? animcurveset[0].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[0], &atime, curveflags[0]));
            jt.y = curveflags[1] == 0 ? animcurveset[1].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[1], &atime, curveflags[1]));
            jt.z = curveflags[2] == 0 ? animcurveset[2].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[2], &atime, curveflags[2]));
        }
        if (clear) {
            ajoint->s = js;
            ajoint->t = jt;
            ajoint->r = jr;
        } else {
            ajoint->s.x += ((js.x - ajoint->s.x) * blend);
            ajoint->s.y += ((js.y - ajoint->s.y) * blend);
            ajoint->s.z += ((js.z - ajoint->s.z) * blend);
            ajoint->t.x += ((jt.x - ajoint->t.x) * blend);
            ajoint->t.y += ((jt.y - ajoint->t.y) * blend);
            ajoint->t.z += ((jt.z - ajoint->t.z) * blend);
            br = ajoint->r;
            br.x -= (br.x - jr.x > 3.1415927f) * 6.2831855f;
            jr.x -= (jr.x - br.x > 3.1415927f) * 6.2831855f;
            br.y -= (br.y - jr.y > 3.1415927f) * 6.2831855f;
            jr.y -= (jr.y - br.y > 3.1415927f) * 6.2831855f;
            br.z -= (br.z - jr.z > 3.1415927f) * 6.2831855f;
            jr.z -= (jr.z - br.z > 3.1415927f) * 6.2831855f;
            ajoint->r.x = br.x * iblend + jr.x * blend;
            ajoint->r.y = br.y * iblend + jr.y * blend;
            ajoint->r.z = br.z * iblend + jr.z * blend;
        }
    }
    anim_buff->njoints = hgobj->num_joints;
}

/* Carves a buffer for njoints joints out of buff. */
__inline NUANIMBUFF *NuAnimBuffCreate(int njoints, VARIPTR *buff, VARIPTR buffend) {
    NUANIMBUFF *abuff;

    abuff = (NUANIMBUFF *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + sizeof(NUANIMBUFF);
    abuff->joints = (NUJOINT *)((buff->intaddr + 15) & ~15);
    buff->intaddr = ((buff->intaddr + 15) & ~15) + njoints * sizeof(NUJOINT);
    abuff->CurveSetFlags = buff->s8;
    buff->intaddr += njoints;
    abuff->max_joints = njoints;
    abuff->njoints = 0;
    return abuff;
}

void NuAnimBuffEvaluateCallback(NUANIMBUFFEVALUATECB fn, void **data, int *joints) {
    AnimBuffEvalCB = fn;
    AnimBuffEvalData = data;
    AnimBuffEvalJoint = joints;
}

/* As NuAnimBuffEvaluate_3, but joints listed in xid take an extra matrix from xmtx,
 * every joint is translated (around its locator offset if flagged), and the root
 * callback gets the two translations and the blend. */
void NuAnimBuffEvaluateX_3(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, ANI3_ANIMHEADER *animdata, ANI3_ANIMHEADER *animdata2,
                           nuhgobjevalanimblendrootfn *rootfn, NUVEC *loc_off, void *rootdata, NUMTX *xmtx, short *xid, short xcnt,
                           NUVEC *lptrans1, NUVEC *lptrans2, float blend) {
    int i;
    NUMTX *WT;
    NUJOINT *ajoint;
    NUVEC *scale;
    NUVEC *parentscale;

    static NUVEC scale_array[256];
    NUMTX *xmtx_array[256];
    NUVEC lo;
    NUJOINTDATA *jointdata;
    char curvesetflags;
    unsigned char *pCurveSetFlags;
    NUANIMBUFF *anim_buff;
    NUVEC t;
    NUVEC r;
    NUANGVEC rf;
    int NumJoints;
    int Parent;
    NUVEC inv_scale;

    anim_buff = anim_buff2 == NULL ? globalbuffer : anim_buff2;
    if (xcnt != 0) {
        memset(xmtx_array, 0, hgobj->num_joints * sizeof(NUMTX *));
        for (i = 0; i < xcnt; i++) {
            if (xid[i] < hgobj->num_joint_ixs && hgobj->joint_ixs[xid[i]] != 0xff) {
                xmtx_array[hgobj->joint_ixs[xid[i]]] = &xmtx[i];
            }
        }
    }
    scale_array[255].x = scale_array[255].y = scale_array[255].z = 1.0f;
    WT = mtx_array;
    ajoint = anim_buff->joints;
    jointdata = hgobj->joints;
    NumJoints = hgobj->num_joints;
    if (animdata->NumNodes < NumJoints) {
        NumJoints = animdata->NumNodes;
    }
    if (animdata2 != NULL && animdata2->NumNodes < NumJoints) {
        NumJoints = animdata2->NumNodes;
    }
    pCurveSetFlags = (unsigned char *)anim_buff->CurveSetFlags;
    scale = &scale_array[0];
    for (i = 0; i < NumJoints; i++, WT++, ajoint++, jointdata++, scale++) {
        Parent = jointdata->parent_ix;
        curvesetflags = *pCurveSetFlags++;
        if (curvesetflags & 1) {
            r.x = ajoint->r.x;
            r.y = ajoint->r.y;
            r.z = ajoint->r.z;
            rf.x = r.x * 10430.378f;
            rf.y = r.y * 10430.378f;
            rf.z = r.z * 10430.378f;
            NuMtxSetRotateXYZVU0(WT, &rf);
            if (curvesetflags & 0x20) {
                NuMtxMulRVU0(WT, WT, &jointdata->orient);
            }
        } else if (curvesetflags & 0x20) {
            *WT = jointdata->orient;
        } else {
            *WT = numtx_identity;
        }
        if (curvesetflags & 8) {
            scale->x = ajoint->s.x;
            scale->y = ajoint->s.y;
            scale->z = ajoint->s.z;
            NuMtxPreScaleVU0(WT, scale);
            parentscale = &scale_array[Parent];
            scale->x *= parentscale->x;
            scale->y *= parentscale->y;
            scale->z *= parentscale->z;
        } else {
            *scale = scale_array[hgobj->joints[i].parent_ix];
        }
        if (curvesetflags & 0x10) {
            parentscale = &scale_array[Parent];
            if (parentscale->x == 0.0f || parentscale->y == 0.0f || parentscale->z == 0.0f) {
                FUN_00569420(&inv_scale);
                FUN_00569420(scale);
            } else {
                inv_scale.x = 1.0f / parentscale->x;
                inv_scale.y = 1.0f / parentscale->y;
                inv_scale.z = 1.0f / parentscale->z;
                scale->x *= inv_scale.x;
                scale->y *= inv_scale.y;
                scale->z *= inv_scale.z;
            }
            NuMtxScaleVU0(WT, &inv_scale);
        }
        t.x = ajoint->t.x;
        t.y = ajoint->t.y;
        t.z = ajoint->t.z;
        NuMtxTranslate(WT, &t);
        if (jointdata->flags & 8) {
            NuMtxPreTranslate(WT, &jointdata->locator_offset);
            lo.x = -jointdata->locator_offset.x;
            lo.y = -jointdata->locator_offset.y;
            lo.z = -jointdata->locator_offset.z;
            NuMtxTranslate(WT, &lo);
        }
        WT->_02 = -WT->_02;
        WT->_12 = -WT->_12;
        WT->_20 = -WT->_20;
        WT->_21 = -WT->_21;
        WT->_23 = -WT->_23;
        WT->_32 = -WT->_32;
        if (rootfn != NULL) {
            rootfn(WT, rootdata, lptrans1, lptrans2, loc_off, blend);
            lptrans2 = NULL;
            lptrans1 = NULL;
            rootfn = NULL;
        }
        if (xcnt != 0 && xmtx_array[i] != NULL) {
            NuMtxMulVU0(WT, xmtx_array[i], WT);
        }
        if (Parent == 0xff) {
            if (curvesetflags & 0x40) {
                scale->x = scale->y = scale->z = 1.0f;
            }
        } else {
            NuMtxMulVU0(WT, WT, &mtx_array[Parent]);
        }
    }
    for (; i < hgobj->num_joints; i++, WT++) {
        *WT = numtx_identity;
    }
}

/* As NuAnimBuffEvaluate_3, but a flagged joint is moved around its locator offset, loc_off
 * gets where the locator ends up, and the root callback the two translations and the blend. */
void FUN_0056aad0(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, ANI3_ANIMHEADER *animdata1, ANI3_ANIMHEADER *animdata2,
                  nuhgobjevalanimblendrootfn *rootfn, NUVEC *loc_off, void *rootdata, NUVEC *trans1, NUVEC *trans2, float blend) {
    NUMTX *T;
    NUMTX LOCAL_T;
    NUMTX *WT;
    int i;
    NUJOINT *ajoint;
    NUVEC *scale;
    NUVEC *parentscale;
    NUVEC lo;
    NUVEC t;
    NUVEC r;
    NUVEC inv_scale;
    NUANGVEC rf;
    static NUVEC scale_array[256];
    NUJOINTDATA *jointdata;
    char curvesetflags;
    char *pCurveSetFlags;
    NUANIMBUFF *anim_buff;

    anim_buff = anim_buff2 != NULL ? anim_buff2 : globalbuffer;
    scale_array[255].x = 1.0f;
    scale_array[255].y = 1.0f;
    scale_array[255].z = 1.0f;
    pCurveSetFlags = anim_buff->CurveSetFlags;
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = &mtx_array[i];
        if (i >= animdata1->NumNodes) {
            memcpy(WT, &numtx_identity, sizeof(NUMTX));
            continue;
        }
        T = &LOCAL_T;
        ajoint = &anim_buff->joints[i];
        jointdata = &hgobj->joints[i];
        scale = &scale_array[i];
        parentscale = &scale_array[hgobj->joints[i].parent_ix];
        curvesetflags = *pCurveSetFlags++;
        if (curvesetflags & 1) {
            r.x = ajoint->r.x;
            r.y = ajoint->r.y;
            r.z = ajoint->r.z;
            rf.x = r.x * 10430.378f;
            rf.y = r.y * 10430.378f;
            rf.z = r.z * 10430.378f;
            NuMtxSetRotateXYZVU0(T, &rf);
        } else {
            NuMtxSetIdentity(T);
        }
        if (curvesetflags & 0x20) {
            NuMtxMulRVU0(T, T, &jointdata->orient);
        }
        if (curvesetflags & 8) {
            scale->x = ajoint->s.x;
            scale->y = ajoint->s.y;
            scale->z = ajoint->s.z;
            NuMtxPreScaleVU0(T, scale);
            scale->x *= parentscale->x;
            scale->y = (scale->y * parentscale->y);
            scale->z = (scale->z * parentscale->z);
        } else {
            *scale = *parentscale;
        }
        if (curvesetflags & 0x10) {
            if (parentscale->x == 0.0f || parentscale->y == 0.0f || parentscale->z == 0.0f) {
                FUN_00569420(&inv_scale);
                FUN_00569420(scale);
            } else {
                inv_scale.x = 1.0f / parentscale->x;
                inv_scale.y = 1.0f / parentscale->y;
                inv_scale.z = 1.0f / parentscale->z;
                scale->x *= inv_scale.x;
                scale->y *= inv_scale.y;
                scale->z *= inv_scale.z;
            }
            NuMtxScaleVU0(WT, &inv_scale);
        }
        t.x = ajoint->t.x;
        t.y = ajoint->t.y;
        t.z = ajoint->t.z;
        NuMtxTranslate(T, &t);
        if (jointdata->flags & 8) {
            NuMtxPreTranslate(T, &jointdata->locator_offset);
            lo.x = -jointdata->locator_offset.x;
            lo.y = -jointdata->locator_offset.y;
            lo.z = -jointdata->locator_offset.z;
            NuMtxTranslate(T, &lo);
            if (loc_off != NULL) {
                NuVecMtxRotate(loc_off, &jointdata->locator_offset, T);
                NuVecSub(loc_off, loc_off, &jointdata->locator_offset);
                loc_off->z *= -1.0f;
            }
        }
        T->_02 = -T->_02;
        T->_12 = -T->_12;
        T->_20 = -T->_20;
        T->_21 = -T->_21;
        T->_23 = -T->_23;
        T->_32 = -T->_32;
        if (rootfn != NULL) {
            rootfn(T, rootdata, trans1, trans2, loc_off, blend);
            trans2 = NULL;
            trans1 = NULL;
            rootfn = NULL;
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            if (curvesetflags & 0x40) {
                scale_array[i].x = 1.0f;
                scale_array[i].y = 1.0f;
                scale_array[i].z = 1.0f;
            }
            *WT = *T;
        } else {
            NuMtxMulVU0(WT, T, &mtx_array[hgobj->joints[i].parent_ix]);
        }
    }
}

void NuAnimBuffInit(int njoints, VARIPTR *buff, VARIPTR buffend) {
    globalbuffer = NuAnimBuffCreate(njoints, buff, buffend);
}

/* Evaluates node NodeNum's curves at current_frame into the global buffer, returned as
 * a float array. */
float *NuAnimCurveExtractAllNodeCurves_3(ANI3_ANIMHEADER *animdata, int NodeNum, float current_frame, signed char *CurveFilter) {
    float *Results;

    Results = (float *)globalbuffer->joints;
    ANI_Ani3ExtractAllNodeCurves(animdata, current_frame - 1.0f, Results, NodeNum, CurveFilter);
    return Results;
}

/* Builds Mat from node NodeNum: rotation (flag 1) from curves 3-5, scale (flag 8) from
 * 6-8 and translation from 0-2, mirrored in z. */
void NuAnimCurve2SetApplyToMatrix_3(ANI3_ANIMHEADER *animdata, int NodeNum, float current_frame, NUMTX *Mat) {
    NUANGVEC rf;
    int curvesetflags;
    float *Results;

    curvesetflags = ANI3_PTR(animdata, curvesetflags, unsigned char *)[NodeNum];
    Results = (float *)globalbuffer->joints;
    ANI_Ani3ExtractAllNodeCurves(animdata, current_frame - 1.0f, Results, NodeNum, NULL);
    if (curvesetflags & 1) {
        rf.x = Results[3] * 10430.378f;
        rf.y = Results[4] * 10430.378f;
        rf.z = Results[5] * 10430.378f;
        NuMtxSetRotateXYZVU0(Mat, &rf);
    } else {
        NuMtxSetIdentity(Mat);
    }
    if (curvesetflags & 8) {
        NuMtxPreScaleVU0(Mat, (NUVEC *)&Results[6]);
    }
    NuMtxTranslate(Mat, (NUVEC *)&Results[0]);
    Mat->_02 = -Mat->_02;
    Mat->_12 = -Mat->_12;
    Mat->_20 = -Mat->_20;
    Mat->_21 = -Mat->_21;
    Mat->_23 = -Mat->_23;
    Mat->_32 = -Mat->_32;
}

static __inline void FUN_0056b0c0(NUMTX *m) {
    NuMtxCopyInl(m, &numtx_identity);
}

/* Builds each joint's world matrix from the buffer's channels (curve set flags: 1
 * rotate, 0x20 the joint's orientation, 8 scale, 0x10 undo the parent's scale, 2
 * translate, 0x40 root scale 1), mirrored in z and multiplied by its parent's. The
 * root callback sees the root's matrix and translation; joints given data through
 * NuAnimBuffEvaluateCallback get the evaluate callback. Joints beyond the animation's
 * nodes get identity. The callbacks are one-shot. */
void NuAnimBuffEvaluate_3(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, ANI3_ANIMHEADER *animdata, ANI3_ANIMHEADER *animdata2,
                          nuhgobjevalanimblendrootfn *rootfn, NUVEC *loc_off, void *rootdata) {
    NUJOINT *ajoint;
    int i;
    NUMTX *WT;
    NUVEC *scale;
    NUVEC *parentscale;

    static NUVEC scale_array[256];
    NUJOINTDATA *jointdata;
    char curvesetflags;
    unsigned char *pCurveSetFlags;
    NUANIMBUFF *anim_buff;
    int NumJoints;
    int Parent;
    int cindex;
    void **data;
    int *joint;
    void *d;
    /* The original's frame is 8-aligned (and esp, -8); some 8-byte local is behind it. The alignment sits on
     * cb_data_array, the frame's first local, since the original's trans1 (0x34) is not 8-aligned. */
    __declspec(align(8)) void *cb_data_array[256];
    NUVEC r;
    NUANGVEC rf;
    NUVEC t;
    NUVEC trans1;
    NUVEC inv_scale;

    anim_buff = anim_buff2 != NULL ? anim_buff2 : globalbuffer;
    if (NULL != AnimBuffEvalData && AnimBuffEvalJoint != NULL) {
        memset(cb_data_array, 0, hgobj->num_joints * sizeof(void *));
        d = AnimBuffEvalData[0];
        if (d != NULL) {
            joint = AnimBuffEvalJoint;
            data = AnimBuffEvalData;
            do {
                cindex = *joint;
                if (0 <= cindex && cindex < hgobj->num_joint_ixs) {
                    cindex = hgobj->joint_ixs[cindex];
                    if (cindex != 0xff) {
                        cb_data_array[cindex] = d;
                    }
                }
                joint++;
                data++;
                d = *data;
            } while (d != NULL);
        }
    }
    WT = mtx_array;
    scale_array[255].x = scale_array[255].y = scale_array[255].z = 1.0f;
    jointdata = hgobj->joints;
    ajoint = anim_buff->joints;
    NumJoints = hgobj->num_joints;
    if (animdata->NumNodes < hgobj->num_joints) {
        NumJoints = animdata->NumNodes;
    }
    pCurveSetFlags = (unsigned char *)anim_buff->CurveSetFlags;
    FUN_00569420(&trans1);
    scale = scale_array;
    for (i = 0; i < NumJoints; i++, WT++, ajoint++, jointdata++, scale++) {
        Parent = jointdata->parent_ix;
        curvesetflags = *pCurveSetFlags++;
        if (curvesetflags & 1) {
            r.x = ajoint->r.x;
            r.y = ajoint->r.y;
            r.z = ajoint->r.z;
            rf.x = 10430.378f * r.x;
            rf.y = r.y * 10430.378f;
            rf.z = 10430.378f * r.z;
            NuMtxSetRotateXYZVU0(WT, &rf);
            if (curvesetflags & 0x20) {
                NuMtxMulRVU0(WT, WT, &jointdata->orient);
            }
        } else if (curvesetflags & 0x20) {
            NuMtxCopy(WT, &jointdata->orient);
        } else {
            FUN_0056b0c0(WT);
        }
        if (curvesetflags & 8) {
            scale->x = ajoint->s.x;
            scale->y = ajoint->s.y;
            scale->z = ajoint->s.z;
            NuMtxPreScaleVU0(WT, scale);
            NuVecMulInl(scale, &scale_array[Parent], scale);
        } else {
            *scale = scale_array[hgobj->joints[i].parent_ix];
        }
        if (curvesetflags & 0x10) {
            parentscale = &scale_array[Parent];
            if (!(parentscale->x == 0.0f || parentscale->y == 0.0f || parentscale->z == 0.0f)) {
                inv_scale.x = 1.0f / parentscale->x;
                inv_scale.y = 1.0f / parentscale->y;
                inv_scale.z = 1.0f / parentscale->z;
                scale->x *= inv_scale.x;
                scale->y *= inv_scale.y;
                scale->z *= inv_scale.z;
            } else {
                FUN_00569420(&inv_scale);
                FUN_00569420(scale);
            }
            NuMtxScaleVU0(WT, &inv_scale);
        }
        if (curvesetflags & 2) {
            t.x = ajoint->t.x;
            t.y = ajoint->t.y;
            t.z = ajoint->t.z;
            trans1.x = t.x;
            trans1.y = t.y;
            trans1.z = -t.z;
            NuMtxTranslate(WT, &t);
        }
        WT->_02 = -WT->_02;
        WT->_12 = -WT->_12;
        WT->_20 = -WT->_20;
        WT->_21 = -WT->_21;
        WT->_23 = -WT->_23;
        WT->_32 = -WT->_32;
        if (NULL != rootfn) {
            rootfn(WT, rootdata, &trans1, &trans1, loc_off, 0);
            rootfn = NULL;
        }
        if (Parent == 0xff) {
            if (curvesetflags & 0x40) {
                scale->x = scale->y = scale->z = 1.0f;
            }
        } else {
            NuMtxMulVU0(WT, WT, &mtx_array[Parent]);
        }
        if (NULL != AnimBuffEvalCB && NULL != cb_data_array[i]) {
            AnimBuffEvalCB(WT, cb_data_array[i]);
        }
    }
    for (; i < hgobj->num_joints; i++, WT++) {
        FUN_0056b0c0(WT);
    }
    AnimBuffEvalCB = NULL;
    AnimBuffEvalData = NULL;
    AnimBuffEvalJoint = NULL;
}

/* NuAnimBuffEvaluate_3 for an animation of any version; version 2 has its curve set flags
 * in the animation. */
void NuAnimBuffEvaluate(NUANIMBUFF *anim_buff2, NUHGOBJ *hgobj, NUMTX *mtx_array, NUANIMDATA2 *animdata, nuhgobjevalanimblendrootfn *rootfn,
                        NUVEC *loc_off, void *rootdata) {
    NUMTX *WT;
    NUMTX LOCAL_T;
    int i;
    NUJOINT *ajoint;
    NUVEC trans1;
    NUVEC *scale;
    NUVEC *parentscale;
    NUVEC t;
    NUVEC r;
    NUVEC inv_scale;
    NUANGVEC rf;
    static NUVEC scale_array[256];
    NUJOINTDATA *jointdata;
    NUVEC *parent;
    char curvesetflags;
    NUANIMBUFF *anim_buff;

    if (*(int *)&animdata->_endframe >= 'ANI4' && *(int *)&animdata->_endframe <= 'ANI5') {
        NuAnimBuffEvaluate_3(anim_buff2, hgobj, mtx_array, (ANI3_ANIMHEADER *)animdata, NULL, rootfn, loc_off, rootdata);
        return;
    }
    anim_buff = anim_buff2 == NULL ? globalbuffer : anim_buff2;
    for (i = 0; i < hgobj->num_joints; i++) {
        WT = &mtx_array[i];
        if (i >= animdata->_nnodes) {
            *WT = numtx_identity;
            continue;
        }
        ajoint = &anim_buff->joints[i];
        jointdata = &hgobj->joints[i];
        scale = &scale_array[i];
        parentscale = &scale_array[hgobj->joints[i].parent_ix];
        if (loc_off != NULL) {
            FUN_00569420(loc_off);
        }
        FUN_00569420(&trans1);
        curvesetflags = animdata->curvesetflags[i];
        r.x = ajoint->r.x;
        r.y = ajoint->r.y;
        r.z = ajoint->r.z;
        rf.x = r.x * 10430.378f;
        rf.y = r.y * 10430.378f;
        rf.z = r.z * 10430.378f;
        NuMtxSetRotateXYZVU0(&LOCAL_T, &rf);
        if (curvesetflags & 0x20) {
            NuMtxMulRVU0(&LOCAL_T, &LOCAL_T, &jointdata->orient);
        }
        scale->x = ajoint->s.x;
        scale->y = ajoint->s.y;
        scale->z = ajoint->s.z;
        NuMtxPreScaleVU0(&LOCAL_T, scale);
        parent = parentscale; // Exact, but this spelling is a guess: the second pointer sets the order of the reads.
        scale->x *= parent->x;
        scale->y *= parentscale->y;
        scale->z *= parent->z;
        if (curvesetflags & 0x10) {
            inv_scale.x = 1.0f / parentscale->x;
            inv_scale.y = 1.0f / parentscale->y;
            inv_scale.z = 1.0f / parentscale->z;
            NuMtxScaleVU0(&LOCAL_T, &inv_scale);
            scale->x *= inv_scale.x;
            scale->y *= inv_scale.y;
            scale->z *= inv_scale.z;
        }
        t.x = ajoint->t.x;
        t.y = ajoint->t.y;
        t.z = ajoint->t.z;
        trans1.x = t.x;
        trans1.y = t.y;
        trans1.z = -t.z;
        NuMtxTranslate(&LOCAL_T, &t);
        LOCAL_T._02 = -LOCAL_T._02;
        LOCAL_T._12 = -LOCAL_T._12;
        LOCAL_T._20 = -LOCAL_T._20;
        LOCAL_T._21 = -LOCAL_T._21;
        LOCAL_T._23 = -LOCAL_T._23;
        LOCAL_T._32 = -LOCAL_T._32;
        if (i == 0 && rootfn != NULL) {
            rootfn(&LOCAL_T, rootdata, &trans1, &trans1, loc_off, 0.0f);
        }
        if (hgobj->joints[i].parent_ix == 0xff) {
            if (curvesetflags & 0x40) {
                scale_array[i].x = 1.0f;
                scale_array[i].y = 1.0f;
                scale_array[i].z = 1.0f;
            }
            *WT = LOCAL_T;
        } else {
            NuMtxMulVU0(WT, &LOCAL_T, &mtx_array[hgobj->joints[i].parent_ix]);
        }
    }
}

/* Builds Mat from node NodeNum of an animation at current_frame: 'ANI4'/'ANI5' data
 * through the buffer, version 1 data through its curve set. */
void NuAnimData2CalcMatrix(NUANIMDATA *animdata, int NodeNum, float current_frame, NUMTX *Mat) {
    NUANIMTIME atime;
    NUANIMDATACHUNK *chunk;

    if (*(int *)&animdata->time >= 'ANI4' && *(int *)&animdata->time <= 'ANI5') {
        NuAnimCurve2SetApplyToMatrix_3((ANI3_ANIMHEADER *)animdata, NodeNum, current_frame, Mat);
        return;
    }
    NuAnimDataCalcTime(animdata, current_frame, &atime);
    chunk = animdata->chunks[atime.chunk];
    NuAnimCurveSetApplyToMatrix(chunk->animcurvesets[NodeNum * chunk->animcurvesets[0]->ncurves], &atime, Mat);
}

/* As NuHGobjEvalAnim2Root, by way of the animation buffer. */
void NuHGobjEvalAnim2Root_buff(NUHGOBJ *hgobj, NUANIMDATA2 *animdata, float time, int njanims, NUJOINTANIM *janim, NUMTX *mtx_array,
                               nuhgobjevalanimblendrootfn *rootfn, void *rootdata) {
    NUVEC loc_off;
    int start;

    loc_off.x = 0.0f;
    loc_off.y = 0.0f;
    loc_off.z = 0.0f;
    start = 0; // Exact, but this spelling is a guess: a plain 0 is pushed as a constant.
    NuAnimBuffAccumulate(NULL, animdata, time, 1, 0.0f, start, hgobj);
    if (njanims != 0) {
        NuAnimBuffProceduralAnimation(NULL, hgobj, njanims, janim);
    }
    NuAnimBuffEvaluate(NULL, hgobj, mtx_array, animdata, rootfn, &loc_off, rootdata);
}

void Unk_0056bb60(void) {
}
