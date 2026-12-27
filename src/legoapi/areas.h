// from saga-pc src/legoapi/lib/hub.h
#pragma once

#include "common.h"

#define AREA_COUNT 29

/* An area: a group of levels (its other members are not known yet). */
typedef struct area_data_s {
    i16 *levels; /* 0x00 */
    unsigned char unknown_04[0x24];
    i16 minikit_id; /* 0x28, a character of the list */
    u16 flags;      /* 0x2a */
    unsigned char unknown_2c[0x36 - 0x2c];
    i8 cheat_index;   /* 0x36, in Cheat, what the red brick gives; -1 for none */
    u8 level_count;   /* 0x37 */
    i8 episode_index; /* 0x38 */
    unsigned char unknown_39[0x64 - 0x39];
    i16 *free_play_characters; /* 0x64, ends with -1 */
    unsigned char unknown_68[4];
} AREA_DATA;

typedef char check_AREA_DATA_size[sizeof(AREA_DATA) == 0x6c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern AREA_DATA AData[AREA_COUNT];
    extern int Area;
#ifdef __cplusplus
}
#endif
