// from saga-pc src/legoapi/gizmos/transport/teleport.h
#pragma once

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/numtx.h"
#ifdef __cplusplus
}
#endif

/* A teleport: a spline a character crawls or flies along, with two flaps at its ends. */
typedef struct TELEPORT_CONFIG {
    NUGSPLINE *path;             /* 0x00 */
    float duration;              /* 0x04 */
    float range_squared;         /* 0x08 */
    unsigned char flags;         /* 0x0c, 1: no way back, 2: with a range of its own, 4: slow, 8: the flaps open the other way */
    signed char chain;           /* 0x0d, of obstacles, -1 without one */
    signed char chain_phase;     /* 0x0e */
    unsigned char active;        /* 0x0f, 1: in use */
    NUHSPECIAL blocking_special; /* 0x10 */
    NUHSPECIAL flap_special[2];  /* 0x1c */
    u16 flap_angle[2];           /* 0x34 */
    u16 flap_target[2];          /* 0x38 */
    NUMTX flap_matrix[2];        /* 0x3c */
} TELEPORT_CONFIG;

typedef char check_TELEPORT_CONFIG_size[sizeof(TELEPORT_CONFIG) == 0xbc ? 1 : -1];
