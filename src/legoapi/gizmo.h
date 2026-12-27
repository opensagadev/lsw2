// from saga-pc src/legoapi/gizmo/base/gizmessage.h
#ifndef GIZMO_H
#define GIZMO_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

/* A thing of the level that scripts and characters can use: the pointer fits its type. */
/* GIZBUILDIT.flags */
#define GIZBUILDIT_CLUNK_ANGLE 1   /* clunk_angle */
#define GIZBUILDIT_CHARACTER 2     /* character: it turns into this one */
#define GIZBUILDIT_START_PUSH 4    /* not start_push_off */
#define GIZBUILDIT_END_PUSH 8      /* end_push_on */
#define GIZBUILDIT_PIECE_PUSH 0x10 /* push_from_pieces */
#define GIZBUILDIT_PUSH_WHILE_BUILDING 0x20

/* A brick of a buildit. */
typedef struct GIZBUILDITPIECE {
    NUHSPECIAL start_special;       /* 0x00, where it lies at first */
    NUHSPECIAL end_special;         /* 0x0c, where it is built in */
    float start_reflection_height;  /* 0x18 */
    NUVEC start_position;           /* 0x1c */
    NUVEC end_position;             /* 0x28 */
    float end_reflection_height;    /* 0x34 */
    float wobble_time;              /* 0x38 */
    unsigned char wobble_direction; /* 0x3c */
    unsigned char locked;           /* 0x3d, the level does not let it be built yet */
    unsigned char unknown_3e[2];
    NUMTX start_mtx; /* 0x40 */
} GIZBUILDITPIECE;

/* A thing that is built from bricks. */
typedef struct GIZBUILDIT {
    char name[0x10];               /* 0x00 */
    char character[0x20];          /* 0x10 */
    NUVEC start_position;          /* 0x30, between the bricks as they lie */
    NUVEC position;                /* 0x3c, between the bricks as they are built */
    float radius;                  /* 0x48 */
    float time;                    /* 0x4c */
    float step_time;               /* 0x50 */
    float hop_mul;                 /* 0x54 */
    float coin_y_offset;           /* 0x58 */
    u16 coin_value;                /* 0x5c */
    u16 size;                      /* 0x5e, with all its pieces */
    u16 clunk_angle;               /* 0x60 */
    unsigned char being_built;     /* 0x62 */
    unsigned char reacting;        /* 0x63 */
    unsigned char built_count;     /* 0x64, how many pieces are in place */
    unsigned char complete;        /* 0x65, 1 when the last piece is in place, 2 after the hop */
    unsigned char active;          /* 0x66 */
    unsigned char piece_count;     /* 0x67 */
    unsigned char move_set_size;   /* 0x68, how many pieces are built from the same place */
    unsigned char flags;           /* 0x69, GIZBUILDIT_ */
    signed char area_hack;         /* 0x6a */
    unsigned char collide_y_scale; /* 0x6b, percent */
    GIZBUILDITPIECE pieces[1];     /* 0x6c, piece_count of them */
} GIZBUILDIT;

typedef char check_GIZBUILDIT_size[sizeof(GIZBUILDIT) == 0xec ? 1 : -1];

/* Something that is turned by pushing. */
typedef struct GIZSPINNER_s {
    unsigned char unknown_00[0x2c];
    u16 flags; /* 0x2c */
    unsigned char unknown_2e;
    signed char unknown_2f;
} GIZSPINNER;

typedef struct gizmo_s { // size 0x8

    union { // size 0x4
        void *object;
        struct attracto_s *attracto;
        struct security_door_record_s *security_door;
        struct techno_s *techno;
        struct HATMACHINE *hat_machine;
        struct SIGNAL_s *signal;
        struct SHARD_s *shard;
        struct GIZBOMBGEN_s *bomb_generator;
        struct LEDGE_s *ledge;
        struct zipup_s *zipup;
        struct TIGHTROPE_s *tightrope;
        struct GIZMO_LEVER *lever;
        struct panel_movement_s *panel;
        struct gizforce_s *force;
        struct gizobstacle_s *obstacle;
        struct GIZBUILDIT *buildit;
        struct level_script_process_s *script_process;
        struct GIZMOBLOWUP *blowup;
        struct GIZTURRET_s *turret;
        struct GIZSPINNER_s *spinner;
        struct GIZSPECIAL_s *special;
        struct gizrandom_s *random;
        struct GIZMOPICKUP *pickup;
        struct giztimer_s *timer;
        struct gizaimessage_s *message;
        struct carry_plug_s *plug;
        struct GRAPPLE_MOTION *grapple;
        struct TUBE *tube;
        struct pushblock_s *push_block;
        struct TELEPORT_CONFIG *teleport;
        struct minicut_s *minicut;
    }; // 0x0

    i16 user_index;           // 0x4
    unsigned char type_id;    // 0x6
    unsigned char unknown_07; // 0x7
} GIZMO;

#ifdef __cplusplus
extern "C" {
#endif
    struct GIZBUILDIT *BuildIt_Find(WORLDINFO *world, char *name);
    struct GIZSPINNER_s *Spinner_FindBySpecialName(WORLDINFO *world_ptr, char *name);
#ifdef __cplusplus
}
#endif

#endif
