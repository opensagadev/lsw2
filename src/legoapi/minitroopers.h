// from saga-pc src/legoapi/simpletons.cpp
#ifndef MINITROOPERS_H
#define MINITROOPERS_H

#include "legoapi/world.h"

/* One of the little soldiers that are drawn without being characters. */
typedef struct minisnowtrooper_s {
    unsigned char formation_index; /* 0x00, his place in the formation */
    unsigned char unknown_01 : 2;  /* 0x01 */
    unsigned char step_frame : 2;
    unsigned char slot : 2; /* how fast he goes */
    unsigned char stopped : 1;
    unsigned char aligned : 1;
    unsigned char unknown_02;    /* 0x02 */
    unsigned char speed_divisor; /* 0x03, his steps in a second */
    u16 rotation;                /* 0x04 */
    u16 target_rotation;         /* 0x06 */
    float timer;                 /* 0x08, since his last step */
    float formation_x;           /* 0x0c, from the middle of the squad */
    float formation_z;           /* 0x10 */
    NUVEC shot_position;         /* 0x14 */
} MINISNOWTROOPER;

#define MINITROOPERS 32 /* in each squad */

/* A squad of them. */
typedef struct minitrooperteam_s {
    float origin_x;                   /* 0x00 */
    float origin_z;                   /* 0x04 */
    float height;                     /* 0x08 */
    float formation_width;            /* 0x0c */
    float formation_depth;            /* 0x10 */
    u16 facing_angle;                 /* 0x14 */
    unsigned int formation_shape : 4; /* 0x18 */
    unsigned int formation_mode : 4;
    unsigned int previous_mode : 4;
    unsigned int mode_changed : 1;
    unsigned int route_index : 3;
    unsigned int waypoint_current : 3;
    unsigned int waypoint_index : 3;
    unsigned int waypoint_count : 3;
    unsigned int team_side : 1;
    unsigned char trooper_count;        /* 0x1c */
    unsigned int state_flags;           /* 0x20, 1: in front of the camera, 4: it has a way to go */
    float state_timer;                  /* 0x24 */
    float debris_timer;                 /* 0x28 */
    float fire_timer;                   /* 0x2c */
    int bolt_type;                      /* 0x30 */
    NUVEC *route_point;                 /* 0x34 */
    struct nugspline_s *path;           /* 0x38 */
    struct minisnowtrooper_s *troopers; /* 0x3c */
    NUVEC position;                     /* 0x40 */
    int target_index;                   /* 0x4c, the squad it shoots at */
} MINITROOPERTEAM;

extern "C" {
    extern NUHSPECIAL *hothtroopers; /* what the snow troopers look like, six of them */
    void InitMiniSnowTroopers(WORLDINFO *world);
    void DrawMiniSnowTroopers(WORLDINFO *world);
    void UpdateMiniSnowTroopers(WORLDINFO *world);
}

#endif
