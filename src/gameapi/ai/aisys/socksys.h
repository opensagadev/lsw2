// from saga-pc src/legoapi/props/system/socksys.h
#pragma once

#include "common.h"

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
