#ifndef CABLE_H
#define CABLE_H

#include "legoapi/gameobject.h"

/* A tow cable between two characters. */
typedef struct CABLE_s {
    GAMEOBJECT *source;        /* 0x000 */
    GAMEOBJECT *target;        /* 0x004 */
    NUVEC points[16];          /* 0x008 */
    NUVEC velocities[16];      /* 0x0c8 */
    float segment_lengths[15]; /* 0x188 */
    float max_length;          /* 0x1c4 */
    float total_length;        /* 0x1c8 */
    unsigned char unknown_1cc[4];
    float slack;                    /* 0x1d0 */
    float pull_time;                /* 0x1d4 */
    unsigned char wrap_indices[15]; /* 0x1d8 */
    unsigned char point_count;      /* 0x1e7 */
    unsigned char wrap_count;       /* 0x1e8 */
    u16 active : 1;                 /* 0x1ea */
    u16 can_detach : 1;             /* the special button of the source releases the cable */
    u16 released : 1;               /* let go: it falls to the ground and is destroyed there */
} CABLE;

typedef char check_CABLE_size[sizeof(CABLE) == 0x1ec ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern float max_cable_length;
    extern CABLE g_unk03735fe0[8];
    void InitCables(void);
    GAMEOBJECT *CableTargetGameObject(GAMEOBJECT *source, NUVEC *position, float radius);
    CABLE *CreateCable(GAMEOBJECT *source, GAMEOBJECT *target, int unknown);
#ifdef __cplusplus
}
#endif

#endif
