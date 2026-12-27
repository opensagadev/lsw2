// from saga-pc src/legoapi/gizmos/door/door.h
#pragma once

#include "legoapi/world.h"

struct nugspline_s;

typedef struct DOOR_s {
    char name[0x40];               /* 0x00, of its spline */
    char camera_spline_name[0x20]; /* 0x40, when the scene does not have it (yet) */
    struct nugspline_s *spline;    /* 0x60, the four corners, then two points for the place and direction of each player */
    NUVEC center;                  /* 0x64 */
    float radius;                  /* 0x70 */
    NUVEC normal;                  /* 0x74 */
    i16 level_index;               /* 0x80, where it leads to, -1 for nowhere */
    signed char next_sock;         /* 0x82, -1 for none */
    unsigned char flags;           /* 0x83, 1: one way, 2: the camera looks at the players, 4: not to be used, 8: the camera only once */
    signed char unknown_84;
    signed char area_index;            /* 0x85, of the level */
    signed char episode_index;         /* 0x86 */
    signed char chain;                 /* 0x87, of obstacles, -1 without one */
    signed char chain_phase;           /* 0x88 */
    struct nugspline_s *camera_spline; /* 0x8c */
    float camera_wait;                 /* 0x90 */
    float camera_blend_time;           /* 0x94 */
    u64 characters;                    /* 0x98, a bit for each character of the level that is let through, all bits: everyone */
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
    void SetDoorCutCam(DOOR *door);
    void GoThroughDoor(DOOR *door, int grab_screen);
    void CheckDoors(struct GameObject_s *object);
    DOOR *FindDoor(WORLDINFO *world, char *name);
    DOOR *FUN_004767a0(WORLDINFO *world, int area, int level, NUVEC *position);
#ifdef __cplusplus
}
#endif
