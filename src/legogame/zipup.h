// from saga-pc src/legogame/zipup.cpp
#ifndef ZIPUP_H
#define ZIPUP_H

#include "nu2api/nu3d/numtl.h"
#include "nu2api/numath/numath.h"

#ifdef __cplusplus
extern "C" {
#endif

    void InitRopeMtl(char *name, VARIPTR *buffer, VARIPTR *buffer_end);
    void DrawRopeSingle(NUVEC *start, NUVEC *end, float amount, NUMTL *material, float time, float grow_time, float spacing, float scale);

#ifdef __cplusplus
}
#endif

#endif
