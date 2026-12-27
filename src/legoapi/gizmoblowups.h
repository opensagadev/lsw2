// from saga-pc src/legoapi/gizmos/gizmoblowups.h
#ifndef GIZMOBLOWUPS_H
#define GIZMOBLOWUPS_H

#include "common.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/nuvec.h"

/* What the objects that blow up alike have in common. */
typedef struct GIZMOBLOWUPTYPE {
    unsigned char unknown_00[0x1c];
    int score; /* 0x1c */
} GIZMOBLOWUPTYPE;

/* An object that can be blown up. */
typedef struct GIZMOBLOWUP {
    unsigned char unknown_00[8];
    char *name;         /* 0x08 */
    NUHSPECIAL special; /* 0x0c */
    unsigned char unknown_18[8];
    u16 flags; /* 0x20, 0x100: it is blown up */
    unsigned char unknown_22[0x40 - 0x22];
    GIZMOBLOWUPTYPE *type; /* 0x40 */
    unsigned char unknown_44[0x5c - 0x44];
    u16 score; /* 0x5c */
    unsigned char unknown_5e[0x6c - 0x5e];
    NUVEC position; /* 0x6c */
} GIZMOBLOWUP;

/* An object of the level that can be blown up. */
typedef struct BLOWNUP {
    GIZMOBLOWUP *blowup; /* 0x00 */
    unsigned char unknown_04[0x12 - 4];
    i16 sfx_id; /* 0x12 */
} BLOWNUP;

#endif
