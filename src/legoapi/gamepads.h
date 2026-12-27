#ifndef GAMEPADS_H
#define GAMEPADS_H

#include "nu2api/nucore/nupad.h"
#include "nu2api/nucore/nutypes.h"

typedef struct GAMEPAD {
    NUPAD *bound_pad;             /* 0x00 */
    unsigned int buttons_held;    /* 0x04 */
    unsigned int buttons_pressed; /* 0x08 */
    unsigned int left_held;       /* 0x0c */
    unsigned int left_pressed;    /* 0x10 */
    unsigned int left_previous;   /* 0x14 */
    unsigned int right_held;      /* 0x18 */
    unsigned int right_pressed;   /* 0x1c */
    unsigned int right_previous;  /* 0x20 */
    unsigned char input_ready;    /* 0x24 */
    unsigned char unknown_25[0x5a - 0x25];
    unsigned char runtime_flags; /* 0x5a, what the AI wants: 0x4 use the Force, 0x10 push with it */
    unsigned char unknown_5b[5];
} GAMEPAD;

typedef char check_GAMEPAD_size[sizeof(GAMEPAD) == 0x60 ? 1 : -1];

#endif
