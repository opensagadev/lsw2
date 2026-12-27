// from saga-pc src/legoapi/world/level.h
#pragma once

#include "common.h"

/* LEVELDATA.flags */
enum LEVEL_FLAGS {
    LEVEL_CONFIG_LOADED = 0x1,        /* set once the level's config file has been read */
    LEVEL_FLAT_TERRAIN = 0x10,        /* flat_terrain */
    LEVEL_STATUS = 0x40,              /* reads levels\\status\\status.txt */
    LEVEL_METAL = 0x80,               /* metal */
    LEVEL_FIX_STROBING_ANIMS = 0x100, /* fix_strobing_anims */
    LEVEL_DOUBLE_SCORE = 0x800        /* double_score */
};

typedef struct level_data_s {      // size 0x78
    char *dir;                     // 0x000
    u32 flags;                     // 0x004
    unsigned char pad_008[0x1c];   // 0x008
    i8 area_index;                 // 0x024
    unsigned char pad_025[0x7];    // 0x025
    i16 music_index;               // 0x02c
    u8 mipmap_mode;                // 0x02e
    u8 blob_shadow_alpha;          // 0x02f
    unsigned char pad_030[0x2];    // 0x030
    u8 blob_shadow_fade_near;      // 0x032
    u8 blob_shadow_fade_far;       // 0x033
    f32 near_clip;                 // 0x034
    i16 far_clip;                  // 0x038
    unsigned char pad_03a[0x6];    // 0x03a
    f32 farclip_hack;              // 0x040
    u8 cam_pos_seek;               // 0x044
    u8 cam_angle_seek;             // 0x045
    u8 reflection_range;           // 0x046
    u8 raycast_step;               // 0x047
    u8 platform_scan_distance;     // 0x048
    unsigned char pad_049[0x1];    // 0x049
    i16 max_ter_platforms;         // 0x04a
    i16 max_ter_groups;            // 0x04c
    i16 music_other_index;         // 0x04e
    f32 cam_tilt;                  // 0x050
    f32 hover_height;              // 0x054
    u8 water_ripple_start_rgba[4]; // 0x058
    u8 water_ripple_end_rgba[4];   // 0x05c
    f32 water_ripple_life;         // 0x060
    f32 cam_pullback_dist;         // 0x064
    f32 cam_lateral_dist;          // 0x068
    f32 cam_look_rot_mul_x;        // 0x06c
    f32 cam_look_rot_mul_y;        // 0x070
    f32 reflection_y;              // 0x074
} LEVELDATA;

extern volatile LEVELDATA *levelconfig_ldata;
