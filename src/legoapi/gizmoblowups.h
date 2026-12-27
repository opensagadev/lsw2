// from saga-pc src/legoapi/gizmos/gizmoblowups.h
#ifndef GIZMOBLOWUPS_H
#define GIZMOBLOWUPS_H

#include "common.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/nuvec.h"

/* An object that can be blown up. */
typedef struct GIZMOBLOWUP {
    unsigned char unknown_00[8];
    char *name;         /* 0x08 */
    NUHSPECIAL special; /* 0x0c */
    unsigned char unknown_18[0x6c - 0x18];
    NUVEC position; /* 0x6c */
} GIZMOBLOWUP;

/* An explosion of such an object. */
typedef struct BLOWNUP {
    GIZMOBLOWUP *blowup; /* 0x00 */
    unsigned char unknown_04[0x12 - 4];
    i16 sfx_id; /* 0x12 */
} BLOWNUP;

#endif
