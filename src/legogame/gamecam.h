// from saga-pc src/legoapi/legoapi_types.h
#ifndef GAMECAM_H
#define GAMECAM_H

#include "gameapi/ai/aisys/socksys.h"

/* One side of what the camera sees. */
typedef struct PLAYPLANE_s {
    NUVEC point;
    NUVEC normal;
} PLAYPLANE;

/* The camera that follows the players. */
typedef struct gamecamera_s {
    union { /* 0x000 */
        SOCKPOSITION sock_position;

        struct {
            unsigned char unknown_00;
            unsigned char sock;
        };
    };

    NUMTX mtx;                        /* 0x038 */
    NUMTX target_mtx;                 /* 0x078 */
    NUMTX render_mtx;                 /* 0x0b8 */
    NUVEC shaken_right;               /* 0x0f8 */
    NUVEC shaken_up;                  /* 0x104 */
    NUVEC dir;                        /* 0x110 */
    NUVEC position;                   /* 0x11c */
    NUVEC target;                     /* 0x128 */
    NUVEC blend_start_position;       /* 0x134 */
    NUVEC desired_position;           /* 0x140 */
    NUVEC blend_end_position;         /* 0x14c */
    NUVEC blend_destination_position; /* 0x158 */
    NUVEC blend_start_target;         /* 0x164 */
    unsigned char unknown_170[0xc];
    NUVEC blend_end_target;         /* 0x17c */
    NUVEC blend_destination_target; /* 0x188 */
    NUVEC shake_offset;             /* 0x194 */
    NUVEC shake_direction;          /* 0x1a0 */
    NUVEC shake_target;             /* 0x1ac */
    int seek_override;              /* 0x1b8 */
    float blend_time;               /* 0x1bc */
    float blend_duration;           /* 0x1c0 */
    float blend_curve;              /* 0x1c4 */
    float judder_time;              /* 0x1c8 */
    float judder_duration;          /* 0x1cc */
    float shake_amplitude;          /* 0x1d0 */
    float shake_intensity;          /* 0x1d4 */
    float shake_decay;              /* 0x1d8 */
    float shake_freq;               /* 0x1dc */
    float position_seek;            /* 0x1e0 */
    float angle_seek;               /* 0x1e4 */
    float pullback_target;          /* 0x1e8 */
    float pullback;                 /* 0x1ec */
    float lateral_target;           /* 0x1f0 */
    float lateral;                  /* 0x1f4 */
    int pitch;                      /* 0x1f8 */
    int heading;                    /* 0x1fc, the direction of the pads' up */
    int roll;                       /* 0x200 */
    float look_pitch_target;        /* 0x204 */
    float look_yaw_target;          /* 0x208 */
    float look_pitch;               /* 0x20c */
    float look_yaw;                 /* 0x210 */
    float adjusted_pitch_offset;    /* 0x214 */
    float adjusted_yaw_offset;      /* 0x218 */
    u16 blend_start_pitch;          /* 0x21c */
    u16 desired_pitch;              /* 0x21e */
    u16 blend_start_yaw;            /* 0x220 */
    u16 desired_yaw;                /* 0x222 */
    u16 blend_start_roll;           /* 0x224 */
    u16 desired_roll;               /* 0x226 */
    unsigned char judder_reverse;   /* 0x228 */
    unsigned char judder_axis;      /* 0x229 */
    unsigned char reset_blend;      /* 0x22a */
    unsigned char blend_mode;       /* 0x22b */
    signed char mode;               /* 0x22c, -1 before it has moved */
    signed char previous_mode;      /* 0x22d */
    unsigned char unknown_22e;      /* 0x22e */
} GAMECAMERA;

#ifdef __cplusplus
extern "C" {
#endif
    extern GAMECAMERA GameCam[1];
    extern PLAYPLANE g_unk03735c40[6]; /* the sides of what the camera sees */
    void GameCam_Judder(GAMECAMERA *camera, float amount, int axis, NUVEC *position);
    void GameCam_NewShake(GAMECAMERA *camera, float amount, float duration, float speed);
    void GameCam_Blend(GAMECAMERA *camera, float duration, float start, int smooth);
    struct GAMEPAD *ViewCamGetGamePad(void);
    void GameCam_Reset(GAMECAMERA *camera);
    void GameCam_Blend(GAMECAMERA *camera, float duration, float curve, int mode);
#ifdef __cplusplus
}
#endif

#endif
