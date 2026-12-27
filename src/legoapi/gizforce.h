#ifndef GIZFORCE_H
#define GIZFORCE_H

#include "legoapi/world.h"

typedef struct gizforce_config_s {
    unsigned char unknown_00[0xc];
    unsigned int flags; /* 0x0c, bit 3: only the dark side can use it */
} GIZFORCE_CONFIG;

/* An object that the Force moves. */
typedef struct gizforce_s {
    unsigned char unknown_00[0xc];
    NUHSPECIAL special; /* 0x0c */
    unsigned char unknown_18[0x21 - 0x18];
    unsigned char complete : 1; /* 0x21 */
    unsigned char unknown_22[0x40 - 0x22];
    GIZFORCE_CONFIG *config; /* 0x40 */
} GIZFORCE;

#ifdef __cplusplus
extern "C" {
#endif

    GIZFORCE *FindForceObject(WORLDINFO *world, char *name, int unknown);
    void BlowUpForceObject(GIZFORCE *force, int unknown_1, int unknown_2);

#ifdef __cplusplus
}
#endif

#endif
