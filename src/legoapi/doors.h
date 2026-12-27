// from saga-pc src/legoapi/gizmos/door/door.h
#pragma once

#include "legoapi/world.h"

/* Only the member that is known: the full size is not. */
typedef struct DOOR_s {
    unsigned char unknown_00[0x98];
    u64 characters; /* 0x98, a bit for each character of the level that is let through, all bits: everyone */
} DOOR;

#ifdef __cplusplus
extern "C" {
#endif
    extern DOOR *last_door;
#ifdef __cplusplus
}
#endif
