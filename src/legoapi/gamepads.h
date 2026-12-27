// from saga-pc src/legoapi/core/input/gamepads.h and characters/motion/move.h
#ifndef GAMEPADS_H
#define GAMEPADS_H

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/nucore/nupad.h"
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

/* The buttons of the game. */
#define GAMEPAD_TAG 0x10
#define GAMEPAD_SPECIAL 0x20
#define GAMEPAD_JUMP 0x40
#define GAMEPAD_ACTION 0x80

typedef struct RUMBLE_PACKET_RESOURCE {
    float intensity;
    float amount;
    float decay_duration;
    float duration;
    unsigned char active;
} RUMBLE_PACKET_RESOURCE;

typedef struct GAMEPAD {
    NUPAD *bound_pad;                /* 0x00 */
    unsigned int buttons_held;       /* 0x04 */
    unsigned int buttons_pressed;    /* 0x08 */
    unsigned int left_held;          /* 0x0c */
    unsigned int left_pressed;       /* 0x10 */
    unsigned int left_previous;      /* 0x14 */
    unsigned int right_held;         /* 0x18 */
    unsigned int right_pressed;      /* 0x1c */
    unsigned int right_previous;     /* 0x20 */
    unsigned char input_ready;       /* 0x24 */
    unsigned char input_mode;        /* 0x25 */
    u16 input_angle;                 /* 0x26 */
    float input_magnitude;           /* 0x28 */
    float input_direction_z;         /* 0x2c */
    float input_direction_x;         /* 0x30 */
    float animation_input_magnitude; /* 0x34 */
    float previous_input_magnitude;  /* 0x38 */
    float waggle_magnitude;          /* 0x3c */
    RUMBLE_PACKET_RESOURCE rumble;   /* 0x40 */
    NUVEC *operator_data;            /* 0x54 */
    u16 previous_input_angle;        /* 0x58 */

    union {
        unsigned char runtime_flags; /* 0x5a, what the AI wants */

        struct {
            unsigned char unknown_5a_0 : 2;
            unsigned char use_force : 1;
            unsigned char unknown_5a_3 : 1;
            unsigned char push_force : 1;
            unsigned char unknown_5a_5 : 3;
        };
    };

    unsigned char unknown_5b[5];
} GAMEPAD;

/* The bits of the pad words. */
#define PADBIT_SELECT 0x100
#define PADBIT_START 0x800
#define PADBIT_UP 0x1000
#define PADBIT_RIGHT 0x2000
#define PADBIT_DOWN 0x4000
#define PADBIT_LEFT 0x8000

/* The bits of the pad words. */
#define PADBIT_SELECT 0x100
#define PADBIT_START 0x800
#define PADBIT_UP 0x1000
#define PADBIT_RIGHT 0x2000
#define PADBIT_DOWN 0x4000
#define PADBIT_LEFT 0x8000

struct GameObject_s;

#ifdef __cplusplus
extern "C" {
#endif
    void ClearGamePadDB(void);
    /* The game leaves the pads alone while the controls screen waits for a key. */
    extern unsigned char g_unk00669c70;
    extern GAMEPAD GamePad[64];
    /* The magnitude and the angle of the input of both players, one and two frames ago. */
    extern float g_unk0370fd00[2];
    extern u16 g_unk0370fd08[2];
    extern float g_unk0370fd10[2];
    extern u16 g_unk0370e4e8[2];
    extern unsigned int GAMEPAD_MENUSELECT;
    extern unsigned int GAMEPAD_MENUCANCEL;
    void InitPads(void);
    int NoPad(int index, int ready);
    int ReadPad(int port);
    void ReadPads(void);
    void DoInput(void);
    float PadRotate(struct GameObject_s *object);
    void UpdateRumble(RUMBLE_PACKET_RESOURCE *rumble);
    void NewRumble(void *pad, float amount);
    void NewBuzz(void *pad, float duration);
    void NewBuzzFrames(void *pad, int frames);
    void NewRumbleAllPlayers(float strength, float duration, int frames);
#ifdef __cplusplus
}
#endif

#endif
