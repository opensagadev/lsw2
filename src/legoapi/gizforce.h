// from saga-pc src/legoapi/gizmos/force/gizforce.h
#ifndef GIZFORCE_H
#define GIZFORCE_H

#include "legoapi/world.h"

struct GameObject_s;

typedef struct gizforce_config_s {
    unsigned char unknown_00[4];
    unsigned int type; /* 0x04, 0x4000: a block to push */
    unsigned char unknown_08;
    unsigned char coin_count : 4; /* 0x09 */
    unsigned char unknown_09_4 : 4;
    i16 group_index; /* 0x0a, into WORLDINFO.force_groups when the type is 1 */

    union { /* 0x0c */
        u16 flags;

        struct {
            u16 unknown_0 : 3;
            u16 dark_side : 1; /* 3, only the dark side can use it */
            u16 unknown_4 : 4;
            u16 one_time : 1; /* 8, does nothing any more once complete */
            u16 unknown_9 : 4;
            u16 unknown_13 : 1; /* 13, a push block that does not move */
            u16 unknown_14 : 2;
        };
    };

    unsigned char unknown_0e[0x1c - 0xe];
    int coin_score; /* 0x1c, of each coin */
    unsigned char unknown_20[4];
    float radius; /* 0x24 */
} GIZFORCE_CONFIG;

struct GIZFORCEGROUP;

/* An object that the Force moves. */
typedef struct gizforce_s {
    unsigned char active : 1; /* 0x00 */
    unsigned char visible : 1;
    unsigned char unknown_00_2 : 1;
    unsigned char unknown_00_3 : 1;
    unsigned char unknown_00_4 : 4;
    unsigned char unknown_01[5];
    i16 platform;                      /* 0x06, -1 without one */
    char *name;                        /* 0x08 */
    NUHSPECIAL special;                /* 0x0c */
    NUVEC *sfx_position;               /* 0x18 */
    struct GameObject_s *using_object; /* 0x1c */

    union {        /* 0x20 */
        u16 flags; /* 0x100: complete */

        struct {
            unsigned char finished : 1;
            unsigned char unknown_20_1 : 7;
            unsigned char complete : 1; /* 0x21 */
            unsigned char unknown_21_1 : 3;
            unsigned char being_used : 1;
            unsigned char unknown_21_5 : 3;
        };
    };

    unsigned char unknown_22[0x30 - 0x22];
    NUHSPECIAL shadow_special; /* 0x30 */
    unsigned char unknown_3c[4];
    GIZFORCE_CONFIG *config; /* 0x40 */
    unsigned char unknown_44[0x60 - 0x44];
    struct GIZFORCEGROUP *group; /* 0x60 */
    unsigned char unknown_64[4];
    float use_range_squared; /* 0x68 */
    NUVEC position;          /* 0x6c */
    unsigned char unknown_78[0x9c - 0x78];
    struct GameObject_s *user;        /* 0x9c */
    struct gizforce_s *next_in_stack; /* 0xa0 */
    unsigned char unknown_a4[0xbc - 0xa4];
    i16 process_sfx;  /* 0xbc, -1 without one */
    i16 complete_sfx; /* 0xbe */
    i16 return_sfx;   /* 0xc0 */
    unsigned char unknown_c2[0xc8 - 0xc2];
} GIZFORCE;

typedef char check_GIZFORCE_size[sizeof(GIZFORCE) == 0xc8 ? 1 : -1];

/* A place where force objects are put on each other. */
typedef struct GIZFORCESTACK {
    unsigned char unknown_00[3];
    unsigned char complete; /* 0x3 */
    unsigned char unknown_04[4];
    GIZFORCE *first; /* 0x8 */
    unsigned char unknown_0c[8];
} GIZFORCESTACK;

/* A piece of a force object that the Force has blown up. */
typedef struct GIZFORCEBLOWUPPART {
    NUHSPECIAL special;
    unsigned char flags; /* 2: it stays hidden after a reset */
    unsigned char unknown_0d[3];
} GIZFORCEBLOWUPPART;

/* How a force object blows up. */
typedef struct GIZFORCEBLOWUP {
    GIZFORCE *force;
    unsigned char unknown_04[0x54 - 4];
    u8 unknown_54;
    u8 unknown_55;
    u8 part_count; /* 0x56 */
    unsigned char unknown_57[5];
    GIZFORCEBLOWUPPART parts[1]; /* 0x5c, part_count of them */
} GIZFORCEBLOWUP;

/* Force objects that belong together. */
typedef struct GIZFORCEGROUP {
    GIZFORCE *forces[(0x340 - 0) / 4];
    int count; /* 0x340 */
    unsigned char unknown_344[0xc];
} GIZFORCEGROUP;

#ifdef __cplusplus
extern "C" {
#endif

    GIZFORCE *FindForceObject(WORLDINFO *world, char *name, NUHSPECIAL *special);
    int NumberForceObjects(WORLDINFO *world, APIOBJECT *object, int check_object, int ignore_range);
    GIZFORCEBLOWUP *FindForceBlowUp(WORLDINFO *world, GIZFORCE *force, int *index, int *flagged_index);
    void ResetForceObjectSingle(GIZFORCE *force, int unknown);
    void BlowUpForceObject(GIZFORCE *force, int unknown_1, int unknown_2);
    void AddForcePickups(GIZFORCE *force, int unknown, NUVEC *position);
    void HitForceJudder(void);
    void ResetForce(WORLDINFO *world);
    void ResetBlowUps(WORLDINFO *world);
    void ResetBlowUpEffectKeys(WORLDINFO *world);
    void Force_FixUpBlowUpsAndTurrets(WORLDINFO *world);
    int HitForce(struct GameObject_s *owner, NUVEC *points, int count, float radius, NUVEC *minimum, NUVEC *maximum, struct bolt_s *bolt,
                 int how, unsigned char *hit_flags);

#ifdef __cplusplus
}
#endif

#endif
