// from saga-pc src/legoapi/core/config/cheat.h
#pragma once

#include "common.h"

/* A row of the extras menu. */
typedef struct EXTRASCHEAT {
    u16 text_id;
    char on;
    signed char area_index;
    unsigned char unknown_4[0x10];
} EXTRASCHEAT;

#ifdef __cplusplus
extern "C" {
#endif
    extern EXTRASCHEAT ExtrasCheats[26];
#ifdef __cplusplus
}
#endif
