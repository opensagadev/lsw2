// from saga-pc src/legoapi/gizmos/gizmoblowups.h
#ifndef GIZMOBLOWUPS_H
#define GIZMOBLOWUPS_H

#include "common.h"
#include "nu2api/numath/nuvec.h"

/* An object that can be blown up. */
typedef struct GIZMOBLOWUP {
    unsigned char unknown_00[8];
    char *name; /* 0x08 */
    unsigned char unknown_0c[0x6c - 0xc];
    NUVEC position; /* 0x6c */
} GIZMOBLOWUP;

/* An explosion of such an object. */
typedef struct BLOWNUP {
    GIZMOBLOWUP *blowup;
} BLOWNUP;

#endif
