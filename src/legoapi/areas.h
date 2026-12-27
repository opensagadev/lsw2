// from saga-pc src/legoapi/lib/hub.h
#pragma once

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/nu3d/nuspecial.h"
#ifdef __cplusplus
}
#endif

#define AREA_COUNT 29

/* An area: a group of levels (its other members are not known yet). */
typedef struct area_data_s {
    i16 *levels;              /* 0x00 */
    char *dir;                /* 0x04, of its config file below levels */
    char *file;               /* 0x08 */
    char *door_name;          /* 0x0c, what is in the hub for it, by name */
    char *minikit_door_name;  /* 0x10 */
    char *viewer_spline_name; /* 0x14 */
    i16 name_id;              /* 0x18, in TTab */
    i16 text_id;              /* 0x1a, of the text before it */
    char *light_name;         /* 0x1c */
    float minikit_height;     /* 0x20, what lifts its model in the hub */
    void (*new_area)(void);   /* 0x24, when the players come in */
    i16 minikit_id;           /* 0x28, a character of the list */
    u8 flags;                 /* 0x2a */
    unsigned char unknown_2b;
    unsigned int buildup_target[2];    /* 0x2c, coins that fill the bar, in the story and in free play */
    u16 challenge_trial_time;          /* 0x34, seconds */
    i8 cheat_index;                    /* 0x36, in Cheat, what the red brick gives; -1 for none */
    u8 level_count;                    /* 0x37 */
    i8 episode_index;                  /* 0x38 */
    i8 area_index;                     /* 0x39, in the episode */
    i16 unknown_3a;                    /* 0x3a, a level: the one after the last in free play */
    struct AREA_SAVE *save;            /* 0x3c */
    struct obstacle_s *door;           /* 0x40, the door to it in the hub, locked until the area is */
    struct obstacle_s *minikit_door;   /* 0x44, locked until a piece of its minikit is found */
    NUHSPECIAL open_light;             /* 0x48, shown at a door that is open */
    NUHSPECIAL closed_light;           /* 0x54 */
    struct nugspline_s *viewer_spline; /* 0x60, the camera of the minikit viewer and what it looks at */
    i16 *free_play_characters;         /* 0x64, ends with -1 */
    i16 music_index;                   /* 0x68 */
    unsigned char unknown_6a[2];
} AREA_DATA;

typedef struct episode_data_s {
    i16 name_id;              /* 0x00 */
    i16 text_id;              /* 0x02 */
    i8 areas[13];             /* 0x04, ends with -1 */
    unsigned char all_count;  /* 0x11, of its areas */
    unsigned char area_count; /* 0x12, without the ones of flags 6 */
    signed char unknown_13;   /* an area, -1 for none */
    signed char unknown_14;   /* and another */
    unsigned char unknown_15[3];
} EPISODE_DATA;

typedef char check_AREA_DATA_size[sizeof(AREA_DATA) == 0x6c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern AREA_DATA AData[AREA_COUNT];
    extern int Area;
    extern EPISODE_DATA EDataList[3];

    int AreaFromMiniKitID(int id);
    int Old_AreaFromMiniKitID(int id);
    int CountOpenEpisodeAreas(int episode, int area);
    int EpisodeComplete(int episode, int *complete_count);
    void ClearUpAreaData(void);
    void DumpAreaData(int mode);
    unsigned char LevelCharacterID(i16 id);
#ifdef __cplusplus
}
#endif
