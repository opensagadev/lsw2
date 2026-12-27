// from saga-pc src/legoapi/lib/hub.h
#pragma once

#include "common.h"

/* What a level pack ("area") is made of. */
typedef struct area_data_s {
    unsigned char unknown_00[0x28]; /* 0x00 */
    i16 name_id;                    /* 0x28 */
    u16 flags;                      /* 0x2a */
    unsigned char unknown_2c[0x40]; /* 0x2c */
} AREA_DATA;

typedef char check_AREA_DATA_size[sizeof(AREA_DATA) == 0x6c ? 1 : -1];
