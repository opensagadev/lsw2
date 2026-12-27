// from saga-pc src/legoapi/gizmos/transport/tubes.h
#pragma once

#include "legoapi/gizforce.h"
#include "legoapi/world.h"

/* A tube that sucks characters up. */
typedef struct TUBE {
    char name[16];              /* 0x00 */
    float x;                    /* 0x10 */
    float z;                    /* 0x14 */
    float bottom;               /* 0x18 */
    float top;                  /* 0x1c */
    float radius_squared;       /* 0x20 */
    float rise_speed;           /* 0x24 */
    GIZFORCE *force;            /* 0x28, only there once it is complete */
    signed char active;         /* 0x2c */
    signed char chain[2];       /* 0x2d, of obstacles, -1 without one */
    signed char chain_phase[2]; /* 0x2f */
    unsigned char unknown_31[3];
} TUBE;

typedef char check_TUBE_size[sizeof(TUBE) == 0x34 ? 1 : -1];
