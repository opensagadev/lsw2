// from saga-pc src/legoapi/characters/core/character.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/gamelib/apiobject.h"
#ifdef __cplusplus
}
#endif

#define CHARCOUNT 240

/* The numbers of the characters that the code names. */
#define ID_SPEEDERBIKE 25
#define CHARCATEGORYCOUNT 8

/* A name for a kind of character that scripts can test (IsCategory). */
typedef struct CHARCATEGORY {
    char *name;
    unsigned int model_flags; /* CHARACTERDATA.model_flags that a character needs */
} CHARCATEGORY;

/* CHARACTERDATA.model_flags: the keywords of a character's config file */
#define CHARACTER_MODEL_CONFIGURED 0x1                         /* set once the character config has been read */
#define CHARACTER_MODEL_BADDIE 0x4                             /* baddie */
#define CHARACTER_MODEL_JEDI 0x8                               /* jedi */
#define CHARACTER_MODEL_DROID 0x10                             /* droid */
#define CHARACTER_MODEL_PROTOCOL 0x20                          /* protocol (with CHARACTER_MODEL_DROID) */
#define CHARACTER_MODEL_ASTROMECH 0x40                         /* astromech (with CHARACTER_MODEL_DROID) */
#define CHARACTER_MODEL_BLASTER 0x80                           /* blaster (with CHARACTER_MODEL_CAN_FIRE) */
#define CHARACTER_MODEL_ORIENTATE 0x100                        /* orientate */
#define CHARACTER_MODEL_NEUTRAL 0x200                          /* neutral */
#define CHARACTER_MODEL_CAN_OPEN_DOORS 0x400                   /* can_open_doors */
#define CHARACTER_MODEL_NON_STICK 0x800                        /* non_stick */
#define CHARACTER_MODEL_CAN_SHOOT_OFFSCREEN 0x1000             /* can_shoot_offscreen */
#define CHARACTER_MODEL_VEHICLE 0x2000                         /* vehicle */
#define CHARACTER_MODEL_DONT_PUSH 0x4000                       /* dontpush */
#define CHARACTER_MODEL_JETPACK 0x8000                         /* jetpack */
#define CHARACTER_MODEL_COMPLEX_SHADOW 0x10000                 /* complex_shadow */
#define CHARACTER_MODEL_OLD_HEAD_MOVEMENT 0x20000              /* oldheadmovement */
#define CHARACTER_MODEL_TELEPORT 0x40000                       /* teleport */
#define CHARACTER_MODEL_UNTARGETABLE 0x80000                   /* untargetable */
#define CHARACTER_MODEL_ZIPUP 0x100000                         /* zipup */
#define CHARACTER_MODEL_CANNOT_BIG_JUMP 0x200000               /* cannotbigjump */
#define CHARACTER_MODEL_NO_OFFPATH_TELEPORT 0x400000           /* no_offpath_teleport */
#define CHARACTER_MODEL_BOUNTY_HUNTER 0x1000000                /* bounty_hunter */
#define CHARACTER_MODEL_NO_KILL_PARTS 0x2000000                /* no_kill_parts */
#define CHARACTER_MODEL_MINIKIT 0x4000000                      /* minikit */
#define CHARACTER_MODEL_RESPAWN 0x8000000                      /* respawn */
#define CHARACTER_MODEL_CAN_FIRE 0x10000000                    /* can_fire */
#define CHARACTER_MODEL_ONLY_ACTIVE_WHEN_TAKEN_OVER 0x20000000 /* only_active_when_taken_over */
#define CHARACTER_MODEL_BEAST 0x40000000                       /* beast */

/* PLAYERCHARACTERCONFIG.flags: the same for the game's own part */
#define CHARACTER_GAME_BANKING 0x1
#define CHARACTER_GAME_CHOKE 0x2
#define CHARACTER_GAME_LIGHTNING 0x4
#define CHARACTER_GAME_NO_TIPTOE 0x8
#define CHARACTER_GAME_ALREADY_GOT_HAT 0x10
#define CHARACTER_GAME_PUNCH_WEAPON_OUT 0x20
#define CHARACTER_GAME_CAN_TAKE_OVER 0x40
#define CHARACTER_GAME_DONT_MOVE 0x80
#define CHARACTER_GAME_TURNING_CIRCLE 0x100
#define CHARACTER_GAME_SLIDE_ORIENTATION 0x200
#define CHARACTER_GAME_CAN_DRAG_BOMBS 0x400
#define CHARACTER_GAME_EXTRA_TOGGLE 0x800
#define CHARACTER_GAME_CAN_FLATTEN 0x1000
#define CHARACTER_GAME_DONT_MOVE_OUT_OF_WAY 0x2000
#define CHARACTER_GAME_RESIST_ZAP 0x4000
#define CHARACTER_GAME_GHOST 0x8000
#define CHARACTER_GAME_HAS_NO_TURN 0x10000

/* PLAYERCHARACTERCONFIG.variant */
#define CHARVARIANT_STORMTROOPER 0
#define CHARVARIANT_FETT 1
#define CHARVARIANT_MACEWINDU 2
#define CHARVARIANT_BATTLEDROID 3
#define CHARVARIANT_WOOKIEE 4
#define CHARVARIANT_OBIWANKENOBI 5
#define CHARVARIANT_LEIA 6
#define CHARVARIANT_CLONE 7
#define CHARVARIANT_REBEL 8
#define CHARVARIANT_TIE 9
#define CHARVARIANT_LANDO 10
#define CHARVARIANT_WEIRDO 11
#define CHARVARIANT_LUKE 12
#define CHARVARIANT_PADME 13

struct CHARACTER_EFFECT_CONFIG;
struct GameObject_s;

typedef struct PLAYERCHARACTERCONFIG { // size 0x11c
    f32 stop_speed;                    // 0x000
    f32 idle_speed;                    // 0x004
    f32 tiptoe_speed;                  // 0x008
    f32 walk_speed;                    // 0x00c
    f32 run_speed;                     // 0x010
    f32 backwards_factor;              // 0x014
    f32 gravity;                       // 0x018
    f32 lunge_gravity;                 // 0x01c
    f32 slam_gravity;                  // 0x020
    f32 hover_height;                  // 0x024
    f32 jump_speed;                    // 0x028
    f32 jump_duration;                 // 0x02c
    f32 jump_height;                   // 0x030
    f32 second_jump_speed;             // 0x034
    f32 second_jump_duration;          // 0x038
    f32 second_jump_height;            // 0x03c
    f32 acceleration;                  // 0x040
    f32 lunge_speed;                   // 0x044
    f32 lunge_jump_speed;              // 0x048
    f32 slam_jump_speed;               // 0x04c
    f32 double_jump_speed;             // 0x050
    f32 jump_hold_duration;            // 0x054
    f32 unknown_058;                   // 0x058
    f32 head_yaw_limit;                // 0x05c
    f32 head_pitch_limit;              // 0x060
    f32 head_turn_rate;                // 0x064
    f32 lean_max;                      // 0x068
    f32 lean_min;                      // 0x06c
    f32 viewdistance;                  // 0x070
    f32 heardistance;                  // 0x074
    f32 maxviewheight;                 // 0x078
    f32 minviewheight;                 // 0x07c
    f32 turn_rate;                     // 0x080
    f32 turn_rate_2;                   // 0x084
    f32 speed_up_time;                 // 0x088
    f32 slow_down_time;                // 0x08c
    f32 jump_move_speed_scale;         // 0x090
    f32 loop_height;                   // 0x094
    f32 shadow_radius;                 // 0x098
    u32 flags;                         // 0x09c
    i32 shop_cost;                     // 0x0a0
    u32 layer_mask_special;            // 0x0a4
    u32 layer_mask;                    // 0x0a8
    u32 layer_mask_medium;             // 0x0ac
    u32 layer_mask_low;                // 0x0b0
    u32 layer_mask_dead;               // 0x0b4
    f32 layer_distance_medium;         // 0x0b8
    f32 layer_distance_low;            // 0x0bc
    f32 ai_update_distances[4];        // 0x0c0
    u8 ai_update_intervals[4];         // 0x0d0
    i16 sfx_misc[6];                   // 0x0d4, up to the first -1
    i16 sfx_die;                       // 0x0e0
    i16 sfx_hurt;                      // 0x0e2
    i16 sfx_engine;                    // 0x0e4
    i16 sfx_shoot;                     // 0x0e6
    i16 sfx_footstep;                  // 0x0e8
    i16 weapon_model;                  // 0x0ea
    i16 collect_index;                 // 0x0ec, its item in MasterCollection
    i16 coin_value;                    // 0x0ee
    u16 shadow_locators;               // 0x0f0
    u16 thrust_locators;               // 0x0f2
    u8 hitpoints;                      // 0x0f4
    u8 shield_hitpoints;               // 0x0f5
    u8 blob_shadow_alpha;              // 0x0f6
    u8 flags_0f7;                      // 0x0f7, 1: the item of kind 4
    i8 weapon_joints[4];               // 0x0f8
    i8 weapon_shoot_joints[4];         // 0x0fc
    i8 streak_joints[4][2];            // 0x100
    i8 hand_locators[2];               // 0x108
    i8 rocket_locator;                 // 0x10a
    i8 shield_locator;                 // 0x10b
    i8 head_locator;                   // 0x10c
    i8 collision_locator;              // 0x10d
    i8 thingy_locator;                 // 0x10e
    i8 helmet_locator;                 // 0x10f
    i8 throw_locator;                  // 0x110
    i8 ride_locator;                   // 0x111
    i8 poo_locator;                    // 0x112
    i8 hair_layer;                     // 0x113
    i8 variant;                        // 0x114
    u8 streak_color;                   // 0x115
    i8 head_joint;                     // 0x116
    i8 cloak_joint;                    // 0x117
    i8 cloak_joint_2;                  // 0x118
    unsigned char pad_119[0x3];        // 0x119
} PLAYERCHARACTERCONFIG;

typedef struct characterdata_s {                    // size 0x48
    i32 name_id;                                    // 0x000
    u32 model_flags;                                // 0x004
    char *dir;                                      // 0x008
    char *name;                                     // 0x00c
    CHARACTERANIM_CONFIG *animations;               // 0x010
    void (*move_fn)(struct GameObject_s *);         // 0x014
    void (*animate_fn)(struct GameObject_s *);      // 0x018
    void (*post_animate_fn)(struct GameObject_s *); // 0x01c
    PLAYERCHARACTERCONFIG *game_character;          // 0x020
    struct CHARACTER_EFFECT_CONFIG *effects;        // 0x024
    f32 scaled_radius;                              // 0x028
    f32 collision_radius;                           // 0x02c
    f32 bottom;                                     // 0x030
    f32 top;                                        // 0x034
    f32 model_scale;                                // 0x038
    u8 flags;                                       // 0x03c
    unsigned char pad_03d[1];                       // 0x03d
    i16 icon_model;                                 // 0x03e
    u32 ai_path_capabilities;                       // 0x040
    u32 extra_flags;                                // 0x044
} CHARACTERDATA;

#ifdef __cplusplus
extern "C" {
#endif
    extern CHARACTERDATA CDataList[CHARCOUNT];
    extern LEVELCHARACTERGLOBALID *LevelCharacterGlobalIDFn;
    extern LEVELCHARACTERTYPEID *LevelCharacterTypeIDFn;

    extern CHARCATEGORY CharCategory[CHARCATEGORYCOUNT];
    int IsCategory(struct GameObject_s *object, int category);
#ifdef __cplusplus
}
#endif
