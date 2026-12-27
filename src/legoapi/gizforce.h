#ifndef GIZFORCE_H
#define GIZFORCE_H

#include "legoapi/world.h"

typedef struct gizforce_config_s {
    unsigned char unknown_00[0xc];
    unsigned int flags; /* 0x0c, bit 3: only the dark side can use it */
} GIZFORCE_CONFIG;

struct GIZFORCEGROUP;

/* An object that the Force moves. */
typedef struct gizforce_s {
    unsigned char unknown_00[6];
    i16 platform; /* 0x06, -1 without one */
    unsigned char unknown_08[4];
    NUHSPECIAL special; /* 0x0c */
    unsigned char unknown_18[0x20 - 0x18];

    union { /* 0x20 */
        u16 flags;

        struct {
            unsigned char finished : 1; /* 0x20 */
            unsigned char unknown_20_1 : 7;
            unsigned char complete : 1; /* 0x21 */
            unsigned char unknown_21_1 : 3;
            unsigned char being_used : 1;
            unsigned char unknown_21_5 : 3;
        };
    };

    unsigned char unknown_22[0x40 - 0x22];
    GIZFORCE_CONFIG *config; /* 0x40 */
    unsigned char unknown_44[0x60 - 0x44];
    struct GIZFORCEGROUP *group; /* 0x60 */
    unsigned char unknown_64[4];
    float use_range_squared; /* 0x68 */
    NUVEC position;          /* 0x6c */
    unsigned char unknown_78[0xc8 - 0x78];
} GIZFORCE;

typedef char check_GIZFORCE_size[sizeof(GIZFORCE) == 0xc8 ? 1 : -1];

/* Force objects that belong together. */
typedef struct GIZFORCEGROUP {
    GIZFORCE *forces[(0x340 - 0) / 4];
    int count; /* 0x340 */
} GIZFORCEGROUP;

#ifdef __cplusplus
extern "C" {
#endif

    GIZFORCE *FindForceObject(WORLDINFO *world, char *name, int unknown);
    int NumberForceObjects(WORLDINFO *world, APIOBJECT *object, int check_object, int ignore_range);
    void BlowUpForceObject(GIZFORCE *force, int unknown_1, int unknown_2);

#ifdef __cplusplus
}
#endif

#endif
