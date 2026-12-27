// from saga-pc src/legoapi/cutscenes.cpp
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"

typedef struct cut_player_state_s CUT_PLAYER_STATE;

typedef struct CUT_LOAD_SFX {
    short id;
    unsigned char flags;
    unsigned char unknown_03;
    float frame;
    NUVEC position;
} CUT_LOAD_SFX;

typedef struct CUT_LOAD_TEXANIM {
    float frame;
    int index;
} CUT_LOAD_TEXANIM;

typedef struct CUT_LOAD_FADE_FOG {
    float frame;
    float near_distance;
    float far_distance;
    float value;
} CUT_LOAD_FADE_FOG;

typedef struct cutinfo_s {
    void *scene;
    struct instnugcutscene_s *instance;
    char name[64];
    CUT_PLAYER_STATE *player_states;
    unsigned char player_state_count;
    unsigned char unknown_4d[3];
    unsigned int flags;
    float previous_frame;
    float current_frame;
    float frames_per_second;
    float burnout_threshold;
    float burnout_intensity;
    float burnout_flare;
    float camera_near_clip;
    struct CUT_LOAD_SFX sfx[6];
    unsigned short camera_far_clip;
    short legacy_music_index;
    short skip_level;
    unsigned char linked_audio;
    unsigned char blob_shadow_alpha;
    unsigned char blob_shadow_fade_near;
    unsigned char blob_shadow_fade_far;
    unsigned char reflection_range;
    char debris_render_group;
    char door_name[16];
    char next_cutscene[64];
    struct CUT_LOAD_TEXANIM texture_animations[4];
    struct CUT_LOAD_FADE_FOG fade_fog[2];
    struct CUT_LOAD_SUBTITLE *subtitle_data;
    unsigned short subtitle_count;
    char end_flags;
    unsigned char subtitle_shown;
    int music_handle;
} CUTINFO;

typedef struct cutsys_s {
    CUTINFO **records;
    int count;
    unsigned int *character_bits;
} cutsys_s;
typedef struct cutsys_s CUTSYS;
CUTINFO *CutScene_Find(CUTSYS *system, char *name);
extern int NewCutInfoCount;
extern CUTINFO *NewCutInfo[8];

CUTINFO *NewCutScene(CUTINFO *cutscene, CUTSYS *system, char *name, int unused_4) {
    if (cutscene == NULL) {
        if (system == NULL || name == NULL) {
            return NULL;
        }
        cutscene = CutScene_Find(system, name);
    }
    if (cutscene != NULL && NewCutInfoCount < 8) {
        NewCutInfo[NewCutInfoCount++] = cutscene;
        return cutscene;
    }
    return NULL;
}
