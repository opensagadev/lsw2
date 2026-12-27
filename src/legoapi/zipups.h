// from saga-pc src/legoapi/gizmos/door/zipups.h
#pragma once

#include "legoapi/gizforce.h"
#include "legoapi/world.h"

struct GameObject_s;

/* A hook to swing up to on a rope. */
typedef struct zipup_s {
    NUGSPLINE *path;         /* 0x00, where to stand, the hook, where to land */
    GIZFORCE *force;         /* 0x04, only there once it is complete */
    NUHSPECIAL special;      /* 0x08, only there while it shows or once its animation is over */
    unsigned char active;    /* 0x14 */
    signed char chain;       /* 0x15, of obstacles, -1 without one */
    signed char chain_phase; /* 0x16 */
    unsigned char unknown_17;
    NUVEC from_landing;            /* 0x18, the rope at the start of the swing */
    NUVEC rope;                    /* 0x24, as it hangs now */
    NUVEC *position;               /* 0x30 */
    struct GameObject_s *occupant; /* 0x34 */
    u16 swing_angle;               /* 0x38 */

    union { /* 0x3a */
        unsigned char flags;

        struct {
            unsigned char swing : 1;
            unsigned char in_use : 1;
            unsigned char flags_2 : 1;
            unsigned char no_draw : 1;
        };
    };

    unsigned char hack; /* 0x3b */
} ZIPUP;

typedef char check_ZIPUP_size[sizeof(ZIPUP) == 0x3c ? 1 : -1];
