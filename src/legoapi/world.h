// from saga-pc src/legoapi/world/world.h
#ifndef WORLD_H
#define WORLD_H

#ifdef __cplusplus
extern "C" {
#endif
#include "legoapi/bolts.h"
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/cutscenes.h"
#include "legoapi/levels.h"
#include "legoapi/minikits.h"
#include "nu2api/nu3d/nugscn.h"
#ifdef __cplusplus
}
#endif

/* A looping sound of the level and where it is heard. */
typedef struct LEVELSFXENTRY {
    NUVEC position;            /* 0x0 */
    i16 id;                    /* 0xc */
    unsigned char references;  /* 0xe */
    unsigned char unknown_00f; /* 0xf */
} LEVELSFXENTRY;

/* What a level remembers while the player is away from it. */
typedef struct level_progress_s {
    unsigned int flags; /* 0x0 */
    unsigned int unknown_04;
    u64 disabled_ai_objects; /* 0x8, a bit for each game object that is switched off */
    u64 activated_creatures; /* 0x10, by AIPACKET.creatdataix */
    u64 pickups_taken[4];    /* 0x18, a bit for each pickup */
    u16 minikits_taken;      /* 0x38 */
    u16 characters_taken;    /* 0x3a, the pickups of the last type */
    unsigned char unknown_3c[4];
    u64 obstacles_finished[4];              /* 0x40, a bit for each obstacle */
    unsigned char obstacle_chain_phase[64]; /* 0x60 */
    unsigned int destroyed_turrets;         /* 0xa0, a bit for each turret */
    unsigned char unknown_a4[4];
    u64 forces_complete[6];     /* 0xa8, a bit for each force object */
    u64 forces_blown_up[6];     /* 0xd8 */
    u64 forces_pickups_done[6]; /* 0x108, its pickups have been thrown out */

    struct {
        i16 forces[8]; /* GIZFORCE_CONFIG.index of each one, all -1 when nothing is remembered */
        unsigned char height;
        unsigned char unknown_11;
    } force_stacks[8]; /* 0x138 */

    struct {
        float position; /* of the animation, 0 to 1 */
        u16 rotation;
    } spinners[8]; /* 0x1c8 */

    unsigned char buildits_built[0x40];         /* 0x208, how many pieces of each buildit are in place */
    unsigned int push_blocks_stored;            /* 0x248, a bit for each push block that has a position here */
    unsigned int push_blocks_hidden;            /* 0x24c */
    NUVEC push_block_positions[32];             /* 0x250 */
    NUVEC grabber_position;                     /* 0x3d0, y is 2000000 when nothing is remembered */
    unsigned int destroyed_trooper_cannon_mask; /* 0x3dc */
} LEVELPROGRESS;

/* A sound that an animation of the level plays at a frame. */
typedef struct SPECIAL_RESOURCE_EVENT {
    float previous_frame; /* 0x0 */

    union {
        unsigned char flags; /* 0x4 */

        struct {
            unsigned char unknown_flag : 1;
            unsigned char looping : 1;
            unsigned char forward : 1;
            unsigned char backward : 1;
        };
    };

    i16 sfx_id;                          /* 0x6 */
    float trigger_frame;                 /* 0x8 */
    struct SPECIAL_RESOURCE_EVENT *next; /* 0xc */
} SPECIAL_RESOURCE_EVENT;

/* An object of the game in the level's scene. */
typedef struct LEVEL_OBJECT_RUNTIME {
    NUHSPECIAL special;   /* 0x0 */
    i16 platform_id;      /* 0xc */
    unsigned char active; /* 0xe */
    unsigned char unknown_0f;
} LEVEL_OBJECT_RUNTIME;

/* A portal of the level that a door opens and shuts. */
#define PORTALDOOR_OPEN_AT_END 1 /* only the end of the animation opens it */
#define PORTALDOOR_OPEN 2
#define PORTALDOOR_SHUT 4

typedef struct PORTALDOOR {
    unsigned int portal : 8;
    unsigned int flags : 16; /* PORTALDOOR_ */
    NUHSPECIAL special;      /* 0x4 */
} PORTALDOOR;

/* The scene of a character that is drawn without its model. */
typedef struct CHARSCENE {
    NUGSCN *scene;      /* 0x0 */
    NUHSPECIAL special; /* 0x4 */
} CHARSCENE;

/* The pickups of an id can only be taken when all these force objects are complete. */
typedef struct PICKUPLOCK {
    i16 id;                     /* 0x0 */
    struct PICKUPLOCK *next;    /* 0x4 */
    struct gizforce_s **forces; /* 0x8 */
    unsigned char force_count;  /* 0xc */
} PICKUPLOCK;

/* A loaded level with everything that lives in its buffer. Members without a proven place are padding: name them here
 * when the code shows them (saga-pc has about the same members in the same order). */
/* Specials that stand for each other, only one of them visible at a time; the next group follows after size bytes. */
typedef struct EQUIVALENT_GROUP {
    i16 count;
    i16 size;
    NUHSPECIAL specials[1];
} EQUIVALENT_GROUP;

struct WORLDINFO_s;

/* What a level's objects start with, for each special of the scene. */
typedef struct SCENESTATEOBJ {
    unsigned int visible : 1;
    unsigned int playing : 1;
    unsigned int backwards : 1;
    unsigned int waiting : 1;
    unsigned int repeating : 1;
    unsigned int oscillate : 1;
} SCENESTATEOBJ;

typedef struct SCENESTATE {
    SCENESTATEOBJ *objects;
} SCENESTATE;

typedef struct WORLDINFO_s {
    char name[0x80];                              /* 0x0000 */
    char config_file[0x80];                       /* 0x0080 */
    void *buffer_start;                           /* 0x0100 */
    VARIPTR giz_buffer;                           /* 0x0104 */
    VARIPTR buffer_end;                           /* 0x0108 */
    int config_count;                             /* 0x010c */
    int loaded;                                   /* 0x0110 */
    unsigned int initialized;                     /* 0x0114 */
    int reset_flags;                              /* 0x0118 */
    int level_idx;                                /* 0x011c */
    int area_index;                               /* 0x0120 */
    int episode_index;                            /* 0x0124 */
    int unknown_128;                              /* 0x0128, from the area like episode_index */
    LEVELDATA *current_level;                     /* 0x012c */
    struct area_data_s *area;                     /* 0x0130 */
    struct episode_data_s *episode;               /* 0x0134 */
    struct level_progress_s *level_progress;      /* 0x0138 */
    struct APIDEBRISSYS *game_debris_sys;         /* 0x013c */
    struct partdebrissys_s *part_debris_sys;      /* 0x0140 */
    NUGSCN *current_gscn;                         /* 0x0144 */
    SCENESTATE *scene_state;                      /* 0x0148, current_gscn as it was loaded */
    void *terrain;                                /* 0x014c */
    struct GAMEANIMSYS_s *game_anim_sys;          /* 0x0150 */
    NUGSCN *icons_scene;                          /* 0x0154 */
    MINIKIT minikit;                              /* 0x0158, the area's */
    CHARSCENE character_scenes[3];                /* 0x0170 */
    MINIKIT **minikits;                           /* 0x01a0 */
    MINIKITSTAND *minikit_stands;                 /* 0x01a4 */
    struct TELEPORT_CONFIG *teleports;            /* 0x01a8 */
    int teleport_count;                           /* 0x01ac */
    struct zipup_s *zipups;                       /* 0x01b0 */
    int zipup_count;                              /* 0x01b4 */
    struct TUBE *tubes;                           /* 0x01b8 */
    int tube_count;                               /* 0x01bc */
    struct DOOR_s *doors;                         /* 0x01c0 */
    int door_count;                               /* 0x01c4 */
    struct obstacle_s *obstacle_buffer;           /* 0x01c8, the obstacles one after another */
    int obstacle_count;                           /* 0x01cc */
    unsigned char chain_phase[0x40];              /* 0x01d0, how far each chain of obstacles is */
    unsigned char chain_phase_count[0x40];        /* 0x0210 */
    struct obstacle_s **obstacles;                /* 0x0250 */
    struct EQUIVALENT_GROUP *equivalent_groups;   /* 0x0254 */
    int equivalent_group_count;                   /* 0x0258 */
    int no_socks;                                 /* 0x025c, set for films and the page after an area */
    struct socksys_s *sock_sys;                   /* 0x0260 */
    struct APIOBJECTSYS *object_sys;              /* 0x0264 */
    int ai_loaded;                                /* 0x0268 */
    AISYS *ai_sys;                                /* 0x026c */
    int script_processor_count;                   /* 0x0270 */
    AISCRIPTPROCESS script_processors[8];         /* 0x0274, the scripts Level, Level1 ... of the level */
    AIPATHCNXCONTROLSYS *ai_path_cnx_control_sys; /* 0x07d4 */
    struct AITRIGGERSETSYS_s *ai_trigger_set;     /* 0x07d8 */
    struct AILOCATORGROUPSYS *locator_groups;     /* 0x07dc */
    struct GIZTURRETSYS_s *turret_sys;            /* 0x07e0 */
    struct BOMBGENERATORSYS_s *bomb_generators;   /* 0x07e4 */
    int unknown_7e8;                              /* 0x07e8, without it there are no force objects */
    struct gizforce_config_s *force_configs;      /* 0x07ec */
    int force_config_count;                       /* 0x07f0 */
    unsigned char unknown_7f4[4];
    struct gizforce_s *forces;          /* 0x07f8 */
    int force_count;                    /* 0x07fc */
    int force_reflection_count;         /* 0x0800 */
    struct GIZFORCESTACK *force_stacks; /* 0x0804 */
    struct GIZFORCEGROUP *force_groups; /* 0x0808 */
    struct gizforce_s **twin_forces;    /* 0x080c, those with a second object that is drawn */
    int twin_force_count;               /* 0x0810 */
    unsigned char unknown_814[4];
    u64 unknown_818[4]; /* 0x0818, a bit for each force object that is visible from the start */
    unsigned char unknown_838[0x10];
    int unknown_848;                                   /* 0x0848 */
    struct PICKUPLOCK *pickup_locks;                   /* 0x084c */
    int push_block_count;                              /* 0x0850 */
    struct pushblock_s *push_blocks;                   /* 0x0854 */
    int push_position_count;                           /* 0x0858 */
    NUVEC *push_positions;                             /* 0x085c */
    int special_sfx_count;                             /* 0x0860 */
    struct SPECIAL_RESOURCE_ENTRY *special_sfx;        /* 0x0864 */
    int special_sfx_event_count;                       /* 0x0868 */
    struct SPECIAL_RESOURCE_EVENT *special_sfx_events; /* 0x086c */
    struct GIZFORCEBLOWUP *blowup_buffer;              /* 0x0870, one after another */
    int blownup_count;                                 /* 0x0874 */
    int blownup_minikit_count;                         /* 0x0878 */
    struct BLOWNUP **blownups;                         /* 0x087c, the same as GIZFORCEBLOWUP */
    struct GIZSPINNER_s *spinners;                     /* 0x0880 */
    int spinner_count;                                 /* 0x0884 */
    struct GIZBUILDIT *buildit_buffer;                 /* 0x0888, one after another */
    int buildit_count;                                 /* 0x088c */
    struct GIZBUILDIT **buildits;                      /* 0x0890 */
    int page_pp;                                       /* 0x0894 */
    int page_part;                                     /* 0x0898 */
    int page_anim;                                     /* 0x089c */
    struct burnset_s *burnset;                         /* 0x08a0 */
    struct GRABBER *grabber;                           /* 0x08a4 */
    CUTINFO cutscenes[MAX_LEVEL_CUTSCENES];            /* 0x08a8 */
    int cutscene_count;                                /* 0x10a8 */
    unsigned int cutscene_characters[8];               /* 0x10ac, a bit for each character id the cut scenes use */
    int unknown_10cc;                                  /* 0x10cc, with it there are no pickups */
    struct pickup_s *pickups;                          /* 0x10d0 */
    struct pickup_s *temp_pickups;                     /* 0x10d4, coins that came to rest */
    struct pickup_s *pickups_of_type[10];              /* 0x10d8, into pickups */
    int pickup_type_count[10];                         /* 0x1100 */
    int pickup_count;                                  /* 0x1128 */
    int temp_pickup_index;                             /* 0x112c, the next one to use */
    unsigned char unknown_1130[4];
    struct ripple_effect_s *ripple_effects;     /* 0x1134 */
    int ripple_effect_count;                    /* 0x1138 */
    struct rtlset *rtl_set;                     /* 0x113c */
    int rtl_index;                              /* 0x1140, the light that the shadows come from, -1 for none */
    NUVEC *rtl_direction;                       /* 0x1144 */
    struct LEVEL_OBJECT_RUNTIME *level_objects; /* 0x1148 */
    void *player_starts;                        /* 0x114c */
    struct nugspline_s *start_cam_spline;       /* 0x1150 */
    struct nugspline_s *titles_cam_spline;      /* 0x1154, two points: the camera and what it looks at */
    unsigned char unknown_1158[0x1160 - 0x1158];
    struct nugspline_s *door_line;           /* 0x1160, two points: the side of it tells the next level */
    struct nugspline_s *newgame_cam_spline;  /* 0x1164, the way of the camera when a new game starts */
    struct nugspline_s *newgame_look_spline; /* 0x1168 */
    unsigned char unknown_116c[0x117c - 0x116c];
    struct nugspline_s *customise_cam_spline;    /* 0x117c */
    struct nugspline_s *camera_splines[2];       /* 0x1180, a vehicle stays inside the first and outside the second */
    struct nugspline_s *customise_spline;        /* 0x1188 */
    struct nugspline_s *double_score_splines[5]; /* 0x118c, the areas where studs count double */
    struct nugspline_s *mission_cam_spline;      /* 0x11a0 */
    unsigned char unknown_11a4[0x11ac - 0x11a4];
    LEVELSFXENTRY level_sfx[64];                  /* 0x11ac */
    int level_sfx_count;                          /* 0x15ac */
    SoundTable sfx_remove;                        /* 0x15b0, the sounds that the level does not load */
    int default_sfx[4];                           /* 0x162c, for picking an item of a menu, its form, a switch, none */
    struct FADER_s *faders;                       /* 0x163c */
    int fader_count;                              /* 0x1640 */
    struct BOLTTYPE_s bolt_types[8];              /* 0x1644 */
    void *mini_trooper_packets;                   /* 0x1aa4 */
    struct minitrooperteam_s *mini_trooper_teams; /* 0x1aa8 */
    NUMTX *mini_trooper_matrices;                 /* 0x1aac */
    struct PORTALDOOR *portal_doors;              /* 0x1ab0 */
    i16 portal_door_count;                        /* 0x1ab4 */
} WORLDINFO;

typedef char check_WORLDINFO_size[sizeof(WORLDINFO) == 0x1ab8 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

    extern WORLDINFO WorldInfo[2];
    extern LEVELPROGRESS LevelProgressData[12];
    extern WORLDINFO *WORLD;

    void UpdateLevel(WORLDINFO *world);
    void DrawLevel(WORLDINFO *world);
    SCENESTATE *StoreSceneState(NUGSCN *scene, VARIPTR *buffer, VARIPTR *buffer_end);
    void RestoreSceneState(NUGSCN *scene, SCENESTATE *state);
    SCENESTATEOBJ *FindSceneStateObj(NUGSCN *scene, SCENESTATE *state, NUHSPECIAL *special);
    int OtherWorldInfoLevel(WORLDINFO *world);
    void DumpWorldInfo(WORLDINFO *world);
    void LoadPerm1(void);
    void LoadPerm2(void);
    void ReArrangeLevelBuffers(void);
    void LoadAreaCharacters(void);
    void DestroyRippleMtls(WORLDINFO *world);
    void DrawWorldScenes(void);
    void UpdateLevelLoad(void);
    void ConveyorCode(struct GameObject_s *object, NUVEC *velocity);
    void InitPositions(WORLDINFO *world);
    void NewArea(void);
    int ResetWorldInfo(WORLDINFO *world, int level);
    void LoadWorldInfo(WORLDINFO *world);
    void InitWorldInfo(WORLDINFO *world);
    extern int Level; /* the level that the game is in */
    void ClearLevelProgress(int area, int restore);
    void StoreLevelProgress(WORLDINFO *world);

#ifdef __cplusplus
}
#endif

#endif
