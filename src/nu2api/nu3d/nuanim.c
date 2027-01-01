// from matohero src/nu2api/nu3d/nuanim.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nuanim.h"

#include "nu2api/nu3d/nuanimv3.h"

#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nucore/nuptrblock.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

#include <float.h>
#include <string.h>

static float nu2api_paused;
static float nu2api_frametime = 1.0f / 60.0f;

static int isBitCountTable;

/* The number of set bits in each byte value. */
unsigned char BitCountTable[256];

/* A pointer saved relative to a file, moved by offset (NULL stays NULL). */
#define NUANIM_RELOC(p, offset) ((p) != NULL ? (void *)((int)(p) + (offset)) : NULL)

void Unk_00563ec0(void) {
}

static __inline void FUN_00563ed0(NUVEC *v) {
    v->x = v->y = v->z = 0.0f;
}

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

void NuAnimInit(int max_joints, VARIPTR *buff, VARIPTR buffend) {
    buildBitCountTable();
    NuAnimBuffInit(max_joints, buff, buffend);
}

/* Writes an animation, each chunk with its keys, curves and curve sets. */
void NuAnimDataWrite(NUFILE fh, NUANIMDATA *animdata) {
    int i;
    int j;
    int k;
    int nkeys;
    int nanimcurves;
    int length;
    NUANIMCURVESET *animcurveset;
    NUANIMCURVE *animcurve;
    NUANIMDATACHUNK *chunk;

    if (animdata->node_name != NULL) {
        length = strlen(animdata->node_name) + 1;
        NuFileWriteInt(fh, length);
        NuFileWrite(fh, animdata->node_name, length);
    } else {
        NuFileWriteInt(fh, 0);
    }
    NuFileWriteFloat(fh, animdata->time);
    NuFileWriteInt(fh, animdata->nchunks);
    for (k = 0; k < animdata->nchunks; k++) {
        chunk = animdata->chunks[k];
        nkeys = 0;
        nanimcurves = 0;
        NuFileWriteInt(fh, chunk->numnodes);
        for (i = 0; i < chunk->numnodes; i++) {
            animcurveset = chunk->animcurvesets[i];
            if (animcurveset != NULL) {
                for (j = 0; j < 9; j++) {
                    animcurve = animcurveset->set[j];
                    if (animcurve != NULL) {
                        nanimcurves++;
                        nkeys += animcurve->numkeys;
                    }
                }
            }
        }
        NuFileWriteInt(fh, nkeys);
        for (i = 0; i < chunk->numnodes; i++) {
            if (chunk->animcurvesets[i] != NULL) {
                for (j = 0; j < 9; j++) {
                    animcurve = chunk->animcurvesets[i]->set[j];
                    if (animcurve != NULL) {
                        NuFileWrite(fh, animcurve->animkeys, animcurve->numkeys * sizeof(NUANIMKEY));
                    }
                }
            }
        }
        NuFileWriteInt(fh, nanimcurves);
        for (i = 0; i < chunk->numnodes; i++) {
            for (j = 0; j < 9; j++) {
                if (chunk->animcurvesets[i] != NULL && chunk->animcurvesets[i]->set[j] != NULL) {
                    NuFileWrite(fh, chunk->animcurvesets[i]->set[j], sizeof(NUANIMCURVE));
                }
            }
        }
        for (i = 0; i < chunk->numnodes; i++) {
            if (chunk->animcurvesets[i] != NULL) {
                NuFileWriteChar(fh, 1);
                NuFileWriteInt(fh, chunk->animcurvesets[i]->flags);
                for (j = 0; j < 9; j++) {
                    NuFileWriteFloat(fh, chunk->animcurvesets[i]->constants[j]);
                }
            } else {
                NuFileWriteChar(fh, 0);
            }
        }
    }
}

NUANIMDATA *NuAnimDataCreate(int nchunks);

NUANIMDATACHUNK *NuAnimDataChunkCreate(int numnodes);

NUANIMCURVESET *NuAnimCurveSetCreate(int ncurves);

NUANIMDATA *NuAnimDataRead(NUFILE fh) {
    char *name;
    int size;
    float time;
    NUANIMDATA *animdata;
    int i;

    if (!isBitCountTable) {
        buildBitCountTable();
    }
    size = NuFileReadInt(fh);
    if (size != 0) {
        name = NuMemAllocFn(size, ".\\nuanim.c", 585);
        NuFileRead(fh, name, size);
    } else {
        name = NULL;
    }
    time = NuFileReadFloat(fh);
    animdata = NuAnimDataCreate(NuFileReadInt(fh));
    animdata->time = time;
    animdata->node_name = name;
    for (i = 0; i < animdata->nchunks; i++) {
        int numnodes = NuFileReadInt(fh);
        NUANIMDATACHUNK *chunk;
        int count;
        int j;
        int k;
        NUANIMCURVE *curves;
        NUANIMKEY *keys;

        animdata->chunks[i] = NuAnimDataChunkCreate(numnodes);
        chunk = animdata->chunks[i];
        chunk->numnodes = numnodes;
        count = NuFileReadInt(fh);
        if (count != 0) {
            chunk->keys = NuMemAllocFn(count * sizeof(NUANIMKEY), ".\\nuanim.c", 611);
            NuFileRead(fh, chunk->keys, count * sizeof(NUANIMKEY));
        } else {
            chunk->keys = NULL;
        }
        keys = chunk->keys;
        count = NuFileReadInt(fh);
        if (count != 0) {
            chunk->curves = NuMemAllocFn(count * sizeof(NUANIMCURVE), ".\\nuanim.c", 624);
            NuFileRead(fh, chunk->curves, count * sizeof(NUANIMCURVE));
        } else {
            chunk->curves = NULL;
        }
        for (j = 0; j < numnodes; j++) {
            int ncurves = NuFileReadChar(fh);
            if (ncurves != 0) {
                chunk->animcurvesets[j] = NuAnimCurveSetCreate(ncurves);
                chunk->animcurvesets[j]->flags = NuFileReadInt(fh);
                for (k = 0; k < chunk->animcurvesets[j]->ncurves; k++) {
                    chunk->animcurvesets[j]->constants[k] = NuFileReadFloat(fh);
                }
            }
        }
        curves = chunk->curves;
        for (j = 0; j < chunk->numnodes; j++) {
            if (chunk->animcurvesets[j] == NULL) {
                continue;
            }
            for (k = 0; k < chunk->animcurvesets[j]->ncurves; k++) {
                NUANIMCURVESET *set = chunk->animcurvesets[j];
                if (set->constants[k] == FLT_MAX) {
                    set->set[k] = curves;
                    chunk->num_valid_animcurvesets++;
                    curves->animkeys = keys;
                    keys += curves->numkeys;
                    curves++;
                }
            }
        }
    }
    return animdata;
}

NUANIMDATACHUNK *NuAnimDataChunkCreate(int numnodes) {
    NUANIMDATACHUNK *chunk;
    int size;

    chunk = NuMemAllocFn(sizeof(NUANIMDATACHUNK), ".\\nuanim.c", 827);
    memset(chunk, 0, sizeof(NUANIMDATACHUNK));
    chunk->numnodes = numnodes;
    size = numnodes * sizeof(NUANIMCURVESET *);
    chunk->animcurvesets = NuMemAllocFn(size, ".\\nuanim.c", 831);
    memset(chunk->animcurvesets, 0, size);
    return chunk;
}

/* The data and the table of its chunks behind it. */
NUANIMDATA *NuAnimDataCreate(int nchunks) {
    NUANIMDATA *animdata;
    int size;

    size = sizeof(NUANIMDATA) + nchunks * sizeof(NUANIMDATACHUNK *);
    animdata = NuMemAllocFn(size, ".\\nuanim.c", 847);
    memset(animdata, 0, size);
    animdata->chunks = (NUANIMDATACHUNK **)(animdata + 1);
    animdata->nchunks = nchunks;
    return animdata;
}

#define NUANIM_FIXPTR(type, p) ((p) != NULL ? (type)((int)(p) + address_offset) : NULL)

NUANIMDATA *NuAnimDataFixPtrs(NUANIMDATA *animdata, int address_offset) {
    int i;
    int j;
    int k;

    if (!isBitCountTable) {
        buildBitCountTable();
    }
    animdata = NUANIM_FIXPTR(NUANIMDATA *, animdata);
    animdata->node_name = NUANIM_FIXPTR(char *, animdata->node_name);
    animdata->chunks = NUANIM_FIXPTR(NUANIMDATACHUNK **, animdata->chunks);
    if (animdata->chunks != NULL) {
        for (i = 0; i < animdata->nchunks; i++) {
            animdata->chunks[i] = NUANIM_FIXPTR(NUANIMDATACHUNK *, animdata->chunks[i]);
            if (animdata->chunks[i] != NULL) {
                NUANIMDATACHUNK *chunk = animdata->chunks[i];
                chunk->animcurvesets = NUANIM_FIXPTR(NUANIMCURVESET **, chunk->animcurvesets);
                if (chunk->animcurvesets != NULL) {
                    for (j = 0; j < chunk->numnodes; j++) {
                        chunk->animcurvesets[j] = NUANIM_FIXPTR(NUANIMCURVESET *, chunk->animcurvesets[j]);
                        if (chunk->animcurvesets[j] != NULL) {
                            NUANIMCURVESET *set = chunk->animcurvesets[j];
                            set->constants = NUANIM_FIXPTR(float *, set->constants);
                            set->set = NUANIM_FIXPTR(NUANIMCURVE **, set->set);
                            if (set->set != NULL) {
                                for (k = 0; k < set->ncurves; k++) {
                                    set->set[k] = NUANIM_FIXPTR(NUANIMCURVE *, set->set[k]);
                                    if (set->set[k] != NULL) {
                                        NUANIMCURVE *curve = set->set[k];
                                        curve->animkeys = NUANIM_FIXPTR(NUANIMKEY *, curve->animkeys);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return animdata;
}

/* Relocates version 2 data by address_offset (its curves, flags and each flagged
 * curve's arrays). 'ANI4'/'ANI5' data fixes itself up, against address_offset when
 * relocating or else its own address. */
/* The bytes from the header to the end of the curve set flags, the last thing in the file. */
int NuAnimGetAnimDataSizeANI3(ANI3_ANIMHEADER *AHdr) {
    if (AHdr->curvesetflags == NULL) {
        NuError("Cant calculate anim data block size");
        return 0;
    }
    return AHdr->NumNodes - (int)AHdr + (int)AHdr->curvesetflags;
}

/* Moves a fixed up header's pointers by delta. */
void NuAnimRelocatePtrsANI3(ANI3_ANIMHEADER *AHdr, int delta) {
    if (AHdr->FrameIndexList != NULL) {
        AHdr->FrameIndexList = (FRAMEGROUPINDEX *)((int)AHdr->FrameIndexList + delta);
    }
    if (AHdr->CurveScalesMins != NULL) {
        AHdr->CurveScalesMins = (ANI3_SCALEMIN *)((int)AHdr->CurveScalesMins + delta);
    }
    if (AHdr->Constants != NULL) {
        AHdr->Constants = (u16 *)((int)AHdr->Constants + delta);
    }
    if (AHdr->KeyTypes != NULL) {
        AHdr->KeyTypes = (u16 *)((int)AHdr->KeyTypes + delta);
    }
    if (AHdr->Keys != NULL) {
        AHdr->Keys = (void *)((int)AHdr->Keys + delta);
    }
    if (AHdr->curvesetflags != NULL) {
        AHdr->curvesetflags = (unsigned char *)((int)AHdr->curvesetflags + delta);
    }
    if (AHdr->TangentKeys != NULL) {
        AHdr->TangentKeys = (unsigned char *)((int)AHdr->TangentKeys + delta);
    }
}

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

void NuAnimKeyWrite(NUFILE fh, NUANIMKEY *key) {
    if (key != NULL) {
        NuFileWriteFloat(fh, key->time);
        NuFileWriteFloat(fh, key->dtime);
        NuFileWriteFloat(fh, key->c);
        NuFileWriteFloat(fh, key->d);
    }
}

int NuAnimKeyRead(NUFILE fh, NUANIMKEY *key) {
    key->time = NuFileReadFloat(fh);
    key->dtime = NuFileReadFloat(fh);
    key->c = NuFileReadFloat(fh);
    key->d = NuFileReadFloat(fh);
    return 1;
}

void NuAnimCurveWrite(NUFILE fh, NUANIMCURVE *curve) {
    unsigned int i;

    if (curve != NULL) {
        NuFileWriteInt(fh, 1);
        NuFileWriteInt(fh, curve->numkeys);
        NuFileWriteInt(fh, curve->mask);
        for (i = 0; i < curve->numkeys; i++) {
            NuAnimKeyWrite(fh, &curve->animkeys[i]);
        }
        NuFileWriteInt(fh, curve->flags);
    } else {
        NuFileWriteInt(fh, 0);
    }
}

NUANIMCURVE *NuAnimCurveCreate(int numkeys) {
    NUANIMCURVE *curve;
    int size;

    curve = NuMemAllocFn(sizeof(NUANIMCURVE), ".\\nuanim.c", 1477);
    memset(curve, 0, sizeof(NUANIMCURVE));
    curve->numkeys = numkeys;
    size = numkeys * sizeof(NUANIMKEY);
    curve->animkeys = NuMemAllocFn(size, ".\\nuanim.c", 1481);
    memset(curve->animkeys, 0, size);
    return curve;
}

void NuAnimCurveDestroy(NUANIMCURVE *curve) {
    if (curve->animkeys != NULL) {
        NuMemFreeFn(curve->animkeys, ".\\nuanim.c", 1491);
    }
    NuMemFreeFn(curve, ".\\nuanim.c", 1492);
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

void NuAnimCurveScale(NUANIMCURVE *curve, float scale, float offset) {
    unsigned int i;
    NUANIMKEY *key;

    for (i = 0; i < curve->numkeys; i++) {
        key = &curve->animkeys[i];
        key->time = key->time * scale + offset;
        key->dtime *= 1.0f / scale;
        key->c *= 1.0f / scale;
    }
}

void NuAnimCurveSetWrite(NUFILE fh, NUANIMCURVESET *set) {
    int i;

    if (set != NULL) {
        NuFileWriteInt(fh, 1);
        NuFileWriteInt(fh, set->flags);
        for (i = 0; i < 9; i++) {
            NuFileWriteFloat(fh, set->constants[i]);
        }
        for (i = 0; i < 9; i++) {
            NuAnimCurveWrite(fh, set->set[i]);
        }
    } else {
        NuFileWriteInt(fh, 0);
    }
}

NUANIMCURVESET *NuAnimCurveSetCreate(int ncurves) {
    NUANIMCURVESET *set = NULL;
    int size;

    if (ncurves != 0) {
        set = NuMemAllocFn(sizeof(NUANIMCURVESET), ".\\nuanim.c", 1839);
        memset(set, 0, sizeof(NUANIMCURVESET));
        set->ncurves = ncurves;
        size = ncurves * sizeof(NUANIMCURVE *);
        set->set = NuMemAllocFn(size, ".\\nuanim.c", 1846);
        memset(set->set, 0, size);
        set->constants = NuMemAllocFn(size, ".\\nuanim.c", 1851);
        memset(set->constants, 0, size);
    }
    return set;
}

void NuAnimCurveSetDestroy(NUANIMCURVESET *set, int destroy_curves) {
    int i;

    if (set == NULL) {
        return;
    }
    if (set->set != NULL) {
        if (destroy_curves) {
            for (i = 0; i < set->ncurves; i++) {
                if (set->set[i] != NULL) {
                    NuAnimCurveDestroy(set->set[i]);
                }
            }
        }
        NuMemFreeFn(set->set, ".\\nuanim.c", 1874);
    }
    if (set->constants != NULL) {
        NuMemFreeFn(set->constants, ".\\nuanim.c", 1878);
    }
    NuMemFreeFn(set, ".\\nuanim.c", 1880);
}

void NuAnimCurveSetApplyBlendToJoint2(NUANIMCURVESET *first, NUANIMTIME *first_time, NUANIMCURVESET *second, NUANIMTIME *second_time,
                                      float blend, NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T,
                                      NUJOINTANIM *offset) {
    float inverse_blend = 1.0f - blend;
    unsigned char flags = offset != NULL ? offset->flags : 0;
    NUANGVEC angles;
    float r[3];
    float r0[3];
    float r1[3];
    float s0[3];
    float s1[3];
    NUVEC translation;
    NUVEC negative_pivot;
    int component;
    if ((first->flags & 1) || (second->flags & 1) || (flags & NUJOINTANIM_ROTATE)) {
        for (component = 3; component <= 5; ++component) {
            if (first->set[component] != NULL) {
                r0[component - 3] = NuAnimCurveCalcVal2(first->set[component], first_time);
            } else {
                r0[component - 3] = first->constants[component];
            }
            if (second->set[component] != NULL) {
                r1[component - 3] = NuAnimCurveCalcVal2(second->set[component], second_time);
            } else {
                r1[component - 3] = second->constants[component];
            }
        }
        r0[0] -= (r0[0] - r1[0] > 3.1415927f) * 6.2831855f;
        r1[0] -= (r1[0] - r0[0] > 3.1415927f) * 6.2831855f;
        r0[1] -= (r0[1] - r1[1] > 3.1415927f) * 6.2831855f;
        r1[1] -= (r1[1] - r0[1] > 3.1415927f) * 6.2831855f;
        r0[2] -= (r0[2] - r1[2] > 3.1415927f) * 6.2831855f;
        r1[2] -= (r1[2] - r0[2] > 3.1415927f) * 6.2831855f;
        r[0] = r0[0] * inverse_blend + r1[0] * blend;
        r[1] = r0[1] * inverse_blend + r1[1] * blend;
        r[2] = r0[2] * inverse_blend + r1[2] * blend;
        if (flags & NUJOINTANIM_ROTATE) {
            r[0] += offset->rx;
            r[1] += offset->ry;
            r[2] += offset->rz;
            angles.x = (int)(r[0] * 10430.378f);
            angles.y = (int)(r[1] * 10430.378f);
            angles.z = (int)(r[2] * 10430.378f);
            if (flags & NUJOINTANIM_APPLY_X_ROTATE_LIMITS) {
                angles.x &= 0xffff;
                if (angles.x >= 32768) {
                    angles.x -= 65536;
                }
                if (angles.x > offset->max_rx) {
                    angles.x = offset->max_rx;
                } else if (angles.x < offset->min_rx) {
                    angles.x = offset->min_rx;
                }
            }
            if (flags & NUJOINTANIM_APPLY_Y_ROTATE_LIMITS) {
                angles.y &= 0xffff;
                if (angles.y >= 32768) {
                    angles.y -= 65536;
                }
                if (angles.y > offset->max_ry) {
                    angles.y = offset->max_ry;
                } else if (angles.y < offset->min_ry) {
                    angles.y = offset->min_ry;
                }
            }
            if (flags & NUJOINTANIM_APPLY_Z_ROTATE_LIMITS) {
                angles.z &= 0xffff;
                if (angles.z >= 32768) {
                    angles.z -= 65536;
                }
                if (angles.z > offset->max_rz) {
                    angles.z = offset->max_rz;
                } else if (angles.z < offset->min_rz) {
                    angles.z = offset->min_rz;
                }
            }
        } else {
            angles.x = (int)(r[0] * 10430.378f);
            angles.y = (int)(r[1] * 10430.378f);
            angles.z = (int)(r[2] * 10430.378f);
        }
        NuMtxSetRotateXYZVU0(T, &angles);
    } else {
        NuMtxSetIdentity(T);
    }
    if ((first->flags & 0x20) || (second->flags & 0x20)) {
        NuMtxMulRVU0(T, T, &jointdata->orient);
    }
    if ((first->flags & 8) || (second->flags & 8) || (flags & NUJOINTANIM_SCALE)) {
        for (component = 6; component <= 8; ++component) {
            if (first->set[component] != NULL) {
                s0[component - 6] = NuAnimCurveCalcVal2(first->set[component], first_time);
            } else {
                s0[component - 6] = first->constants[component];
            }
            if (second->set[component] != NULL) {
                s1[component - 6] = NuAnimCurveCalcVal2(second->set[component], second_time);
            } else {
                s1[component - 6] = second->constants[component];
            }
        }
        scale->x = blend * s0[0] + inverse_blend * s1[0];
        scale->y = blend * s0[1] + inverse_blend * s1[1];
        scale->z = blend * s0[2] + inverse_blend * s1[2];
        if (flags & NUJOINTANIM_SCALE) {
            scale->x += offset->sx;
            scale->y += offset->sy;
            scale->z += offset->sz;
        }
        NuMtxPreScaleVU0(T, scale);
        scale->x *= parentscale->x;
        scale->y *= parentscale->y;
        scale->z *= parentscale->z;
    } else {
        *scale = *parentscale;
    }
    if ((first->flags | second->flags) & 0x10) {
        NUVEC inverse_scale;

        if (parentscale->x != 0.0f && parentscale->y != 0.0f && parentscale->z != 0.0f) {
            inverse_scale.x = 1.0f / parentscale->x;
            inverse_scale.y = 1.0f / parentscale->y;
            inverse_scale.z = 1.0f / parentscale->z;
        } else {
            inverse_scale.x = 0.0f;
            inverse_scale.y = 0.0f;
            inverse_scale.z = 0.0f;
        }
        NuMtxScaleVU0(T, &inverse_scale);
        scale->x *= inverse_scale.x;
        scale->y *= inverse_scale.y;
        scale->z *= inverse_scale.z;
    }
    for (component = 0; component <= 2; ++component) {
        if (first->set[component] != NULL) {
            (&translation.x)[component] = NuAnimCurveCalcVal2(first->set[component], first_time) * inverse_blend;
        } else {
            (&translation.x)[component] = first->constants[component] * inverse_blend;
        }
        if (second->set[component] != NULL) {
            (&translation.x)[component] += NuAnimCurveCalcVal2(second->set[component], second_time) * blend;
        } else {
            (&translation.x)[component] += second->constants[component] * blend;
        }
    }
    if (flags & NUJOINTANIM_TRANSLATE) {
        translation.x += offset->tx;
        translation.y += offset->ty;
        translation.z += offset->tz;
    }
    NuMtxTranslate(T, &translation);
    if (jointdata->flags & 8) {
        NuMtxPreTranslate(T, &jointdata->locator_offset);
        negative_pivot.x = -jointdata->locator_offset.x;
        negative_pivot.y = -jointdata->locator_offset.y;
        negative_pivot.z = -jointdata->locator_offset.z;
        NuMtxTranslate(T, &negative_pivot);
    }
    T->_02 = -T->_02;
    T->_12 = -T->_12;
    T->_20 = -T->_20;
    T->_21 = -T->_21;
    T->_23 = -T->_23;
    T->_32 = -T->_32;
}

/* Blends a joint's transform between two curve sets into T: rotation, orientation, scale
 * and translation, each with offset's procedural part. trans1 and trans2 get the two
 * translations and loc_off where the locator ends up. Mirrored in z. */
void NuAnimCurve2SetApplyBlendToJoint2TransLoc(NUANIMCURVE2 *curves1, char *curveflags1, char curvesetflags1, NUANIMTIME *atime1,
                                               NUANIMCURVE2 *curves2, char *curveflags2, char curvesetflags2, NUANIMTIME *atime2,
                                               float blend, NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T,
                                               NUJOINTANIM *offset, NUVEC *trans1, NUVEC *trans2, NUVEC *loc_off) {
    float omblend = 1.0f - blend;
    char procanim_flags;
    int i;
    float r1[3];
    float r2[3];
    float r[3];
    float t[3];
    NUANGVEC rf;
    NUVEC lo;

    if (trans1 != NULL) {
        FUN_00563ed0(trans1);
    }
    if (trans2 != NULL) {
        FUN_00563ed0(trans2);
    }
    if (loc_off != NULL) {
        FUN_00563ed0(loc_off);
    }
    if (offset != NULL) {
        procanim_flags = offset->flags;
    } else {
        procanim_flags = 0;
    }
    if ((curvesetflags1 & 1) || (curvesetflags2 & 1) || (procanim_flags & NUJOINTANIM_ROTATE)) {
        for (i = 3; i <= 5; i++) {
            r1[i - 3] = curveflags1[i] == 0 ? curves1[i].data.constant : (NuAnimCurve2CalcValEx(&curves1[i], atime1, curveflags1[i]));
            r2[i - 3] = curveflags2[i] == 0 ? curves2[i].data.constant : (NuAnimCurve2CalcValEx(&curves2[i], atime2, curveflags2[i]));
        }
        r1[0] -= (r1[0] - r2[0] > 3.1415927f) * 6.2831855f;
        r2[0] -= (r2[0] - r1[0] > 3.1415927f) * 6.2831855f;
        r1[1] -= (r1[1] - r2[1] > 3.1415927f) * 6.2831855f;
        r2[1] -= (r2[1] - r1[1] > 3.1415927f) * 6.2831855f;
        r1[2] -= (r1[2] - r2[2] > 3.1415927f) * 6.2831855f;
        r2[2] -= (r2[2] - r1[2] > 3.1415927f) * 6.2831855f;
        r[0] = r1[0] * omblend + r2[0] * blend;
        r[1] = r1[1] * omblend + r2[1] * blend;
        r[2] = r1[2] * omblend + r2[2] * blend;
        if (procanim_flags & NUJOINTANIM_ROTATE) {
            r[0] += offset->rx;
            r[1] += offset->ry;
            r[2] += offset->rz;
            rf.x = r[0] * 10430.378f;
            rf.y = r[1] * 10430.378f;
            rf.z = r[2] * 10430.378f;
            if (procanim_flags & NUJOINTANIM_APPLY_X_ROTATE_LIMITS) {
                rf.x &= 0xffff;
                if (rf.x >= 0x8000) {
                    rf.x -= 0x10000;
                }
                if (rf.x > offset->max_rx) {
                    rf.x = offset->max_rx;
                } else if (rf.x < offset->min_rx) {
                    rf.x = offset->min_rx;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Y_ROTATE_LIMITS) {
                rf.y &= 0xffff;
                if (rf.y >= 0x8000) {
                    rf.y -= 0x10000;
                }
                if (rf.y > offset->max_ry) {
                    rf.y = offset->max_ry;
                } else if (rf.y < offset->min_ry) {
                    rf.y = offset->min_ry;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Z_ROTATE_LIMITS) {
                rf.z &= 0xffff;
                if (rf.z >= 0x8000) {
                    rf.z -= 0x10000;
                }
                if (rf.z > offset->max_rz) {
                    rf.z = offset->max_rz;
                } else if (rf.z < offset->min_rz) {
                    rf.z = offset->min_rz;
                }
            }
        } else {
            rf.x = r[0] * 10430.378f;
            rf.y = r[1] * 10430.378f;
            rf.z = r[2] * 10430.378f;
        }
        NuMtxSetRotateXYZVU0(T, &rf);
    } else {
        NuMtxSetIdentity(T);
    }
    if ((curvesetflags1 & 0x20) || (curvesetflags2 & 0x20)) {
        NuMtxMulRVU0(T, T, &jointdata->orient);
    }
    if ((curvesetflags1 & 8) || (curvesetflags2 & 8) || (procanim_flags & NUJOINTANIM_SCALE)) {
        float s1[3];
        float s2[3];

        for (i = 6; i <= 8; i++) {
            s1[i - 6] = curveflags1[i] == 0 ? curves1[i].data.constant : (NuAnimCurve2CalcValEx(&curves1[i], atime1, curveflags1[i]));
            s2[i - 6] = curveflags2[i] == 0 ? curves2[i].data.constant : (NuAnimCurve2CalcValEx(&curves2[i], atime2, curveflags2[i]));
        }
        scale->x = s1[0] * omblend + s2[0] * blend;
        scale->y = s1[1] * omblend + s2[1] * blend;
        scale->z = s1[2] * omblend + s2[2] * blend;
        if (procanim_flags & NUJOINTANIM_SCALE) {
            scale->x += offset->sx;
            scale->y += offset->sy;
            scale->z += offset->sz;
        }
        NuMtxPreScaleVU0(T, scale);
        scale->x *= parentscale->x;
        scale->y *= parentscale->y;
        scale->z *= parentscale->z;
    } else {
        *scale = *parentscale;
    }
    if ((curvesetflags1 | curvesetflags2) & 0x10) {
        NUVEC inv_scale;

        if (parentscale->x == 0.0f || parentscale->y == 0.0f || parentscale->z == 0.0f) {
            inv_scale.x = 0.0f;
            inv_scale.y = 0.0f;
            inv_scale.z = 0.0f;
        } else {
            inv_scale.x = 1.0f / parentscale->x;
            inv_scale.y = 1.0f / parentscale->y;
            inv_scale.z = 1.0f / parentscale->z;
        }
        NuMtxScaleVU0(T, &inv_scale);
        scale->x *= inv_scale.x;
        scale->y *= inv_scale.y;
        scale->z *= inv_scale.z;
    }
    for (i = 0; i <= 2; i++) {
        float tt1;
        float tt2;

        tt1 = curveflags1[i] == 0 ? curves1[i].data.constant : (NuAnimCurve2CalcValEx(&curves1[i], atime1, curveflags1[i]));
        tt2 = curveflags2[i] == 0 ? curves2[i].data.constant : (NuAnimCurve2CalcValEx(&curves2[i], atime2, curveflags2[i]));
        if (trans1 != NULL) {
            (&trans1->x)[i] = i == 2 ? -tt1 : tt1;
        }
        if (trans2 != NULL) {
            float *out = &trans2->x + i;
            if (i == 2) {
                *out = -tt2;
            } else {
                *out = tt2;
            }
        }
        t[i] = tt1 * omblend + tt2 * blend;
    }
    if (procanim_flags & NUJOINTANIM_TRANSLATE) {
        t[0] += offset->tx;
        t[1] += offset->ty;
        t[2] += offset->tz;
    }
    NuMtxTranslate(T, (NUVEC *)t);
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
}

void NuAnimCurve2SetApplyBlendToJoint2(NUANIMCURVE2 *curves1, char *curveflags1, char curvesetflags1, NUANIMTIME *atime1,
                                       NUANIMCURVE2 *curves2, char *curveflags2, char curvesetflags2, NUANIMTIME *atime2, float blend,
                                       NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset) {
    NuAnimCurve2SetApplyBlendToJoint2TransLoc(curves1, curveflags1, curvesetflags1, atime1, curves2, curveflags2, curvesetflags2, atime2,
                                              blend, jointdata, scale, parentscale, T, offset, NULL, NULL, NULL);
}

/* Builds a joint's transform from a curve set and offset's procedural part. Mirrored in z. */
void NuAnimCurveSetApplyToJoint2(NUANIMCURVESET *animcurveset, NUANIMTIME *atime, NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale,
                                 NUMTX *T, NUJOINTANIM *offset) {
    NUVEC t;
    NUVEC r;
    NUVEC lo;
    NUANGVEC rf;
    char procanim_flags;

    if (offset != NULL) {
        procanim_flags = offset->flags;
    } else {
        procanim_flags = 0;
    }
    if ((animcurveset->flags & 1) || (procanim_flags & NUJOINTANIM_ROTATE)) {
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
        } else {
            FUN_00563ed0(&r);
        }
        if (procanim_flags & NUJOINTANIM_ROTATE) {
            r.x += offset->rx;
            r.y += offset->ry;
            r.z += offset->rz;
            rf.x = r.x * 10430.378f;
            rf.y = r.y * 10430.378f;
            rf.z = r.z * 10430.378f;
            if (procanim_flags & NUJOINTANIM_APPLY_X_ROTATE_LIMITS) {
                rf.x &= 0xffff;
                if (rf.x >= 0x8000) {
                    rf.x -= 0x10000;
                }
                if (rf.x > offset->max_rx) {
                    rf.x = offset->max_rx;
                } else if (rf.x < offset->min_rx) {
                    rf.x = offset->min_rx;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Y_ROTATE_LIMITS) {
                rf.y &= 0xffff;
                if (rf.y >= 0x8000) {
                    rf.y -= 0x10000;
                }
                if (rf.y > offset->max_ry) {
                    rf.y = offset->max_ry;
                } else if (rf.y < offset->min_ry) {
                    rf.y = offset->min_ry;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Z_ROTATE_LIMITS) {
                rf.z &= 0xffff;
                if (rf.z >= 0x8000) {
                    rf.z -= 0x10000;
                }
                if (rf.z > offset->max_rz) {
                    rf.z = offset->max_rz;
                } else if (rf.z < offset->min_rz) {
                    rf.z = offset->min_rz;
                }
            }
        } else {
            rf.x = r.x * 10430.378f;
            rf.y = r.y * 10430.378f;
            rf.z = r.z * 10430.378f;
        }
        NuMtxSetRotateXYZVU0(T, &rf);
    } else {
        NuMtxSetIdentity(T);
    }
    if (animcurveset->flags & 0x20) {
        NuMtxMulRVU0(T, T, &jointdata->orient);
    }
    if ((animcurveset->flags & 8) || (procanim_flags & NUJOINTANIM_SCALE)) {
        if (animcurveset->flags & 8) {
            if (animcurveset->set[6] != NULL) {
                scale->x = NuAnimCurveCalcVal2(animcurveset->set[6], atime);
            } else {
                scale->x = animcurveset->constants[6];
            }
            if (animcurveset->set[7] != NULL) {
                scale->y = NuAnimCurveCalcVal2(animcurveset->set[7], atime);
            } else {
                scale->y = animcurveset->constants[7];
            }
            if (animcurveset->set[8] != NULL) {
                scale->z = NuAnimCurveCalcVal2(animcurveset->set[8], atime);
            } else {
                scale->z = animcurveset->constants[8];
            }
        } else {
            FUN_00563ed0(scale);
        }
        if (procanim_flags & NUJOINTANIM_SCALE) {
            scale->x += offset->sx;
            scale->y += offset->sy;
            scale->z += offset->sz;
        }
        NuMtxPreScaleVU0(T, scale);
        scale->x *= parentscale->x;
        scale->y *= parentscale->y;
        scale->z *= parentscale->z;
    } else {
        *scale = *parentscale;
    }
    if (animcurveset->flags & 0x10) {
        NUVEC inv_scale;

        if (parentscale->x == 0.0f || parentscale->y == 0.0f || parentscale->z == 0.0f) {
            inv_scale.x = 0.0f;
            inv_scale.y = 0.0f;
            inv_scale.z = 0.0f;
        } else {
            inv_scale.x = 1.0f / parentscale->x;
            inv_scale.y = 1.0f / parentscale->y;
            inv_scale.z = 1.0f / parentscale->z;
        }
        NuMtxScaleVU0(T, &inv_scale);
        scale->x *= inv_scale.x;
        scale->y *= inv_scale.y;
        scale->z *= inv_scale.z;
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
    if (procanim_flags & NUJOINTANIM_TRANSLATE) {
        t.x += offset->tx;
        t.y += offset->ty;
        t.z += offset->tz;
    }
    NuMtxTranslate(T, &t);
    if (jointdata->flags & 8) {
        NuMtxPreTranslate(T, &jointdata->locator_offset);
        lo.x = -jointdata->locator_offset.x;
        lo.y = -jointdata->locator_offset.y;
        lo.z = -jointdata->locator_offset.z;
        NuMtxTranslate(T, &lo);
    }
    T->_02 = -T->_02;
    T->_12 = -T->_12;
    T->_20 = -T->_20;
    T->_21 = -T->_21;
    T->_23 = -T->_23;
    T->_32 = -T->_32;
}

/* Builds a joint's matrix T from packed curves plus the procedural offset: rotation
 * (with the offset's limits), the joint's orientation (flag 0x20), scale (into scale,
 * then by parentscale; flag 0x10 undoes the parent's scale) and translation. trans1
 * gets the curves' translation and loc_off where the locator ends up. Mirrored in z. */
void NuAnimCurve2SetApplyToJointTransLoc(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime,
                                         NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset,
                                         NUVEC *trans1, NUVEC *loc_off) {
    NUVEC t;
    NUVEC r;
    NUVEC lo;
    NUANGVEC rf;
    char procanim_flags;

    if (trans1 != NULL) {
        FUN_00563ed0(trans1);
    }
    if (loc_off != NULL) {
        FUN_00563ed0(loc_off);
    }
    if (offset != NULL) {
        procanim_flags = offset->flags;
    } else {
        procanim_flags = 0;
    }
    if ((curvesetflags & 1) || (procanim_flags & NUJOINTANIM_ROTATE)) {
        if (curvesetflags & 1) {
            r.x = curveflags[3] == 0 ? animcurveset[3].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[3], atime, curveflags[3]));
            r.y = curveflags[4] == 0 ? animcurveset[4].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[4], atime, curveflags[4]));
            r.z = curveflags[5] == 0 ? animcurveset[5].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[5], atime, curveflags[5]));
        } else {
            FUN_00563ed0(&r);
        }
        if (procanim_flags & NUJOINTANIM_ROTATE) {
            r.x += offset->rx;
            r.y += offset->ry;
            r.z += offset->rz;
            rf.x = r.x * 10430.378f;
            rf.y = r.y * 10430.378f;
            rf.z = r.z * 10430.378f;
            if (procanim_flags & NUJOINTANIM_APPLY_X_ROTATE_LIMITS) {
                rf.x &= 0xffff;
                if (rf.x >= 0x8000) {
                    rf.x -= 0x10000;
                }
                if (rf.x > offset->max_rx) {
                    rf.x = offset->max_rx;
                } else if (rf.x < offset->min_rx) {
                    rf.x = offset->min_rx;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Y_ROTATE_LIMITS) {
                rf.y &= 0xffff;
                if (rf.y >= 0x8000) {
                    rf.y -= 0x10000;
                }
                if (rf.y > offset->max_ry) {
                    rf.y = offset->max_ry;
                } else if (rf.y < offset->min_ry) {
                    rf.y = offset->min_ry;
                }
            }
            if (procanim_flags & NUJOINTANIM_APPLY_Z_ROTATE_LIMITS) {
                rf.z &= 0xffff;
                if (rf.z >= 0x8000) {
                    rf.z -= 0x10000;
                }
                if (rf.z > offset->max_rz) {
                    rf.z = offset->max_rz;
                } else if (rf.z < offset->min_rz) {
                    rf.z = offset->min_rz;
                }
            }
        } else {
            rf.x = r.x * 10430.378f;
            rf.y = r.y * 10430.378f;
            rf.z = r.z * 10430.378f;
        }
        NuMtxSetRotateXYZVU0(T, &rf);
    } else {
        NuMtxSetIdentity(T);
    }
    if (curvesetflags & 0x20) {
        NuMtxMulRVU0(T, T, &jointdata->orient);
    }
    if ((curvesetflags & 8) || (procanim_flags & NUJOINTANIM_SCALE)) {
        if (curvesetflags & 8) {
            scale->x = curveflags[6] == 0 ? animcurveset[6].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[6], atime, curveflags[6]));
            scale->y = curveflags[7] == 0 ? animcurveset[7].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[7], atime, curveflags[7]));
            scale->z = curveflags[8] == 0 ? animcurveset[8].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[8], atime, curveflags[8]));
        } else {
            FUN_00563ed0(scale);
        }
        if (procanim_flags & NUJOINTANIM_SCALE) {
            scale->x += offset->sx;
            scale->y += offset->sy;
            scale->z += offset->sz;
        }
        NuMtxPreScaleVU0(T, scale);
        scale->x *= parentscale->x;
        scale->y *= parentscale->y;
        scale->z *= parentscale->z;
    } else {
        *scale = *parentscale;
    }
    if (curvesetflags & 0x10) {
        NUVEC inv_scale;

        if (parentscale->x == 0.0f || parentscale->y == 0.0f || parentscale->z == 0.0f) {
            inv_scale.x = 0.0f;
            inv_scale.y = 0.0f;
            inv_scale.z = 0.0f;
        } else {
            inv_scale.x = 1.0f / parentscale->x;
            inv_scale.y = 1.0f / parentscale->y;
            inv_scale.z = 1.0f / parentscale->z;
        }
        NuMtxScaleVU0(T, &inv_scale);
        scale->x *= inv_scale.x;
        scale->y *= inv_scale.y;
        scale->z *= inv_scale.z;
    }
    t.x = curveflags[0] == 0 ? animcurveset[0].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[0], atime, curveflags[0]));
    t.y = curveflags[1] == 0 ? animcurveset[1].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[1], atime, curveflags[1]));
    t.z = curveflags[2] == 0 ? animcurveset[2].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[2], atime, curveflags[2]));
    if (trans1 != NULL) {
        trans1->x = t.x;
        trans1->y = t.y;
        trans1->z = -t.z;
    }
    if (procanim_flags & NUJOINTANIM_TRANSLATE) {
        t.x += offset->tx;
        t.y += offset->ty;
        t.z += offset->tz;
    }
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
}

/* NuAnimCurve2SetApplyToJointTransLoc without the translation and locator offsets. */
void NuAnimCurve2SetApplyToJoint(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime,
                                 NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset) {
    NuAnimCurve2SetApplyToJointTransLoc(animcurveset, curveflags, curvesetflags, atime, jointdata, scale, parentscale, T, offset, NULL,
                                        NULL);
}

/* Builds a joint's transform from a curve set that only rotates: the translation is
 * constant and the scale the parent's. Mirrored in z. */
void NuAnimCurveSetApplyToJointBasic(NUANIMCURVESET *animcurveset, NUANIMTIME *atime, NUJOINTDATA *jointdata, NUVEC *scale,
                                     NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset) {
    NUVEC r;
    NUANGVEC rf;
    char procanim_flags;

    if (offset != NULL) {
        procanim_flags = offset->flags;
    } else {
        procanim_flags = 0;
    }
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
    if (procanim_flags & NUJOINTANIM_ROTATE) {
        r.x += offset->rx;
        r.y += offset->ry;
        r.z += offset->rz;
        rf.x = r.x * 10430.378f;
        rf.y = r.y * 10430.378f;
        rf.z = r.z * 10430.378f;
        if (procanim_flags & NUJOINTANIM_APPLY_X_ROTATE_LIMITS) {
            rf.x &= 0xffff;
            if (rf.x >= 0x8000) {
                rf.x -= 0x10000;
            }
            if (rf.x > offset->max_rx) {
                rf.x = offset->max_rx;
            } else if (rf.x < offset->min_rx) {
                rf.x = offset->min_rx;
            }
        }
        if (procanim_flags & NUJOINTANIM_APPLY_Y_ROTATE_LIMITS) {
            rf.y &= 0xffff;
            if (rf.y >= 0x8000) {
                rf.y -= 0x10000;
            }
            if (rf.y > offset->max_ry) {
                rf.y = offset->max_ry;
            } else if (rf.y < offset->min_ry) {
                rf.y = offset->min_ry;
            }
        }
        if (procanim_flags & NUJOINTANIM_APPLY_Z_ROTATE_LIMITS) {
            rf.z &= 0xffff;
            if (rf.z >= 0x8000) {
                rf.z -= 0x10000;
            }
            if (rf.z > offset->max_rz) {
                rf.z = offset->max_rz;
            } else if (rf.z < offset->min_rz) {
                rf.z = offset->min_rz;
            }
        }
    } else {
        rf.x = r.x * 10430.378f;
        rf.y = r.y * 10430.378f;
        rf.z = r.z * 10430.378f;
    }
    NuMtxSetRotateXYZVU0(T, &rf);
    if (animcurveset->flags & 0x20) {
        NuMtxMulRVU0(T, T, &jointdata->orient);
    }
    T->_30 = animcurveset->constants[0];
    T->_31 = animcurveset->constants[1];
    T->_32 = animcurveset->constants[2];
    if (procanim_flags & NUJOINTANIM_TRANSLATE) {
        T->_30 += offset->tx;
        T->_31 += offset->ty;
        T->_32 += offset->tz;
    }
    *scale = *parentscale;
    T->_02 = -T->_02;
    T->_12 = -T->_12;
    T->_20 = -T->_20;
    T->_21 = -T->_21;
    T->_23 = -T->_23;
    T->_32 = -T->_32;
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

/* As NuAnimCurveSetApplyToMatrix for the packed curves: curveflags gives each curve's
 * key type, 0 for a constant. */
void NuAnimCurve2SetApplyToMatrix(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime, NUMTX *T) {
    NUVEC t;
    NUVEC r;
    NUANGVEC rf;
    NUVEC scale;

    if (curvesetflags & 1) {
        r.x = curveflags[3] == 0 ? animcurveset[3].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[3], atime, curveflags[3]));
        r.y = curveflags[4] == 0 ? animcurveset[4].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[4], atime, curveflags[4]));
        r.z = curveflags[5] == 0 ? animcurveset[5].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[5], atime, curveflags[5]));
        rf.x = r.x * 10430.378f;
        rf.y = r.y * 10430.378f;
        rf.z = r.z * 10430.378f;
        NuMtxSetRotateXYZVU0(T, &rf);
    } else {
        NuMtxSetIdentity(T);
    }
    if (curvesetflags & 8) {
        scale.x = curveflags[6] == 0 ? animcurveset[6].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[6], atime, curveflags[6]));
        scale.y = curveflags[7] == 0 ? animcurveset[7].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[7], atime, curveflags[7]));
        scale.z = curveflags[8] == 0 ? animcurveset[8].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[8], atime, curveflags[8]));
        NuMtxPreScaleVU0(T, &scale);
    }
    t.x = curveflags[0] == 0 ? animcurveset[0].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[0], atime, curveflags[0]));
    t.y = curveflags[1] == 0 ? animcurveset[1].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[1], atime, curveflags[1]));
    t.z = curveflags[2] == 0 ? animcurveset[2].data.constant : (NuAnimCurve2CalcValEx(&animcurveset[2], atime, curveflags[2]));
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

int NuIsPaused(void) {
    return nu2api_paused;
}

/* Relocates a loaded file's data and returns it. 'ANI5' files carry a pointer block,
 * 'ANI3'/'ANI4' fix themselves up, and version 2 is relocated by the address it was
 * saved at (the header then records the file size and its new address). */

void NuFrameTimeSet(float time) {
    nu2api_frametime = time;
}

float NuFrameTime(void) {
    return nu2api_frametime;
}

void NuAnimDataChunkDestroy(NUANIMDATACHUNK *chunk) {
    int destroy_curves = chunk->curves == NULL;
    int i;

    for (i = 0; i < chunk->numnodes; i++) {
        if (chunk->animcurvesets[i] != NULL) {
            NuAnimCurveSetDestroy(chunk->animcurvesets[i], destroy_curves);
        }
    }
    if (chunk->keys != NULL) {
        NuMemFreeFn(chunk->keys, ".\\nuanim.c", 896);
    }
    if (chunk->curves != NULL) {
        NuMemFreeFn(chunk->curves, ".\\nuanim.c", 898);
    }
    if (chunk->animcurvesets != NULL) {
        NuMemFreeFn(chunk->animcurvesets, ".\\nuanim.c", 901);
    }
    NuMemFreeFn(chunk, ".\\nuanim.c", 903);
}

NUANIMDATA *NuAnimDataLoad(char *file) {
    NUANIMDATA *animdata = NULL;
    NUFILE fh;

    NuError("Obsolete - do not use!!!");
    while (1) {
    }
    fh = NuFileOpen(file, NUFILE_READ);
    if (fh != 0) {
        animdata = NuAnimDataRead(fh);
        NuFileClose(fh);
    } else {
        NuError("NuAnimLoad : Failed to open animation file %s!", file);
    }
    return animdata;
}

NUANIMDATA *NuAnimDataLoadBuff(char *file, VARIPTR *buff, VARIPTR *endbuff) {
    int fsize;
    NUANIMDATAHDR *animhdr;

    buff->intaddr = (buff->intaddr + 15) & ~15;
    fsize = NuFileLoadBuffer(file, buff->voidptr, (int)(endbuff->intaddr - buff->intaddr));
    if (fsize <= 0) {
        NuError("Could not read from <%s>, either file is not there or the buffer may be full", file);
    }
    animhdr = buff->voidptr;
    if (animhdr->version == 2) {
        NuError("NuAnimDataLoadBuff: Is in new format, expecting old format.");
    }
    buff->intaddr += fsize;
    animhdr->address_offset = (int)animhdr - animhdr->address_offset;
    animhdr->animdata = NuAnimDataFixPtrs(animhdr->animdata, animhdr->address_offset);
    return animhdr->animdata;
}

NUANIMDATA2 *NuAnimData2Fixup(int fsize, NUANIMDATAHDR **animhdr) {
    NUANIMDATAHDR *hdr;
    int Version;
    int offset;

    hdr = *animhdr;
    Version = hdr->version;
    if (Version == 'ANI3' || Version == 'ANI4') {
        ANI_FixUpAddrs((ANI3_ANIMHEADER *)hdr, (int)hdr);
        return (NUANIMDATA2 *)hdr;
    }
    if (Version != 2) {
        NuError("NuAnimDataLoadBuff: Is in old format, expecting new format.");
    }
    hdr->version = fsize;
    offset = (int)*animhdr - (*animhdr)->address_offset;
    (*animhdr)->animdata = NuAnimData2FixPtrs((*animhdr)->animdata, offset, 0);
    (*animhdr)->address_offset = (int)*animhdr;
    return (*animhdr)->animdata;
}

/* Moves an animation file's data to the next 16 aligned place of buff and fixes its
 * pointers for there; animhdr is set to the copy. */
NUANIMDATA2 *NuAnimData2Relocate(NUANIMDATAHDR **animhdr, VARIPTR *buff) {
    int offset;

    if ((*animhdr)->version >= 'ANI4' && (*animhdr)->version <= 'ANI5') {
        ANI3_ANIMHEADER *old = (ANI3_ANIMHEADER *)*animhdr;
        ANI3_ANIMHEADER *AHdr;
        int size;

        size = NuAnimGetAnimDataSizeANI3(old);
        AHdr = (ANI3_ANIMHEADER *)((buff->intaddr + 15) & ~15);
        buff->intaddr = ((buff->intaddr + 15) & ~15) + size;
        *animhdr = (NUANIMDATAHDR *)AHdr;
        memcpy(AHdr, old, size);
        NuAnimRelocatePtrsANI3(AHdr, (int)AHdr - (int)old);
        return (NUANIMDATA2 *)AHdr;
    }
    buff->intaddr = (buff->intaddr + 15) & ~15;
    memcpy(buff->voidptr, *animhdr, (*animhdr)->version);
    *animhdr = buff->voidptr;
    buff->intaddr += (*animhdr)->version;
    offset = (int)*animhdr - (*animhdr)->address_offset;
    (*animhdr)->animdata = NuAnimData2FixPtrs((*animhdr)->animdata, offset, 0);
    (*animhdr)->address_offset = (int)*animhdr;
    return (*animhdr)->animdata;
}

NUANIMCURVE *NuAnimCurveRead(NUFILE fh) {
    NUANIMCURVE *curve = NULL;
    unsigned int i;

    if (NuFileReadInt(fh) != 0) {
        curve = NuAnimCurveCreate(NuFileReadInt(fh));
        curve->mask = NuFileReadInt(fh);
        for (i = 0; i < curve->numkeys; i++) {
            NuAnimKeyRead(fh, &curve->animkeys[i]);
        }
        curve->flags = NuFileReadInt(fh);
    }
    return curve;
}

void NuAnimDataDestroy(NUANIMDATA *animdata) {
    int i;

    for (i = 0; i < animdata->nchunks; i++) {
        NuAnimDataChunkDestroy(animdata->chunks[i]);
    }
    if (animdata->node_name != NULL) {
        NuMemFreeFn(animdata->node_name, ".\\nuanim.c", 867);
    }
    NuMemFreeFn(animdata, ".\\nuanim.c", 869);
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

NUANIMDATA2 *NuAnimData2LoadBuffFromPAK(void *data, int size) {
    int use_autoptr_load = 0;
    NUANIMDATAHDR *animhdr;
    void *buffer = data;

    if (size == 0) {
        return NULL;
    }
    if (((NUANIMDATAHDR *)buffer)->address_offset == 'ANI5') {
        use_autoptr_load = 1;
        buffer = NuPtrBlockFix(buffer);
    }
    animhdr = buffer;
    if (!use_autoptr_load) {
        return NuAnimData2Fixup(size, &animhdr);
    }
    return buffer;
}

NUANIMDATA2 *NuAnimData2LoadBuff(char *file, VARIPTR *buff, VARIPTR *endbuff) {
    NUANIMDATAHDR *animhdr;

    return NuAnimData2LoadBuffEx(file, buff, endbuff, &animhdr);
}
