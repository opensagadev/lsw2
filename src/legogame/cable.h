#ifndef CABLE_H
#define CABLE_H

#include "legoapi/gameobject.h"

/* A tow cable between two characters. */
typedef struct CABLE_s {
    GAMEOBJECT *source; /* NULL when it is free */
    GAMEOBJECT *target;
} CABLE;

#ifdef __cplusplus
extern "C" {
#endif
    extern float max_cable_length;
    CABLE *CreateCable(GAMEOBJECT *source, GAMEOBJECT *target, int unknown);
#ifdef __cplusplus
}
#endif

#endif
