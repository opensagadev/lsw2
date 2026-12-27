#ifndef NUWIND_H
#define NUWIND_H

#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/numtl.h"

typedef struct {
    short allocated;
    short collide;
    NUGOBJ *ginstance;
    NUMTX *mtx;
    NUVEC center;
    char onscreen;
    char inrange;
    short objcount;
    float wind;
    float height;
    float radius;
    float radiusroot;
    float fadenear;
    float fadefar;
    float fadefarrad2;
    float fadedist;
    float movespeed;
    float movespeed2;
    float give;
} NuWindGType;

extern NuWindGType *NuWindGroup;
extern NuWindGType *NuWindCurGrp;
extern int NuWindWave;
extern int NuWindDir;
extern int NuWindDir2;

void NuWindInit(void);
NuWindGType *NuWindAllocateGrp(void);
NuWindGType *NuWindCreateMtx(NUHSPECIAL *special, NUMTX *mtxin, short count, float wind, float height, int collide, float nearfade,
                             float farfade);
void NuWindUpdateArray(NUVEC **pos);
void NuWindUpdate(NUVEC *pos);
void NuWindCallBack(RNDRSTREAM *rs, NUMTX *mtx, int outcode);
void NuWindDraw(void);
void NuWindSetup(VARIPTR *buffer, VARIPTR buffer_end, int mats, int groups);

#endif
