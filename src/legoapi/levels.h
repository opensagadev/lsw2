// from saga-pc src/legoapi/world/level.h
#pragma once

#include "common.h"

#define LEVEL_MAP 0xb0

/* LEVELDATA.flags */
enum LEVEL_FLAGS {
    LEVEL_CONFIG_LOADED = 0x1,        /* set once the level's config file has been read */
    LEVEL_TERRAIN = 0x8,              /* it has a terrain file */
    LEVEL_FLAT_TERRAIN = 0x10,        /* flat_terrain */
    LEVEL_STATUS = 0x40,              /* reads levels\\status\\status.txt */
    LEVEL_METAL = 0x80,               /* metal */
    LEVEL_FIX_STROBING_ANIMS = 0x100, /* fix_strobing_anims */
    LEVEL_DOUBLE_SCORE = 0x800        /* double_score */
};

typedef struct level_data_s { // size 0x78
    i32 name_id;              // 0x000

    union {
        u32 flags; // 0x004, LEVEL_

        struct {
            u32 loaded_config : 1;
            u32 unknown_flags_1 : 3;
            u32 flat_terrain : 1;
            u32 unknown_flags_5 : 2;
            u32 metal : 1;
            u32 unknown_flags_8 : 3;
            u32 double_score : 1;
        };
    };

    char *dir;                                                               // 0x008
    char *name;                                                              // 0x00c
    void (*load)(struct WORLDINFO_s *world, void *buffer, void *buffer_end); // 0x010
    void (*init)(struct WORLDINFO_s *world);                                 // 0x014
    void (*reset)(struct WORLDINFO_s *world);                                // 0x018
    void (*update)(struct WORLDINFO_s *world);                               // 0x01c
    void (*always_update)(struct WORLDINFO_s *world);                        // 0x020
    void (*draw)(struct WORLDINFO_s *world);                                 // 0x024
    void (*draw_panel)(struct WORLDINFO_s *world);                           // 0x028
    i16 music_index;                                                         // 0x02c
    u8 mipmap_mode;                                                          // 0x02e
    u8 blob_shadow_alpha;                                                    // 0x02f
    i8 area_index;                                                           // 0x030
    i8 unknown_031;                                                          // 0x031, where the vehicles of the level belong
    u8 blob_shadow_fade_near;                                                // 0x032
    u8 blob_shadow_fade_far;                                                 // 0x033
    f32 near_clip;                                                           // 0x034
    i16 far_clip;                                                            // 0x038
    u8 bg_red_top;                                                           // 0x03a
    u8 bg_red_bottom;                                                        // 0x03b
    u8 bg_green_top;                                                         // 0x03c
    u8 bg_green_bottom;                                                      // 0x03d
    u8 bg_blue_top;                                                          // 0x03e
    u8 bg_blue_bottom;                                                       // 0x03f
    f32 farclip_hack;                                                        // 0x040
    u8 cam_pos_seek;                                                         // 0x044
    u8 cam_angle_seek;                                                       // 0x045
    u8 reflection_range;                                                     // 0x046
    u8 raycast_step;                                                         // 0x047
    u8 platform_scan_distance;                                               // 0x048
    unsigned char pad_049[0x1];                                              // 0x049
    i16 max_ter_platforms;                                                   // 0x04a
    i16 max_ter_groups;                                                      // 0x04c
    i16 music_other_index;                                                   // 0x04e
    f32 cam_tilt;                                                            // 0x050
    f32 hover_height;                                                        // 0x054
    u8 water_ripple_start_rgba[4];                                           // 0x058
    u8 water_ripple_end_rgba[4];                                             // 0x05c
    f32 water_ripple_life;                                                   // 0x060
    f32 cam_pullback_dist;                                                   // 0x064
    f32 cam_lateral_dist;                                                    // 0x068
    f32 cam_look_rot_mul_x;                                                  // 0x06c
    f32 cam_look_rot_mul_y;                                                  // 0x070
    f32 reflection_y;                                                        // 0x074
} LEVELDATA;

#define LEVELCOUNT 180

extern volatile LEVELDATA *levelconfig_ldata; // volatile: see config.cpp

#ifdef __cplusplus
extern "C" {
#endif
    extern LEVELDATA LDataList[LEVELCOUNT];
    extern int LastLData;
    extern int MiniCutCam;
    extern struct AIMESSAGESYS_s *gizaimessagesys;
    extern struct APICHARACTERMODELLIST_s *CurrentStoryCList;
#ifdef __cplusplus
}
#endif

/* The members of LEVELDATA from near_clip to bg_blue_bottom, as GameDisplaySettings takes them. */
typedef struct LEVEL_DISPLAY {
    float near_clip;
    i16 far_clip;
    u8 bg_red_top;
    u8 bg_red_bottom;
    u8 bg_green_top;
    u8 bg_green_bottom;
    u8 bg_blue_top;
    u8 bg_blue_bottom;
} LEVEL_DISPLAY;
