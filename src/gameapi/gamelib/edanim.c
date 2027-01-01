// from saga-pc src/gameapi/gameliball.cpp
#include "gameapi/edtools/edcam.h"
#include "gameapi/edtools/edfile.h"
#include "gameapi/edtools/edmain.h"
#include "gameapi/edtools/edui.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/edbits.h"
#include "gameapi/gamelib/edptl.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nuthread.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct edanim_param_s {
    int instance_id;
    int effect_count;
    int sound_count;
    int control_mode;
    int control_switch;
    float control_distance;
    float switch_delay;
    char effect_names[8][16];
    int effect_ids[8];
    int effect_intervals[8];
    int effect_flags[8];
    float effect_positions[8][3];
    short effect_angles[8];
    short effect_angle_ranges[8];
    float previous_time;
    char sound_names[8][16];
    int sound_ids[8];
    int sound_flags[8];
    float sound_values[8];
    NUVEC sound_positions[8];
    int platform_id;
    float bounce_impulse;
    float bounce_spring;
    float bounce_damping;
    char page;
    unsigned char unknown_2d1[3];
} EDANIM_PARAM;

EDUIMENU *edanim_switch_menu;
int edanim_nearest_sound = 0;
NUMTL *edanim_mtl_zoff = 0;
int edanim_cam_ax = 0;
NUMTL *edanim_mtl = 0;
int edanim_nearest = 0;
int edanim_particle_type = 0;
int edanim_sound_mode = 0;
int edanim_sound_type = 0;
int edanim_cam_ay = 0;
int edanim_nearest_particle = 0;
int edanim_page_on[8] = {0};
NUVEC edanim_cam_pos = {0};
EDANIM_PARAM AnimParams[64] = {0};
extern int edSfxAllCount;
int edanim_next_param = 0;
NUGSCN *edanim_page_scene[8] = {0};
int edanim_particle_mode = 0;
int edanim_page_used[8] = {0};
int edanim_nearest_param_id = 0;
EDUIMENU *edanim_active_menu = 0;
EDUIMENU *edanim_options_menu = 0;
EDUIMENU *edanim_particle_menu = 0;
EDUIMENU *edanim_particletype_menu = 0;
EDUIMENU *edanim_localparticletype_menu = 0;
EDUIMENU *edanim_localparticle_menu = 0;
EDUIMENU *edanim_switchtype_menu = 0;
EDUIMENU *edanim_sound_menu = 0;
EDUIMENU *edanim_soundtype_menu = 0;
EDUIMENU *edanim_localsoundtype_menu = 0;
EDUIMENU *edanim_localsound_menu = 0;
EDUIMENU *edanim_bouncy_menu = 0;
EDUIMENU *edanim_mctb_menu = 0;
int edanim_params_used = 0;
int edanim_emitrotz = 0;
int edanim_emitroty = 0;
extern NUGSCN *edbits_base_scene;
extern char edbits_level_save_directory[256];
extern char edbits_level_save_name[256];
extern char edbits_level_save_extension[256];
int EdAnimLocalFrameCount = 0;

float edanimPlayerAnimDistance(int parameter_index);
void edanimDetermineNearestAnim(float distance);
void edanimDetermineNearestParticle(float distance);
void edanimDetermineNearestSound(float distance);
void edanimFreeParam(int index);
void edanimSoundPlace(int sound_index, NUVEC *position);
void edanimSoundDestroy(int parameter_index, int sound_index);
void edanimParticlePlace(int particle_index, NUVEC *position);
void edanimParticleCreate(NUVEC *position);
void edanimParticleDestroy(int parameter_index, int particle_index);
int edanimFileSave(char *path);
static void FUN_005320a0(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons);
void edanimcbSetSwitchType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbSetSwitchId(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbSetSwitchDelay(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbSetSwitchVar(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
static void edanimcbCancelSwitchTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbSwitchTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimcbCancelSwitchMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbSwitchMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimParamReset(void);
void edanimStartPage(int page);
void edanimStopPage(int page);
void edanimClearPage(int page);
void edanimStartAllPages(void);
void edanimcbCancelBouncyMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbToggleSoundType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbSetSoundType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbSetSoundTiming(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
static void edanimcbToggleParticleSwitch(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbSetParticleType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbSetLocalParticleType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
static void edanimcbSetParticleRate(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbCancelParticleTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbParticleTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbCancelLocalParticleTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbLocalParticleTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbCancelLocalParticleMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbLocalParticleMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimcbCancelParticleMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbParticleMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimcbCancelSoundTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbCancelLocalSoundTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbCancelLocalSoundMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbCancelSoundMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbCancelOptMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbFileSave(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbMCTBCardPresent(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimcbMCTBCardType(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimcbMCTBCardCheckFormat(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimcbMCTBCardFreeSpace(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimcbMCTBCardSlotsUsed(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimcbMCTBCardSaveSlot(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbMCTBCardLoadSlot(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbMCTBCardDeleteSlot(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbMCTBCardUnFormat(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimcbMCTBCardFormat(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbMCTBCardWriteKeyCard(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbMCTBCardCheckKeyCard(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbCancelMCTBMenu(EDUIMENU *unused0, EDUIMENU *unused1);
void edanimcbMCTBMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimClose(void);
void edanimEnter();
void edanimUpdateObjects(float elapsed);
int edanimParamCreate(int instance_id);
void edanimSoundCreate(NUVEC *position);
void edanimDoInput(NUPAD *pad);
int edanimLoadPage(char *path, NUGSCN *scene);
void edanimDrawCursor(void);
void edanimcbSetBouncyPlayerGrav(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbSetBouncyTension(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbSetBouncyDamping(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2);
void edanimcbBouncyMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbSetLocalSoundType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2);
void edanimcbSoundTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
static void edanimcbLocalSoundTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimcbLocalSoundMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimcbSoundMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2);
void edanimcbFileLoad(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2);
void edanimInit(void);
int edanimProc(float delta_time, NUPAD *pad);
void edanimRenderParticleEmitters(int parameter_index);
void edanimRenderSoundEmitters(int parameter_index);
void edanimRender(void);

int saveloadWriteKeyCode(char *id, unsigned char *code);
int saveloadCheckKeyCode(char *id, unsigned char *code);
void PlatInstBounce(int plat, float impulse, float spring, float damping);

int *g_unk00684cb4;
int g_unk00684cfc;
NUCAMERA *g_unk00684d00;
unsigned char edanim_keycode[16] = {1, 2, 3, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

float edanimPlayerAnimDistance(int parameter_index) {
    if (edmainQueryLocVec() != NULL) {
        NUHSPECIAL special;
        NuGScnGetSpecial(&special, edanim_page_scene[AnimParams[parameter_index].page], AnimParams[parameter_index].instance_id);
        return NuVecDist(NuSpecialGetPos(&special), edmainQueryLocVec(), NULL);
    }
    return 0.0f;
}

void edanimDetermineNearestAnim(float distance) {
    NUHSPECIAL special;
    NUVEC delta;
    float candidate;
    int i;
    if (edbits_base_scene == NULL) {
        return;
    }
    if (edanim_nearest != -1) {
        NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
        NuVecSub(&delta, &edanim_cam_pos, NuSpecialGetPos(&special));
        candidate = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (candidate == 0.0f) {
            return;
        }
    }
    edanim_nearest = -1;
    edanim_nearest_param_id = -1;
    for (i = 0; i < NuGScnNumSpecials(edbits_base_scene); ++i) {
        NuGScnGetSpecial(&special, edbits_base_scene, i);
        NuVecSub(&delta, &edanim_cam_pos, NuSpecialGetPos(&special));
        candidate = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (distance < 0.0f || candidate < distance) {
            edanim_nearest = i;
            distance = candidate;
        }
    }
    if (edanim_nearest != -1) {
        for (i = 0; i < 64; ++i) {
            if (AnimParams[i].instance_id == edanim_nearest) {
                edanim_nearest_param_id = i;
                return;
            }
        }
    }
}

void edanimDetermineNearestParticle(float distance) {
    NUHSPECIAL special;
    struct nuvec_s *base_position;
    NUVEC delta;
    NUVEC world_position;
    float length;
    int particle;
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        edanim_nearest_particle = -1;
        return;
    }

    NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
    base_position = NuSpecialGetPos(&special);

    if (edanim_nearest_particle != -1) {
        NuVecAdd(&world_position, base_position,
                 ((NUVEC *)(AnimParams[edanim_nearest_param_id].effect_positions[edanim_nearest_particle])));
        NuVecSub(&delta, &edanim_cam_pos, &world_position);
        length = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (length == 0.0f) {
            return;
        }
    }
    edanim_nearest_particle = -1;
    for (particle = 0; particle < AnimParams[edanim_nearest_param_id].effect_count; ++particle) {
        float candidate;
        NuVecAdd(&world_position, base_position, ((NUVEC *)(AnimParams[edanim_nearest_param_id].effect_positions[particle])));
        NuVecSub(&delta, &edanim_cam_pos, &world_position);
        candidate = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (distance < 0.0f || candidate < distance) {
            edanim_nearest_particle = particle;
            distance = candidate;
        }
    }
}

void edanimDetermineNearestSound(float distance) {
    NUHSPECIAL special;
    struct nuvec_s *base_position;
    NUVEC delta;
    NUVEC world_position;
    float length;
    int sound;
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        edanim_nearest_sound = -1;
        return;
    }

    NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
    base_position = NuSpecialGetPos(&special);

    if (edanim_nearest_sound != -1) {
        NuVecAdd(&world_position, base_position, &AnimParams[edanim_nearest_param_id].sound_positions[edanim_nearest_sound]);
        NuVecSub(&delta, &edanim_cam_pos, &world_position);
        length = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (length == 0.0f) {
            return;
        }
    }
    edanim_nearest_sound = -1;
    for (sound = 0; sound < AnimParams[edanim_nearest_param_id].sound_count; ++sound) {
        float candidate;
        NuVecAdd(&world_position, base_position, &AnimParams[edanim_nearest_param_id].sound_positions[sound]);
        NuVecSub(&delta, &edanim_cam_pos, &world_position);
        candidate = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (distance < 0.0f || candidate < distance) {
            edanim_nearest_sound = sound;
            distance = candidate;
        }
    }
}

int edanimParamCreate(int instance_id) {
    int start;
    int index;
    int found;
    NUHSPECIAL special;
    if (edanim_params_used == 64) {
        return -1;
    }
    start = edanim_next_param;
    found = 1;
    while (AnimParams[edanim_next_param].instance_id != -1) {
        edanim_next_param++;
        if (edanim_next_param > 64) {
            edanim_next_param = 0;
        }
        if (edanim_next_param == start) {
            found = 0;
            break;
        }
    }
    if (found != 0) {
        AnimParams[edanim_next_param].instance_id = instance_id;
        AnimParams[edanim_next_param].effect_count = 0;
        NuGScnGetSpecial(&special, edbits_base_scene, instance_id);
        AnimParams[edanim_next_param].platform_id = FindPlatInst(NuSpecialGetInstanceix(&special));
        AnimParams[edanim_next_param].bounce_impulse = 0.0f;
        AnimParams[edanim_next_param].bounce_spring = 0.0f;
        AnimParams[edanim_next_param].bounce_damping = 0.0f;
        if (AnimParams[edanim_next_param].platform_id != -1) {
            PlatInstBounce(AnimParams[edanim_next_param].platform_id, AnimParams[edanim_next_param].bounce_impulse,
                           AnimParams[edanim_next_param].bounce_spring, AnimParams[edanim_next_param].bounce_damping);
        }
        AnimParams[edanim_next_param].page = (signed char)edbits_anim_page;
        edanim_page_used[edbits_anim_page] = 1;
        edanim_page_on[edbits_anim_page] = 1;
        if (!edanim_page_scene[edbits_anim_page]) {
            edanim_page_scene[edbits_anim_page] = edbits_base_scene;
        }
        index = edanim_next_param++;
        ++edanim_params_used;
        return index;
    }
    return -1;
}

void edanimFreeParam(int index) {
    if (AnimParams[index].instance_id != -1) {
        AnimParams[index].instance_id = -1;
    }
    --edanim_params_used;
}

void edanimSoundPlace(int sound_index, NUVEC *position) {
    NUHSPECIAL special;
    NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
    NuVecSub(&AnimParams[edanim_nearest_param_id].sound_positions[sound_index], position, NuSpecialGetPos(&special));
}

void edanimSoundCreate(NUVEC *position) {
    int index = AnimParams[edanim_nearest_param_id].sound_count;
    if (index != 8 && edanim_sound_type != -1) {
        edanimSoundPlace(index, position);
        AnimParams[edanim_nearest_param_id].sound_ids[index] = edanim_sound_type;
        AnimParams[edanim_nearest_param_id].sound_flags[index] = 1;
        strcpy(AnimParams[edanim_nearest_param_id].sound_names[index], edbitsGetSoundName(edanim_sound_type));
        AnimParams[edanim_nearest_param_id].sound_values[index] = 50.0f;
        ++AnimParams[edanim_nearest_param_id].sound_count;
    }
}

void edanimSoundDestroy(int parameter_index, int sound_index) {
    int i;
    for (i = sound_index; i < AnimParams[parameter_index].sound_count - 1; ++i) {
        AnimParams[parameter_index].sound_ids[i] = AnimParams[parameter_index].sound_ids[i + 1];
        AnimParams[parameter_index].sound_values[i] = AnimParams[parameter_index].sound_values[i + 1];
        memcpy(&AnimParams[parameter_index].sound_positions[i], &AnimParams[parameter_index].sound_positions[i + 1], sizeof(NUVEC));
        strcpy(AnimParams[parameter_index].sound_names[i], AnimParams[parameter_index].sound_names[i + 1]);
    }
    --AnimParams[parameter_index].sound_count;
}

void edanimParticlePlace(int particle_index, NUVEC *position) {
    NUHSPECIAL special;
    NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
    NuVecSub((NUVEC *)AnimParams[edanim_nearest_param_id].effect_positions[particle_index], position, NuSpecialGetPos(&special));
    AnimParams[edanim_nearest_param_id].effect_angles[particle_index] = edanim_emitrotz;
    AnimParams[edanim_nearest_param_id].effect_angle_ranges[particle_index] = edanim_emitroty;
}

void edanimParticleCreate(NUVEC *position) {
    int index = AnimParams[edanim_nearest_param_id].effect_count;
    if (index != 8 && edanim_particle_type != -1) {
        edanimParticlePlace(index, position);
        AnimParams[edanim_nearest_param_id].effect_ids[index] = edanim_particle_type;
        strcpy(AnimParams[edanim_nearest_param_id].effect_names[index], debtab[edanim_particle_type]->id);
        AnimParams[edanim_nearest_param_id].effect_intervals[index] = 60;
        AnimParams[edanim_nearest_param_id].effect_flags[index] = 0;
        ++AnimParams[edanim_nearest_param_id].effect_count;
    }
}

void edanimParticleDestroy(int parameter_index, int particle_index) {
    int index;
    for (index = particle_index; index < AnimParams[parameter_index].effect_count - 1; ++index) {
        AnimParams[parameter_index].effect_ids[index] = AnimParams[parameter_index].effect_ids[index + 1];
        AnimParams[parameter_index].effect_intervals[index] = AnimParams[parameter_index].effect_intervals[index + 1];
        AnimParams[parameter_index].effect_flags[index] = AnimParams[parameter_index].effect_flags[index + 1];
        memcpy(AnimParams[parameter_index].effect_positions[index], AnimParams[parameter_index].effect_positions[index + 1], sizeof(NUVEC));
        strcpy(AnimParams[parameter_index].effect_names[index], AnimParams[parameter_index].effect_names[index + 1]);
    }
    --AnimParams[parameter_index].effect_count;
}

void edanimDoInput(NUPAD *pad) {
    NUVEC *origin;
    int index;
    int effect;
    if (g_unk00684cfc != 0) {
        if (g_unk00684d00 == NULL) {
            g_unk00684d00 = NuCameraCreate();
            g_unk00684d00->fov = 1.5707999f;
            g_unk00684d00->aspect = 1.0f;
        }
        switch (g_unk00684cfc) {
            case 60:
                edmainExtCamera(g_unk00684d00);
                edcamSetDist(0.0f);
                edcamSetAng(0, 0x4000);
                break;
            case 55:
                if (g_unk00684cb4 != NULL) {
                    *g_unk00684cb4 = 11;
                }
                break;
            case 50:
                edcamSetAng(0, 0xc000);
                break;
            case 45:
                if (g_unk00684cb4 != NULL) {
                    *g_unk00684cb4 = 12;
                }
                break;
            case 40:
                edcamSetAng(0xc000, 0);
                break;
            case 35:
                if (g_unk00684cb4 != NULL) {
                    *g_unk00684cb4 = 13;
                }
                break;
            case 30:
                edcamSetAng(0x4000, 0);
                break;
            case 25:
                if (g_unk00684cb4 != NULL) {
                    *g_unk00684cb4 = 14;
                }
                break;
            case 20:
                edcamSetAng(0, 0);
                break;
            case 15:
                if (g_unk00684cb4 != NULL) {
                    *g_unk00684cb4 = 15;
                }
                break;
            case 10:
                edcamSetAng(0, 0x8000);
                break;
            case 5:
                if (g_unk00684cb4 != NULL) {
                    *g_unk00684cb4 = 16;
                }
                break;
            case 1:
                edmainExtCamera(NULL);
                break;
        }
        g_unk00684cfc--;
        return;
    }
    if ((pad->paddata & 0x100) == 0) {
        edcamMove(pad);
    }
    if (pad->paddata & 0x100) {
        if (edanim_sound_mode == 0 && (pad->paddata_db & 0x80)) {
            if (edanim_particle_mode) {
                edanim_particle_mode = 0;
            } else if (edanim_nearest != -1 && edanim_nearest_param_id != -1) {
                edanim_particle_mode = 1;
                edanim_nearest_particle = -1;
            }
        }
        if (edanim_particle_mode == 0 && (pad->paddata_db & 0x10)) {
            if (edanim_sound_mode) {
                edanim_sound_mode = 0;
            } else if (edanim_nearest != -1 && edanim_nearest_param_id != -1) {
                edanim_sound_mode = 1;
                edanim_nearest_sound = -1;
            }
        }
        if (edanim_particle_mode) {
            if (edanim_nearest_particle != -1) {
                if (pad->paddata_db & 8) {
                    if (++edanim_nearest_particle == AnimParams[edanim_nearest_param_id].effect_count) {
                        edanim_nearest_particle = 0;
                    }
                }
                if (pad->paddata_db & 2) {
                    if (--edanim_nearest_particle == -1) {
                        edanim_nearest_particle = AnimParams[edanim_nearest_param_id].effect_count - 1;
                    }
                }
            } else {
                edanimDetermineNearestParticle(-1.0f);
            }
            if (edanim_nearest_particle != -1) {
                NUHSPECIAL special;
                NUVEC position;
                NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
                origin = NuSpecialGetPos(&special);
                NuVecAdd(&position, origin, (NUVEC *)AnimParams[edanim_nearest_param_id].effect_positions[edanim_nearest_particle]);
                edcamSetPos(&position);
                edanim_emitrotz = AnimParams[edanim_nearest_param_id].effect_angles[edanim_nearest_particle];
                edanim_emitroty = AnimParams[edanim_nearest_param_id].effect_angle_ranges[edanim_nearest_particle];
                edanim_particle_type = AnimParams[edanim_nearest_param_id].effect_ids[edanim_nearest_particle];
            }
        } else if (edanim_sound_mode) {
            if (edanim_nearest_sound != -1) {
                if (pad->paddata_db & 8) {
                    if (++edanim_nearest_sound == AnimParams[edanim_nearest_param_id].sound_count) {
                        edanim_nearest_sound = 0;
                    }
                }
                if (pad->paddata_db & 2) {
                    if (--edanim_nearest_sound == -1) {
                        edanim_nearest_sound = AnimParams[edanim_nearest_param_id].sound_count - 1;
                    }
                }
            } else {
                edanimDetermineNearestSound(-1.0f);
            }
            if (edanim_nearest_sound != -1) {
                NUHSPECIAL special;
                NUVEC position;
                NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
                origin = NuSpecialGetPos(&special);
                NuVecAdd(&position, origin, &AnimParams[edanim_nearest_param_id].sound_positions[edanim_nearest_sound]);
                edcamSetPos(&position);
                edanim_sound_type = AnimParams[edanim_nearest_param_id].sound_ids[edanim_nearest_sound];
            }
        } else {
            if (edanim_nearest != -1) {
                if (pad->paddata_db & 8) {
                    if (++edanim_nearest == NuGScnNumSpecials(edbits_base_scene)) {
                        edanim_nearest = 0;
                    }
                }
                if (pad->paddata_db & 2) {
                    if (--edanim_nearest == -1) {
                        edanim_nearest = NuGScnNumSpecials(edbits_base_scene) - 1;
                    }
                }
            } else {
                edanimDetermineNearestAnim(-1.0f);
            }
            if (edanim_nearest != -1) {
                NUHSPECIAL special;
                NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
                edcamSetPos(NuSpecialGetPos(&special));
                edanim_nearest_param_id = -1;
                for (index = 0; index < 64; ++index) {
                    if (AnimParams[index].instance_id == edanim_nearest) {
                        edanim_nearest_param_id = index;
                        break;
                    }
                }
            }
        }
    }
    if (edanim_nearest_param_id != -1) {
        for (effect = 0; effect < AnimParams[edanim_nearest_param_id].effect_count; ++effect) {
            if ((AnimParams[edanim_nearest_param_id].effect_ids[effect] == -1 ||
                 !debtab[AnimParams[edanim_nearest_param_id].effect_ids[effect]]) &&
                AnimParams[edanim_nearest_param_id].effect_names[effect][0]) {
                AnimParams[edanim_nearest_param_id].effect_ids[effect] =
                    LookupDebrisEffect(AnimParams[edanim_nearest_param_id].effect_names[effect]);
                if (AnimParams[edanim_nearest_param_id].effect_ids[effect] == -1) {
                    edanimParticleDestroy(edanim_nearest_param_id, effect);
                    --effect;
                }
            }
        }
    }
    edcamGetPosAng(&edanim_cam_pos, &edanim_cam_ax, &edanim_cam_ay);
    if ((pad->paddata & 0x100) == 0) {
        if (pad->paddata_db & 0x80) {
            edanim_active_menu = edanim_options_menu;
        }
        if (pad->paddata_db & 0x40) {
            if (edanim_particle_mode) {
                edanimParticleCreate(&edanim_cam_pos);
            } else if (edanim_sound_mode) {
                edanimSoundCreate(&edanim_cam_pos);
            } else if (edanim_nearest != -1 && edanim_nearest_param_id == -1) {
                edanim_nearest_param_id = edanimParamCreate(edanim_nearest);
            }
        }
        if (pad->paddata & 0x20) {
            if (edanim_particle_mode) {
                if (edanim_nearest_particle != -1) {
                    edanimParticlePlace(edanim_nearest_particle, &edanim_cam_pos);
                }
            } else if (edanim_sound_mode && edanim_nearest_sound != -1) {
                edanimSoundPlace(edanim_nearest_sound, &edanim_cam_pos);
            }
        }
        if (pad->paddata_db & 0x10) {
            if (edanim_particle_mode) {
                if (edanim_nearest_particle != -1) {
                    edanimParticleDestroy(edanim_nearest_param_id, edanim_nearest_particle);
                    edanim_nearest_particle = -1;
                }
            } else if (edanim_sound_mode) {
                if (edanim_nearest_sound != -1) {
                    edanimSoundDestroy(edanim_nearest_param_id, edanim_nearest_sound);
                    edanim_nearest_sound = -1;
                }
            } else {
                if (edanim_nearest_param_id != -1) {
                    edanimFreeParam(edanim_nearest_param_id);
                }
                edanim_nearest_param_id = -1;
                edanim_nearest = -1;
                return;
            }
        }
    }
    if (edanim_particle_mode) {
        edanim_emitroty += pad->l_algpad_r;
        edanim_emitroty -= pad->l_algpad_l;
        edanim_emitrotz += pad->l_algpad_u;
        if (edanim_emitrotz > 0) {
            edanim_emitrotz = 0;
        }
        edanim_emitrotz -= pad->l_algpad_d;
        if (edanim_emitrotz < -0x8000) {
            edanim_emitrotz = -0x8000;
        }
    }
}

int edanimFileSave(char *path) {
    NUHSPECIAL special;
    char name[20];
    int count;
    int i;
    int index;
    count = 0;
    for (i = 0; i < 64; ++i) {
        if (AnimParams[i].instance_id != -1) {
            ++count;
        }
    }
    EdFileSetMedia(1);
    if (EdFileOpen(path, 1)) {
        EdFileWriteInt(6);
        EdFileWriteInt(count);
        for (i = 0; i < 64; ++i) {
            if (AnimParams[i].instance_id == -1) {
                continue;
            }
            NuGScnGetSpecial(&special, edbits_base_scene, AnimParams[i].instance_id);
            strncpy(name, NuSpecialGetName(&special), sizeof(name));
            name[sizeof(name) - 1] = 0;
            EdFileWrite(name, sizeof(name));
            EdFileWriteInt(AnimParams[i].effect_count);
            EdFileWriteInt(AnimParams[i].sound_count);
            EdFileWriteInt(AnimParams[i].control_mode);
            EdFileWriteInt(AnimParams[i].control_switch);
            EdFileWriteFloat(AnimParams[i].control_distance);
            EdFileWriteFloat(AnimParams[i].switch_delay);
            for (index = 0; index < AnimParams[i].effect_count; ++index) {
                EdFileWrite(AnimParams[i].effect_names[index], sizeof(AnimParams[i].effect_names[index]));
                EdFileWriteInt(AnimParams[i].effect_intervals[index]);
                EdFileWriteInt(AnimParams[i].effect_flags[index]);
                EdFileWrite(AnimParams[i].effect_positions[index], sizeof(NUVEC));
                EdFileWriteShort(AnimParams[i].effect_angles[index]);
                EdFileWriteShort(AnimParams[i].effect_angle_ranges[index]);
            }
            for (index = 0; index < AnimParams[i].sound_count; ++index) {
                EdFileWrite(AnimParams[i].sound_names[index], sizeof(AnimParams[i].sound_names[index]));
                EdFileWriteInt(AnimParams[i].sound_flags[index]);
                EdFileWriteFloat(AnimParams[i].sound_values[index]);
                EdFileWrite(&AnimParams[i].sound_positions[index], sizeof(NUVEC));
            }
            EdFileWriteFloat(AnimParams[i].bounce_impulse);
            EdFileWriteFloat(AnimParams[i].bounce_spring);
            EdFileWriteFloat(AnimParams[i].bounce_damping);
        }
        EdFileClose();
        return 1;
    }
    return 0;
}

void edanimDrawCursor(void) {
    NUVTX_TC1 line[2];
    NUVEC direction;
    NUHSPECIAL special;
    line[0].pnt.x = edanim_cam_pos.x - 0.5f;
    line[0].pnt.y = edanim_cam_pos.y;
    line[0].pnt.z = edanim_cam_pos.z;
    line[0].diffuse = 0xffffffff;
    line[1].pnt.x = edanim_cam_pos.x + 0.5f;
    line[1].pnt.y = edanim_cam_pos.y;
    line[1].pnt.z = edanim_cam_pos.z;
    line[1].diffuse = 0xffffffff;
    NuRndrLine3d(line, edanim_mtl_zoff, NULL);
    line[0].pnt.x = edanim_cam_pos.x;
    line[0].pnt.y = edanim_cam_pos.y - 0.5f;
    line[0].pnt.z = edanim_cam_pos.z;
    line[0].diffuse = 0xffffffff;
    line[1].pnt.x = edanim_cam_pos.x;
    line[1].pnt.y = edanim_cam_pos.y + 0.5f;
    line[1].pnt.z = edanim_cam_pos.z;
    line[1].diffuse = 0xffffffff;
    NuRndrLine3d(line, edanim_mtl_zoff, NULL);
    line[0].pnt.x = edanim_cam_pos.x;
    line[0].pnt.y = edanim_cam_pos.y;
    line[0].pnt.z = edanim_cam_pos.z - 0.5f;
    line[0].diffuse = 0xffffffff;
    line[1].pnt.x = edanim_cam_pos.x;
    line[1].pnt.y = edanim_cam_pos.y;
    line[1].pnt.z = edanim_cam_pos.z + 0.5f;
    line[1].diffuse = 0xffffffff;
    NuRndrLine3d(line, edanim_mtl_zoff, NULL);
    if (edanim_particle_mode) {
        direction.x = 0.0f;
        direction.y = 0.375f;
        direction.z = 0.0f;
        NuVecRotateZ(&direction, &direction, edanim_emitrotz);
        NuVecRotateY(&direction, &direction, edanim_emitroty);
        line[0].pnt.x = edanim_cam_pos.x;
        line[0].pnt.y = edanim_cam_pos.y;
        line[0].pnt.z = edanim_cam_pos.z;
        line[0].diffuse = 0xff0000ff;
        line[1].pnt.x = edanim_cam_pos.x + direction.x;
        line[1].pnt.y = edanim_cam_pos.y + direction.y;
        line[1].pnt.z = edanim_cam_pos.z + direction.z;
        line[1].diffuse = 0xff0000ff;
        NuRndrLine3d(line, edanim_mtl_zoff, NULL);
    }
    NuRndrRect2di(0x1720, 0xa50, 0xdc0, 0x370, 0x80808080, edanim_mtl);
    NuRndrRect2di(0x1710, 0x990, 0xde0, 0xc0, 0x80000000, edanim_mtl);
    NuRndrLine2di(0x1710, 0xa50, 0x1710, 0xdc8, 0x80000000, edanim_mtl);
    NuRndrLine2di(0x24f0, 0xa50, 0x24f0, 0xdc8, 0x80000000, edanim_mtl);
    NuRndrLine2di(0x1710, 0xdc8, 0x24f0, 0xdc8, 0x80000000, edanim_mtl);
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(1);
    NuQFntSet(system_qfont);
    NuQFntSetColour(system_qfont, 0xe0e0e0e0);
    NuQFntPrintEx(system_qfont, 0x17c0, 0xa28, 0, "Info Box");
    NuQFntSetColour(system_qfont, 0x80000000);
    if (edanim_nearest == -1) {
        NuQFntPrintEx(system_qfont, 0x17c0, 0xaf0, 0, "Curr Spcl: <none>");
    } else {
        NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
        NuQFntPrintEx(system_qfont, 0x17c0, 0xaf0, 0, "Curr Spcl: %s", NuSpecialGetName(&special));
    }
    if (edanim_nearest_param_id == -1) {
        NuQFntPrintEx(system_qfont, 0x17c0, 0xb90, 0, "Params: No");
    } else {
        NuQFntPrintEx(system_qfont, 0x17c0, 0xb90, 0, "Params: Yes");
        if (edanim_particle_mode) {
            NuQFntPrintEx(system_qfont, 0x1810, 0xc30, 0, "Particles: %d (Max %d)", AnimParams[edanim_nearest_param_id].effect_count, 8);
            if (edanim_particle_type == -1) {
                NuQFntPrintEx(system_qfont, 0x1810, 0xcd0, 0, "Select Type: <none>");
            } else {
                NuQFntPrintEx(system_qfont, 0x1810, 0xcd0, 0, "Select Type: %s", debtab[edanim_particle_type]->id);
            }
        } else if (edanim_sound_mode) {
            NuQFntPrintEx(system_qfont, 0x1810, 0xc30, 0, "Sounds: %d (Max %d)", AnimParams[edanim_nearest_param_id].sound_count, 8);
            if (edanim_sound_type == -1) {
                NuQFntPrintEx(system_qfont, 0x1810, 0xcd0, 0, "Select Type: <none>");
            } else {
                NuQFntPrintEx(system_qfont, 0x1810, 0xcd0, 0, "Select Type: %s", edbitsGetSoundName(edanim_sound_type));
            }
        }
    }
    NuQFntPrintEx(system_qfont, 0x17c0, 0xd70, 0, "%5.2f", edanim_cam_pos.x);
    NuQFntPrintEx(system_qfont, 0x1c20, 0xd70, 0, "%5.2f", edanim_cam_pos.y);
    NuQFntPrintEx(system_qfont, 0x2080, 0xd70, 0, "%5.2f", edanim_cam_pos.z);
    NuQFntPopPrintMode();
    NuQFntPopCoordinateSystem();
}

static void FUN_005320a0(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edanim_active_menu = NULL;
    g_unk00684cfc = 60;
}

void edanimcbSetSwitchType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    edanim_switchtype_menu = NULL;
    AnimParams[edanim_nearest_param_id].control_mode = item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

void edanimcbSetSwitchId(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        return;
    }
    AnimParams[edanim_nearest_param_id].control_switch = (int)((EDUIITEM_SLIDER *)item)->actval;
}

void edanimcbSetSwitchDelay(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        return;
    }
    AnimParams[edanim_nearest_param_id].switch_delay = ((EDUIITEM_SLIDER *)item)->actval;
}

void edanimcbSetSwitchVar(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        return;
    }
    AnimParams[edanim_nearest_param_id].control_distance = ((EDUIITEM_SLIDER *)item)->actval;
}

static void edanimcbCancelSwitchTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_switchtype_menu);
    edanim_switchtype_menu = NULL;
}

void edanimcbSwitchTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_switchtype_menu = eduiMenuCreate(70, 70, 250, 200, ed_fnt, edanimcbCancelSwitchTypeMenu, "Switch Type");
    if (!edanim_switchtype_menu) {
        return;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(0, colours, AnimParams[edanim_nearest_param_id].control_mode == 0, 1,
                                                                edanimcbSetSwitchType, "None"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(1, colours, AnimParams[edanim_nearest_param_id].control_mode == 1, 1,
                                                                edanimcbSetSwitchType, "Switch"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(2, colours, AnimParams[edanim_nearest_param_id].control_mode == 2, 1,
                                                                edanimcbSetSwitchType, "Switch One Cycle"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(3, colours, AnimParams[edanim_nearest_param_id].control_mode == 3, 1,
                                                                edanimcbSetSwitchType, "Switch Continuous"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(4, colours, AnimParams[edanim_nearest_param_id].control_mode == 4, 1,
                                                                edanimcbSetSwitchType, "Proximity"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(5, colours, AnimParams[edanim_nearest_param_id].control_mode == 5, 1,
                                                                edanimcbSetSwitchType, "Proximity One Cycle"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(6, colours, AnimParams[edanim_nearest_param_id].control_mode == 6, 1,
                                                                edanimcbSetSwitchType, "Proximity Continuous"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(7, colours, AnimParams[edanim_nearest_param_id].control_mode == 7, 1,
                                                                edanimcbSetSwitchType, "Terrain"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(8, colours, AnimParams[edanim_nearest_param_id].control_mode == 8, 1,
                                                                edanimcbSetSwitchType, "Terrain One Cycle"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(9, colours, AnimParams[edanim_nearest_param_id].control_mode == 9, 1,
                                                                edanimcbSetSwitchType, "Terrain Continuous"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(10, colours, AnimParams[edanim_nearest_param_id].control_mode == 10, 1,
                                                                edanimcbSetSwitchType, "Override NoAnim"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(11, colours, AnimParams[edanim_nearest_param_id].control_mode == 11, 1,
                                                                edanimcbSetSwitchType, "Override Play"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAddItem(edanim_switchtype_menu, eduiItemCheckCreate(12, colours, AnimParams[edanim_nearest_param_id].control_mode == 12, 1,
                                                                edanimcbSetSwitchType, "Override PlayCont"));
    if (edui_last_item->highlight) {
        edanim_switchtype_menu->curr = edui_last_item;
    }
    eduiMenuAttach(parent, edanim_switchtype_menu);
    edanim_switchtype_menu->x = parent->x + 10;
    edanim_switchtype_menu->y = parent->y + 40;
}

void edanimcbCancelSwitchMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_switch_menu);
    edanim_switch_menu = NULL;
}

void edanimcbSwitchMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest == -1 || edanim_nearest_param_id == -1) {
        return;
    }
    edanim_switch_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edanimcbCancelSwitchMenu, "Switch Menu");
    if (!edanim_switch_menu) {
        return;
    }
    eduiMenuAddItem(edanim_switch_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbSwitchTypeMenu, "Switch Type..."));
    eduiMenuAddItem(edanim_switch_menu, eduiItemSliderCreateInt(0, colours, 0, edanimcbSetSwitchId, -1, 129,
                                                                AnimParams[edanim_nearest_param_id].control_switch, "Switch ID"));
    eduiMenuAddItem(edanim_switch_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetSwitchDelay, 0.0f, 20.0f,
                                                             AnimParams[edanim_nearest_param_id].switch_delay, "Switch Delay"));
    eduiMenuAddItem(edanim_switch_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetSwitchVar, 0.0f, 20.0f,
                                                             AnimParams[edanim_nearest_param_id].control_distance, "Switch Var"));
    eduiMenuAttach(parent, edanim_switch_menu);
    edanim_switch_menu->x = parent->x + 10;
    edanim_switch_menu->y = parent->y + 40;
}

void edanimParamReset(void) {
    int i;

    for (i = 0; i < 64; ++i) {
        AnimParams[i].instance_id = -1;
    }
    edanim_next_param = 0;
    edanim_params_used = 0;
    for (i = 0; i < 8; ++i) {
        edanim_page_used[i] = 0;
        edanim_page_on[i] = 0;
    }
}

void edanimStartPage(int page) {
    if (edanim_page_used[page] != 0 && edanim_page_scene[page] != NULL && edanim_page_on[page] == 0) {
        edanim_page_on[page] = 1;
    }
}

void edanimStopPage(int page) {
    edanim_page_on[page] = 0;
}

void edanimClearPage(int page) {
    int index;

    if (edanim_page_on[page] != 0) {
        edanimStopPage(page);
    }
    for (index = 0; index < 64; ++index) {
        if (AnimParams[index].page == page) {
            AnimParams[index].instance_id = -1;
            --edanim_params_used;
        }
    }
    edanim_page_used[page] = 0;
    edanim_page_scene[page] = NULL;
}

void edanimStartAllPages(void) {
    int page;

    for (page = 0; page < 8; ++page) {
        edanimStartPage(page);
    }
}

void edanimcbSetBouncyPlayerGrav(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    EDUIITEM_SLIDER *slider = (EDUIITEM_SLIDER *)item;
    float value;
    if (edanim_nearest == -1) {
        return;
    }
    value = slider->actval;
    AnimParams[edanim_nearest_param_id].bounce_impulse = value;
    if (AnimParams[edanim_nearest_param_id].platform_id != -1) {
        PlatInstBounce(AnimParams[edanim_nearest_param_id].platform_id, AnimParams[edanim_nearest_param_id].bounce_impulse,
                       AnimParams[edanim_nearest_param_id].bounce_spring, AnimParams[edanim_nearest_param_id].bounce_damping);
    }
}

void edanimcbSetBouncyTension(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    EDUIITEM_SLIDER *slider = (EDUIITEM_SLIDER *)item;
    float value;
    if (edanim_nearest == -1) {
        return;
    }
    value = slider->actval;
    AnimParams[edanim_nearest_param_id].bounce_spring = value;
    if (AnimParams[edanim_nearest_param_id].platform_id != -1) {
        PlatInstBounce(AnimParams[edanim_nearest_param_id].platform_id, AnimParams[edanim_nearest_param_id].bounce_impulse,
                       AnimParams[edanim_nearest_param_id].bounce_spring, AnimParams[edanim_nearest_param_id].bounce_damping);
    }
}

void edanimcbSetBouncyDamping(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    EDUIITEM_SLIDER *slider = (EDUIITEM_SLIDER *)item;
    float value;
    if (edanim_nearest == -1) {
        return;
    }
    value = slider->actval;
    AnimParams[edanim_nearest_param_id].bounce_damping = value;
    if (AnimParams[edanim_nearest_param_id].platform_id != -1) {
        PlatInstBounce(AnimParams[edanim_nearest_param_id].platform_id, AnimParams[edanim_nearest_param_id].bounce_impulse,
                       AnimParams[edanim_nearest_param_id].bounce_spring, AnimParams[edanim_nearest_param_id].bounce_damping);
    }
}

void edanimcbCancelBouncyMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_bouncy_menu);
    edanim_bouncy_menu = NULL;
}

void edanimcbBouncyMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest != -1) {
        edanim_bouncy_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelBouncyMenu, ("Bounciness"));
        if (!edanim_bouncy_menu) {
            return;
        }

        eduiMenuAddItem(edanim_bouncy_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetBouncyPlayerGrav, -0.1f, 0.2f,
                                                                 AnimParams[edanim_nearest_param_id].bounce_impulse, ("Player Grav")));
        eduiMenuAddItem(edanim_bouncy_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetBouncyTension, 0.0f, 1.0f,
                                                                 AnimParams[edanim_nearest_param_id].bounce_spring, ("Tension")));
        eduiMenuAddItem(edanim_bouncy_menu, eduiItemSliderCreate(0, colours, 0, edanimcbSetBouncyDamping, 0.0f, 1.0f,
                                                                 AnimParams[edanim_nearest_param_id].bounce_damping, ("Damping")));

        eduiMenuAttach(parent, edanim_bouncy_menu);
        edanim_bouncy_menu->x = parent->x + 10;
        edanim_bouncy_menu->y = parent->y + 40;
    }
}

void edanimcbToggleSoundType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    edanim_soundtype_menu = NULL;
    if (!(item->highlight & 1)) {
        AnimParams[edanim_nearest_param_id].sound_flags[edanim_nearest_sound] = 0;
        AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound] = 1.0f;
    } else {
        AnimParams[edanim_nearest_param_id].sound_flags[edanim_nearest_sound] = 1;
        AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound] = 50.0f;
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

void edanimcbSetSoundType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    edanim_soundtype_menu = NULL;
    edanim_sound_type = item->uval == 0x1869f ? -1 : item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

static void edanimcbSetLocalSoundType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    edanim_localsoundtype_menu = NULL;
    AnimParams[edanim_nearest_param_id].sound_ids[edanim_nearest_sound] = item->uval;
    strcpy(AnimParams[edanim_nearest_param_id].sound_names[edanim_nearest_sound], edbitsGetSoundName(item->uval));
    edanim_sound_type = item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

void edanimcbSetSoundTiming(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound] = ((EDUIITEM_SLIDER *)item)->actval;
}

void edanimcbToggleParticleSwitch(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    if (edanim_nearest_param_id == -1 || edanim_nearest_particle == -1) {
        return;
    }
    AnimParams[edanim_nearest_param_id].effect_flags[edanim_nearest_particle] = item->highlight & 1;
}

void edanimcbSetParticleType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    edanim_particletype_menu = NULL;
    edanim_particle_type = item->uval == 0 ? -1 : item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

void edanimcbSetLocalParticleType(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    edanim_localparticletype_menu = NULL;
    AnimParams[edanim_nearest_param_id].effect_ids[edanim_nearest_particle] = item->uval;
    strcpy(AnimParams[edanim_nearest_param_id].effect_names[edanim_nearest_particle], debtab[edanim_nearest_particle]->id);
    edanim_particle_type = item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

static void edanimcbSetParticleRate(EDUIMENU *unused0, EDUIITEM *item, unsigned int unused2) {
    AnimParams[edanim_nearest_param_id].effect_intervals[edanim_nearest_particle] = (int)(((EDUIITEM_SLIDER *)item)->actval);
}

void edanimcbCancelParticleTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_particletype_menu);
    edanim_particletype_menu = NULL;
}

void edanimcbParticleTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    int index;
    int selected;
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_particletype_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edanimcbCancelParticleTypeMenu, "Particle Type");
    if (!edanim_particletype_menu) {
        return;
    }

    eduiMenuAddItem(edanim_particletype_menu,
                    eduiItemCheckCreate(0, colours, edanim_particle_type == -1, 0, edanimcbSetParticleType, "NONE"));
    for (index = 1; index < EDPP_MAX_TYPES; ++index) {
        if (!debtab[index]) {
            continue;
        }
        selected = edanim_particle_type == index;
        eduiMenuAddItem(edanim_particletype_menu,
                        eduiItemCheckCreate(index, colours, selected, 1, edanimcbSetParticleType, debtab[index]->id));
        if (selected == 1) {
            edanim_particletype_menu->curr = edui_last_item;
        }
    }

    eduiMenuAttach(parent, edanim_particletype_menu);
    edanim_particletype_menu->x = parent->x + 10;
    edanim_particletype_menu->y = parent->y + 40;
}

static void edanimcbCancelLocalParticleTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_localparticletype_menu);
    edanim_localparticletype_menu = NULL;
}

void edanimcbLocalParticleTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    int index;
    int selected;
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_localparticletype_menu =
        eduiMenuCreate(70, 70, 250, 200, ed_fnt, edanimcbCancelLocalParticleTypeMenu, ("Highlighted Particle Type"));
    if (!edanim_localparticletype_menu) {
        return;
    }

    for (index = 1; index < EDPP_MAX_TYPES; ++index) {
        if (!debtab[index]) {
            continue;
        }
        selected = AnimParams[edanim_nearest_param_id].effect_ids[edanim_nearest_particle] == index;
        eduiMenuAddItem(edanim_localparticletype_menu,
                        eduiItemCheckCreate(index, colours, selected, 1, edanimcbSetLocalParticleType, debtab[index]->id));
        if (selected == 1) {
            edanim_localparticletype_menu->curr = edui_last_item;
        }
    }

    eduiMenuAttach(parent, edanim_localparticletype_menu);
    edanim_localparticletype_menu->x = parent->x + 10;
    edanim_localparticletype_menu->y = parent->y + 40;
}

static void edanimcbCancelLocalParticleMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_localparticle_menu);
    edanim_localparticle_menu = NULL;
}

void edanimcbLocalParticleMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest_particle != -1) {
        edanim_localparticle_menu =
            eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelLocalParticleMenu, ("Highlighted Particle Settings"));
        if (!edanim_localparticle_menu) {
            return;
        }

        eduiMenuAddItem(edanim_localparticle_menu,
                        eduiItemSelCreate(1, colours, 0, 0, edanimcbLocalParticleTypeMenu, ("Highlighted Particle Type...")));
        eduiMenuAddItem(edanim_localparticle_menu,
                        eduiItemSliderCreateInt(0, colours, 0, edanimcbSetParticleRate, 0, 300,
                                                AnimParams[edanim_nearest_param_id].effect_intervals[edanim_nearest_particle],
                                                ("Particles Per Sec")));
        eduiMenuAddItem(edanim_localparticle_menu,
                        eduiItemToggleCreate(0, colours, AnimParams[edanim_nearest_param_id].effect_flags[edanim_nearest_particle], 1,
                                             edanimcbToggleParticleSwitch, ("Only On Moving")));

        eduiMenuAttach(parent, edanim_localparticle_menu);
        edanim_localparticle_menu->x = parent->x + 10;
        edanim_localparticle_menu->y = parent->y + 40;
    }
}

void edanimcbCancelParticleMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_particle_menu);
    edanim_particle_menu = NULL;
}

void edanimcbParticleMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest_param_id == -1) {
        return;
    }

    edanim_particle_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelParticleMenu, "Attached Particles");
    if (!edanim_particle_menu) {
        return;
    }

    eduiMenuAddItem(edanim_particle_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbParticleTypeMenu, "Particle Type..."));
    if (edanim_nearest_particle != -1) {
        eduiMenuAddItem(edanim_particle_menu,
                        eduiItemSelCreate(1, colours, 0, 0, edanimcbLocalParticleMenu, "Highlighted Ptl Settings..."));
    }

    eduiMenuAttach(parent, edanim_particle_menu);
    edanim_particle_menu->x = parent->x + 10;
    edanim_particle_menu->y = parent->y + 40;
}

void edanimcbCancelSoundTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_soundtype_menu);
    edanim_soundtype_menu = NULL;
}

void edanimcbSoundTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    int index;
    int selected;
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_soundtype_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edanimcbCancelSoundTypeMenu, "Sound Type");
    if (!edanim_soundtype_menu) {
        return;
    }

    eduiMenuAddItem(edanim_soundtype_menu, eduiItemCheckCreate(0x1869f, colours, edanim_sound_type == -1, 0, edanimcbSetSoundType, "NONE"));
    for (index = 0; index < edSfxAllCount; ++index) {
        selected = edanim_sound_type == index;
        eduiMenuAddItem(edanim_soundtype_menu,
                        eduiItemCheckCreate(index, colours, selected, 1, edanimcbSetSoundType, edbitsGetSoundName(index)));
        if (selected == 1) {
            edanim_soundtype_menu->curr = edui_last_item;
        }
    }

    eduiMenuAttach(parent, edanim_soundtype_menu);
    edanim_soundtype_menu->x = parent->x + 10;
    edanim_soundtype_menu->y = parent->y + 40;
}

void edanimcbCancelLocalSoundTypeMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_localsoundtype_menu);
    edanim_localsoundtype_menu = NULL;
}

static void edanimcbLocalSoundTypeMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    int index;
    int selected;
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_localsoundtype_menu = eduiMenuCreate(70, 70, 250, 200, ed_fnt, edanimcbCancelLocalSoundTypeMenu, ("Highlighted Sound Type"));
    if (!edanim_localsoundtype_menu) {
        return;
    }

    for (index = 0; index < edSfxAllCount; ++index) {
        selected = AnimParams[edanim_nearest_param_id].sound_ids[edanim_nearest_sound] == index;
        eduiMenuAddItem(edanim_localsoundtype_menu,
                        eduiItemCheckCreate(index, colours, selected, 1, edanimcbSetLocalSoundType, edbitsGetSoundName(index)));
        if (selected == 1) {
            edanim_localsoundtype_menu->curr = edui_last_item;
        }
    }

    eduiMenuAttach(parent, edanim_localsoundtype_menu);
    edanim_localsoundtype_menu->x = parent->x + 10;
    edanim_localsoundtype_menu->y = parent->y + 40;
}

void edanimcbCancelLocalSoundMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_localsound_menu);
    edanim_localsound_menu = NULL;
}

void edanimcbLocalSoundMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    NUHSPECIAL special;
    if (edanim_nearest_sound == -1) {
        return;
    }
    edanim_localsound_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelLocalSoundMenu, "Highlighted Sound Settings");
    if (!edanim_localsound_menu) {
        return;
    }
    eduiMenuAddItem(edanim_localsound_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbLocalSoundTypeMenu, "Highlighted Sound Type..."));
    eduiMenuAddItem(edanim_localsound_menu,
                    eduiItemToggleCreate(1, colours, AnimParams[edanim_nearest_param_id].sound_flags[edanim_nearest_sound] == 1, 1,
                                         edanimcbToggleSoundType, "Repeating Sound"));
    if (AnimParams[edanim_nearest_param_id].sound_flags[edanim_nearest_sound] == 1) {
        eduiMenuAddItem(edanim_localsound_menu,
                        eduiItemSliderCreateInt(0, colours, 0, edanimcbSetSoundTiming, 1, 99,
                                                (int)AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound],
                                                "Repeat Every"));
    } else {
        NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
        if (NuSpecialTestAnim(&special)) {
            eduiMenuAddItem(
                edanim_localsound_menu,
                eduiItemSliderCreate(
                    0, colours, 0, edanimcbSetSoundTiming, 1.0f,
                    *(float *)edbits_base_scene->instanimdata[edbits_base_scene->specials[edanim_nearest].instance->anim->anim_ix],
                    AnimParams[edanim_nearest_param_id].sound_values[edanim_nearest_sound], "Sound Trigger Time"));
            eduiItemSliderSetFmt((EDUIITEM_SLIDER *)edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity((EDUIITEM_SLIDER *)edui_last_item, 0.1f);
        }
    }
    eduiMenuAttach(parent, edanim_localsound_menu);
    edanim_localsound_menu->x = parent->x + 10;
    edanim_localsound_menu->y = parent->y + 40;
}

void edanimcbCancelSoundMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_sound_menu);
    edanim_sound_menu = NULL;
}

void edanimcbSoundMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    if (edanim_nearest_param_id == -1) {
        return;
    }
    edanim_sound_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edanimcbCancelSoundMenu, "Attached Sounds");
    if (!edanim_sound_menu) {
        return;
    }
    eduiMenuAddItem(edanim_sound_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbSoundTypeMenu, "Sound Type..."));
    if (edanim_nearest_sound != -1) {
        eduiMenuAddItem(edanim_sound_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbLocalSoundMenu, "Highlighted Snd Settings..."));
    }
    eduiMenuAttach(parent, edanim_sound_menu);
    edanim_sound_menu->x = parent->x + 10;
    edanim_sound_menu->y = parent->y + 40;
}

void edanimcbCancelOptMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    edanim_active_menu = NULL;
}

void edanimcbFileSave(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    char name[256];
    char directory[256];
    char extension[256];
    char path[256];
    if (edbits_level_save_directory[0] == 0) {
        sprintf(directory, ".");
    } else {
        strcpy(directory, edbits_level_save_directory);
    }
    if (edbits_level_save_name[0] == 0) {
        sprintf(name, "anims");
    } else {
        strcpy(name, edbits_level_save_name);
    }
    if (edbits_level_save_extension[0] == 0) {
        sprintf(extension, "anm");
    } else {
        strcpy(extension, edbits_level_save_extension);
    }
    sprintf(path, "%s\\%s.%s", directory, name, extension);
    if (edanimFileSave(path)) {
        eduiCreateMessageMenu(menu, "Saved OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "File Save Error", 0);
    }
}

static void edanimcbMCTBCardPresent(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadCheckCardPresent()) {
        eduiCreateMessageMenu(menu, "Present", 1);
    } else {
        eduiCreateMessageMenu(menu, "Not Present", 0);
    }
}

void edanimcbMCTBCardType(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadCheckCardType()) {
        eduiCreateMessageMenu(menu, "PS2 Card", 1);
    } else {
        eduiCreateMessageMenu(menu, "Not a PS2 Card", 0);
    }
}

void edanimcbMCTBCardCheckFormat(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadCheckCardFormatted()) {
        eduiCreateMessageMenu(menu, "Formatted", 1);
    } else {
        eduiCreateMessageMenu(menu, "Not Formatted", 0);
    }
}

void edanimcbMCTBCardFreeSpace(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    char message[32];
    sprintf(message, "Space = %05d", saveloadCheckCardFreeSpace(0));
    eduiCreateMessageMenu(menu, message, 1);
}

void edanimcbMCTBCardSlotsUsed(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    char message[32];
    sprintf(message, "Slots Used = %02d", saveloadCheckSlotsUsed());
    eduiCreateMessageMenu(menu, message, 1);
}

void edanimcbMCTBCardSaveSlot(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    char data[32];
    sprintf(data, "This is slot %d", item->uval);
    if (saveloadSaveSlot(item->uval, data, sizeof(data))) {
        eduiCreateMessageMenu(menu, "Saved OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "Save Error", 0);
    }
}

void edanimcbMCTBCardLoadSlot(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    char data[32];
    if (saveloadLoadSlot(item->uval, data, sizeof(data))) {
        eduiCreateMessageMenu(menu, data, 1);
    } else {
        eduiCreateMessageMenu(menu, "Load Error", 0);
    }
}

void edanimcbMCTBCardDeleteSlot(EDUIMENU *menu, EDUIITEM *item, unsigned int unused2) {
    if (saveloadDeleteSlot(item->uval)) {
        eduiCreateMessageMenu(menu, "Delete OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "Delete Error", 0);
    }
}

void edanimcbMCTBCardUnFormat(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadUnFormatCard()) {
        eduiCreateMessageMenu(menu, "Unformat OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "Unformat Fail", 0);
    }
}

void edanimcbMCTBCardFormat(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadFormatCard()) {
        eduiCreateMessageMenu(menu, "Format OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "Format Fail", 0);
    }
}

static void edanimcbMCTBCardWriteKeyCard(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadWriteKeyCode("Travellers Tales", edanim_keycode) != 0) {
        eduiCreateMessageMenu(menu, "KeyCard Write OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "KeyCard Write Fail", 0);
    }
}

static void edanimcbMCTBCardCheckKeyCard(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    if (saveloadCheckKeyCode("Travellers Tales", edanim_keycode) != 0) {
        eduiCreateMessageMenu(menu, "KeyCard Check OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "KeyCard Check Fail", 0);
    }
}

static void edanimcbCancelMCTBMenu(EDUIMENU *unused0, EDUIMENU *unused1) {
    eduiMenuDestroy(edanim_mctb_menu);
    edanim_mctb_menu = NULL;
}

void edanimcbMCTBMenu(EDUIMENU *parent, EDUIITEM *unused1, unsigned int unused2) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanim_mctb_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edanimcbCancelMCTBMenu, "Memory Card Test Menu");
    if (!edanim_mctb_menu) {
        return;
    }
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardPresent, "Card Present Test"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardType, "Card Type Test"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardCheckFormat, "Card Format Test"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardFreeSpace, "Card Free Space"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardSlotsUsed, "Card Slots Used"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(0, colours, 0, 0, edanimcbMCTBCardSaveSlot, "Card Save Slot 0"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(0, colours, 0, 0, edanimcbMCTBCardLoadSlot, "Card Load Slot 0"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(0, colours, 0, 0, edanimcbMCTBCardDeleteSlot, "Card Delete Slot 0"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardSaveSlot, "Card Save Slot 1"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardLoadSlot, "Card Load Slot 1"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardDeleteSlot, "Card Delete Slot 1"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardFormat, "Format Card"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardUnFormat, "Unformat Card"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardWriteKeyCard, "Write KeyCard"));
    eduiMenuAddItem(edanim_mctb_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBCardCheckKeyCard, "Check KeyCard"));
    eduiMenuAttach(parent, edanim_mctb_menu);
    edanim_mctb_menu->x = parent->x + 10;
    edanim_mctb_menu->y = parent->y + 40;
}

void edanimClose(void) {
    eduiMenuDestroy(edanim_options_menu);
}

void edanimEnter() {
    edanim_nearest = -1;
    edanim_nearest_param_id = -1;
    edanim_nearest_particle = -1;
    edanim_particle_mode = 0;
    edanim_particle_type = -1;
    edanim_sound_type = -1;
}

int edanimProc(float delta_time, NUPAD *pad) {
    if (edanim_active_menu) {
        eduiMenuProcess(edanim_active_menu, delta_time, pad);
        return 0;
    }
    edanimDoInput(pad);
    if (edanim_particle_mode) {
        edanimDetermineNearestParticle(1.0f);
    } else if (edanim_sound_mode) {
        edanimDetermineNearestSound(1.0f);
    } else {
        edanimDetermineNearestAnim(1.0f);
    }
    if (pad->paddata_db & 0x800) {
        edanim_particle_mode = 0;
        return 1;
    }
    return 0;
}

void edanimRenderParticleEmitters(int parameter_index) {
    NUHSPECIAL special;
    NUVEC *base_position;
    int particle;
    int colour;
    NuGScnGetSpecial(&special, edbits_base_scene, AnimParams[parameter_index].instance_id);
    base_position = NuSpecialGetPos(&special);
    for (particle = 0; particle < AnimParams[parameter_index].effect_count; ++particle) {
        if (AnimParams[parameter_index].effect_ids[particle] == -1) {
            continue;
        }
        if (edanim_particle_mode && edanim_nearest_particle == particle) {
            debinftype *definition = debtab[AnimParams[parameter_index].effect_ids[particle]];
            if (definition->gensort == 0) {
                edbitsDrawCube(base_position->x + AnimParams[parameter_index].effect_positions[particle][0],
                               base_position->y + AnimParams[parameter_index].effect_positions[particle][1],
                               base_position->z + AnimParams[parameter_index].effect_positions[particle][2], definition->variable_start.x,
                               definition->variable_start.y, definition->variable_start.z, edanim_emitrotz, edanim_emitroty, 0, 0, 0,
                               0xff008000, edanim_mtl);
            }
            colour = 0xff00ff00;
        } else {
            colour = 0xffffffff;
        }
        edbitsDrawDiagonalCross(base_position->x + AnimParams[parameter_index].effect_positions[particle][0],
                                base_position->y + AnimParams[parameter_index].effect_positions[particle][1],
                                base_position->z + AnimParams[parameter_index].effect_positions[particle][2], 0.25f, colour, edanim_mtl);
    }
}

void edanimRenderSoundEmitters(int parameter_index) {
    NUHSPECIAL special;
    NUVEC *base_position;
    int sound;
    int colour;
    NuGScnGetSpecial(&special, edbits_base_scene, AnimParams[parameter_index].instance_id);
    base_position = NuSpecialGetPos(&special);
    for (sound = 0; sound < AnimParams[parameter_index].sound_count; ++sound) {
        if (AnimParams[parameter_index].sound_flags[sound] == -1) {
            continue;
        }
        colour = edanim_sound_mode && edanim_nearest_sound == sound ? 0xffff0000 : 0xffffffff;
        edbitsDrawDiagonalCross(base_position->x + AnimParams[parameter_index].sound_positions[sound].x,
                                base_position->y + AnimParams[parameter_index].sound_positions[sound].y,
                                base_position->z + AnimParams[parameter_index].sound_positions[sound].z, 0.25f, colour, edanim_mtl);
    }
}

void edanimRender(void) {
    if (g_unk00684cfc != 0) {
        return;
    }
    edcamSet();
    edanimDrawCursor();

    if (edanim_nearest != -1) {
        NUHSPECIAL special;
        struct nuvec_s *position;
        int colour;
        if (edanim_particle_mode) {
            colour = 0xff00ff00;
        } else if (edanim_sound_mode) {
            colour = 0xffff0000;
        } else {
            colour = edanim_nearest_param_id != -1 ? 0xffffffff : 0xff808080;
        }

        NuGScnGetSpecial(&special, edbits_base_scene, edanim_nearest);
        position = NuSpecialGetPos(&special);
        edbitsDrawCube(position->x, position->y, position->z, 0.5f, 0.5f, 0.5f, 0, 0, 0, 0, 0, colour, edanim_mtl);

        if (edanim_particle_mode) {
            edanimRenderParticleEmitters(edanim_nearest_param_id);
        }
        if (edanim_sound_mode) {
            edanimRenderSoundEmitters(edanim_nearest_param_id);
        }
    }

    if (edanim_active_menu) {
        eduiMenuRender(edanim_active_menu);
    }
}

void edanimUpdateObjects(float elapsed) {
    NUMTX matrix;
    NUVEC position;
    NUINSTANIM *animation;
    NUHSPECIAL special;
    float seconds;
    int index;
    int particle_index;
    int sound_index;
    int play;
    if (NuVideoGetMode() == 3) {
        seconds = elapsed / 50.0f;
    } else {
        seconds = elapsed / 60.0f;
    }
    for (index = 0; index < 64; ++index) {
        if (AnimParams[index].instance_id == -1 || edanim_page_on[AnimParams[index].page] == 0) {
            continue;
        }
        animation = NULL;
        if (edanim_page_scene[AnimParams[index].page] != NULL) {
            NuGScnGetSpecial(&special, edanim_page_scene[AnimParams[index].page], AnimParams[index].instance_id);
            animation = (NUINSTANIM *)NuSpecialGetInstAnim(&special);
            NuSpecialGetInstanceix(&special);
        }
        if (animation != NULL) {
            switch (AnimParams[index].control_mode) {
                case 1:
                    animation->playing = 0;
                    if (AnimParams[index].control_switch != -1 && object_switches[AnimParams[index].control_switch] != 0) {
                        animation->playing = 1;
                    }
                    break;
                case 2:
                    animation->repeating = 0;
                    if (AnimParams[index].control_switch != -1 && object_switches[AnimParams[index].control_switch] != 0 &&
                        animation->playing == 0) {
                        animation->ltime = 1.0f;
                        animation->playing = 1;
                        animation->backwards = 0;
                        animation->waiting = 0;
                    }
                    break;
                case 3:
                    animation->repeating = 1;
                    if (AnimParams[index].control_switch != -1 && object_switches[AnimParams[index].control_switch] != 0) {
                        animation->playing = 1;
                    }
                    break;
                case 4:
                    if (edanimPlayerAnimDistance(index) < AnimParams[index].control_distance) {
                        animation->playing = 1;
                    } else {
                        animation->playing = 0;
                    }
                    break;
                case 5:
                    animation->repeating = 0;
                    if (edanimPlayerAnimDistance(index) < AnimParams[index].control_distance && animation->playing == 0) {
                        animation->ltime = 1.0f;
                        animation->playing = 1;
                        animation->backwards = 0;
                        animation->waiting = 0;
                    }
                    break;
                case 6:
                    animation->repeating = 1;
                    if (edanimPlayerAnimDistance(index) < AnimParams[index].control_distance) {
                        animation->playing = 1;
                    }
                    break;
                case 10:
                    animation->ltime = 1.0f;
                    animation->playing = 0;
                    break;
                case 11:
                    animation->playing = 1;
                    break;
                case 12:
                    animation->playing = 1;
                    animation->repeating = 1;
                    break;
            }
            if (index == edanim_nearest_param_id && (edanim_particle_mode != 0 || edanim_sound_mode != 0)) {
                animation->ltime = 1.0f;
            }
        }
        if (NuSpecialGetVisibilityFn(&special) != 0) {
            for (particle_index = 0; particle_index < AnimParams[index].effect_count; ++particle_index) {
                if (AnimParams[index].effect_ids[particle_index] != -1 && debtab[AnimParams[index].effect_ids[particle_index]] != NULL) {
                    if (AnimParams[index].effect_flags[particle_index] == 0 || (animation != NULL && animation->playing != 0)) {
                        NUMTX orientation;
                        NuMtxInvRSS(&matrix, NuSpecialGetMtx(&special));
                        NuMtxMul(&matrix, &matrix, NuSpecialGetDrawMtx(&special));
                        position = *(NUVEC *)AnimParams[index].effect_positions[particle_index];
                        NuVecMtxTransform(&position, &position, &matrix);
                        orientation = numtx_identity;
                        NuMtxRotateZ(&orientation, AnimParams[index].effect_angles[particle_index]);
                        NuMtxRotateY(&orientation, AnimParams[index].effect_angle_ranges[particle_index]);
                        NuMtxMul(&matrix, &orientation, &matrix);
                        AddVariableShotDebrisEffectTimed3(AnimParams[index].effect_ids[particle_index], &position, &nuvec_zero,
                                                          AnimParams[index].effect_intervals[particle_index], seconds, &matrix,
                                                          &numtx_identity);
                    }
                } else if (AnimParams[index].effect_names[particle_index][0] != 0) {
                    AnimParams[index].effect_ids[particle_index] = LookupDebrisEffect(AnimParams[index].effect_names[particle_index]);
                    if (AnimParams[index].effect_ids[particle_index] == -1) {
                        edanimParticleDestroy(index, particle_index);
                        --particle_index;
                    }
                }
            }
            for (sound_index = 0; sound_index < AnimParams[index].sound_count; ++sound_index) {
                if (AnimParams[index].sound_ids[sound_index] != -1) {
                    play = -1;
                    if (AnimParams[index].sound_flags[sound_index] == 1) {
                        if ((int)(EdAnimLocalFrameCount + elapsed) / (int)AnimParams[index].sound_values[sound_index] >
                            EdAnimLocalFrameCount / (int)AnimParams[index].sound_values[sound_index]) {
                            play = AnimParams[index].sound_ids[sound_index];
                        }
                    } else if (animation != NULL) {
                        if (animation->ltime >= AnimParams[index].sound_values[sound_index] &&
                            AnimParams[index].sound_values[sound_index] > AnimParams[index].previous_time) {
                            play = AnimParams[index].sound_ids[sound_index];
                        }
                        if (animation->oscillate != 0 && animation->ltime <= AnimParams[index].sound_values[sound_index] &&
                            AnimParams[index].sound_values[sound_index] < abs((int)AnimParams[index].previous_time)) {
                            play = AnimParams[index].sound_ids[sound_index];
                        }
                    }
                    if (play != -1) {
                        NUMTX sound_matrix;
                        NUVEC sound_position;
                        NuMtxInvRSS(&sound_matrix, NuSpecialGetMtx(&special));
                        NuMtxMul(&sound_matrix, &sound_matrix, NuSpecialGetDrawMtx(&special));
                        sound_position = AnimParams[index].sound_positions[particle_index];
                        NuVecMtxTransform(&sound_position, &sound_position, &sound_matrix);
                        edbitsSoundPlay(&sound_position, play);
                    }
                } else if (AnimParams[index].sound_names[sound_index][0] != 0) {
                    AnimParams[index].sound_ids[sound_index] = edbitsLookupSoundFX(AnimParams[index].sound_names[sound_index]);
                    if (AnimParams[index].sound_ids[sound_index] == -1) {
                        edanimSoundDestroy(index, sound_index);
                        --sound_index;
                    }
                }
            }
        }
        if (animation != NULL) {
            if (animation->oscillate != 0) {
                AnimParams[index].previous_time = -animation->ltime;
            } else {
                AnimParams[index].previous_time = animation->ltime;
            }
        }
    }
    EdAnimLocalFrameCount += (int)elapsed;
}

int edanimLoadPage(char *path, NUGSCN *scene) {
    int page;
    int version;
    int count;
    int slot;
    int index;
    int item;
    int extra;
    int interval;
    int max_version = 6;
    char name[20];
    char discarded_name[16];
    NUVEC discarded_position;
    NUHSPECIAL special;
    page = -1;
    for (index = 0; index < 8; ++index) {
        if (!edanim_page_used[index]) {
            page = index;
            break;
        }
    }
    if (page == -1) {
        return -1;
    }
    EdFileSetMedia(1);
    if (EdFileOpen(path, 0)) {
        EdFileSetReadWrongEndianess(1);
        version = EdFileReadInt();
        if (version > max_version) {
            EdFileSetReadWrongEndianess(0);
            EdFileClose();
            return -1;
        }
        count = EdFileReadInt();
        if (count + edanim_params_used > 64) {
            count = 64 - edanim_params_used;
        }
        slot = 0;
        for (index = 0; index < count; ++index) {
            while (AnimParams[slot].instance_id != -1 && slot < 64) {
                ++slot;
            }
            if (slot < 64) {
                EdFileRead(name, 20);
                AnimParams[slot].instance_id = edbitsLookupInstance(name, scene);
                AnimParams[slot].effect_count = EdFileReadInt();
                if (version >= 2) {
                    AnimParams[slot].sound_count = EdFileReadInt();
                } else {
                    AnimParams[slot].sound_count = 0;
                }
                AnimParams[slot].control_mode = EdFileReadInt();
                AnimParams[slot].control_switch = EdFileReadInt();
                AnimParams[slot].control_distance = EdFileReadFloat();
                AnimParams[slot].switch_delay = EdFileReadFloat();
                extra = 0;
                if (AnimParams[slot].effect_count > 8) {
                    extra = 8 - AnimParams[slot].effect_count;
                    AnimParams[slot].effect_count = 8;
                }
                for (item = 0; item < AnimParams[slot].effect_count; ++item) {
                    EdFileRead(AnimParams[slot].effect_names[item], 16);
                    AnimParams[slot].effect_ids[item] = -1;
                    if (version < 5) {
                        interval = EdFileReadInt();
                        if (interval > 0) {
                            AnimParams[slot].effect_intervals[item] = interval * 60;
                        } else if (interval < 0) {
                            AnimParams[slot].effect_intervals[item] = -60 / interval;
                        } else {
                            AnimParams[slot].effect_intervals[item] = 0;
                        }
                    } else if (version == 5) {
                        float seconds = EdFileReadFloat();
                        AnimParams[slot].effect_intervals[item] = (int)seconds;
                    } else {
                        AnimParams[slot].effect_intervals[item] = EdFileReadInt();
                    }
                    AnimParams[slot].effect_flags[item] = EdFileReadInt();
                    AnimParams[slot].effect_positions[item][0] = EdFileReadFloat();
                    AnimParams[slot].effect_positions[item][1] = EdFileReadFloat();
                    AnimParams[slot].effect_positions[item][2] = EdFileReadFloat();
                    if (version >= 3) {
                        AnimParams[slot].effect_angles[item] = EdFileReadShort();
                        AnimParams[slot].effect_angle_ranges[item] = EdFileReadShort();
                    } else {
                        AnimParams[slot].effect_angles[item] = 0;
                        AnimParams[slot].effect_angle_ranges[item] = 0;
                    }
                }
                for (item = 0; item < extra; ++item) {
                    EdFileRead(discarded_name, 16);
                    EdFileReadInt();
                    EdFileReadInt();
                    EdFileRead(&discarded_position, sizeof(NUVEC));
                    if (version >= 3) {
                        EdFileReadShort();
                        EdFileReadShort();
                    }
                }
                AnimParams[slot].previous_time = 0.99f;
                if (version >= 2) {
                    extra = 0;
                    if (AnimParams[slot].sound_count > 8) {
                        extra = 8 - AnimParams[slot].sound_count;
                        AnimParams[slot].sound_count = 8;
                    }
                    for (item = 0; item < AnimParams[slot].sound_count; ++item) {
                        EdFileRead(AnimParams[slot].sound_names[item], 16);
                        AnimParams[slot].sound_ids[item] = -1;
                        AnimParams[slot].sound_flags[item] = EdFileReadInt();
                        AnimParams[slot].sound_values[item] = EdFileReadFloat();
                        AnimParams[slot].sound_positions[item].x = EdFileReadFloat();
                        AnimParams[slot].sound_positions[item].y = EdFileReadFloat();
                        AnimParams[slot].sound_positions[item].z = EdFileReadFloat();
                    }
                    for (item = 0; item < extra; ++item) {
                        EdFileRead(discarded_name, 16);
                        EdFileReadInt();
                        EdFileReadFloat();
                        EdFileRead(&discarded_position, sizeof(NUVEC));
                    }
                }
                NuGScnGetSpecial(&special, scene, AnimParams[slot].instance_id);
                AnimParams[slot].platform_id = FindPlatInst(NuSpecialGetInstanceix(&special));
                if (version >= 4) {
                    AnimParams[slot].bounce_impulse = EdFileReadFloat();
                    AnimParams[slot].bounce_spring = EdFileReadFloat();
                    AnimParams[slot].bounce_damping = EdFileReadFloat();
                } else {
                    AnimParams[slot].bounce_impulse = 0;
                    AnimParams[slot].bounce_spring = 0;
                    AnimParams[slot].bounce_damping = 0;
                }
                if (AnimParams[slot].platform_id != -1) {
                    PlatInstBounce(AnimParams[slot].platform_id, AnimParams[slot].bounce_impulse, AnimParams[slot].bounce_spring,
                                   AnimParams[slot].bounce_damping);
                }
                AnimParams[slot].page = (signed char)page;
                ++edanim_params_used;
            }
        }
        EdFileSetReadWrongEndianess(0);
        EdFileClose();
        edanim_page_used[page] = 1;
        edanim_page_scene[page] = scene;
        edbits_anim_page = page;
        edanim_next_param = count;
        edanim_particle_mode = 0;
        edanim_nearest = -1;
        edanim_nearest_param_id = -1;
        edanimDetermineNearestAnim(1.0f);
        return page;
    }
    return -1;
}

void edanimcbFileLoad(EDUIMENU *menu, EDUIITEM *unused1, unsigned int unused2) {
    char name[256];
    char directory[256];
    char extension[256];
    char path[256];
    int page;
    page = -1;
    if (edbits_level_save_directory[0] == 0) {
        sprintf(directory, ".");
    } else {
        strcpy(directory, edbits_level_save_directory);
    }
    if (edbits_level_save_name[0] == 0) {
        sprintf(name, "anims");
    } else {
        strcpy(name, edbits_level_save_name);
    }
    if (edbits_level_save_extension[0] == 0) {
        sprintf(extension, "anm");
    } else {
        strcpy(extension, edbits_level_save_extension);
    }
    sprintf(path, "%s\\%s.%s", directory, name, extension);
    edanimParamReset();
    if (NuFileExists(path)) {
        page = edanimLoadPage(path, edbits_base_scene);
    }
    edanimStartAllPages();
    if (page > -1) {
        eduiCreateMessageMenu(menu, "Loaded OK", 1);
    } else {
        eduiCreateMessageMenu(menu, "File Load Error", 0);
    }
}

void edanimInit(void) {
    unsigned int colours[4] = {0x80000000, 0x80ff0000, 0x80808080, 0x80404040};
    edanimParamReset();
    edanim_mtl_zoff = NuMtlCreate(1);
    edanim_mtl_zoff->diffuse.r = 0.5f;
    edanim_mtl_zoff->diffuse.g = 0.5f;
    edanim_mtl_zoff->diffuse.b = 0.5f;
    edanim_mtl_zoff->attrib.cull = 2;
    edanim_mtl_zoff->attrib.zmode = 0;
    edanim_mtl_zoff->alpha = 1.0f;
    edanim_mtl_zoff->attrib.alpha = 0;
    NuMtlUpdate(edanim_mtl_zoff);
    edanim_mtl = NuMtlCreate(1);
    edanim_mtl->diffuse.r = 0.5f;
    edanim_mtl->diffuse.g = 0.5f;
    edanim_mtl->diffuse.b = 0.5f;
    edanim_mtl->attrib.cull = 2;
    edanim_mtl->attrib.zmode = 3;
    edanim_mtl->alpha = 1.0f;
    edanim_mtl->attrib.alpha = 0;
    NuMtlUpdate(edanim_mtl);
    edanim_options_menu = eduiMenuCreate(70, 70, 220, 300, ed_fnt, edanimcbCancelOptMenu, "Options");
    if (!edanim_options_menu) {
        return;
    }
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbParticleMenu, "Attached Particles..."));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbSoundMenu, "Attached Sounds..."));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbBouncyMenu, "Bounciness..."));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbSwitchMenu, "Switch Properties..."));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbFileSave, "Save Params"));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbFileLoad, "Load Params"));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, FUN_005320a0, "Dump Cube Map"));
    eduiMenuAddItem(edanim_options_menu, eduiItemSelCreate(1, colours, 0, 0, edanimcbMCTBMenu, "Memory Card Test Bed..."));
}

EDREG edanimdesc = {NULL, NULL, "Anim Editor", edanimInit, edanimClose, edanimEnter, NULL,
                    NULL, NULL, NULL,          0x6d696e61, edanimProc,  edanimRender};
