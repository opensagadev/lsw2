// from saga-pc src/legoapi/gizmo/base/gizmessage.h
#ifndef GIZMO_H
#define GIZMO_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

/* A thing of the level that scripts and characters can use: the pointer fits its type. */
/* A thing that is built from bricks. */
typedef struct GIZBUILDIT {
    unsigned char unknown_00[0x10];
    char name[0x10]; /* 0x10 */
    unsigned char unknown_20[0x3c - 0x20];
    NUVEC position; /* 0x3c */
    unsigned char unknown_48[0x65 - 0x48];
    unsigned char complete; /* 0x65 */
} GIZBUILDIT;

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
