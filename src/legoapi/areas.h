// from saga-pc src/legoapi/lib/hub.h
#pragma once

#include "common.h"

#define AREA_COUNT 29

/* An area: a group of levels (its other members are not known yet). */
typedef struct area_data_s {
    i16 *levels; /* 0x00 */
    char *dir;   /* 0x04, of its config file below levels */
    char *file;  /* 0x08 */
    unsigned char unknown_0c[0x18 - 0xc];
    i16 name_id; /* 0x18, in TTab */
    i16 text_id; /* 0x1a, of the text before it */
    unsigned char unknown_1c[0x24 - 0x1c];
    void (*new_area)(void); /* 0x24, when the players come in */
    i16 minikit_id;         /* 0x28, a character of the list */
    unsigned char flags;    /* 0x2a */
    unsigned char unknown_2b;
    int buildup_target[2];    /* 0x2c, coins that fill the bar, in the story and in free play */
    u16 challenge_trial_time; /* 0x34, seconds */
    i8 cheat_index;           /* 0x36, in Cheat, what the red brick gives; -1 for none */
    u8 level_count;           /* 0x37 */
    i8 episode_index;         /* 0x38 */
    i8 area_index;            /* 0x39, in the episode */
    i16 unknown_3a;           /* 0x3a, a level: the one after the last in free play */
    struct AREA_SAVE *save;   /* 0x3c */
    unsigned char unknown_40[0x60 - 0x40];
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
