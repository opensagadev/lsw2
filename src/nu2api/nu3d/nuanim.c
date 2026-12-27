// from matohero src/nu2api/nu3d/nuanim.c
#include "nu2api/nu3d/nuanim.h"

#include "nu2api/nucore/nufile.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nucore/nuptrblock.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

static float nu2api_paused;

static void NuError(char *msg) {
}

static void NuWarning(char *msg, char *arg) {
}

static int isBitCountTable;

/* The number of set bits in each byte value. */
unsigned char BitCountTable[256];

/* A pointer saved relative to a file, moved by offset (NULL stays NULL). */
#define NUANIM_RELOC(p, offset) ((p) != NULL ? (void *)((int)(p) + (offset)) : NULL)

void buildBitCountTable(void) {
    int i;
    int j;

    for (i = 0; i < 256; i++) {
        BitCountTable[i] = 0;
        for (j = 0; j < 8; j++) {
            if ((i >> j) & 1) {
                BitCountTable[i]++;
            }
        }
    }
    isBitCountTable = 1;
}

/* Relocates version 2 data by address_offset (its curves, flags and each flagged
 * curve's arrays). 'ANI4'/'ANI5' data fixes itself up, against address_offset when
 * relocating or else its own address. */
NUANIMDATA2 *NuAnimData2FixPtrs(NUANIMDATA2 *animdata, int address_offset, int RelocateFlag) {
    int i;
    int totncurves;
    NUANIMCURVE2 *curve;

    if (!isBitCountTable) {
        buildBitCountTable();
    }
    animdata = NUANIM_RELOC(animdata, address_offset);
    if (animdata != NULL) {
        if (*(int *)&animdata->_endframe >= 'ANI4' && *(int *)&animdata->_endframe <= 'ANI5') {
            if (RelocateFlag) {
                ANI_FixUpAddrs((ANI3_ANIMHEADER *)animdata, address_offset);
                return animdata;
            }
            ANI_FixUpAddrs((ANI3_ANIMHEADER *)animdata, (int)animdata);
            return animdata;
        }
        animdata->curves = NUANIM_RELOC(animdata->curves, address_offset);
        animdata->curveflags = NUANIM_RELOC(animdata->curveflags, address_offset);
        animdata->curvesetflags = NUANIM_RELOC(animdata->curvesetflags, address_offset);
        totncurves = animdata->_nnodes * animdata->ncurves;
        for (i = 0; i < totncurves; i++) {
            if (animdata->curveflags[i]) {
                curve = &animdata->curves[i];
                curve->data.curvedata = NUANIM_RELOC(curve->data.curvedata, address_offset);
                curve->data.curvedata->mask = NUANIM_RELOC(curve->data.curvedata->mask, address_offset);
                curve->data.curvedata->key_ixs = NUANIM_RELOC(curve->data.curvedata->key_ixs, address_offset);
                curve->data.curvedata->key_array = NUANIM_RELOC(curve->data.curvedata->key_array, address_offset);
            }
        }
    }
    return animdata;
}

int NuAnimDataFindVersion(char *path) {
    unsigned int header[3] = {0};
    NUFILE file = NuFileOpen(path, NUFILE_READ);
    if (file != 0) {
        NuFileRead(file, header, sizeof(header));
        NuFileClose(file);
        return (int)header[0];
    }
    return -1;
}

/* Clamps a time to [1, end - 0.01] and splits it into 32-frame chunks. An end time of
 * exactly 1 pins every time to the first frame. */
void NuAnimDataCalcTime(NUANIMDATA *animdata, float time, NUANIMTIME *atime) {
    int frame;

    if (time >= animdata->time) {
        if (animdata->time == 1.0f) {
            atime->time = 1.0f;
            atime->chunk = 0;
            atime->time_byte = 0;
            atime->time_mask = 1;
            return;
        }
        atime->time = animdata->time - 0.01f;
    } else if (time < 1.0f) {
        atime->time = 1.0f;
    } else {
        atime->time = time;
    }
    atime->chunk = ((int)atime->time - 1) >> 5;
    if (atime->chunk >= animdata->nchunks) {
        atime->chunk = animdata->nchunks - 1;
    }
    atime->time_offset = atime->time - (atime->chunk << 5);
    frame = (int)NuFloor(atime->time_offset) - 1;
    atime->chunk_frame = frame;
    atime->time_byte = (unsigned char)(frame / 8);
    atime->time_mask = (unsigned char)((1 << (frame % 8 + 1)) - 1);
}

/* As NuAnimDataCalcTime; 'ANI4'/'ANI5' data only clamps the time to its frame count. */
void NuAnimData2CalcTime(NUANIMDATA2 *animdata, float time, NUANIMTIME *atime) {
    int frame;

    if (*(int *)&animdata->_endframe >= 'ANI4' && *(int *)&animdata->_endframe <= 'ANI5') {
        if (time < 1.0f) {
            atime->time = 1.0f;
        } else if (time >= (unsigned short)animdata->pad) {
            atime->time = (unsigned short)animdata->pad - 0.01f;
        } else {
            atime->time = time;
        }
        return;
    }
    if (time >= animdata->_endframe) {
        if (animdata->_endframe == 1.0f) {
            atime->time = 1.0f;
            atime->chunk = 0;
            atime->time_byte = 0;
            atime->time_mask = 1;
            return;
        }
        atime->time = animdata->_endframe - 0.01f;
    } else if (time < 1.0f) {
        atime->time = 1.0f;
    } else {
        atime->time = time;
    }
    atime->chunk = ((int)atime->time - 1) >> 5;
    if (atime->chunk >= animdata->nchunks) {
        atime->chunk = animdata->nchunks - 1;
    }
    atime->time_offset = atime->time - (atime->chunk << 5);
    frame = (int)NuFloor(atime->time_offset) - 1;
    atime->chunk_frame = frame;
    atime->time_byte = (unsigned char)(frame / 8);
    atime->time_mask = (unsigned char)((1 << (frame % 8 + 1)) - 1);
}

/* A curve's value at a time. The keys up to the time are counted from the curve's mask
 * bits (one per frame); the value is a Hermite spline between that key and the next,
 * or with flag 1 the key's value held (flag 2 snaps to the nearer key). */
float NuAnimCurveCalcVal2(NUANIMCURVE *animcurve, NUANIMTIME *atime) {
    NUANIMKEY *key;
    float dt;
    float r1;
    float r4;
    float time;
    int offset;

    offset = 0;
    switch (atime->time_byte) {
        case 0:
            offset = BitCountTable[((unsigned char *)&animcurve->mask)[0] & atime->time_mask];
            break;
        case 1:
            offset = BitCountTable[((unsigned char *)&animcurve->mask)[0]] +
                     BitCountTable[((unsigned char *)&animcurve->mask)[1] & atime->time_mask];
            break;
        case 2:
            offset = BitCountTable[((unsigned char *)&animcurve->mask)[0]] + BitCountTable[((unsigned char *)&animcurve->mask)[1]] +
                     BitCountTable[((unsigned char *)&animcurve->mask)[2] & atime->time_mask];
            break;
        case 3:
            offset = BitCountTable[((unsigned char *)&animcurve->mask)[0]] + BitCountTable[((unsigned char *)&animcurve->mask)[1]] +
                     BitCountTable[((unsigned char *)&animcurve->mask)[2]] +
                     BitCountTable[((unsigned char *)&animcurve->mask)[3] & atime->time_mask];
            break;
    }
    key = &animcurve->animkeys[offset - 1];
    if (animcurve->flags & 1) {
        if ((animcurve->flags & 2) && offset - 1 < animcurve->numkeys && atime->time - key->time > key[1].time - atime->time) {
            return key[1].d;
        }
        return key->d;
    }
    time = (atime->time - key->time) * key->dtime;
    dt = key[1].time - key->time;
    r1 = key->c * dt;
    r4 = key[1].c * dt;
    return (((2.0f * (key->d - key[1].d) + r1 + r4) * time - 3.0f * (key->d - key[1].d) - 2.0f * r1 - r4) * time + r1) * time + key->d;
}

/* A packed curve's value at a time. Booleans are the frame's mask bit; otherwise the
 * keys up to the time are counted from the chunk's mask and the value interpolated
 * between that key and the next, in the curve's key format. Small and intermediate
 * keys are quantised against a header of scales (and a time scale). */
float NuAnimCurve2CalcValEx(NUANIMCURVE2 *animcurve, NUANIMTIME *atime, NUANIMKEYTYPES keytype) {
    unsigned int *mask;
    unsigned int chunk_start_ix;
    unsigned int offset;
    int frame;

    offset = 0;
    mask = &animcurve->data.curvedata->mask[atime->chunk];
    if (keytype == NUANIMKEYTYPE_BOOLEAN) {
        frame = (int)NuFloor(atime->time_offset) - 1;
        return (*mask >> frame) & 1;
    }
    switch (atime->time_byte) {
        case 0:
            offset = BitCountTable[((unsigned char *)mask)[0] & atime->time_mask];
            break;
        case 1:
            offset = BitCountTable[((unsigned char *)mask)[0]] + BitCountTable[((unsigned char *)mask)[1] & atime->time_mask];
            break;
        case 2:
            offset = BitCountTable[((unsigned char *)mask)[0]] + BitCountTable[((unsigned char *)mask)[1]] +
                     BitCountTable[((unsigned char *)mask)[2] & atime->time_mask];
            break;
        case 3:
            offset = BitCountTable[((unsigned char *)mask)[0]] + BitCountTable[((unsigned char *)mask)[1]] +
                     BitCountTable[((unsigned char *)mask)[2]] + BitCountTable[((unsigned char *)mask)[3] & atime->time_mask];
            break;
    }
    chunk_start_ix = animcurve->data.curvedata->key_ixs[atime->chunk];
    switch (keytype) {
        case NUANIMKEYTYPE_NONE:
            NuError("NuAnimCurve2CalcVal: should have already evaluated NUANIMKEYTYPE_NONE");
            break;
        case NUANIMKEYTYPE_BIG: {
            NUANIMKEYBIG *nextkey;
            NUANIMKEYBIG *key;
            float val;
            float dt;
            float r1;
            float r4;
            float time;

            key = &((NUANIMKEYBIG *)animcurve->data.curvedata->key_array)[chunk_start_ix + offset - 1];
            nextkey = key + 1;
            time = (atime->time - key->time) * key->dtime;
            dt = nextkey->time - key->time;
            r1 = key->grad * dt;
            r4 = nextkey->grad * dt;
            val = (((2.0f * (key->val - nextkey->val) + r1 + r4) * time - 3.0f * (key->val - nextkey->val) - 2.0f * r1 - r4) * time + r1) *
                      time +
                  key->val;
            return val;
        }
        case NUANIMKEYTYPE_INTERMEDIATE: {
            NUANIMKEYINTERMEDIATE *nextkey;
            NUANIMKEYINTERMEDIATE *key;
            float val;
            float dt;
            float r1;
            float r4;
            float time;
            float kv1;
            float kv2;
            float grad_scale;
            float value_range;
            float value_min;
            float dtime;
            float key_time;
            float nextkey_time;

            grad_scale = ((float *)animcurve->data.curvedata->key_array)[0];
            value_range = ((float *)animcurve->data.curvedata->key_array)[1];
            value_min = ((float *)animcurve->data.curvedata->key_array)[2];
            key = &((NUANIMKEYINTERMEDIATE *)animcurve->data.curvedata->key_array)[chunk_start_ix + offset + 2];
            nextkey = key + 1;
            key_time = key->time;
            nextkey_time = nextkey->time;
            dt = nextkey_time - key_time;
            r1 = key->grad * grad_scale * dt;
            r4 = nextkey->grad * grad_scale * dt;
            kv1 = key->val * value_range + value_min;
            kv2 = nextkey->val * value_range + value_min;
            dtime = 1.0f / dt;
            time = (atime->time - 1.0f - key_time) * dtime;
            val = (((2.0f * (kv1 - kv2) + r1 + r4) * time - 3.0f * (kv1 - kv2) - 2.0f * r1 - r4) * time + r1) * time + kv1;
            return val;
        }
        case NUANIMKEYTYPE_INTERMEDIATE_TIMESCALE: {
            NUANIMKEYSMALL *nextkey;
            NUANIMKEYSMALL *key;
            float val;
            float dt;
            float r1;
            float r4;
            float time;
            float kv1;
            float kv2;
            float grad_scale;
            float value_range;
            float value_min;
            float time_scale;
            float dtime;
            float key_time;
            float nextkey_time;

            key = &((NUANIMKEYSMALL *)animcurve->data.curvedata->key_array)[chunk_start_ix + offset + 3];
            nextkey = key + 1;
            grad_scale = ((float *)animcurve->data.curvedata->key_array)[0];
            value_range = ((float *)animcurve->data.curvedata->key_array)[1];
            value_min = ((float *)animcurve->data.curvedata->key_array)[2];
            time_scale = ((float *)animcurve->data.curvedata->key_array)[3];
            key_time = key->time * time_scale;
            nextkey_time = nextkey->time * time_scale;
            if (nextkey_time == key_time) {
                nextkey_time = key_time + 1.0f;
            }
            dt = nextkey_time - key_time;
            r1 = key->grad * grad_scale * dt;
            r4 = nextkey->grad * grad_scale * dt;
            kv1 = key->val * value_range + value_min;
            kv2 = nextkey->val * value_range + value_min;
            dtime = 1.0f / dt;
            time = (atime->time - 1.0f - key_time) * dtime;
            val = (((2.0f * (kv1 - kv2) + r1 + r4) * time - 3.0f * (kv1 - kv2) - 2.0f * r1 - r4) * time + r1) * time + kv1;
            return val;
        }
        case NUANIMKEYTYPE_SMALL: {
            NUANIMKEYSMALL *nextkey;
            NUANIMKEYSMALL *key;
            float val;
            float dt;
            float r1;
            float r4;
            float time;
            float kv1;
            float kv2;
            float grad_scale;
            float value_scale;
            float dtime;
            float key_time;

            key = &((NUANIMKEYSMALL *)animcurve->data.curvedata->key_array)[chunk_start_ix + offset + 1];
            nextkey = key + 1;
            key_time = key->time;
            dt = nextkey->time - key_time;
            dtime = dt == 0.0f ? 0.0f : 1.0f / dt;
            grad_scale = ((float *)animcurve->data.curvedata->key_array)[0];
            value_scale = ((float *)animcurve->data.curvedata->key_array)[1];
            r1 = key->grad * grad_scale * dt;
            r4 = nextkey->grad * grad_scale * dt;
            kv1 = key->val * value_scale;
            kv2 = nextkey->val * value_scale;
            time = (atime->time - 1.0f - key_time) * dtime;
            val = (((2.0f * (kv1 - kv2) + r1 + r4) * time - 3.0f * (kv1 - kv2) - 2.0f * r1 - r4) * time + r1) * time + kv1;
            return val;
        }
        case NUANIMKEYTYPE_INTEGER:
            return ((NUANIMKEYINTEGER *)animcurve->data.curvedata->key_array)[chunk_start_ix + offset - 1].val;
        case NUANIMKEYTYPE_BOOLEAN:
            NuError("NuAnimCurve2CalcVal: should have already evaluated NUANIMKEYTYPE_BOOLEAN");
            break;
    }
    return 0.0f;
}

/* NuAnimCurve2SetApplyToJointTransLoc without the translation and locator offsets. */
void NuAnimCurve2SetApplyToJoint(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime,
                                 NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset) {
    NuAnimCurve2SetApplyToJointTransLoc(animcurveset, curveflags, curvesetflags, atime, jointdata, scale, parentscale, T, offset, NULL,
                                        NULL);
}

/* Builds T from a curve set: rotation (flag 1, curves 3-5, radians), scale (flag 8,
 * curves 6-8) and translation (curves 0-2), each from its curve or its constant,
 * then mirrored in z. */
void NuAnimCurveSetApplyToMatrix(NUANIMCURVESET *animcurveset, NUANIMTIME *atime, NUMTX *T) {
    NUVEC t;
    NUVEC r;
    NUANGVEC rf;
    NUVEC scale;

    if (animcurveset->flags & 1) {
        if (animcurveset->set[3] != NULL) {
            r.x = NuAnimCurveCalcVal2(animcurveset->set[3], atime);
        } else {
            r.x = animcurveset->constants[3];
        }
        if (animcurveset->set[4] != NULL) {
            r.y = NuAnimCurveCalcVal2(animcurveset->set[4], atime);
        } else {
            r.y = animcurveset->constants[4];
        }
        if (animcurveset->set[5] != NULL) {
            r.z = NuAnimCurveCalcVal2(animcurveset->set[5], atime);
        } else {
            r.z = animcurveset->constants[5];
        }
        rf.x = r.x * 10430.378f;
        rf.y = r.y * 10430.378f;
        rf.z = r.z * 10430.378f;
        NuMtxSetRotateXYZVU0(T, &rf);
    } else {
        NuMtxSetIdentity(T);
    }
    if (animcurveset->flags & 8) {
        if (animcurveset->set[6] != NULL) {
            scale.x = NuAnimCurveCalcVal2(animcurveset->set[6], atime);
        } else {
            scale.x = animcurveset->constants[6];
        }
        if (animcurveset->set[7] != NULL) {
            scale.y = NuAnimCurveCalcVal2(animcurveset->set[7], atime);
        } else {
            scale.y = animcurveset->constants[7];
        }
        if (animcurveset->set[8] != NULL) {
            scale.z = NuAnimCurveCalcVal2(animcurveset->set[8], atime);
        } else {
            scale.z = animcurveset->constants[8];
        }
        NuMtxPreScaleVU0(T, &scale);
    }
    if (animcurveset->set[0] != NULL) {
        t.x = NuAnimCurveCalcVal2(animcurveset->set[0], atime);
    } else {
        t.x = animcurveset->constants[0];
    }
    if (animcurveset->set[1] != NULL) {
        t.y = NuAnimCurveCalcVal2(animcurveset->set[1], atime);
    } else {
        t.y = animcurveset->constants[1];
    }
    if (animcurveset->set[2] != NULL) {
        t.z = NuAnimCurveCalcVal2(animcurveset->set[2], atime);
    } else {
        t.z = animcurveset->constants[2];
    }
    NuMtxTranslate(T, &t);
    T->_02 = -T->_02;
    T->_12 = -T->_12;
    T->_20 = -T->_20;
    T->_21 = -T->_21;
    T->_23 = -T->_23;
    T->_32 = -T->_32;
}

void NuPause(int paused) {
    nu2api_paused = paused;
}

/* Loads an animation file into buff (16-byte aligned) and fixes it up. */
NUANIMDATA2 *NuAnimData2LoadBuffEx(char *file, VARIPTR *buff, VARIPTR *endbuff, NUANIMDATAHDR **animhdr) {
    int fsize;
    int use_autoptr_load;

    use_autoptr_load = 0;
    buff->intaddr = (buff->intaddr + 15) & ~15;
    fsize = NuFileLoadBuffer(file, buff->voidptr, (int)(endbuff->intaddr - buff->intaddr));
    if (fsize == 0) {
        NuWarning("******** MISSING ANIMATION %s ***********\n", file);
        return NULL;
    }
    if (((NUANIMDATAHDR *)buff->voidptr)->address_offset == 'ANI5') {
        use_autoptr_load = 1;
        buff->voidptr = NuPtrBlockFix(buff->voidptr);
    }
    *animhdr = buff->voidptr;
    buff->intaddr += fsize;
    if (use_autoptr_load) {
        return (NUANIMDATA2 *)*animhdr;
    }
    return NuAnimData2Fixup(fsize, animhdr);
}

NUANIMDATA2 *NuAnimData2LoadBuff(char *file, VARIPTR *buff, VARIPTR *endbuff) {
    NUANIMDATAHDR *animhdr;

    return NuAnimData2LoadBuffEx(file, buff, endbuff, &animhdr);
}
