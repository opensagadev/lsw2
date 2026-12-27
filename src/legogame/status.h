// from saga-pc src/legogame/legoapi_status.h
#ifndef STATUS_H
#define STATUS_H

#include "legoapi/gamepads.h"

/* What the screen after a level keeps. */
typedef struct STATUSPACKET {
    unsigned char unknown_00[8];
    RUMBLE_PACKET_RESOURCE rumble[2]; /* 0x08 */
    unsigned char unknown_30[0x90 - 0x30];
    unsigned char player_active[2]; /* 0x90 */
    unsigned char player_count;     /* 0x92 */
    unsigned char unknown_93[0x118 - 0x93];
} STATUSPACKET;

#ifdef __cplusplus
extern "C" {
#endif
    extern STATUSPACKET StatusPacket;

    void NewStatusRumbleBuzz(int player, float amount, float buzz, int priority);
    void StatusRumbleUpdate(void);
#ifdef __cplusplus
}
#endif

#endif
