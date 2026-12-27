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
    unsigned char unknown_17[0x30 - 0x17];
    NUVEC *position;               /* 0x30 */
    struct GameObject_s *occupant; /* 0x34 */
    u16 unknown_38;
    unsigned char flags; /* 0x3a */
    unsigned char unknown_3b;
} ZIPUP;

typedef char check_ZIPUP_size[sizeof(ZIPUP) == 0x3c ? 1 : -1];
