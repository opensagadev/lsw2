// from saga-pc src/legogame/gameai.cpp
#include "nu2api/nucore/nutypes.h"

typedef struct CHARACTER_MODEL_LAYERS {
    short model_id;
    unsigned char area : 1;
    unsigned char state;
    struct NUHGOBJ_EVAL *hierarchy;

    union {
        struct CHARACTER_ANIMATION_LOCATOR **animations;
        struct CHARACTERANIM_CONFIG **animation_configs;
    };

    union {
        void **action_animations;
        void **model_data_b;
    };
    struct NUANIMDATA2 **model_data_c;
    void *points_of_interest[16];
} CHARACTER_MODEL_LAYERS;
typedef struct apicharacterdata_s APICHARACTERDATA;

typedef struct apicharsys_s {
    int character_count;
    int model_capacity;
    int model_id_capacity;
    int permanent_model_count;
    int loaded_model_count;
    int animation_capacity;
    struct CHARACTER_MODEL_LAYERS *models;
    short *playermodelids;
    APICHARACTERDATA *char_data;
    struct API_ANIMATION_CACHE *animations;
    int area_animation_count;
    int loaded_animation_count;
    int animation_load_attempts;
    void (*set_creature_lights)(struct APIOBJECT *);
} APICHARSYS;

extern APICHARSYS *apicharsys;

void *GlobalCharacterHGobj(int id) {
    short model;
    if (id == -1) {
        return NULL;
    }
    model = apicharsys->playermodelids[id];
    if (model != -1) {
        return apicharsys->models[model].hierarchy;
    }
    return NULL;
}
