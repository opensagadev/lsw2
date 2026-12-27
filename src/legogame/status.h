// from saga-pc src/legogame/legoapi_status.h
#ifndef STATUS_H
#define STATUS_H

#include "legoapi/gamepads.h"

struct area_data_s;

/* STATUSPACKET.phases: what the screen shows, one after the other */
#define STATUS_STAGE_TRUE_JEDI 1       /* the bar was filled for the first time */
#define STATUS_STAGE_TRUE_JEDI_SCORE 2 /* the coins collected, the bar not filled */
#define STATUS_STAGE_COINS 3
#define STATUS_STAGE_MINIKIT 4
#define STATUS_STAGE_NEW_CHARACTERS 5
#define STATUS_STAGE_PROMPT 9
#define STATUS_STAGE_EXIT 10
#define STATUS_STAGE_SAVE 11
#define STATUS_STAGE_FADE 12
#define STATUS_STAGE_EPISODE1_COMPLETE 13
#define STATUS_STAGE_EPISODE2_COMPLETE 14
#define STATUS_STAGE_EPISODE3_COMPLETE 15
#define STATUS_STAGE_AREA_COMPLETE 16
#define STATUS_STAGE_SUPER_STORY_COMPLETE 17
#define STATUS_STAGE_SUPER_STORY_TIME 18
#define STATUS_STAGE_SUPER_STORY_SCORE 19
#define STATUS_STAGE_ALL_MINIKITS 20
#define STATUS_STAGE_RED_BRICK 21
#define STATUS_STAGE_GOLD_BRICK 22
#define STATUS_STAGE_BONUS_WIN 23
#define STATUS_STAGE_BONUS_TIME 24
#define STATUS_STAGE_BONUS_COMPLETE 25
#define STATUS_STAGE_MISSION 26

/* What the screen after a level keeps. */
typedef struct STATUSPACKET {
    struct area_data_s *area;         /* 0x00 */
    unsigned int *score;              /* 0x04, Game.coins */
    RUMBLE_PACKET_RESOURCE rumble[2]; /* 0x08 */
    float area_time;                  /* 0x30 */
    float phase_time;                 /* 0x34 */
    float phase_duration;             /* 0x38 */
    float buildup_coins;              /* 0x3c */
    float buildup_target;             /* 0x40 */
    float buildup_percent;            /* 0x44 */
    float previous_best_time;         /* 0x48 */
    float new_best_time;              /* 0x4c, 0 when it is not better */
    float superstory_time;            /* 0x50 */
    float elapsed_time;               /* 0x54 */
    unsigned int previous_best_score; /* 0x58 */
    unsigned int new_best_score;      /* 0x5c */
    unsigned int original_score;      /* 0x60 */
    unsigned int reward_score;        /* 0x64 */
    unsigned int time_reward_score;   /* 0x68 */
    unsigned int final_reward_score;  /* 0x6c */
    unsigned int superstory_score;    /* 0x70 */
    int coins_remaining[2];           /* 0x74, what is not added to the score yet */
    int coins_total[2];               /* 0x7c, what each player collected */
    int new_minikits;                 /* 0x84 */
    unsigned char unknown_88[4];
    i16 player_models[2];               /* 0x8c */
    unsigned char player_active[2];     /* 0x90 */
    unsigned char player_count;         /* 0x92 */
    unsigned char unknown_93;           /* 0x93 */
    unsigned char free_play;            /* 0x94 */
    unsigned char buildup_done;         /* 0x95 */
    unsigned char continue_story;       /* 0x96, there is a next chapter */
    unsigned char minikit_count;        /* 0x97 */
    unsigned char minikit_max;          /* 0x98 */
    unsigned char phase_count;          /* 0x99 */
    unsigned char phase;                /* 0x9a, index in phases */
    unsigned char step;                 /* 0x9b, of the phase */
    unsigned char unknown_9c;           /* 0x9c, the area was left before its end */
    unsigned char save_step;            /* 0x9d */
    unsigned char exit;                 /* 0x9e, back to the hub was chosen */
    unsigned char new_minikit_complete; /* 0x9f */
    unsigned char newly_completed;      /* 0xa0 */
    unsigned char super_story;          /* 0xa1 */
    unsigned char bonus;                /* 0xa2 */
    unsigned char super_bonus;          /* 0xa3 */
    unsigned char bonus_winner;         /* 0xa4 */
    unsigned char previous_completion;  /* 0xa5 */
    unsigned char previous_gold_bricks; /* 0xa6 */
    unsigned char unknown_a7;           /* 0xa7 */
    unsigned char mission_state;        /* 0xa8, MISSION_STATE_ */
    unsigned char unknown_a9;           /* 0xa9 */
    unsigned char unknown_aa[2];
    signed char unknown_ac; /* 0xac */
    unsigned char unknown_ad[7];
    signed char phases[0x20];       /* 0xb4, STATUS_STAGE_, ends with -1 */
    unsigned char gold_brick[0x20]; /* 0xd4, by phase: it gives a gold brick */
    signed char area_id;            /* 0xf4 */
    signed char next_area;          /* 0xf5 */
    signed char episode_id;         /* 0xf6 */
    signed char chapter;            /* 0xf7 */
    i16 gold_brick_messages[16];    /* 0xf8, their numbers in TTab */
} STATUSPACKET;

typedef char check_STATUSPACKET_size[sizeof(STATUSPACKET) == 0x118 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern STATUSPACKET StatusPacket;

    void MakeStatusPacket(int area, int unknown);
    void DrawStatusPacket(void);
    void FinishStatusPacket(int exit);
    void UpdateAchievements(int unused);
    void UpdateStatusPacket(void);
    void NewStatusRumbleBuzz(int player, float amount, float buzz, int priority);
    void StatusRumbleUpdate(void);
#ifdef __cplusplus
}
#endif

#endif
