// from saga-pc src/legogame/game.h, legoapi/audio/audio.h
#pragma once

#include "common.h"

typedef struct OPTIONSSAVE {
    unsigned char rumble_1; /* for each player */
    unsigned char rumble_2;
    unsigned char dolby_surround;
    unsigned char sound_volume;
    unsigned char music_volume;
    unsigned char master_volume;
    unsigned char music_enabled;
    signed char screen_x;
    signed char screen_y;
    unsigned char option_0009;
    unsigned char option_000a;
    unsigned char widescreen;
    unsigned char brightness;
} OPTIONSSAVE;

/* What the player has done in an area. */
typedef struct AREA_SAVE {
    unsigned char unlocked;
    unsigned char complete;
    unsigned char buildup_done[2]; /* in the story and in free play */
    unsigned char minikit_complete;
    unsigned char minikit_count;
    unsigned char red_brick_collected;
    unsigned char unknown_7;
    float challenge_time;
} AREA_SAVE;

typedef struct EPISODESAVE {
    float time;
    float superstory_time_limit;
    unsigned int superstory_score_target;
    unsigned char superstory_complete;
    unsigned char pad_d[3];
} EPISODESAVE;

typedef struct GAMESAVE {
    unsigned char header_00;                   /* 0x000 */
    unsigned char difficulty;                  /* 0x001 */
    unsigned char header_02;                   /* 0x002 */
    unsigned char areas_opened;                /* 0x003 */
    OPTIONSSAVE options_save;                  /* 0x004 */
    unsigned char unknown_011;                 /* 0x011 */
    i16 level_save[181];                       /* 0x012 */
    AREA_SAVE area_save[29];                   /* 0x17c */
    EPISODESAVE episode_save[3];               /* 0x2d8 */
    unsigned int hint_purchased_bits[2];       /* 0x308 */
    unsigned int character_shop_bits[2];       /* 0x310, the characters bought in the shop */
    unsigned int extra_unlocked_bits[1];       /* 0x318 */
    unsigned int gold_brick_purchased_bits[1]; /* 0x31c, eight bits */
    unsigned char customiser[2][12];           /* 0x320, the piece of each category */
    unsigned int character_purchased_bits[8];  /* 0x338 */
    unsigned int character_unlocked_bits[8];   /* 0x358 */
    unsigned int extra_purchased_bits;         /* 0x378 */
    unsigned int hints_done[2];                /* 0x37c */
    unsigned int coins;                        /* 0x384 */
    u16 completion_points;                     /* 0x388 */
    unsigned char gold_bricks;                 /* 0x38a */
    unsigned char unknown_38b;                 /* 0x38b */
    float game_time;                           /* 0x38c */
    unsigned char unknown_390;                 /* 0x390 */
    unsigned char unknown_391;                 /* 0x391 */
    unsigned char unknown_392;                 /* 0x392 */
    unsigned char unknown_393;                 /* 0x393 */
    float mission_times[10];                   /* 0x394 */
    unsigned char missions_complete[10];       /* 0x3bc */
    unsigned char unknown_3c6[2];              /* 0x3c6 */
    char weirdo_names[2][16];                  /* 0x3c8 */
    unsigned char weirdo_named[2];             /* 0x3e8 */
    unsigned char unknown_3ea[2];              /* 0x3ea */
} GAMESAVE;

typedef char check_GAMESAVE_size[sizeof(GAMESAVE) == 0x3ec ? 1 : -1];

/* What the first game saved. */
typedef struct OLDGAMESAVE {
    unsigned char missing; /* 0x000 */
    unsigned char unknown_001[0x113 - 0x1];
    unsigned char characters[22][8]; /* 0x113 */
    unsigned char unknown_1c3[0x1d8 - 0x1c3];
    unsigned int purchased[5]; /* 0x1d8 */
    unsigned char unknown_1ec[0x210 - 0x1ec];
} OLDGAMESAVE;

/* How easy the game is, from how the players do. */
typedef struct ADAPTIVEDIFFICULTY {
    int level;         /* -4 to 4 */
    float accumulator; /* 0 to 1 */
    float unknown_8;
} ADAPTIVEDIFFICULTY;

/* An object that the game draws by its number. */
typedef struct OBJECTTABLE {
    int scene; /* the scene it is in: 0 the things, 1 the level, 2 the characters, 3 the level's or the vehicles', 4 the panel */
    char *name;
} OBJECTTABLE;

/* The blade of a light sabre. */
typedef struct BLADE {
    i16 unknown_0;
    i16 model;               /* 0x2, of the glow around what the force moves */
    i16 force_colour;        /* 0x4 */
    i16 combo_effect;        /* 0x6 */
    i16 spark_effect;        /* 0x8, where it touches the level */
    unsigned char colour[3]; /* 0xa */
    unsigned char unknown_d[3];
} BLADE;

#ifdef __cplusplus
extern "C" {
#endif
    extern GAMESAVE Game;
    extern OPTIONSSAVE TempOptions;
    extern int GAMEDEMO;
    extern int SHOPACTIVE;
    extern float DEFAULT_MOVE_RANGE;
    extern struct nugspline_s *ObstacleCamSpl;
    extern int disable_narrow_socks;
    extern int g_unk0066a2b8;          /* how often the players died in the area */
    extern int g_unk0066a2c0;          /* and in the level */
    extern int speeder_hitpoints_lost; /* how many speeders were shot down */
    extern float g_unk037007d0;
    extern float drop_back_in_timer;
    extern int FreePlay;
    extern int VehicleArea;
    extern float TargetDist_Near2;
    extern float TargetDist_Mid2;
    extern u16 TargetDeg_Near;
    extern u16 TargetDeg_Mid;
    extern u16 TargetDeg_Far;
    extern float g_unk0064cedc; /* how long a shield flickers after a hit */
    extern int BonusWinner;
    void BuildIt_SetToStart(struct GIZBUILDIT *buildit, int effect, int first);
    extern ADAPTIVEDIFFICULTY adaptivedifficulty;
    extern int g_unk03735fbc;
    float AdaptiveDifficultyChange(ADAPTIVEDIFFICULTY *difficulty, float amount);
    extern int g_unk036f60d0;
    extern int players_cannot_exit_speeder;
    extern float g_unk038a7460; /* the least y of the normal of a floor that one stands on */
    extern int BonusArea;
    extern int LevSafePlatID[2];
    extern int NextArea_FreePlay;
    extern int SuperStory;
    extern unsigned int SuperStoryScore;
    extern int UsePlayerList;
    extern int Paused;
    extern int pause_i_pad;
    extern int new_mode;
    extern int ResetBits;
    extern int reset_restart;
    extern int reset_area;
    extern int gone_through_door_to_new_level;
    extern int editor_active;
    /* The level to go to, -1 for none. */
    extern int new_level;

    extern OBJECTTABLE ObjectTable[];
    /* The signals that the level's texture animations wait for. */
    extern unsigned int texanimbits;
    extern struct numtl_s *g_unk037106f0;
    extern struct numtl_s *g_unk037106f4;
    extern struct numtl_s *g_unk03710f10;
    void NewGame(void);
    void NewGameMode(int mode);
    void ResumeGame(int resume_sfx);
    void RestoreOptions(void);
    void NewLevelFromMenu(int level);
    float GameSetSoundVolume(OPTIONSSAVE *options);
    float GameGetMusicVolume(OPTIONSSAVE *options);
    float GameSetMusicVolume(OPTIONSSAVE *options);
    void ReCalculateCompletionPoints(void);
    void UpdateGameComplete(void);
    void DropOut(int player, int resume, int force);
    void Game_KillPart(struct PART_s *part, int reason);
    void DeflectPart(struct PART_s *part, struct GameObject_s *object, float speed, float gravity, int deflect, int debris);
    void FUN_004398e0(struct PART_s *part, int reason);
    struct PART_s *FindIncomingPart(void *owner, struct nuvec_s *position, float radius, unsigned int flags, float range);
#ifdef __cplusplus
}
#endif
