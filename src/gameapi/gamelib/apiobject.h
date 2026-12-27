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
    unsigned char unknown_4f[3]; /* 0x4f */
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

typedef struct CHARACTERANIM_CONFIG {
    char *name;                        /* 0x00 */
    unsigned int flags;                /* 0x04 */
    i16 action_id;                     /* 0x08 */
    unsigned char load_group;          /* 0x0a */
    unsigned char priority;            /* 0x0b */
    unsigned char minimum_repetitions; /* 0x0c */
    unsigned char maximum_repetitions; /* 0x0d */
    unsigned char unknown_0e[2];       /* 0x0e */
    float blend_in_time;               /* 0x10 */
    float blend_out_time;              /* 0x14 */
    float playback_rate;               /* 0x18 */
    float movement_speed;              /* 0x1c */
    float movement_rate_cap;           /* 0x20 */
    float action_speed;                /* 0x24 */

    union { /* 0x28 */

        struct {
            float event_frame_1;
            float event_frame_2;
            float event_frame_3;
            float event_frame_4;
        };

        float event_frames[4];
    };
} CHARACTERANIM_CONFIG; /* its tail and its size are not checked yet */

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

#endif
