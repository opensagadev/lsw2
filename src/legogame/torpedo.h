#ifndef TORPEDO_H
#define TORPEDO_H

#include "legoapi/gameobject.h"

/* The torpedoes that follow a vehicle. */
typedef struct TORPEDOPACKET {
    unsigned char count; /* 0x00 */
    unsigned char unknown_01[3];
    float pickup_timer; /* 0x04 */
    unsigned char unknown_08[0x34 - 8];
    NUVEC pickup_positions[4]; /* 0x34 */
} TORPEDOPACKET;

#ifdef __cplusplus
extern "C" {
#endif
    TORPEDOPACKET *GetTorpedoPacket(void);
    void FreeTorpedoPacket(TORPEDOPACKET *packet);
    int getMaxTorpedos(GAMEOBJECT *object);
#ifdef __cplusplus
}
#endif

#endif
