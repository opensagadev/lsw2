// from saga-pc src/legoapi/simpletons.cpp
#ifndef MINITROOPERS_H
#define MINITROOPERS_H

#include "legoapi/world.h"

/* A squad of the little soldiers that are drawn without being characters. */
typedef struct minitrooperteam_s {
    unsigned char unknown_00[0x40];
    NUVEC position; /* 0x40 */
} MINITROOPERTEAM;

extern "C" {
    extern NUHSPECIAL *hothtroopers; /* what the snow troopers look like, six of them */
    void InitMiniSnowTroopers(WORLDINFO *world);
    void DrawMiniSnowTroopers(WORLDINFO *world);
    void UpdateMiniSnowTroopers(WORLDINFO *world);
}

#endif
