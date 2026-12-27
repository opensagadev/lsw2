// from saga-pc src/legoapi/legoapi_types.h
#ifndef GAMECAM_H
#define GAMECAM_H

#include "gameapi/ai/aisys/socksys.h"

/* The camera that follows the players. */
typedef struct gamecamera_s {
    union { /* 0x000 */
        SOCKPOSITION sock_position;

        struct {
            unsigned char unknown_00;
            unsigned char sock;
        };
    };

    NUMTX mtx;          /* 0x038 */
    NUMTX target_mtx;   /* 0x078 */
    NUMTX render_mtx;   /* 0x0b8 */
    NUVEC shaken_right; /* 0x0f8 */
    NUVEC shaken_up;    /* 0x104 */
    NUVEC dir;          /* 0x110 */
    NUVEC position;     /* 0x11c */
    NUVEC target;       /* 0x128 */
    unsigned char unknown_134[0x1fc - 0x134];
    int heading; /* 0x1fc, the direction of the pads' up */
} GAMECAMERA;

#ifdef __cplusplus
extern "C" {
#endif
    extern GAMECAMERA GameCam[1];
    void GameCam_Judder(GAMECAMERA *camera, float amount, int axis, NUVEC *position);
    void GameCam_NewShake(GAMECAMERA *camera, float amount, float duration, float speed);
    void GameCam_Reset(GAMECAMERA *camera);
#ifdef __cplusplus
}
#endif

#endif
