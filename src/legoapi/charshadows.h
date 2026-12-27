// from saga-pc src/legoapi/characters/motion/charshadows.h
#ifndef CHARSHADOWS_H
#define CHARSHADOWS_H

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

typedef struct CHARACTER_SHADOW_RESET_SLOT {
    NUVEC position;
    u16 x_rotation;
    u16 z_rotation;
    float opacity;
} CHARACTER_SHADOW_RESET_SLOT;

typedef struct CHARACTER_SHADOW_PACKET {
    CHARACTER_SHADOW_RESET_SLOT shadows[5];
} CHARACTER_SHADOW_PACKET;

#endif
