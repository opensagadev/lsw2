// from saga-pc src/legoapi/props/system/socksys.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

typedef struct sock_s { // size 0xf8
    unsigned char pad_00[0x65];
    u8 flags; // 0x65
    unsigned char pad_66[0x26];
    f32 cam_pos_seek;   // 0x8c
    f32 cam_angle_seek; // 0x90
    unsigned char pad_94[0x64];
} SOCK;

/* Only the first member: the full size is not known yet. */
typedef struct socksys_s {
    SOCK *socks; // 0x00
} SOCKSYS;

typedef struct SOCKROT {
    u16 x;
    u16 y;
} SOCKROT;

/* Where something is along the socks, the tubes the camera and the players move in. */
typedef struct SOCKPOSITION {
    unsigned char unknown_00; /* 0x00 */
    signed char sock_index;   /* 0x01 */
    i16 segment;              /* 0x02 */
    float ratio;              /* 0x04 */
    NUVEC midpoint;           /* 0x08 */
    NUVEC camera_position;    /* 0x14 */
    SOCKROT camera_rotation;  /* 0x20 */

    union { /* 0x24 */
        SOCKROT midpoint_rotation;

        struct {
            u16 midpoint_pitch;
            u16 heading;
        };
    };

    i16 next_segment;            /* 0x28 */
    signed char candidate_count; /* 0x2a */
    unsigned char flags;         /* 0x2b */
    float distance;              /* 0x2c */
    float normalized_distance;   /* 0x30 */
    unsigned int candidate_mask; /* 0x34 */
} SOCKPOSITION;

typedef char check_SOCKPOSITION_size[sizeof(SOCKPOSITION) == 0x38 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    SOCK *FindSock(SOCKSYS *sys, char *name);
    float MidDistanceFromSockStart(SOCKSYS *, SOCKPOSITION *);
    void SockOff(SOCKSYS *sys, int index);
    void SockOn(SOCKSYS *sys, int index);
#ifdef __cplusplus
}
#endif
