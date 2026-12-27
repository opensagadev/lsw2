#ifndef NUANIM_H
#define NUANIM_H

#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"
#include "nu2api/nu3d/nurndr.h"

typedef struct nujointdata_s {
    NUMTX orient;
    NUVEC locator_offset;
    char *name;
    unsigned char parent_ix;
    char flags;
    char pad[14];
} NUJOINTDATA;

/* Procedural offsets added to a joint's animation, with rotation limits. */
struct nujointanim_s {
    float rx;
    float ry;
    float rz;
    float tx;
    float ty;
    float tz;
    float sx;
    float sy;
    float sz;
    i16 max_rx;
    i16 max_ry;
    i16 max_rz;
    i16 min_rx;
    i16 min_ry;
    i16 min_rz;
    unsigned char joint_id;
    unsigned char flags;
    unsigned char pad[2];
};

enum {
    NUJOINTANIM_ROTATE = 1,
    NUJOINTANIM_TRANSLATE = 2,
    NUJOINTANIM_SCALE = 4,
    NUJOINTANIM_APPLY_X_ROTATE_LIMITS = 8,
    NUJOINTANIM_APPLY_Y_ROTATE_LIMITS = 16,
    NUJOINTANIM_APPLY_Z_ROTATE_LIMITS = 32
};

typedef enum NUANIMKEYTYPES_e {
    NUANIMKEYTYPE_NONE = 0,
    NUANIMKEYTYPE_BIG = 1,
    NUANIMKEYTYPE_SMALL = 2,
    NUANIMKEYTYPE_INTEGER = 3,
    NUANIMKEYTYPE_BOOLEAN = 4,
    NUANIMKEYTYPE_INTERMEDIATE = 5,
    NUANIMKEYTYPE_INTERMEDIATE_TIMESCALE = 6
} NUANIMKEYTYPES;

typedef struct nuanimkey_s {
    float time;
    float dtime;
    float c;
    float d;
} NUANIMKEY;

typedef struct nuanimcurve_s {
    unsigned int mask;
    NUANIMKEY *animkeys;
    unsigned int numkeys;
    unsigned int flags;
} NUANIMCURVE;

typedef struct nuanimcurveset_s {
    int flags;
    float *constants;
    NUANIMCURVE **set;
    char ncurves;
    char pad[3];
} NUANIMCURVESET;

typedef struct nuanimdatachunk_s {
    int numnodes;
    int num_valid_animcurvesets;
    NUANIMCURVESET **animcurvesets;
    NUANIMKEY *keys;
    NUANIMCURVE *curves;
} NUANIMDATACHUNK;

typedef struct nuanimdata_s {
    float time;
    char *node_name;
    int nchunks;
    NUANIMDATACHUNK **chunks;
} NUANIMDATA;

/* Packed key formats for NUANIMCURVE2 data. */
typedef struct NUANIMKEYBIG_s {
    float time;
    float dtime;
    float val;
    float grad;
} NUANIMKEYBIG;

typedef struct NUANIMKEYSMALL_s {
    i16 val;
    char grad;
    unsigned char time;
} NUANIMKEYSMALL;

typedef struct NUANIMKEYINTERMEDIATE_s {
    i16 val;
    char grad;
    u16 time;
} NUANIMKEYINTERMEDIATE;

typedef struct NUANIMKEYINTEGER_s {
    float val;
    float time;
} NUANIMKEYINTEGER;

typedef struct nuanimcurvedata_s {
    unsigned int *mask;
    u16 *key_ixs;
    void *key_array;
} NUANIMCURVEDATA;

typedef struct nuanimcurve2_s {
    union {
        float constant;
        NUANIMCURVEDATA *curvedata;
    } data;
} NUANIMCURVE2;

/* In 'ANI4'/'ANI5' data the first word holds the version and pad the end frame (an
 * unsigned frame count); older data keeps the end frame in _endframe. */
typedef struct nuanimdata2_s {
    float _endframe;
    i16 _nnodes;
    i16 ncurves;
    i16 nchunks;
    i16 pad;
    NUANIMCURVE2 *curves;
    char *curveflags;
    char *curvesetflags;
} NUANIMDATA2;

/* The header of an animation file. */
typedef struct NUANIMDATAHDR_s {
    int version;
    int address_offset;
    void *animdata;
} NUANIMDATAHDR;

/* A time split into 32-frame chunks: chunk_frame is the frame in the chunk, time_byte
 * and time_mask select the key bits up to it. */
typedef struct nuanimtime_s {
    float time;
    float time_offset;
    int chunk;
    unsigned int time_mask;
    unsigned int time_byte;
    unsigned int chunk_frame;
} NUANIMTIME;

void buildBitCountTable(void);
void NuAnimInit(int max_joints, VARIPTR *buff, VARIPTR buffend);
NUANIMDATA2 *NuAnimData2FixPtrs(NUANIMDATA2 *animdata, int address_offset, int RelocateFlag);
void NuAnimDataCalcTime(NUANIMDATA *animdata, float time, NUANIMTIME *atime);
void NuAnimData2CalcTime(NUANIMDATA2 *animdata, float time, NUANIMTIME *atime);
float NuAnimCurveCalcVal2(NUANIMCURVE *animcurve, NUANIMTIME *atime);
float NuAnimCurve2CalcValEx(NUANIMCURVE2 *animcurve, NUANIMTIME *atime, NUANIMKEYTYPES keytype);
void NuAnimCurve2SetApplyToJointTransLoc(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime,
                                         NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset,
                                         NUVEC *trans1, NUVEC *loc_off);
void NuAnimCurve2SetApplyToJoint(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime,
                                 NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset);
void NuAnimCurve2SetApplyBlendToJoint2TransLoc(NUANIMCURVE2 *curves1, char *curveflags1, char curvesetflags1, NUANIMTIME *atime1,
                                               NUANIMCURVE2 *curves2, char *curveflags2, char curvesetflags2, NUANIMTIME *atime2,
                                               float blend, NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T,
                                               NUJOINTANIM *offset, NUVEC *trans1, NUVEC *trans2, NUVEC *loc_off);
void NuAnimCurve2SetApplyBlendToJoint2(NUANIMCURVE2 *curves1, char *curveflags1, char curvesetflags1, NUANIMTIME *atime1,
                                       NUANIMCURVE2 *curves2, char *curveflags2, char curvesetflags2, NUANIMTIME *atime2, float blend,
                                       NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset);
void NuAnimCurveSetApplyBlendToJoint2(NUANIMCURVESET *first, NUANIMTIME *first_time, NUANIMCURVESET *second, NUANIMTIME *second_time,
                                      float blend, NUJOINTDATA *jointdata, NUVEC *scale, NUVEC *parentscale, NUMTX *T, NUJOINTANIM *offset);
void NuAnimCurveSetApplyToMatrix(NUANIMCURVESET *animcurveset, NUANIMTIME *atime, NUMTX *T);
void NuAnimCurve2SetApplyToMatrix(NUANIMCURVE2 *animcurveset, char *curveflags, char curvesetflags, NUANIMTIME *atime, NUMTX *T);
void NuPause(int paused);
int NuIsPaused(void);
NUANIMDATA2 *NuAnimData2Fixup(int fsize, NUANIMDATAHDR **animhdr);
NUANIMDATA2 *NuAnimData2LoadBuffEx(char *file, VARIPTR *buff, VARIPTR *endbuff, NUANIMDATAHDR **animhdr);
NUANIMDATA2 *NuAnimData2LoadBuffFromPAK(void *data, int size);
float NuAnimEndFrame(NUANIMDATA2 *animdata);
NUANIMDATA2 *NuAnimData2LoadBuff(char *file, VARIPTR *buff, VARIPTR *endbuff);

/* nuanimbuffer */
void NuAnimBuffInit(int njoints, VARIPTR *buff, VARIPTR buffend);

/* nuanimv3: fixes up an 'ANI3'/'ANI4' file in place. */
typedef struct ani3_animheader_s ANI3_ANIMHEADER;
void ANI_FixUpAddrs(ANI3_ANIMHEADER *AHdr, int Offset);

/* nuanimbuffer.c */
void NuAnimData2CalcMatrix(NUANIMDATA *animdata, int NodeNum, float current_frame, NUMTX *Mat);

#endif
