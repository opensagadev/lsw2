#ifndef TORPEDO_H
#define TORPEDO_H

#include "legoapi/bolts.h"
#include "legoapi/gameobject.h"
#include "legoapi/gizmoblowups.h"

#define TORPEDO_PACKET_COUNT 16

/* TORPEDOPACKET flags */
#define TORPEDO_USED 1
#define TORPEDO_FIRED 2
#define TORPEDO_HOMING 4
#define TORPEDO_RICOCHET 0x10
#define TORPEDO_RICOCHETED 0x20

/* The torpedoes that follow a vehicle. */
typedef struct TORPEDOPACKET {
    unsigned char count;          /* 0x00 */
    unsigned char flags;          /* 0x01, TORPEDO_ */
    unsigned char ricochet_count; /* 0x02 */
    unsigned char unknown_03;
    float pickup_timer;        /* 0x04 */
    float ricochet_time;       /* 0x08 */
    int pickup_yaw[5];         /* 0x0c */
    int pickup_pitch[5];       /* 0x20 */
    NUVEC pickup_positions[5]; /* 0x34 */
    NUVEC ricochet_position;   /* 0x70 */
    GIZMOBLOWUP *target;       /* 0x7c */
} TORPEDOPACKET;

/* What a machine that hands out torpedoes is drawn with. */
typedef struct TORPEDOMACHINEMODEL {
    unsigned char unknown_00[0xf];
    unsigned char count; /* 0x0f */
    unsigned char unknown_10[4];
    NUHSPECIAL *special; /* 0x14 */
} TORPEDOMACHINEMODEL;

/* A machine that hands out torpedoes. */
typedef struct TORPEDOMACHINE {
    unsigned char unknown_00[0x10];
    NUVEC position; /* 0x10 */
    unsigned char unknown_1c[4];
    TORPEDOMACHINEMODEL *model; /* 0x20 */
    unsigned char unknown_24[0x8c - 0x24];
    float activation_time; /* 0x8c */
} TORPEDOMACHINE;

#ifdef __cplusplus
extern "C" {
#endif
    void InitTorpedoPackets(void);
    TORPEDOPACKET *GetTorpedoPacket(void);
    void FreeTorpedoPacket(TORPEDOPACKET *packet);
    void DropTorpedoPickups(TORPEDOPACKET *packet, int count);
    int getMaxTorpedos(GAMEOBJECT *object);
    void GetTorpedoMachinePos(TORPEDOMACHINE *machine, NUVEC *position);
    GIZMOBLOWUP *FindNearestTorpTarget(WORLDINFO *world, NUVEC *position, float distance);
    void HomeNearestTorpTarget(BOLT *bolt, TORPEDOPACKET *packet);
    int Torpedo_InitRicochet(BOLT *bolt, TORPEDOPACKET *packet, NUVEC position);
    void Torpedo_Ricochet(BOLT *bolt, TORPEDOPACKET *packet);
    void TorpedoHitTarget(BOLT *bolt);
    void TorpedoCode(GAMEOBJECT *object, int fire, float fire_cooldown);
    void DrawTorpedos(GAMEOBJECT *object);
#ifdef __cplusplus
}
#endif

#endif
