#pragma once

#include "legoapi/world.h"

/* An object of the level that fades with an animation. */
typedef struct FADER_s {
    NUHSPECIAL special;          /* 0x00 */
    struct obstacle_s *obstacle; /* 0x0c, the object fades as this one plays */
    unsigned char anim_index;    /* 0x10, which object of the obstacle */
    unsigned char unknown_11[3];
} FADER;

typedef char check_FADER_size[sizeof(FADER) == 0x14 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    int Faders_Configure(WORLDINFO *world, char *config);
    void Faders_Reset(WORLDINFO *world);
    void Faders_Draw(WORLDINFO *world);
#ifdef __cplusplus
}
#endif
