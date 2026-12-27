// from saga-pc src/legoapi/legoapi_types.h
#pragma once

#include "common.h"

/* Only the first member that is known: the full size is not. */
typedef struct GIZSPINNER_s {
    unsigned char unknown_00[0x2c];
    u16 flags; /* 0x2c, 0x1 with 0x40: pushed the other way round */
} GIZSPINNER;
