// from saga-pc src/legoapi/gizmos/door/door.h
#pragma once

#include "legoapi/world.h"

struct nugspline_s;

typedef struct DOOR_s {
    char name[0x60];
    struct nugspline_s *spline; /* 0x60, the four corners, then two points for the place and direction of each player */
    NUVEC center;               /* 0x64 */
    float radius;               /* 0x70 */
    NUVEC normal;               /* 0x74 */
    i16 level_index;            /* 0x80, where it leads to, -1 for nowhere */
    unsigned char unknown_82;
    unsigned char flags; /* 0x83 */
    unsigned char unknown_84[0x98 - 0x84];
    u64 characters; /* 0x98, a bit for each character of the level that is let through, all bits: everyone */
} DOOR;

#ifdef __cplusplus
extern "C" {
#endif
    extern DOOR *last_door;
    extern char DoorExitName[64];
    extern int Door_Start;
    extern int Door_NextSock;

    int StartDoorPositions(void);
    void Door_Reset(void);
    void InitDoors(void);
    DOOR *FindDoor(WORLDINFO *world, char *name);
    DOOR *FUN_004767a0(WORLDINFO *world, int area, int level, NUVEC *position);
#ifdef __cplusplus
}
#endif
