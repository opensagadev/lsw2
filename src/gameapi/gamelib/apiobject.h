// from saga-pc src/legoapi/items/base/apiobject.h and animpacket.h
#ifndef APIOBJECT_H
#define APIOBJECT_H

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/ai/aisys/aisys.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

struct GameObject_s;

/* The animation state of one character: what it plays, what it blends from and to, and which idle comes next. */
typedef struct ANIMPACKET {
    float current_time;          /* 0x00 */
    float previous_time;         /* 0x04 */
    float blend_elapsed;         /* 0x08 */
    float blend_duration;        /* 0x0c */
    float blend_source_time;     /* 0x10 */
    float blend_target_time;     /* 0x14 */
    float idle_total_time;       /* 0x18 */
    float idle_animation_time;   /* 0x1c */
    float idle_animation_limit;  /* 0x20 */
    unsigned int unknown_24[6];  /* 0x24 */
    unsigned char flags;         /* 0x3c */
    unsigned char blending;      /* 0x3d */
    i16 blend_source_animation;  /* 0x3e */
    i16 blend_target_animation;  /* 0x40 */
    i16 animation_index;         /* 0x42 */
    i16 previous_animation;      /* 0x44 */
    i16 requested_animation;     /* 0x46 */
    i16 idle_animation;          /* 0x48 */
    i16 previous_idle_animation; /* 0x4a */
    unsigned char reversed_4c;   /* 0x4c */
    unsigned char reversed_4d;   /* 0x4d */
    unsigned char reversed_4e;   /* 0x4e */
    unsigned char unknown_4f;    /* 0x4f */
    i16 unknown_50;              /* 0x50 */
    i16 overlay_animation;       /* 0x52 */
} ANIMPACKET;

typedef char check_ANIMPACKET_size[sizeof(ANIMPACKET) == 0x54 ? 1 : -1];

/* CHARACTERANIM_CONFIG.flags: the keywords of an anim_start block of a character config (CC_anim_start). */
#define CHARANIM_AREA 0x1                /* loaded with the area's animations, not the character's */
#define CHARANIM_CYCLE 0x2               /* cycle on */
#define CHARANIM_LOAD 0x4                /* the animation file is loaded (set for every anim_start) */
#define CHARANIM_BSA 0x8                 /* bsa on */
#define CHARANIM_IDLE 0x10               /* type idle */
#define CHARANIM_TRANSLATE 0x20          /* translate */
#define CHARANIM_NO_HEADTURN 0x40        /* no_headturn, headturn_off, headturn off */
#define CHARANIM_CAN_PLAY_BACKWARDS 0x80 /* can_play_backwards */
#define CHARANIM_FOOTSTEPS 0x100         /* footsteps */
#define CHARANIM_GUN_OFF 0x400           /* gun_off, gun off */
#define CHARANIM_GUN_ON 0x800            /* gun_on, gun on */
#define CHARANIM_NO_LOAD 0x8000          /* not loaded for this level */

typedef struct CHARACTERANIM_CONFIG {
    char *name;                        /* 0x00 */
    i16 action_id;                     /* 0x04 */
    unsigned char load_group;          /* 0x06 */
    unsigned char priority;            /* 0x07 */
    u16 flags;                         /* 0x08 */
    unsigned char minimum_repetitions; /* 0x0a */
    unsigned char maximum_repetitions; /* 0x0b */
    float blend_in_time;               /* 0x0c */
    float blend_out_time;              /* 0x10 */
    float playback_rate;               /* 0x14 */
    float movement_speed;              /* 0x18 */
    float movement_rate_cap;           /* 0x1c */
    float action_speed;                /* 0x20 */
    float event_frames[4];             /* 0x24 */
    float stop_frame;                  /* 0x34 */
    NUVEC root_translation;            /* 0x38 */
} CHARACTERANIM_CONFIG;

typedef char check_CHARACTERANIM_CONFIG_size[sizeof(CHARACTERANIM_CONFIG) == 0x44 ? 1 : -1];

/* A loaded character model with its animations by action. */
typedef struct CHARACTER_MODEL_LAYERS {
    i16 model_id;           /* 0x00 */
    unsigned char area : 1; /* 0x02 */
    unsigned char state;    /* 0x03 */
    NUHGOBJ *hierarchy;     /* 0x04 */

    union { /* 0x08 */
        CHARACTERANIM_CONFIG **animations;
        CHARACTERANIM_CONFIG **animation_configs;
    };

    union { /* 0x0c */
        void **action_animations;
        void **model_data_b;
    };

    struct nuanimdata2_s **model_data_c; /* 0x10 */
    void *points_of_interest[16];        /* 0x14 */
} CHARACTER_MODEL_LAYERS;

typedef struct APICHARACTERMODELLIST_s {
    i16 model_id;
    i16 count;
} APICHARACTERMODELLIST;

typedef struct API_ANIMATION_CACHE {
    char path[0x30];
    void *animation;
} API_ANIMATION_CACHE;

/* The loaded characters: which model belongs to which character id, and the pool of their animations. */
typedef struct APICHARSYS {
    int character_count;                      /* 0x00 */
    int model_capacity;                       /* 0x04 */
    int model_id_capacity;                    /* 0x08 */
    int permanent_model_count;                /* 0x0c */
    int loaded_model_count;                   /* 0x10 */
    int animation_capacity;                   /* 0x14 */
    CHARACTER_MODEL_LAYERS *models;           /* 0x18 */
    i16 *playermodelids;                      /* 0x1c */
    struct characterdata_s *char_data;        /* 0x20 */
    struct API_ANIMATION_CACHE *animations;   /* 0x24 */
    int area_animation_count;                 /* 0x28 */
    int loaded_animation_count;               /* 0x2c */
    int animation_load_attempts;              /* 0x30 */
    void (*set_creature_lights)(APIOBJECT *); /* 0x34 */
} APICHARSYS;

#ifdef __cplusplus
extern "C" {
#endif
    extern APICHARSYS *apicharsys;
    extern float animduration_blendouttime;
    int PCBuildModelLayerList(CHARACTER_MODEL_LAYERS *model, i16 *indices, unsigned int mask);
    i16 FindAnimIX(struct characterdata_s *character, char *name);
#ifdef __cplusplus
}
#endif

/* The slots of the game's objects (64 of object_size bytes) and which of them see each other. */
typedef struct APIOBJECTSYS {
    unsigned int object_size;     /* 0x000 */
    struct GameObject_s *objects; /* 0x004 */
    u64 line_of_sight[64];        /* 0x008 */
    int los_cursor_208;           /* 0x208 */
    int los_cursor_20c;           /* 0x20c */

    union { /* 0x210 */
        unsigned char flags;
        unsigned int flags_word;
    };
} APIOBJECTSYS;

/* CHARACTER_EFFECT_CONFIG.flags: the keywords of an effect_start block of a character's animation (CC_ReadAnimEffect). */
#define CHAREFFECT_PARTICLE_COUNT 0x1            /* num_particles, particles_per_frame */
#define CHAREFFECT_TIMING_CONSTANT 0x4           /* timing constant */
#define CHAREFFECT_TIMING_BETWEEN 0x8            /* timing between */
#define CHAREFFECT_ON_GROUND 0x10                /* condition on_ground */
#define CHAREFFECT_UNDER_WATER 0x20              /* condition under_water */
#define CHAREFFECT_ABOVE_WATER 0x40              /* condition above_water */
#define CHAREFFECT_INTERSECT_WATER 0x80          /* condition intersect_water */
#define CHAREFFECT_IN_ONLY 0x100                 /* in_only */
#define CHAREFFECT_NOT_IN 0x200                  /* not_in */
#define CHAREFFECT_PLAYER_ONLY 0x400             /* player_only */
#define CHAREFFECT_AT_LOCATOR_AVERAGE 0x800      /* at_locator_average */
#define CHAREFFECT_AT_OBJ_BOTTOM 0x1000          /* at_obj_bottom */
#define CHAREFFECT_AT_TER_SURFACE 0x2000         /* at_ter_surface */
#define CHAREFFECT_AT_TER_LAYER 0x4000           /* at_ter_layer */
#define CHAREFFECT_SFX_3D 0x8000                 /* set by default, sfx_2d clears it */
#define CHAREFFECT_VOLUME 0x10000                /* volume */
#define CHAREFFECT_MIN_XZ_SPEED 0x40000          /* min_mode xz_speed */
#define CHAREFFECT_MAX_XZ_SPEED 0x80000          /* max_mode xz_speed */
#define CHAREFFECT_MIN_XYZ_SPEED 0x100000        /* min_mode xyz_speed */
#define CHAREFFECT_MAX_XYZ_SPEED 0x200000        /* max_mode xyz_speed */
#define CHAREFFECT_AT_OBJ_SPEED 0x400000         /* at_obj_speed */
#define CHAREFFECT_PARTICLES_PER_SECOND 0x800000 /* particles_per_second (with CHAREFFECT_PARTICLE_COUNT) */
#define CHAREFFECT_LEFT_FOOTPRINT 0x1000000      /* left_footprint */
#define CHAREFFECT_RIGHT_FOOTPRINT 0x2000000     /* right_footprint */
#define CHAREFFECT_USE_LOCATOR_MATRIX 0x4000000  /* use_locator_matrix */

typedef struct CHARACTER_EFFECT_CONFIG {
    i16 character_id;             /* 0x00 */
    i16 debris_id;                /* 0x02 */
    i16 action_id;                /* 0x04 */
    unsigned char bits_on;        /* 0x06 */
    unsigned char bits_off;       /* 0x07 */
    float frame[2];               /* 0x08 */
    float particle_rate;          /* 0x10 */
    unsigned int flags;           /* 0x14 */
    u16 locators;                 /* 0x18 */
    unsigned char random;         /* 0x1a */
    unsigned char particle_count; /* 0x1b */
    float rumble;                 /* 0x1c */
    float shake;                  /* 0x20 */
    float judder;                 /* 0x24 */
    i16 sound_id;                 /* 0x28 */
    u16 surfaces;                 /* 0x2a */
    float minimum;                /* 0x2c */
    float maximum;                /* 0x30 */
} CHARACTER_EFFECT_CONFIG;

typedef struct GAMEDEBRISENTRY {
    int effect;
    char name[16];
} GAMEDEBRISENTRY;

typedef struct APIDEBRISSYS {
    int named_count;
    int capacity;
    struct GAMEDEBRISENTRY *entries;
} APIDEBRISSYS;

#ifdef __cplusplus
extern "C" {
#endif
    extern int pc_hw_feature_10;
    void dummyFunc(void);
    void EvalModelAnim(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, NUMTX *world_matrix, NUMTX *joint_matrices,
                       struct deformerweightsarray_s ***dwa_output, NUVEC *locator_positions, NUMTX *locator_matrices,
                       unsigned int layer_mask);
    struct GameObject_s *APIObjectCreate(struct APIOBJECTSYS *system);
    void APIObjectDestroy(struct APIOBJECTSYS *system, struct GameObject_s *object);
    void APIObjectLOSChecks(struct APIOBJECTSYS *system, int checks, int source_count, struct GameObject_s **sources, int target_count,
                            struct GameObject_s **targets, float ray_step);
    void APIObjectDestroyAll(struct APIOBJECTSYS *system);
    int APIObjectCollision2D(struct APIOBJECT_s *first_input, struct APIOBJECT_s *second_input);
    void APIObjectCollisions(int count, struct APIOBJECT_s **objects, NUVEC *minimums, NUVEC *maximums,
                             int (*collide)(struct APIOBJECT_s *, struct APIOBJECT_s *));
    int AddGameDebris(struct APIDEBRISSYS *system, int type, NUVEC *position);
    int AddGameDebrisXYZ(struct APIDEBRISSYS *system, int type, float x, float y, float z);
    APIDEBRISSYS *InitGameDebris(VARIPTR *cursor, VARIPTR *end, int count, int named_count, char **names, int page);
    int AddGameDebrisRot(struct APIDEBRISSYS *system, int type, NUVEC *position, int count, u16 z_rotation, u16 y_rotation);
    int AddGameDebrisMomentum(struct APIDEBRISSYS *system, int type, NUVEC *position, NUVEC *emitter_momentum, NUVEC *particle_momentum);
    int ParticlesPerSecond(float rate, float frame_time);
    void APIObjectRegisterAnimRedirect(int (*callback)(CHARACTERANIM_CONFIG *, char *));
    void APILoadCharacterModels(APICHARACTERMODELLIST *list, int area_animation, VARIPTR *buffer, VARIPTR buffer_end, int area_models);
    void APIDumpCharacterModels(int mode);
    int InModelList(APICHARACTERMODELLIST *list, int id, int *out_index);
    float AnimDuration(int character_id, int animation, float start_frame, float end_frame, int subtract_blend_out);
    void ResetAnimPacket(ANIMPACKET *packet, int animation);
    float *AnimPlaying(ANIMPACKET *packet, int animation, int target, int source);
    int CurrentAnim(ANIMPACKET *packet);
    void UpdateAnimPacket(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, float frame_step, float movement_speed, float blend_step,
                          float backwards_multiplier);
    float AnimSpeed(CHARACTER_MODEL_LAYERS *model, int animation);
    int NewRayCast(NUVEC *position, NUVEC *movement, float radius, int scan_flags);
    float APIObjectSafeDivide(float a, float b);
    void AddFiniteShotDebrisEffect2(int *handle, int effect, NUVEC *position, NUVEC *emitter_momentum, NUVEC *particle_momentum, int count);
    void RootFnEx(NUMTX *matrix, void *data, NUVEC *sampled_root, NUVEC *unused_target, NUVEC *translation, float unused_blend,
                  int include_y);

#ifdef __cplusplus
}
#endif

#endif
