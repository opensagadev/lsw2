// from saga-pc src/legoapi/items/objects/grabber.h
#ifndef GRABBER_H
#define GRABBER_H

#include "legoapi/gameobject.h"
#include "legoapi/gizforce.h"
#include "legoapi/obstacles.h"
#include "legoapi/world.h"

/* GRABBER.state */
#define GRABBER_IDLE 0
#define GRABBER_PICKING_UP 1
#define GRABBER_HOLDING 2
#define GRABBER_DROPPING 3

/* The machine of a level that picks characters and objects up. */
typedef struct GRABBER {
    CHARACTER_MODEL_LAYERS *character_model; /* 0x000, without it the special is drawn */
    ANIMPACKET animation;                    /* 0x004 */
    int unknown_058;
    NUMTX grab_matrices[16];          /* 0x05c, the first one is where the load hangs */
    NUHSPECIAL special;               /* 0x45c */
    NUHSPECIAL shadow_special;        /* 0x468 */
    NUMTX matrix;                     /* 0x474 */
    NUVEC initial_position;           /* 0x4b4 */
    NUVEC grab_position;              /* 0x4c0 */
    NUVEC velocity;                   /* 0x4cc */
    NUVEC target_velocity;            /* 0x4d8 */
    GAMEOBJECT *victim;               /* 0x4e4 */
    GIZFORCEBLOWUP *carried_blowup;   /* 0x4e8 */
    NUMTX carried_matrix;             /* 0x4ec */
    OBSTACLE *action_switch;          /* 0x52c */
    OBSTACLE *direction_switches[4];  /* 0x530 */
    float scale;                      /* 0x540 */
    float speed;                      /* 0x544 */
    float radius;                     /* 0x548 */
    float stuck_timer;                /* 0x54c */
    float shadow_height;              /* 0x550, 2000000 without a floor */
    u16 shadow_x_angle;               /* 0x554 */
    u16 shadow_z_angle;               /* 0x556 */
    float floor_height;               /* 0x558, of a floor that reflects */
    float animation_timer;            /* 0x55c */
    float platform_contact_timer;     /* 0x560 */
    unsigned char state;              /* 0x564, GRABBER_* */
    unsigned char drawn : 1;          /* 0x565, the matrices are up to date */
    unsigned char lifted : 1;         /* the load is picked up or dropped already */
    unsigned char switch_latched : 1; /* wait until the switch is back */
    unsigned char rotate : 1;
    u16 yaw;          /* 0x566 */
    u16 target_yaw;   /* 0x568 */
    i16 character_id; /* 0x56a */
    i16 platform_id;  /* 0x56c */
} GRABBER;

typedef char check_GRABBER_size[sizeof(GRABBER) == 0x570 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    void Grabber_Init(WORLDINFO *world);
    void Grabber_Reset(WORLDINFO *world);
    NUVEC *Grabber_GetGrabPos(GRABBER *grabber, NUMTX *matrix);
    void Grabber_Update(WORLDINFO *world);
    void Grabber_Draw(WORLDINFO *world);
    void Grabber_StoreProgress(WORLDINFO *world);
#ifdef __cplusplus
}
#endif

#endif
