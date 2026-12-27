// from saga-pc src/legoapi/world/world.h
#pragma once

#include "common.h"
#include "legoapi/levels.h"
#include "nu2api/nucore/nutypes.h"

struct socksys_s;

/* The members up to sock_sys only: the full size is not known yet. */
typedef struct WORLDINFO_s {      // size 0x264
    char name[0x80];              // 0x000
    char config_file[0x80];       // 0x080
    unsigned char pad_100[0x4];   // 0x100
    VARIPTR giz_buffer;           // 0x104
    VARIPTR buffer_end;           // 0x108
    i32 config_count;             // 0x10c
    unsigned char pad_110[0xc];   // 0x110
    i32 level_idx;                // 0x11c
    i32 area_index;               // 0x120
    unsigned char pad_124[0x8];   // 0x124
    LEVELDATA *current_level;     // 0x12c
    unsigned char pad_130[0x130]; // 0x130
    struct socksys_s *sock_sys;   // 0x260
} WORLDINFO;

#ifdef __cplusplus
extern "C" {
#endif
    extern WORLDINFO *WORLD;
#ifdef __cplusplus
}
#endif
