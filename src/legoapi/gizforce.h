// from saga-pc src/legoapi/gizmos/force/gizforce.h
#ifndef GIZFORCE_H
#define GIZFORCE_H

#include "legoapi/world.h"

struct GameObject_s;
struct PLAYERPACKET;
struct bolt_s;
struct obstacle_s;

/* GIZFORCE_CONFIG.type */
#define FORCE_TYPE_GROUP 1      /* the objects of a group move together */
#define FORCE_TYPE_BLEND 8      /* changes into a second object, "<name>_b" */
#define FORCE_TYPE_STACK_X 0x10 /* put on each other along an axis */
#define FORCE_TYPE_STACK_MINUS_X 0x20
#define FORCE_TYPE_STACK_Y 0x40
#define FORCE_TYPE_STACK_MINUS_Y 0x80
#define FORCE_TYPE_STACK_Z 0x100
#define FORCE_TYPE_STACK_MINUS_Z 0x200
#define FORCE_TYPE_PROXIMITY 0x1000 /* moves while someone is near */
#define FORCE_TYPE_PUSH_BLOCK 0x4000

#define CONFIG_IS_STACK(config)                                                                                                            \
    ((config)->type == FORCE_TYPE_STACK_Y || (config)->type == FORCE_TYPE_STACK_X || (config)->type == FORCE_TYPE_STACK_MINUS_X ||         \
     (config)->type == FORCE_TYPE_STACK_MINUS_Y || (config)->type == FORCE_TYPE_STACK_Z || (config)->type == FORCE_TYPE_STACK_MINUS_Z)

#define FORCE_IS_STACK(force) CONFIG_IS_STACK((force)->config)

typedef struct gizforce_config_s {
    int index;                    /* 0x00, the object's instance or special in the level's scene, -1 without one */
    int type;                     /* 0x04, 0x4000: a block to push */
    signed char sfx;              /* 0x08, into WORLDINFO.default_sfx, -1 without one */
    unsigned char coin_count : 4; /* 0x09 */
    unsigned char unknown_09_4 : 4;
    i16 group_index; /* 0x0a, into WORLDINFO.force_groups when the type is 1, else of force_stacks */

    union { /* 0x0c */
        u16 flags;

        struct {
            u16 light_side : 1; /* 0, a jedi can use it */
            u16 unknown_1 : 1;
            u16 unknown_2 : 1;
            u16 dark_side : 1; /* 3, only the dark side can use it */
            u16 reflected : 1; /* 4, DrawForceReflections */
            u16 unknown_5 : 1;
            u16 unknown_6 : 1;
            u16 fixed_pickups : 1; /* 7, AddPickups' last argument but one */
            u16 one_time : 1;      /* 8, does nothing any more once complete */
            u16 unknown_9 : 1;
            u16 unknown_10 : 1;
            u16 unknown_11 : 1;
            u16 unknown_12 : 1;
            u16 unknown_13 : 1; /* 13, a push block that does not move */
            u16 unknown_14 : 1;
            u16 unknown_15 : 1;
        };
    };

    unsigned char unknown_0e[2];
    float hit_points;          /* 0x10 */
    float time;                /* 0x14 */
    float random_time;         /* 0x18, up to this much more */
    int coin_score;            /* 0x1c, of each coin */
    unsigned char heart_count; /* 0x20 */
    unsigned char unknown_21[3];
    float radius;           /* 0x24 */
    float unknown_28;       /* how near a character sets it off when the type is 0x2000 */
    NUVEC pickup_direction; /* 0x2c */
    float pickup_scale;     /* 0x38 */
    float reflect_y;        /* 0x3c, the height of the mirror over the object */
} GIZFORCE_CONFIG;

typedef char check_GIZFORCE_CONFIG_size[sizeof(GIZFORCE_CONFIG) == 0x40 ? 1 : -1];

struct GIZFORCEGROUP;

/* An object that the Force moves, that can be hit or both. */
typedef struct gizforce_s {
    unsigned char active : 1;  /* 0x00, it is visible */
    unsigned char visible : 1; /* on the screen */
    unsigned char unknown_00_2 : 1;
    unsigned char unknown_00_3 : 1; /* its pickups have been thrown out */
    unsigned char unknown_00_4 : 4;
    signed char height; /* 0x01, in its stack, -1 without one */
    signed char room;   /* 0x02 */
    unsigned char unknown_03;
    i16 index;          /* 0x04, in WORLDINFO.forces */
    i16 platform;       /* 0x06, -1 without one */
    char *name;         /* 0x08 */
    NUHSPECIAL special; /* 0x0c */
    NUVEC *origin;      /* 0x18, where the special is in the level's scene */
    float playback;     /* 0x1c, how far the animation is */

    union {        /* 0x20 */
        u16 flags; /* 0x100: complete */

        struct {
            unsigned char finished : 1;
            unsigned char unknown_20_1 : 1;
            unsigned char unknown_20_2 : 1;
            unsigned char unknown_20_3 : 5;
            unsigned char complete : 1; /* 0x21 */
            unsigned char unknown_21_1 : 1;
            unsigned char unknown_21_2 : 2;
            unsigned char being_used : 1;
            unsigned char unknown_21_5 : 1;
            unsigned char unknown_21_6 : 2;
        };
    };

    unsigned char unknown_22[2];
    NUHSPECIAL second_special;        /* 0x24, "<name>_b" */
    NUHSPECIAL shadow_special;        /* 0x30, "<name>_shadow" */
    NUVEC *shadow_origin;             /* 0x3c */
    GIZFORCE_CONFIG *config;          /* 0x40 */
    NUVEC offset;                     /* 0x44, how far it was moved */
    NUVEC size;                       /* 0x50 */
    float time_left;                  /* 0x5c */
    struct GIZFORCEGROUP *group;      /* 0x60 */
    float hits_left;                  /* 0x64 */
    float use_range_squared;          /* 0x68 */
    NUVEC position;                   /* 0x6c */
    NUVEC minimum;                    /* 0x78 */
    NUVEC maximum;                    /* 0x84 */
    NUVEC screen_position;            /* 0x90 */
    struct GameObject_s *user;        /* 0x9c */
    struct gizforce_s *next_in_stack; /* 0xa0 */
    float unknown_a4;                 /* 0xa4 */
    float stack_height;               /* 0xa8, what is below it */
    NUHSPECIAL decal_special;         /* 0xac, "<name>_decal" */
    float decal_time;                 /* 0xb8 */
    i16 process_sfx;                  /* 0xbc, -1 without one */
    i16 complete_sfx;                 /* 0xbe */
    i16 return_sfx;                   /* 0xc0 */
    i16 blow_up_index;                /* 0xc2, in WORLDINFO.blownups */
    i16 turret_index;                 /* 0xc4 */
    unsigned char unknown_c6[2];
} GIZFORCE;

typedef char check_GIZFORCE_size[sizeof(GIZFORCE) == 0xc8 ? 1 : -1];

/* A place where force objects are put on each other. */
typedef struct GIZFORCESTACK {
    unsigned char state;    /* 0x0, only of the first one: 1 something was put on a stack, 2 taken off */
    unsigned char count;    /* 0x1, how many are on it */
    unsigned char total;    /* 0x2 */
    unsigned char complete; /* 0x3 */
    float height;           /* 0x4 */
    GIZFORCE *first;        /* 0x8, the top */
    unsigned char unknown_0c[4];
    struct PLAYERPACKET *user; /* 0x10, who moves something of it */
} GIZFORCESTACK;

/* A piece of a force object that the Force has blown up. */
typedef struct GIZFORCEBLOWUPPART {
    union {
        NUHSPECIAL special;

        struct {
            unsigned char unknown_00[8];

            union {                          /* 0x08, instead of a special */
                struct obstacle_s *obstacle; /* with flag 4 */
                GIZFORCE *force;             /* with flag 8 */
            };
        };
    };

    union {
        unsigned char flags; /* 1: it is there before the blow up; 2: it stays hidden after a reset */

        struct {
            unsigned char unknown_0 : 1;
            unsigned char unknown_1 : 7;
        };
    };

    unsigned char unknown_0d[3];
} GIZFORCEBLOWUPPART;

/* How a force object blows up. */
typedef struct GIZFORCEBLOWUP {
    GIZFORCE *force;
    i16 debris[3];   /* 0x04, -1 without one */
    i16 part_effect; /* 0x0a */

    union {                 /* 0x0c */
        unsigned int flags; /* 8: it hides a minikit piece */

        struct {
            unsigned char unknown_0 : 1; /* adds 0x401 to the flags of the parts */
            unsigned char unknown_1 : 7;
        };
    };

    u16 size;                 /* 0x10, with its parts */
    i16 sfx_id;               /* 0x12 */
    char effect_after[0x10];  /* 0x14, seen once it is blown up */
    char effect_before[0x10]; /* 0x24, seen until then */
    float part_speed;         /* 0x34 */
    float user_momentum;      /* 0x38, how much of the user's momentum the parts take */
    float part_gravity;       /* 0x3c */
    float part_life;          /* 0x40 */
    float spread;             /* 0x44 */
    float explosion_radius;   /* 0x48 */
    float part_bounce;        /* 0x4c */
    float respawn_time;       /* 0x50 */
    u8 unknown_54;            /* the hits that are left */
    u8 unknown_55;
    u8 part_count;               /* 0x56 */
    u8 respawn_seconds;          /* 0x57 */
    i16 respawn_debris;          /* 0x58 */
    i16 obstacle_index;          /* 0x5a */
    GIZFORCEBLOWUPPART parts[1]; /* 0x5c, part_count of them */
} GIZFORCEBLOWUP;

/* Force objects that belong together. */
typedef struct GIZFORCEGROUP {
    GIZFORCE *forces[(0x340 - 0) / 4];
    int count;      /* 0x340 */
    NUVEC position; /* 0x344 */
} GIZFORCEGROUP;

#ifdef __cplusplus
extern "C" {
#endif

    /* edfor.c */
    int edforLoadPage(char *file, WORLDINFO *world);
    void edforForceObjectsReset(WORLDINFO *world);

    GIZFORCE *FindForceObject(WORLDINFO *world, char *name, NUHSPECIAL *special);
    int NumberForceObjects(WORLDINFO *world, struct GameObject_s *object, int check_object, int ignore_range);
    GIZFORCEBLOWUP *FindForceBlowUp(WORLDINFO *world, GIZFORCE *force, int *index, int *flagged_index);
    void BlowUpForceObject(GIZFORCE *force, int unknown_1, int unknown_2);
    void AddForcePickups(GIZFORCE *force, int unknown, NUVEC *position);
    void AddBlowUpParts(GIZFORCEBLOWUP *blowup, NUVEC *position);
    void HitForceJudder(void);
    void InitForceOnScreenTab(void);
    void LoadForceFile(WORLDINFO *world);
    void InitForceBuffers(WORLDINFO *world);
    int ResetForceObject(GIZFORCE *force, int all);
    void StoreProgressForce(WORLDINFO *world);
    void CompleteForceObject(GIZFORCE *force, char *name);
    void ProcessForceObject(GIZFORCE *force);
    void ConstantForceRumble(void *pad, float strength, float offset);
    void StartForceUnstack(GIZFORCE *force);
    void SetForceOffset(NUMTX *matrix, NUVEC *origin, float offset, int type);
    int AngleToForce(NUVEC *position, GIZFORCE *force);
    void VehicleMiniKitDetector(WORLDINFO *world);
    void ReSpawnBlowUps(WORLDINFO *world);
    void DrawBlowUpStuff(WORLDINFO *world);
    GIZFORCEBLOWUP *FindNearestBlowUp(WORLDINFO *world, NUVEC *position, float range_squared, int directed, NUVEC *direction, int unused);
    void CompleteForceObjects(GIZFORCE *force);
    void UpdateForceScreenCoordinates(void);
    void DrawForceReflections(WORLDINFO *world);
    void KnockPushBlock(GIZFORCE *force, NUVEC *direction);
    void SwitchOffPushBlock(GIZFORCE *force);
    void DrawTwinForceObjects(void);
    GIZFORCE *FindForcePlatID(int platform);
    GIZFORCE *TargetForce(struct GameObject_s *object, NUVEC *position, NUVEC *direction, float range, float range_squared, int unknown,
                          int directed, int bolt_type, int unknown_2);
    void ResetForce(WORLDINFO *world);
    void ResetBlowUps(WORLDINFO *world);
    void ResetBlowUpEffectKeys(WORLDINFO *world);
    void Force_FixUpBlowUpsAndTurrets(WORLDINFO *world);
    void ProcessForceObject(GIZFORCE *force);
    int SmashForce(struct GameObject_s *object, GIZFORCE *force, struct bolt_s *bolt, int kind, int damage, GIZFORCEBLOWUP **hit_blowup);
    void UpdateForce(WORLDINFO *world);
    int HitForce(struct GameObject_s *owner, NUVEC *points, int count, float radius, NUVEC *minimum, NUVEC *maximum, struct bolt_s *bolt,
                 int how, unsigned char *hit_flags);

#ifdef __cplusplus
}

void ResetForceObjectSingle(GIZFORCE *force, int all);
#endif

#endif
