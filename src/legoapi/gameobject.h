// from saga-pc src/legoapi/items/base/apiobject.h
#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/rtl/rtl.h"
#include "legoapi/characters.h"
#include "legoapi/charshadows.h"
#include "legoapi/edsplines.h"
#include "gameapi/ai/aisys/socksys.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

#define APIOBJECT_BOSS 0x1000000                /* SetBoss */
#define APIOBJECT_CAN_DEFEND 0x2                /* CanDefend */
#define APIOBJECT_DONT_AIM_AT 0x20000000        /* DontAimAt */
#define APIOBJECT_IMMUNE_TO_KILL_TERRAIN 0x8000 /* ImmuneToKillTerrain */
#define APIOBJECT_RESPAWNABLE 0x10000           /* Respawnable, Kill respawn */
#define APIOBJECT_RESPAWN_AT_ORIGIN 0x20000     /* Respawnable origin, Kill respawn_at_origin */
#define APIOBJECT_SHOOT_OPPONENTS 0x20          /* SetShootOpponents */

#define AIPACKET_NO_CREATURE 0xff
#define AIPACKET_RESET_ACTIVE 2                     /* spawned */
#define AIPACKET_ZERO_ACCELERATION 0x40000          /* SetZeroAcceleration: the pad input of the character is zero */
#define APIOBJECT_BEEN_HIT 0x1                      /* hit this frame (ObjHitObj, a batarang); the BeenHit condition */
#define APIOBJECT_BOLTS_DONT_GET_DEFLECTED_BACK 0x1 /* SetBoltsDontGetDeflectedBack */
#define APIOBJECT_CANNOT_BE_FORCED_BACK 0x2000000   /* CannotBeForcedBack */
#define APIOBJECT_CANNOT_BE_SEEN 0x40000000         /* CannotBeSeen */
#define APIOBJECT_FLAG_CHARACTER 0x1000
#define APIOBJECT_FLAG_IN_USE 0x1                /* the object slot is live */
#define APIOBJECT_FLAG_PLAYER_ACTIVE 0x80        /* set when a player drops in, cleared when it drops out */
#define APIOBJECT_IGNORE_SHOVE_SYSTEM 0x20000000 /* IgnoreShoveSystem */
#define APIOBJECT_NO_GRAVITY 0x10000000          /* ApplyGravity FALSE */
#define APIOBJECT_SIDE_BADDIE 0x1
#define APIOBJECT_UPDATE_SOCK_POS 0x800 /* UpdateSockPos (also UseCurrentSpeed, RaceOpponent) */
#define CHARACTER_CONTEXT_BEEN_TAKEN_OVER 61
#define CHARACTER_CONTEXT_FLATTEN 63
#define CHARACTER_CONTEXT_ACTIVATE 67
#define CHARACTER_CONTEXT_BIG_JUMP 32
#define CHARACTER_CONTEXT_DEACTIVATED 24
#define CHARACTER_CONTEXT_FORCED_BACK 35
#define CHARACTER_CONTEXT_GRAB 58
#define CHARACTER_CONTEXT_GET_IN 62
#define CHARACTER_CONTEXT_EAT 65
#define CHARACTER_CONTEXT_COUNT 69
#define CHARACTER_CONTEXT_FORCE_PUSH 28
#define CHARACTER_CONTEXT_PUSH_SPINNER 41
#define CHARACTER_CONTEXT_TURN 43

struct DETONATOR_s;
struct GAMEPAD;
struct GIZBUILDIT;
struct GIZMOBLOWUP;
struct GIZMO_LEVER;
struct GIZSPINNER_s;
struct PART_s;
struct TUBE;
struct bolt_s;
struct zipup_s;

/* The lights an object was drawn with. */
typedef struct OBJECT_LIGHT_STATE_GAME {
    NUVEC ambient;
    NUVEC intensity[3];
    NUVEC direction[3];
} OBJECT_LIGHT_STATE_GAME;

/* What a player's force can see: how long ago it was, for each force object. */
typedef struct player_force_los_slot_s {
    float times[384];
} FORCELOSSLOT;

/* The player packet: the control state of one character, which ResetPlayerPacket clears. */
typedef struct PLAYERPACKET {
    CHARACTER_SHADOW_PACKET shadows;                   /* 0x000 */
    SOCKROT sock_angles;                               /* 0x064 */
    struct player_coin_packet_s *coin_packet;          /* 0x068 */
    struct player_force_los_slot_s *gizforce_los_info; /* 0x06c */
    int *gizforce_blocked;                             /* 0x070, a bit for each force object that is out of sight */
    NUMTX locator_matrices[16];                        /* 0x074 */

    union { /* 0x474 */

        struct {
            NUVEC external_force;
            NUVEC launch_origin;
            NUVEC context_position_offset;
            NUVEC camera_screen_position; /* where the camera sees it, z is negative behind the camera */
        };

        struct { /* the zip-up context: the path from where the player grabbed on to the landing */
            NUVEC entry;
            NUVEC start;
            NUVEC swing;
            NUVEC landing;
        } zipup;
    };

    NUVEC glow_position;                   /* 0x4a4 */
    NUVEC unknown_4b0;                     /* 0x4b0 */
    NUVEC attack_target_position;          /* 0x4bc */
    NUVEC attack_target_velocity;          /* 0x4c8 */
    struct GAMEPAD *pad;                   /* 0x4d4 */
    SOCKPOSITION *previous_sock_position;  /* 0x4d8 */
    struct TORPEDOPACKET *torpedo;         /* 0x4dc */
    struct gizforce_s *gizforce_target;    /* 0x4e0 */
    struct zipup_s *attached_zipup;        /* 0x4e4 */
    NUMTX *throw_matrix;                   /* 0x4e8, where the object that is thrown is */
    NUHSPECIAL *throw_special;             /* 0x4ec */
    struct gizforce_s *force_opponent;     /* 0x4f0 */
    struct PART_s *incoming_part;          /* 0x4f4 */
    struct PART_s *blocked_part;           /* 0x4f8 */
    struct PART_s *force_part;             /* 0x4fc */
    struct GIZBUILDIT *buildit;            /* 0x500 */
    struct GameObject_s *collision_target; /* 0x504 */

    union { /* 0x508 */
        struct GameObject_s *takeover_source;
        struct GameObject_s *rider;
    };

    struct GameObject_s *takeover_owner; /* 0x50c */

    union { /* 0x510 what the character works with in its context */
        void *grapple;
        struct GIZMOBLOWUP *carried_blowup;
        struct GIZSPINNER_s *pushed_spinner;
        struct PART_s *force_throw_part;
        struct TUBE *attached_tube;
        struct GIZMO_LEVER *lever;
        struct panel_movement_s *panel;
        struct TELEPORT_CONFIG *teleport;
        struct DETONATOR_s *detonator;
    };

    void *sabre_streaks[4][2];             /* 0x514 */
    struct GameObject_s *force_target;     /* 0x534 */
    struct GameObject_s *block_attacker;   /* 0x538 */
    struct GameObject_s *incoming_melee;   /* 0x53c */
    struct GameObject_s *incoming_special; /* 0x540 */
    struct bolt_s *incoming_bolt;          /* 0x544 */
    struct bolt_s *blocked_bolt;           /* 0x548 */
    struct obstacle_s *obstacle;           /* 0x54c, the one it pulls the lever of */

    union { /* 0x550 */
        int spawn_state;
        struct gizforce_s *thrown_force;
    };

    struct gizforce_s *force_in_reach;              /* 0x554 */
    struct gizforce_s *throw_highlight;             /* 0x558 */
    struct GameObject_s *throw_target;              /* 0x55c */
    void *glow_object;                              /* 0x560 */
    void *glow_pending;                             /* 0x564 */
    struct GameObject_s *airborne_collision_target; /* 0x568 */
    unsigned int force_action_target;               /* 0x56c */
    float context_timer;                            /* 0x570 */
    float last_countdown_second;                    /* 0x574 */
    float context_duration;                         /* 0x578 */
    float shield_scale;                             /* 0x57c */
    float shield_timer;                             /* 0x580 */
    float communicate_blend;                        /* 0x584 */
    float weapon_scale;                             /* 0x588 */
    float weapon_scale_rate;                        /* 0x58c */
    float sabre_collision_radius;                   /* 0x590 */
    float delayed_turn_timer;                       /* 0x594 */
    float combo_input_timer;                        /* 0x598 */
    float unknown_59c;                              /* 0x59c */
    float quick_shoot_timer;                        /* 0x5a0 */
    float torpedo_fire_cooldown;                    /* 0x5a4 */
    float ground_contact_grace_timer;               /* 0x5a8 */
    float jump_reentry_timer;                       /* 0x5ac */
    float unknown_5b0;                              /* 0x5b0 */
    float hud_icon_timer;                           /* 0x5b4 */
    float unknown_5b8[3];                           /* 0x5b8 */
    float surface_flag8_scale;                      /* 0x5c4 */
    float unknown_5c8[4];                           /* 0x5c8 */
    float terrain_origin_floor_offset;              /* 0x5d8 */
    float glow_alpha;                               /* 0x5dc */
    float glow_target;                              /* 0x5e0 */
    float glow_recovery;                            /* 0x5e4 */
    float glow_radius;                              /* 0x5e8 */
    float glow_hold;                                /* 0x5ec */
    float engine_level;                             /* 0x5f0 */
    float turn_braking;                             /* 0x5f4 */
    float fall_recovery_timer;                      /* 0x5f8 */
    float unknown_5fc;                              /* 0x5fc */
    float nearby_floor_distance;                    /* 0x600 */
    float input_toggle_hold_time;                   /* 0x604 */
    float unknown_608;                              /* 0x608 */
    float keep_time;                                /* 0x60c */
    float fall_animation_timer;                     /* 0x610 */
    float use_cooldown;                             /* 0x614 */
    float fall_hover_height;                        /* 0x618 */
    float pre_reset_hover_height;                   /* 0x61c */
    float hover_blend;                              /* 0x620 */
    float sabre_contact_sfx_timer;                  /* 0x624 */
    float platform_push_timer;                      /* 0x628 */
    float speed_boost;                              /* 0x62c */
    float thrust_effect_scale;                      /* 0x630 */
    float takeover_timer;                           /* 0x634 */
    float arrow_blend;                              /* 0x638 */
    float block_cooldown;                           /* 0x63c */
    float boundary_turn_timer;                      /* 0x640 */
    float pre_terrain_speed;                        /* 0x644 */
    float post_terrain_speed;                       /* 0x648 */
    NUVEC reset_velocity;                           /* 0x64c */
    int dynamic_light_id;                           /* 0x658 */
    u16 unknown_65c;                                /* 0x65c */
    u16 force_heading;                              /* 0x65e, to the force object */
    u16 unknown_660;                                /* 0x660 */
    u16 unknown_662;                                /* 0x662 */
    u16 unknown_664;                                /* 0x664 */
    i16 context_animation;                          /* 0x666 */
    i16 queued_context_animation;                   /* 0x668 */
    i16 previous_block_animation;                   /* 0x66a */
    i16 alternate_animation;                        /* 0x66c */
    i16 held_movement_animation;                    /* 0x66e */
    i16 released_movement_animation;                /* 0x670 */
    i16 movement_lean_angle;                        /* 0x672 */
    i16 secondary_lean_angle;                       /* 0x674 */
    i16 tertiary_lean_angle;                        /* 0x676 */

    /* the bits of saga-pc's flags_e20 and context_variant_flags are here, at other places */
    union { /* 0x678 */
        unsigned int flags_e20;

        struct {
            unsigned int : 4;
            unsigned int unknown_e20_4 : 1;
            unsigned int unknown_e20_5 : 1;
            unsigned int update_skipped : 1; /* a vehicle that waits for a player */
            unsigned int combo_in_time : 1;
            unsigned int : 2;
            unsigned int mind_trick : 1; /* the force push only confuses its victim */
            unsigned int force_highlight_only : 1;
            unsigned int : 4;
            unsigned int flags_e20_bit_16 : 1;
            unsigned int unknown_e20_17 : 1;
            unsigned int combo_ended : 1;
            unsigned int weapon_out : 1;
            unsigned int combo_waiting : 1;
            unsigned int unknown_e20_21 : 1;
            unsigned int unknown_e20_22 : 1;
            unsigned int combo_input_latched : 1;
            unsigned int unknown_e20_24 : 1;
            unsigned int unknown_e20_25 : 1;
            unsigned int : 2;
            unsigned int unknown_e20_28 : 1;
            unsigned int unknown_e20_29 : 1;
            unsigned int unknown_e20_30 : 1;
        };
    };

    union { /* 0x67c */
        u16 flags_e24;

        struct {
            u16 : 1;
            u16 origin_joint_was_ready : 1;
            u16 : 3;
            u16 weapon_was_out : 1; /* before the punch */
            u16 : 4;
            u16 boundary_turn : 1;
            u16 teleport_reverse : 1; /* from the start of the teleport's spline to its end */
            u16 loop_turn : 1;
            u16 locators_updated : 1;
        };
    };

    i16 glow_model;                      /* 0x67e */
    unsigned char effect_noise[4];       /* 0x680 */
    unsigned char combo_stage;           /* 0x684 */
    unsigned char glow_kind;             /* 0x685 */
    unsigned char glow_pending_kind;     /* 0x686 */
    unsigned char blocked_attack_stage;  /* 0x687 */
    unsigned char jump_sequence;         /* 0x688 */
    unsigned char action_movement_state; /* 0x689 */
    unsigned char block_latch;           /* 0x68a */
    unsigned char unknown_68b;           /* 0x68b */
    unsigned char shot_latched;          /* 0x68c, the bolt of this shot has gone */
    unsigned char jump_variant_state;    /* 0x68d */
    unsigned char weapon_draw_state;     /* 0x68e */
    unsigned char unknown_68f;           /* 0x68f, 0xff at a reset */
    unsigned char sabre_flags;           /* 0x690, SABRE_ */
    unsigned char sabre_damage;          /* 0x691 */
    unsigned char unknown_692;           /* 0x692 */
    unsigned char unknown_693;           /* 0x693 */
    unsigned char wall_run_state;        /* 0x694 */
    unsigned char shield_hitpoints;      /* 0x695 */
    unsigned char saved_hitpoints;       /* 0x696 */
    unsigned char context_phase;         /* 0x697 */

    union { /* 0x698 */
        unsigned char big_jump_animation;
        unsigned char buildit_speed; /* how many pieces it has built since it started */
    };

    unsigned char unknown_699[2];          /* 0x699 */
    unsigned char landing_followup;        /* 0x69b */
    unsigned char takeover_turn_direction; /* 0x69c */
    unsigned char combo_branch;            /* 0x69d */
    unsigned char in_narrow_socket;        /* 0x69e */

    union { /* 0x69f */
        unsigned char tag_flags;

        struct {
            unsigned char tag_flags_0 : 1;
            unsigned char falling_together : 1;
            unsigned char landing_together : 1;
        };
    };

    signed char shot_bolt;         /* 0x6a0, the kind of the bolt to shoot after the animation, -1 */
    signed char character_context; /* 0x6a1 */
    signed char slam_effect;       /* 0x6a2, -1 without one */
    unsigned char combo_style;     /* 0x6a3 */
    signed char tag_player_index;  /* 0x6a4 */
    unsigned char raw_surface;     /* 0x6a5, as ShadowInfo gives it */
    unsigned char unknown_6a6;     /* 0x6a6 */
    signed char blade_index;       /* 0x6a7 */
    signed char blade_colours[4];  /* 0x6a8, into BladeTab, -1 without a streak */
} PLAYERPACKET;

typedef char check_PLAYERPACKET_size[sizeof(PLAYERPACKET) == 0x6ac ? 1 : -1];

/* What the character may be interrupted in, by context. */
typedef struct CHARACTER_CONTEXT_INFO {
    u16 flags; /* 0x80: bolts pass through */
} CHARACTER_CONTEXT_INFO;

/* The character context PLAYERPACKET.character_context without one. */
#define HELMET_BOUNTY_HUNTER 6
#define HELMET_STORMTROOPER 5 /* opens stormtrooper panels, the baddies forget the party */
#define CHARACTER_CONTEXT_NONE (-1)
/* PLAYERPACKET.sabre_flags */
#define SABRE_PUSH 1   /* pushes away what it touches */
#define SABRE_STREAK 2 /* leaves a streak */
#define SABRE_DAMAGE 4 /* hits what it touches */
#define APIOBJECT_SIDE_GOODIE_BADDIE 0x10000
#define CHARACTER_CONTEXT_INTERFACE 11
#define APIOBJECT_SIDE_NEUTRAL 0x4
#define AIPACKET_OPPONENT_IS_A_THREAT 0x800 /* the opponent has this packet's object as its opponent (GameOpponentIsAThreat) */

/* A character of the game: a player, a creature of the AI, a vehicle. Its first 0x2b8 bytes are the APIOBJECT of the AI
 * library. Members with an address in their name carry saga-pc's name for them; the offset here is in the comment. */
typedef struct GameObject_s {
    struct GameObject_s *objptr;             /* 0x000 */
    AIPACKET *ai;                            /* 0x004 */
    ANIMPACKET anim_packet;                  /* 0x008 */
    float anim_overlay_weight;               /* 0x05c */
    CHARACTER_MODEL_LAYERS *character_model; /* 0x060 */
    CHARACTERDATA *character_data;           /* 0x064 */
    u16 facing_angle;                        /* 0x068 */
    u16 movement_facing_angle;               /* 0x06a */
    NUVEC position;                          /* 0x06c */
    NUVEC velocity;                          /* 0x078 */
    NUVEC previous_velocity;                 /* 0x084 */
    NUVEC collision_position;                /* 0x090 */
    NUVEC start_position;                    /* 0x09c */
    NUVEC initial_position;                  /* 0x0a8 */
    float scaled_radius;                     /* 0x0b4 */
    float origin_scale;                      /* 0x0b8 */
    float collision_radius;                  /* 0x0bc */
    float collision_half_height;             /* 0x0c0 */
    float scaled_height;                     /* 0x0c4 */
    NUMTX transform;                         /* 0x0c8 */
    NUMTX draw_secondary_mtx;                /* 0x108 */
    NUMTX draw_tertiary_mtx;                 /* 0x148 */
    NUVEC collision_min;                     /* 0x188 */
    NUVEC collision_max;                     /* 0x194 */
    NUVEC upper_position;                    /* 0x1a0 */
    NUVEC lower_position;                    /* 0x1ac */
    NUVEC collision_origin;                  /* 0x1b8 */
    NUVEC last_safe_position;                /* 0x1c4 */
    NUVEC previous_position;                 /* 0x1d0 */
    NUVEC respawn_position;                  /* 0x1dc */
    float respawn_timer;                     /* 0x1e8 */
    float bounds_radius;                     /* 0x1ec */
    float bounds_half_height;                /* 0x1f0 */
    unsigned char unknown_01e4[4];           /* 0x1f4 */
    u64 collision_identity_mask;             /* 0x1f8 */
    u64 collision_contact_mask;              /* 0x200 */

    union { /* 0x208 */
        unsigned int flags_1f8;

        struct {
            unsigned int : 10;
            unsigned int creature : 1;
        };
    };

    union { /* 0x20c */
        unsigned char flags_1fc;
        u16 flags_1fc_half;
        unsigned int flags_1fc_word;

        struct {
            unsigned int flags_1fc_bit_0 : 1;
            unsigned int flags_1fc_bit_1 : 1;
            unsigned int flags_1fc_bits_2_6 : 5;
            unsigned int player_controlled : 1;
            unsigned int ai_controlled : 1;
            unsigned int : 3;
            unsigned int character : 1;
            unsigned int flags_1fc_bit_13 : 1;
            unsigned int in_jump_context : 1;
        };
    };

    union { /* 0x210 */
        NUVEC movement_direction;

        struct {
            float movement_direction_x;
            unsigned char unknown_0204[4];
            float movement_direction_z;
        };
    };

    NUHSPECIAL collision_special;                          /* 0x21c */
    float previous_floor_height;                           /* 0x228 */
    float floor_height;                                    /* 0x22c */
    float water_height;                                    /* 0x230 */
    float roof_height;                                     /* 0x234 */
    float velocity_magnitude;                              /* 0x238 */
    float horizontal_velocity_magnitude;                   /* 0x23c */
    float view_distance;                                   /* 0x240 */
    float hear_distance;                                   /* 0x244 */
    float max_view_height;                                 /* 0x248 */
    float min_view_height;                                 /* 0x24c */
    float ai_visibility_extension;                         /* 0x250 */
    NUVEC previous_animation_root;                         /* 0x254 */
    NUVEC previous_blend_target_root;                      /* 0x260 */
    float previous_animation_root_time;                    /* 0x26c */
    float previous_blend_target_root_time;                 /* 0x270 */
    CHARACTERANIM_CONFIG *previous_animation_root_info;    /* 0x274 */
    CHARACTERANIM_CONFIG *previous_blend_target_root_info; /* 0x278 */
    NUVEC animation_root_delta;                            /* 0x27c */
    u16 pitch_angle;                                       /* 0x288 */
    u16 movement_angle;                                    /* 0x28a */
    u16 roll_angle;                                        /* 0x28c */
    i16 supporting_platform_id;                            /* 0x28e */

    union { /* 0x290, -1 when no player controls the object */
        unsigned char player_slot;
        signed char player_index;
    };

    unsigned char ground_flags;          /* 0x291 */
    unsigned char previous_ground_flags; /* 0x292 */
    signed char ground_layer;            /* 0x293 */
    signed char roof_surface_id;         /* 0x294 */
    signed char floor_surface;           /* 0x295 */
    unsigned char in_water;              /* 0x296 */
    unsigned char water_intersects;      /* 0x297 */
    unsigned char model_draw_result;     /* 0x298 */
    unsigned char effect_flags;          /* 0x299 */
    unsigned char unknown_028a;          /* 0x29a */
    unsigned char dead;                  /* 0x29b */
    unsigned char origin_joint_ready;    /* 0x29c */
    unsigned char object_id;             /* 0x29d */
    u16 surface_effect_count;            /* 0x29e */
    u16 surface_effect_id;               /* 0x2a0 */
    u16 ai_collision_priority;           /* 0x2a2 */
    u16 ai_resolved_collision_priority;  /* 0x2a4 */
    struct APIOBJECT_s *collision_link;  /* 0x2a8 */

    u64 collision_exclusion_mask; /* 0x2b0 */

    AIPACKET ai_packet;      /* 0x2b8 */
    RTLDATA lighting_packet; /* 0x4a8 */

    union { /* 0x5ec */
        OBJECT_LIGHT_STATE_GAME lighting_state;

        struct {
            unsigned char unknown_61c[0xc];
            NUVEC light_intensity[2]; /* 0x5f8 */
        };
    };

    union { /* 0x640 */
        SOCKPOSITION sock_position;

        struct {
            unsigned char unknown_0670;
            signed char sock_index;
            unsigned char unknown_672[0x24];
            u16 sock_heading; /* 0x666 */
        };
    };

    NUVEC contact_position; /* 0x678 */
    NUVEC contact_normal;   /* 0x684 */

    union { /* 0x690 */
        unsigned int contact_material_word;
        unsigned char contact_material[4];
    };

    NUVEC script_target_position;          /* 0x694 */
    NUVEC previous_script_target_position; /* 0x6a0 */
    SPLINEPOS movement_spline_position;    /* 0x6ac */
    NUVEC movement_spline_offset;          /* 0x6cc */
    float movement_spline_lateral_speed;   /* 0x6d8 */
    PLAYERPACKET player;                   /* 0x6dc */

    union { /* 0xd88 */
        struct GameObject_s *aim_target;
        struct GameObject_s *script_fire_target;
    };

    union { /* 0xd8c */
        struct GameObject_s *reciprocal_target;
        struct GameObject_s *takeover_target;
    };

    void (*tag_object_callback)(struct GameObject_s *); /* 0xd90 */
    NUVEC *context_target_position;                     /* 0xd94 */
    u64 seen_opponents;                                 /* 0xd98 */
    u64 excluded_opponents;                             /* 0xda0 */
    struct GameObject_s *alert_target;                  /* 0xda8 */
    float alert_timer;                                  /* 0xdac */
    float unknown_db0;                                  /* 0xdb0 */
    float unknown_db4;                                  /* 0xdb4 */
    float run_speed_override;                           /* 0xdb8 */
    float walk_speed_override;                          /* 0xdbc */
    float unknown_dc0[2];                               /* 0xdc0 */
    float camera_blocked_time;                          /* 0xdc8, since the camera sees it or does not */

    union { /* 0xdcc */
        unsigned int portal_flags;

        struct {
            unsigned int portal_flags_low : 18;
            unsigned int in_portal : 1;
            unsigned int in_portal_flag : 1;
            unsigned int portal_flags_high : 12;
        };

        struct {
            unsigned char combat_flags;
            unsigned char combat_flags2;
            unsigned char combat_flags3;
            unsigned char combat_flags4;
        };

        struct {
            unsigned int : 2;
            unsigned int keep_weapon_out : 1;
            unsigned int : 1;
            unsigned int can_hit_force_objects : 1;
            unsigned int : 1;
            unsigned int can_attack : 1;
            unsigned int : 7;
            unsigned int engage_predictive : 1;
            unsigned int : 1;
            unsigned int respawnable : 1;
            unsigned int respawn_at_origin : 1;
            unsigned int : 3;
            unsigned int tag_disabled : 1;
            unsigned int catch_up_forbidden : 1;
            unsigned int cannot_drop_in : 1;
            unsigned int unknown_dcc_24 : 1;
            unsigned int can_shoot_obstructions : 1;
            unsigned int : 1;
            unsigned int prefers_players : 1;
        };
    };

    union { /* 0xdd0 */
        unsigned int flags_ef0;

        struct {
            unsigned char bolt_flags;
            unsigned char unknown_ef1;
            unsigned char turning_flags;
            unsigned char flags_ef3;
        };

        struct {
            unsigned int bolts_dont_get_deflected_back : 1;
            unsigned int dont_move : 1;
            unsigned int dont_set_stopped_flag : 1;
            unsigned int : 2;
            unsigned int deflect_players_part : 1;
            unsigned int : 2;
            unsigned int doomed_escape_take_damage : 1;
            unsigned int still_take_hit : 1;
            unsigned int jump_slams : 1; /* 0x400 */
            unsigned int : 1;
            unsigned int walk_backwards : 1;
            unsigned int head_turn_restricted : 1;
            unsigned int : 2;
            unsigned int camera_blocked_now : 1;
            unsigned int camera_blocked : 1;
            unsigned int flags_ef0_bit_18 : 1;
            unsigned int invulnerable : 1;
            unsigned int can_pull_levers : 1;
            unsigned int not_with_party : 1;
            unsigned int : 5;
            unsigned int can_take_over : 1;
            unsigned int : 2;
            unsigned int can_be_carried : 1;
            unsigned int flags_ef0_bit_31 : 1;
        };
    };

    union { /* 0xdd4 */
        unsigned int flags_ef4;
        unsigned char ai_update_flags;

        struct {
            unsigned int : 2;
            unsigned int no_time_based_update : 1;
            unsigned int : 1;
            unsigned int awkward_shape_override : 1;
            unsigned int previous_model_draw_result : 1;
            unsigned int being_towed : 1;
            unsigned int ignore_slide_terrain : 1;
            unsigned int flags_ef4_bit_8 : 1;
            unsigned int spline_follow_terrain : 1;
        };
    };

    int route_frame_state;                        /* 0xdd8 */
    float unknown_ddc;                            /* 0xddc */
    float offscreen_time;                         /* 0xde0 */
    AILOCATOR *doomed_escape_locator;             /* 0xde4 */
    NUVEC target_velocity;                        /* 0xde8 */
    NUVEC surface_normal;                         /* 0xdf4 */
    NUVEC facing_direction;                       /* 0xe00 */
    NUJOINTANIM joint_overrides[3];               /* 0xe0c */
    NUVEC *head_target;                           /* 0xea8 */
    NUVEC head_target_position;                   /* 0xeac */
    float head_target_timer;                      /* 0xeb8 */
    float head_target_delay;                      /* 0xebc */
    float character_bottom;                       /* 0xec0 */
    float character_top;                          /* 0xec4 */
    float collision_scale;                        /* 0xec8 */
    float collision_radius_unscaled;              /* 0xecc */
    float spawn_protection_timer;                 /* 0xed0 */
    float collision_y_scale;                      /* 0xed4 */
    float death_timer;                            /* 0xed8 */
    float death_delay;                            /* 0xedc */
    float invulnerable_timer;                     /* 0xee0 */
    float reflection_height;                      /* 0xee4 */
    float vehicle_hit_timer;                      /* 0xee8 */
    float ai_update_distance;                     /* 0xeec */
    float shadow_opacity;                         /* 0xef0 */
    float shadow_radius;                          /* 0xef4 */
    float gravity_height;                         /* 0xef8, from the script, 1e9 for none */
    float scale_override;                         /* 0xefc, the same */
    struct CABLE_s *cable;                        /* 0xf00 */
    unsigned int flags_1044;                      /* 0xf04 */
    unsigned int layer_mask;                      /* 0xf08 */
    unsigned int extra_layer_mask;                /* 0xf0c */
    i16 terrain_contact_mask;                     /* 0xf10 */
    u16 shadow_pitch;                             /* 0xf12 */
    u16 shadow_roll;                              /* 0xf14 */
    u16 surface_pitch;                            /* 0xf16 */
    u16 surface_roll;                             /* 0xf18 */
    u16 shadow_joint_mask;                        /* 0xf1a */
    u16 tilt_target_pitch;                        /* 0xf1c */
    u16 tilt_target_roll;                         /* 0xf1e */
    u16 previous_movement_angle;                  /* 0xf20 */
    i16 id;                                       /* 0xf22 */
    i16 unknown_f24;                              /* 0xf24, the character that it looks for a route with, -1 */
    i16 portal_room;                              /* 0xf26 */
    i16 terrain_platform_id;                      /* 0xf28 */
    i16 excluded_platform_id;                     /* 0xf2a */
    i16 level_object_index;                       /* 0xf2c */
    unsigned char contact_count;                  /* 0xf2e */
    unsigned char use_model_origin;               /* 0xf2f */
    signed char movement_mode;                    /* 0xf30 */
    unsigned char reflection_enabled;             /* 0xf31 */
    unsigned char reflection_active;              /* 0xf32 */
    unsigned char joint_override_count;           /* 0xf33 */
    unsigned char max_hitpoints;                  /* 0xf34 */
    signed char current_hp;                       /* 0xf35 */
    signed char head_target_priority;             /* 0xf36 */
    unsigned char unknown_f37;                    /* 0xf37 */
    unsigned char helmet;                         /* 0xf38, HELMET_* */
    unsigned char creature_set;                   /* 0xf39 */
    unsigned char helper_type;                    /* 0xf3a */
    unsigned char helper_wait;                    /* 0xf3b */
    float special_move_timer;                     /* 0xf3c */
    struct GameObject_s *opponent;                /* 0xf40, the opponent that a script gave it */
    struct GameObject_s *last_attacker;           /* 0xf44 */
    struct snake_body_s *snake_body;              /* 0xf48 */
    void (*move_override)(struct GameObject_s *); /* 0xf4c */
    float ai_elapsed_time;                        /* 0xf50, since its last update */
    NUVEC ai_update_position;                     /* 0xf54 */
    float ai_vertical_velocity;                   /* 0xf60 */
    unsigned int unknown_f64;                     /* 0xf64 */
} GAMEOBJECT;

typedef char check_GAMEOBJECT_size[sizeof(GAMEOBJECT) == 0xf68 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

    extern GAMEOBJECT *Player[8];
    extern GAMEOBJECT *Obj;
    extern CHARACTER_CONTEXT_INFO *CInfo;
    extern int HIGHGAMEOBJECT;

#ifdef __cplusplus
}
#endif

#endif
