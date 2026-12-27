// from saga-pc src/legoapi/core/config/cheat.h
#pragma once

#include "common.h"

/* A row of the extras menu. */
typedef struct EXTRASCHEAT {
    u16 text_id;
    char on;
    signed char area_index;
    unsigned int code; /* 0x4, the CRC of the code that gives it */
    unsigned char unknown_8[4];
    int price;  /* 0xc */
    char *name; /* 0x10, of its object in the shop */
} EXTRASCHEAT;

#ifdef __cplusplus
extern "C" {
#endif
    extern EXTRASCHEAT ExtrasCheats[26];
#ifdef __cplusplus
}
#endif
