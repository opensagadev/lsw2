// from saga-pc src/legoapi/cutscenes.cpp
#include "legogame/gamecam.h"
#include "legogame/game.h"
#include "legoapi/areas.h"
#include "legoapi/cutscenes.h"
#include "legoapi/gameobject.h"
#include "legoapi/doors.h"
#include "legoapi/levels.h"
#include "legoapi/surfaces.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"

#include "gameapi/gamelib/NewTerrain.h"
#include "legoapi/lighting.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "nu2api/gamelib/gcutscn.h"
#include "nu2api/nu3d/nuanimbuffer.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/bgproc.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <stdlib.h>

typedef struct configentry_s {
    char *name;
    void (*func)(int value, float fvalue);
    int type;
} CONFIGENTRY;

/* CONFIGENTRY.type: what follows the name */
#define CONFIG_NONE 0
#define CONFIG_INT 1
#define CONFIG_FLOAT 2
#define CONFIG_TEXT 4

#define MAX_LEVELS 0xb4

/* The names of the level's objects from LEVELOBJECT_REF_FIRST on are those of the reflections. */
#define LEVELOBJECT_REF_FIRST 0x38
#define LEVELOBJECT_REF_END 0x59

typedef struct AREASAVE_s {
    unsigned char unknown_00;
    unsigned char unknown_01;
    unsigned char unknown_02[10];
} AREASAVE;

#define AREA_HUB 0x1c

extern struct nusound_filename_info_s *g_unk03700444;

extern "C" {
    extern float FRAMETIME;
    extern float g_unk036f60b4;
    extern CHARACTERDATA CDataList[];
    extern GameObject_s *Player[8];
    extern int g_unk03735dc8;
    extern unsigned char g_unk03710b2e;
    extern int g_unk0066a3c4;
    extern int MissionMode;
    extern float Fade;
    extern unsigned char g_unk03735f0c;
    extern int g_unk03735c24;
    extern volatile instNUGCUTSCENE *cutscene_load_instance; // served by the background thread
    extern volatile int nuvideo_global_vbcnt;                // counted by the display thread; saga-pc declares it so
    extern AREASAVE g_unk03710c9c[];
    extern float g_unk0066b3b8;
    extern int g_unk0066b3c0;
    extern int g_unk0066b3c4;
    extern int grab_screen_image;
    extern int g_unk0066b3e0;
    extern int g_unk00661be0;
    extern int g_unk0066a37c;
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern int GameMode;
    void instNuGCutSceneServiceLoad(void);
    void CompleteLevel(WORLDINFO *world);

    /* The character that a hat is drawn on when it is no game object. */
    extern int g_unk00641028;
    extern PLAYERCHARACTERCONFIG *g_unk00661b98;
    extern CHARACTER_MODEL_LAYERS *g_unk00661b9c;
    extern int g_unk00661ba0;
    extern int g_unk00661ba4;
    extern float g_unk0064102c;
    extern unsigned char g_unk00643a0e;

    int GetDisguiseObj(void);
    void FUN_00421210(GAMEOBJECT *obj, int model, int locator, NUMTX *locators, int reflect, unsigned int layers);
    float BlobShadowFade(NUVEC *position, float fade_near, float fade_far, float alpha);
    float FindReflectionNoPlatforms(NUVEC *position);
    void DrawCharacterScene(WORLDINFO *world, int id, NUMTX *mtx, NUMTX *reflection);
    void PCStoreModelLocatorCoordinates(CHARACTER_MODEL_LAYERS *model, NUMTX *world_matrix, NUMTX *joint_matrices, NUVEC *positions,
                                        NUMTX *matrices);
    void APITransparentCharDraw(NUHGOBJ *hierarchy, NUMTX *world, int render_count, i16 *indices, NUMTX *joints,
                                DEFORMERWEIGHTSARRAY **weights, int render_flags);
    void NuRndrAddShadow(NUVEC *position, float radius, int alpha, int x_rotation, int y_rotation, int z_rotation);
    int ShadowInfo(void);
    void NuRndrStartReflectionRender(int);
    void NuRndrEndReflectionRender(void);
    void PauseGameAudio(int pause);
    int ExtractConfigString(char *text, char *dest, int max, int, int, int);
    int ExtractMultipleInts(char *text, int *values, int count);
    int ExtractMultipleFloats(char *text, float *values, int count);
    int IntFromString(char *text, int *value);
    int FloatFromString(char *text, float *value);
    int GetMusicIndex(char *name, struct nusound_filename_info_s *music, int count);
    void DebrisSetRenderGroup(int group);
    void ResetPanelPositions(void);
    void ResetGameFog(void);
    void SetLevelLights(float scale);
    void GameCameraMakeMiniCut(void *spline, float blend_in, float duration, float blend_out, float scale, int, int);
    void Draw3DObjectMtx(int object, NUMTX *mtx);
    void CheckOverflow(WORLDINFO *world);
    void NuGCutSceneFixUpExtra(NUGCUTSCENE *cutscene, int);
    void NuSetCutSceneRigidPostRenderFn(NUCUTSCENERIGIDPOSTRENDER *fn);
}

static unsigned char CutBlobShadowAlpha;
static int CutInstEndCount;
static int CutInstEndStop;
static int g_unk00662030;
static float CutReflectRange2;
static float CutReflectRange;
static CUTINFO *NewCutInfo[8];
static int cutaudiopaused;
static instNUGCUTSCENE *CutInstEnd[4];
static CUTINFO *CS_CutInfo;
static float CutBlobShadowFadeNear;
static int CutFrame;
static WORLDINFO *CS_worldinfo;
static float CutBlobShadowFadeFar;
static int ACTIVECUTCOUNT;
float CutBorderScale;
int cut_waiting_for_new_level;
static int NewCutInfoCount;
static int stream_cut_issued;
CUTSCENEPLAYERCLIP *CutScenePlayer;
int RenderHubFromCutscenePlayer;

static __inline float CutAbsFloat(float value) {
    unsigned int bits = *(unsigned int *)&value & 0x7fffffff;
    return *(float *)&bits;
}

static void LocatorFunction_Blaster(instNUGCUTSCENE *icutscene, NUGCUTLOCATORSYS *locatorsys, instNUGCUTLOCATOR *ilocator,
                                    NUGCUTLOCATOR *locator, float current_frame, NUMTX *wm, int paused);

int g_unk00643688 = 1;

NUGCUTLOCFNDATA g_unk0064368c[] = {
    {"blaster", NULL, NULL, NULL, LocatorFunction_Blaster},
    {NULL, NULL, NULL, NULL, NULL},
};

extern "C" instNUGCUTSCENE *FindCutSceneInst(WORLDINFO *world, char *name) {
    int i;

    for (i = 0; i < world->cutscene_count; i++) {
        if (NuStrICmp(world->cutscenes[i].name, name) == 0) {
            return world->cutscenes[i].instance;
        }
    }
    return NULL;
}

static void LocatorFunction_Blaster(instNUGCUTSCENE *icutscene, NUGCUTLOCATORSYS *locatorsys, instNUGCUTLOCATOR *ilocator,
                                    NUGCUTLOCATOR *locator, float current_frame, NUMTX *wm, int paused) {
    NUMTX mtx;
    NUANIMTIME atime;

    NuAnimData2CalcTime(locator->anim, current_frame, &atime);
    if (NuGCutLocatorIsVisble(locator, current_frame, &atime, NULL)) {
        NuGCutLocatorCalcMtx(locator, current_frame, &mtx, &atime);
        if (locator->flags & LOCATOR_GOT_PIVOT) {
            NuMtxPreTranslate(&mtx, &locator->pivot);
        }
        if (wm) {
            NuMtxMul(&mtx, &mtx, wm);
        }
        Draw3DObjectMtx(0x17, &mtx);
        Draw3DObjectMtx(0x18, &mtx);
    }
}

static void *FindCutChar(WORLDINFO *world, char *name, int is_character, int *id) {
    int i;

    if (id) {
        *id = -1;
    }
    if (is_character) {
        for (i = 0; i < apicharsys->loaded_model_count; i++) {
            if (NuStrICmp(name, CDataList[apicharsys->models[i].model_id].name) == 0) {
                if (id) {
                    *id = apicharsys->models[i].model_id;
                }
                return &apicharsys->models[i];
            }
        }
    } else {
        for (i = 0; i < 8; i++) {
            if (Player[i] && (Player[i]->flags_1fc & 1) && NuStrICmp(Player[i]->character_data->name, name) == 0) {
                return Player[i];
            }
        }
    }
    return NULL;
}

static void CUT_FindCharacter(NUGCUTSCENE *cutscene, NUGCUTCHAR *cutchar) {
    NUGCUTLOCATORSYS *locatorsys = cutscene->locators;
    int id;

    cutchar->flags |= 2;
    cutchar->character = FindCutChar(CS_worldinfo, cutchar->name, cutchar->flags & 2, &id);
    if (cutchar->character && id != -1) {
        CS_worldinfo->cutscene_characters[id / 32] |= 1 << (id & 31);
    }
    if (cutchar->nlocators && (int)cutchar->locators < 0xff) {
        cutchar->first_locator = (int)cutchar->locators;
        cutchar->locators = &locatorsys->locators[(int)cutchar->locators];
    } else {
        cutchar->first_locator = 0xff;
    }
}

static void CUT_FindCharacters(NUGCUTSCENE *cutscene) {
    NUGCUTCHARSYS *chars = cutscene->chars;
    int i;

    for (i = 0; i < chars->nchars; i++) {
        CUT_FindCharacter(cutscene, &chars->chars[i]);
    }
}

static void CUT_ResetCharacters(instNUGCUTSCENE *icutscene) {
    NUGCUTCHARSYS *chars = icutscene->cutscene->chars;
    instNUGCUTCHARSYS *ichars = icutscene->ichars;
    instNUGCUTCHAR *ichar;
    int i;

    for (i = 0; i < chars->nchars; i++) {
        ichar = &ichars->ichars[i];
        ichar->blend = 0.0f;
        ichar->flags = 0;
        ichar->prev_animix = 0xff;
    }
}

/* Draws a character of a cut scene: blends its animations, its shadow, its reflection and what hangs on its locators. */
void CUT_DrawCharacter(instNUGCUTSCENE *icutscene, NUGCUTSCENE *cutscene, instNUGCUTCHAR *icutchar, NUGCUTCHAR *cutchar,
                       float current_frame, int paused) {
    NUMTX *scene_mtx;
    NUMTX reflection;
    int index;
    NUANIMDATA2 *joint_anim_b;
    NUANIMDATA2 *face_anim_b;
    i16 layers[32];
    NUMTX joints[256];
    NUMTX locator_matrices[16];
    NUVEC locator_positions[16];
    NUMTX shadow_mtx;
    NUMTX mtx;
    NUVEC shadow_position;
    GameObject_s *obj = NULL;
    CUTINFO *cut;
    float reflection_height = 2000000.0f;
    int layer_mask = -1;
    DEFORMERWEIGHTSARRAY **weights;
    float ground_height;
    float radius;
    float alpha;
    float strength;
    float rate;
    float blend_frames;
    float start_frame;
    int is_visible;
    unsigned int animation;
    CHARACTER_MODEL_LAYERS *model;
    CHARACTERDATA *character;
    PLAYERCHARACTERCONFIG *config;
    NUHGOBJ *hierarchy;
    NUANIMDATA2 *joint_anim;
    NUANIMDATA2 *face_anim;

    int id;
    int layer_count;
    int platform = -1;
    int surface = -1;
    int shadow_done;
    int i;

    cut = NULL;
    for (i = 0; i < WORLD->cutscene_count && cut == NULL; i++) {
        if (WORLD->cutscenes[i].instance == icutscene) {
            cut = &WORLD->cutscenes[i];
        }
    }
    if (cutchar->flags & 2) {
        model = (CHARACTER_MODEL_LAYERS *)icutchar->character;
    } else {
        obj = (GameObject_s *)icutchar->character;
        model = obj->character_model;
    }
    hierarchy = model->hierarchy;
    if (hierarchy == NULL) {
        return;
    }
    id = model->model_id;
    character = &apicharsys->char_data[id];
    config = character->game_character;
    NuGCutCharAnimProcess(cutchar, current_frame, &mtx, &is_visible, &animation, &rate, &blend_frames, &start_frame, &layer_mask);
    if (paused) {
        rate = 0.0f;
    }
    if (layer_mask == -1) {
        layer_mask = config->layer_mask_special;
    }
    if (icutscene->has_mtx) {
        NuMtxMul(&mtx, &mtx, &icutscene->mtx);
    }
    if (obj != NULL) {
        obj->transform = mtx;
        obj->position = *(NUVEC *)&mtx._30;
    }
    if (!is_visible) {
        return;
    }
    layer_count = PCBuildModelLayerList(model, layers, layer_mask);
    if (layer_count < 1) {
        return;
    }
    if (animation != icutchar->prev_animix) {
        if (blend_frames > 0.0f && icutchar->prev_animix != 0xff) {
            if (icutchar->flags & 1) {
                icutchar->current_animix = icutchar->blendto_animix;
                icutchar->frame1 = icutchar->frame2;
            } else if (icutchar->prev_animix > 0) {
                icutchar->current_animix = icutchar->prev_animix;
            } else {
                icutchar->current_animix = animation;
                icutchar->frame1 = current_frame;
            }
            icutchar->blendto_animix = animation;
            if (start_frame > 1.0f) {
                icutchar->frame2 = start_frame;
            } else {
                icutchar->frame2 = 1.0f;
            }
            if ((unsigned char)animation != icutchar->current_animix) {
                icutchar->blend = 0.0f;
                icutchar->flags |= 1;
            }
        } else {
            icutchar->current_animix = animation;
            if (start_frame > 1.0f) {
                icutchar->frame1 = start_frame;
            } else {
                icutchar->frame1 = 1.0f;
            }
        }
        icutchar->prev_animix = animation;
    }
    if (icutchar->flags & 1) {
        if (blend_frames <= 0.0f) {
            icutchar->blend = 1.0f;
        } else {
            icutchar->blend += (FRAMETIME * 60.0f) * (1.0f / blend_frames);
        }
        if (icutchar->blend >= 1.0f) {
            icutchar->blend = 0.0f;
            icutchar->current_animix = icutchar->blendto_animix;
            icutchar->frame1 = icutchar->frame2;
            icutchar->flags ^= 1;
        }
    }
    if (icutchar->current_animix == 0) {
        icutchar->frame1 = current_frame;
        joint_anim = cutchar->joint_anim;
        face_anim = cutchar->face_anim;
    } else {
        joint_anim = (NUANIMDATA2 *)model->model_data_b[icutchar->current_animix - 1];
        face_anim = model->model_data_c[icutchar->current_animix - 1];
    }
    if (icutchar->flags & 1) {
        float frames;
        if (icutchar->blendto_animix == 0) {
            icutchar->frame2 = current_frame;
            joint_anim_b = cutchar->joint_anim;
            face_anim_b = cutchar->face_anim;
        } else {
            joint_anim_b = (NUANIMDATA2 *)model->model_data_b[icutchar->blendto_animix - 1];
            face_anim_b = model->model_data_c[icutchar->blendto_animix - 1];
        }
        if (joint_anim != NULL) {
            if (joint_anim_b != NULL) {
                NuHGobjEvalAnimBlend2(hierarchy, joint_anim, icutchar->frame1, joint_anim_b, icutchar->frame2, icutchar->blend, 0, NULL,
                                      joints);
            } else {
                NuHGobjEvalAnim2(hierarchy, joint_anim, icutchar->frame1, 0, NULL, joints);
            }
        } else if (joint_anim_b != NULL) {
            NuHGobjEvalAnim2(hierarchy, joint_anim_b, icutchar->frame2, 0, NULL, joints);
        } else {
            NuHGobjEval(hierarchy, 0, NULL, joints);
        }
        if (face_anim != NULL && face_anim_b != NULL) {
            weights =
                NuHGobjEvalDwaBlend2(layer_count, layers, face_anim, icutchar->frame1, face_anim_b, icutchar->frame2, icutchar->blend);
        } else {
            weights = NULL;
        }
        if (joint_anim_b != NULL && icutchar->blendto_animix != 0xff && icutchar->blendto_animix > 0 &&
            (cut == NULL || cut != CutStopInfo || !CutSceneWaiting)) {
            frames = FRAMETIME * 60.0f;
            frames = icutchar->frame2 + frames * rate;
            icutchar->frame2 = frames;
            if (frames > joint_anim_b->_endframe) {
                if (model->animation_configs[icutchar->blendto_animix - 1]->flags & CHARANIM_CYCLE) {
                    icutchar->frame2 = icutchar->frame2 - joint_anim_b->_endframe + 1.0f;
                } else {
                    icutchar->frame2 = joint_anim_b->_endframe;
                }
            }
        }
    } else {
        if (joint_anim != NULL) {
            NuHGobjEvalAnim2(hierarchy, joint_anim, icutchar->frame1, 0, NULL, joints);
        } else {
            NuHGobjEval(hierarchy, 0, NULL, joints);
        }
        if (face_anim != NULL) {
            weights = NuHGobjEvalDwa2(layer_count, layers, face_anim, icutchar->frame1);
        } else {
            weights = NULL;
        }
    }
    PCStoreModelLocatorCoordinates(model, &mtx, joints, locator_positions, locator_matrices);
    if (joint_anim != NULL && icutchar->current_animix != 0xff && icutchar->current_animix > 0 &&
        (cut == NULL || cut != CutStopInfo || !CutSceneWaiting)) {
        float frames;
        frames = FRAMETIME * 60.0f;
        frames = icutchar->frame1 + frames * rate;
        icutchar->frame1 = frames;
        if (frames > joint_anim->_endframe) {
            if (model->animation_configs[icutchar->current_animix - 1]->flags & CHARANIM_CYCLE) {
                icutchar->frame1 = icutchar->frame1 - joint_anim->_endframe + 1.0f;
            } else {
                icutchar->frame1 = joint_anim->_endframe;
            }
        }
    }
    FindAndSetLights((NUVEC *)&mtx._30, 1.0f);
    if (!(cutchar->flags & 0x20) && (character->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW) && (cutchar->flags & 0x10)) {
        hierarchy->shadowoff = 0;
    } else {
        hierarchy->shadowoff = 1;
    }
    if (config->flags & 0x8000) {
        APITransparentCharDraw(hierarchy, &mtx, layer_count, layers, joints, weights, cutchar->flags & 8);
    }
    NuHGobjRndrMtxDwa(hierarchy, &mtx, layer_count, layers, joints, weights, cutchar->flags & 8);
    i = config->thingy_locator;
    if (i != -1 && model->points_of_interest[i] != NULL) {
        scene_mtx = &locator_matrices[i];
    } else {
        scene_mtx = &mtx;
    }
    DrawCharacterScene(WORLD, id, scene_mtx, NULL);
    surface = -1;
    platform = -1;
    ground_height = 2000000.0f;
    shadow_done = 0;
    if ((cutchar->flags & 0x10) && CutBlobShadowAlpha > 0 && !(character->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW) && id != 0xef) {
        int shadow_alpha;
        if (config->blob_shadow_alpha < 255) {
            shadow_alpha = config->blob_shadow_alpha;
        } else {
            shadow_alpha = CutBlobShadowAlpha;
        }
        if (shadow_alpha > 0) {
            u16 x_rotation;
            u16 z_rotation;
            if (config->shadow_locators != 0) {
                radius = config->shadow_radius < 99.0f ? config->shadow_radius : character->model_scale * character->collision_radius;
                if (radius > 0.0f) {
                    alpha = BlobShadowFade((NUVEC *)&mtx._30, CutBlobShadowFadeNear, CutBlobShadowFadeFar, 1.0f);
                    if (alpha > 0.0f) {
                        strength = alpha * shadow_alpha;
                        for (i = 0; i < 16; i++) {
                            if ((config->shadow_locators & (1 << i)) && model->points_of_interest[i] != NULL) {
                                shadow_position.x = locator_positions[i].x;
                                shadow_position.y = GameShadow(NULL, &locator_positions[i], 5.0f, -1);
                                shadow_position.z = locator_positions[i].z;
                                if (shadow_position.y != 2000000.0f && ShadNorm.y > 0.0f) {
                                    shadow_position.y += 0.005f;
                                    FindAnglesZX(&ShadNorm, &x_rotation, &z_rotation);
                                    NuRndrAddShadow(&shadow_position, radius, (int)(strength * ShadNorm.y), x_rotation, 0, z_rotation);
                                }
                            }
                        }
                    }
                }
            } else {
                radius =
                    config->shadow_radius < 99.0f ? config->shadow_radius : character->model_scale * character->collision_radius * 2.0f;
                if (radius > 0.0f) {
                    ground_height = GameShadow(NULL, (NUVEC *)&mtx._30, 5.0f, -1);
                    shadow_done = 1;
                    if (ground_height != 2000000.0f) {
                        platform = NewShadowOnPlatform();
                        surface = ShadowInfo();
                        if (ShadNorm.y > 0.0f) {
                            shadow_mtx._30 = mtx._30;
                            shadow_mtx._31 = ground_height + 0.005f;
                            shadow_mtx._32 = mtx._32;
                            alpha = BlobShadowFade((NUVEC *)&shadow_mtx._30, CutBlobShadowFadeNear, CutBlobShadowFadeFar, ShadNorm.y);
                            if (alpha > 0.0f) {
                                FindAnglesZX(&ShadNorm, &x_rotation, &z_rotation);
                                NuRndrAddShadow((NUVEC *)&shadow_mtx._30, radius, (int)(shadow_alpha * alpha * ShadNorm.y), x_rotation, 0,
                                                z_rotation);
                            }
                        }
                    }
                }
            }
        }
    }
    if ((cutchar->flags & 0x20) && !(config->flags & 0x8000) &&
        NuVecDistSqr((NUVEC *)&mtx._30, (NUVEC *)&g_unk03735dc8, NULL) < CutReflectRange2) {
        if (!shadow_done) {
            ground_height = GameShadow(NULL, (NUVEC *)&mtx._30, 5.0f, -1);
            if (ground_height != 2000000.0f) {
                platform = NewShadowOnPlatform();
                surface = ShadowInfo();
            }
        }
        if (surface < 0 || surface >= 32 || !(TerSurface[surface].flags & 2)) {
            ground_height = 2000000.0f;
        }
        if (ground_height == 2000000.0f && platform != -1) {
            ground_height = FindReflectionNoPlatforms((NUVEC *)&mtx._30);
        }
        if (ground_height != 2000000.0f) {
            reflection_height = ground_height;
            reflection = mtx;
            reflection._01 = -reflection._01;
            reflection._11 = -reflection._11;
            reflection._21 = -reflection._21;
            reflection._31 = ground_height - (reflection._31 - ground_height);
            NuRndrStartReflectionRender(0);
            NuHGobjRndrMtxDwa(hierarchy, &reflection, layer_count, layers, joints, weights, cutchar->flags & 8);
            DrawCharacterScene(WORLD, id, NULL, &reflection);
            NuRndrEndReflectionRender();
        }
    }
    if (g_unk00643a0e) {
        g_unk00641028 = id;
        g_unk00661b98 = config;
        g_unk00661b9c = model;
        g_unk00661ba0 = 0;
        g_unk00661ba4 = reflection_height != 2000000.0f ? 2 : 0;
        g_unk0064102c = reflection_height;
        FUN_00421210(NULL, GetDisguiseObj(), config->head_locator, locator_matrices, reflection_height != 2000000.0f, layer_mask);
    }
    if (cutchar->first_locator != 0xff) {
        instNUGCUTLOCATORSYS *ilocators;
        NUGCUTLOCATORSYS *locators;
        locators = cutscene->locators;
        ilocators = icutscene->ilocators;
        for (i = 0; i < cutchar->nlocators; i++) {
            NUMTX locator_parent;
            index = cutchar->first_locator + i;
            if (locators->locators[index].joint_ix == 0xff) {
                instNuGCutLocatorUpdate(icutscene, locators, &ilocators->ilocators[index], &locators->locators[index], current_frame, &mtx,
                                        paused);
            } else {
                NuMtxMulVU0(&locator_parent, &joints[locators->locators[index].joint_ix], &mtx);
                instNuGCutLocatorUpdate(icutscene, locators, &ilocators->ilocators[index], &locators->locators[index], current_frame,
                                        &locator_parent, paused);
            }
        }
    }
}

static void CUT_EvalCharacter(instNUGCUTSCENE *icutscene, NUGCUTSCENE *cutscene, instNUGCUTCHAR *icutchar, NUGCUTCHAR *cutchar,
                              float current_frame) {
    GameObject_s *obj = NULL;
    NUMTX mtx;
    int is_visible;

    if (!(cutchar->flags & 2)) {
        obj = (GameObject_s *)icutchar->character;
    }
    NuGCutCharAnimProcess(cutchar, current_frame, &mtx, &is_visible, NULL, NULL, NULL, NULL, NULL);
    if (icutscene->has_mtx) {
        NuMtxMul(&mtx, &mtx, &icutscene->mtx);
    }
    if (obj) {
        obj->transform = mtx;
        obj->position = *(NUVEC *)&mtx._30;
    }
}

static void CUT_CreateCharacterInstance(NUGCUTCHAR *cutchar, instNUGCUTCHAR *icutchar, VARIPTR *buff) {
    if (cutchar->flags & 2) {
        icutchar->character = cutchar->character;
    }
}

static void CUT_RigidPostRender(NUGCUTRIGID *rigid, instNUGCUTRIGID *irigid, NUMTX *mtx) {
    NUMTX reflection;
    float height;
    int surface;
    int i;
    NUHSPECIAL *special;
    char **name;

    if (rigid->flags & CUTRIGID_REFLECTION) {
        if (NuVecDistSqr((NUVEC *)&mtx->_30, (NUVEC *)&g_unk03735dc8, NULL) < CutReflectRange2) {
            height = GameShadow(NULL, (NUVEC *)&mtx->_30, 5.0f, -1);
            if (height != 2000000.0f) {
                surface = ShadowInfo();
                if (surface >= 0 && surface <= 32 && (TerSurface[surface].flags & TERSURFACE_REFLECTIVE)) {
                    reflection = *mtx;
                    reflection._01 = -reflection._01;
                    reflection._11 = -reflection._11;
                    reflection._21 = -reflection._21;
                    reflection._31 = height - (reflection._31 - height);
                    special = NULL;
                    for (name = &ObjectTable[LEVELOBJECT_REF_FIRST - 0x21].name, i = LEVELOBJECT_REF_FIRST;
                         special == NULL && i < LEVELOBJECT_REF_END;) {
                        if (WORLD->level_objects[i].active && NuStrICmp(NuSpecialGetName(&irigid->special), *name) == 0) {
                            special = &WORLD->level_objects[i].special;
                        } else {
                            i++;
                            name += sizeof(OBJECTTABLE) / sizeof(char *);
                        }
                    }
                    if (special == NULL) {
                        special = &irigid->special;
                    }
                    NuRndrStartReflectionRender(0);
                    NuSpecialDrawAt(special, &reflection);
                    NuRndrEndReflectionRender();
                }
            }
        }
    }
}

extern "C" void InitCutSceneSystem(void) {
    NuGCutSceneSysInit(g_unk0064368c);
    NuSetCutSceneCharacterRenderFn(CUT_DrawCharacter);
    NuSetCutSceneFindCharactersFn(CUT_FindCharacters);
    NuSetCutSceneCharacterCreateDataFn(CUT_CreateCharacterInstance);
    NuSetCutSceneResetCharactersFn(CUT_ResetCharacters);
    NuSetCutSceneCharacterEvalFn(CUT_EvalCharacter);
    NuSetCutSceneRigidPostRenderFn(CUT_RigidPostRender);
}

extern "C" void DestroyCutScenes(WORLDINFO *world) {
    int i;

    for (i = 0; i < MAX_LEVEL_CUTSCENES; i++) {
        if (world->cutscenes[i].instance) {
            instNuGCutSceneDestroy(world->cutscenes[i].instance);
            world->cutscenes[i].instance = NULL;
        }
    }
    for (i = 0; i < MAX_LEVEL_CUTSCENES; i++) {
        if (world->cutscenes[i].scene) {
            NuGCutSceneDestroy(world->cutscenes[i].scene);
            world->cutscenes[i].scene = NULL;
        }
    }
}

static void SetStopCutFlags(CUTINFO *cut) {
    CUTSTOPGAME = 1;
    CutStopInfo = cut;
    CUTDRAWWORLD = cut->flags & CUTINFO_DRAW_WORLD;
    CUTTRANSLATE = cut->flags & CUTINFO_TRANSLATE;
    CUTLOCKFOG = cut->flags & CUTINFO_LOCK_FOG;
    CUTNOFOG = cut->flags & CUTINFO_NO_FOG;
    DebrisSetRenderGroup(cut->debris_render_group);
}

static void ResetCutTexAnims(CUTINFO *cut) {
    int i;

    for (i = 0; i < CUT_TEXANIMS; i++) {
        if (cut->texture_animations[i].index != -1) {
            texanimbits &= ~(1 << cut->texture_animations[i].index);
        }
    }
}

static void UpdateCutTexAnims(CUTINFO *cut) {
    int i;

    for (i = 0; i < CUT_TEXANIMS; i++) {
        if (cut->texture_animations[i].index != -1 && !(texanimbits & (1 << cut->texture_animations[i].index)) &&
            cut->instance->cframe >= cut->texture_animations[i].frame) {
            texanimbits |= 1 << cut->texture_animations[i].index;
        }
    }
}

static int StartCutScene(CUTINFO *cut, int unused) {
    int i;

    if (cut == NULL || cut->instance == NULL) {
        return 0;
    }
    instNuGCutSceneReset(cut->instance);
    cut->instance->rate = cut->frames_per_second * FRAMETIME;
    instNuGCutSceneStart(cut->instance);
    if (cut->flags & CUTINFO_LOOPING) {
        cut->instance->looping = 1;
    } else {
        cut->instance->looping = 0;
    }
    if (cut->music_index != -1) {
        PlayCutMusic(cut->music_index, cut->linked_audio ? 0xd : 0xb, cut->instance);
        cut->instance->rate = 0.0f;
        if (cut->flags & CUTINFO_STOP_GAME) {
            CutSceneWaiting = 1;
            PauseGameAudio(0);
            cutaudiopaused = 1;
        } else {
            cutaudiopaused = 0;
        }
    } else {
        PauseGameAudio(0);
        SetLinkedCutSceneMusic(cut->instance, cut->linked_audio ? 0xd : 0xb);
        cut->instance->rate = cut->frames_per_second * FRAMETIME;
        if (cut->flags & CUTINFO_STOP_GAME) {
            CutSceneWaiting = 0;
            cutaudiopaused = 0;
        }
    }
    if (cut->flags & CUTINFO_STOP_GAME) {
        ResetPanelPositions();
        CutFrame = 0;
        for (i = 0; i < WORLD->cutscene_count; i++) {
            if (WORLD->cutscenes[i].instance->is_playing) {
                if (&WORLD->cutscenes[i] != cut && WORLD->cutscenes[i].instance && (WORLD->cutscenes[i].flags & CUTINFO_STOP_GAME)) {
                    WORLD->cutscenes[i].instance->rate = 0.0f;
                    instNuGCutSceneStop(WORLD->cutscenes[i].instance);
                } else {
                    WORLD->cutscenes[i].instance->rate = 0.0f;
                    instNuGCutScenePause(WORLD->cutscenes[i].instance, 1);
                }
            }
        }
        SetStopCutFlags(cut);
        ACTIVECUTCOUNT = 1;
        CutBorderScale = 1.0f;
        cut_waiting_for_new_level = 0;
        ResetGameFog();
        ResetCutTexAnims(cut);
    }
    return 1;
}

extern "C" void StartNewCutScenes(void) {
    int i;

    for (i = 0; i < NewCutInfoCount; i++) {
        StartCutScene(NewCutInfo[i], 0);
    }
    NewCutInfoCount = 0;
}

extern "C" CUTINFO *FindCutScene(WORLDINFO *world, char *name) {
    int i;

    if (name) {
        for (i = 0; i < world->cutscene_count; i++) {
            if (NuStrICmp(world->cutscenes[i].name, name) == 0) {
                return &world->cutscenes[i];
            }
        }
    }
    return NULL;
}

extern "C" void StopCutScenes(WORLDINFO *world) {
    int i;

    for (i = 0; i < world->cutscene_count; i++) {
        if (world->cutscenes[i].instance) {
            instNuGCutSceneStop(world->cutscenes[i].instance);
        }
    }
}

static void RefindCutCharacters(void) {
    CUTINFO *cut = WORLD->cutscenes;
    NUGCUTCHARSYS *chars;
    instNUGCUTCHARSYS *ichars;
    NUGCUTCHAR *cutchar;
    instNUGCUTCHAR *icutchar;
    int i;
    int j;

    for (i = 0; i < MAX_LEVEL_CUTSCENES; i++, cut++) {
        if (cut->instance) {
            chars = cut->scene->chars;
            ichars = cut->instance->ichars;
            if (chars && ichars) {
                for (j = 0; j < chars->nchars; j++) {
                    cutchar = &chars->chars[j];
                    icutchar = &ichars->ichars[j];
                    if (icutchar->character == (void *)1) {
                        if (icutchar->flags & 2) {
                            icutchar->character = NULL;
                        } else {
                            icutchar->character = FindCutChar(WORLD, cutchar->name, icutchar->flags & 2, NULL);
                        }
                        cutchar->character = icutchar->character;
                    }
                }
            }
        }
    }
}

extern "C" void ResetCutScenes(void) {
    CUTINFO *cut;
    CUTINFO *found;
    int i;

    RefindCutCharacters();
    CutStopInfo = NULL;
    CutSceneWaiting = 0;
    cutaudiopaused = 0;
    CutBorderScale = 0.0f;
    if (reset_restart && ((WORLD->current_level->flags & 0x20) || WORLD->level_progress == NULL || !(WORLD->level_progress->flags & 2))) {
        found = NULL;
        if (CutScenePlayer && WORLD->cutscene_count > 0) {
            found = &WORLD->cutscenes[CutScenePlayer->cutscene];
        }
        if (found == NULL) {
            for (i = 0; found == NULL && i < WORLD->cutscene_count;) {
                if (WORLD->cutscenes[i].flags & CUTINFO_LEVEL_INTRO) {
                    found = &WORLD->cutscenes[i];
                } else {
                    i++;
                }
            }
        }
        if (found) {
            StartCutScene(found, 0);
            if (!(WORLD->current_level->flags & LEVEL_STATUS)) {
                CutBorderScale = 1.0f;
            }
        }
    }
    NewCutInfoCount = 0;
    cut_waiting_for_new_level = 0;
}

extern "C" i32 CutSkippable(CUTINFO *cut) {
    if (Fade == -0.1f && cut && (CutStopInfo != cut || !CutSceneWaiting || !cutaudiopaused)) {
        if (GAMEDEMO) {
            return 0;
        }
    }
    return 0;
}

extern "C" void EndCutScenes(void) {
    int i;

    if (CutScenePlayer && new_level == LEVEL_MAP) {
        return;
    }
    if (CutInstEndCount > 0) {
        for (i = 0; i < CutInstEndCount; i++) {
            instNuGCutSceneEnd(CutInstEnd[i]);
            if (i == CutInstEndStop) {
                CUTSTOPGAME = 0;
                CutStopInfo = NULL;
                GameCam_Reset(GameCam);
            }
        }
        if (g_unk00662030 && WORLD->start_cam_spline) {
            GameCameraMakeMiniCut(WORLD->start_cam_spline, 0.0f, 2.0f, 0.0f, 1.0f, 0, 1);
        }
    }
}

extern "C" void UpdateCutBorders(void) {
    float target;

    if ((CUTSTOPGAME && !(WORLD->current_level->flags & LEVEL_STATUS)) || g_unk03735f0c == 4 || (g_unk03735f0c == 2 && g_unk03735c24)) {
        target = 1.0f;
    } else {
        target = 0.0f;
    }
    CutBorderScale = SeekLinearF(CutBorderScale, target, FRAMETIME * 2.0f);
}

extern "C" void DrawCutScenes(void) {
    if (ACTIVECUTCOUNT > 0) {
        SetLevelLights(1.0f);
        if (CutStopInfo) {
            CutBlobShadowAlpha = CutStopInfo->blob_shadow_alpha;
            CutBlobShadowFadeNear = CutStopInfo->blob_shadow_fade_near;
            CutBlobShadowFadeFar = CutStopInfo->blob_shadow_fade_far;
            CutReflectRange = CutStopInfo->reflection_range;
        } else {
            CutBlobShadowAlpha = WORLD->current_level->blob_shadow_alpha;
            CutBlobShadowFadeNear = WORLD->current_level->blob_shadow_fade_near;
            CutBlobShadowFadeFar = WORLD->current_level->blob_shadow_fade_far;
            CutReflectRange = WORLD->current_level->reflection_range;
        }
        CutReflectRange2 = CutReflectRange * CutReflectRange;
        NuGCutSceneSysRender(Paused);
        if (CUTDRAWWORLD && WORLD->current_gscn) {
            SetLevelLights(1.0f);
            NuGScnRndr3(WORLD->current_gscn);
        }
    }
}

extern "C" void DrawCutBorders(WORLDINFO *world) {
    float scale;
    int size;

    if (CutBorderScale > 0.0f && NuRndrBeginScene(1)) {
        if (world && world->level_idx == 0) {
            scale = 0.21276596f;
        } else {
            scale = 0.1f;
        }
        if (g_unk03710b2e) {
            scale = (scale * 4.0f - 0.5f) / 3.0f;
        }
        if (scale < 0.02f) {
            scale = 0.02f;
        }
        size = (int)((int)(scale * 3616.0f) * NU_SIN_LUT((int)(CutBorderScale * 16384.0f)));
        NuRndrRect2di(-16, -16, 0x2810, size, 0x80ffffff, g_unk037106f4);
        NuRndrRect2di(-16, 0xe30 - size, 0x2810, size, 0x80ffffff, g_unk037106f4);
        NuRndrEndScene();
    }
}

static void bgAckStreamCutScene(BGPROCINFO *info) {
    stream_cut_issued = 0;
}

static void bgLoadStreamCutScene(BGPROCINFO *info) {
    if (cutscene_load_instance) {
        /* The start of a timing whose print is compiled out. The read of the counter is in the original, the local's name is a guess. */
        int start = nuvideo_global_vbcnt;

        instNuGCutSceneServiceLoad();
    }
}

extern "C" void Cut_BGLoadManager(void) {
    if (cutscene_load_instance && !stream_cut_issued) {
        stream_cut_issued = 1;
        bgPostRequest(bgLoadStreamCutScene, bgAckStreamCutScene, NULL, 0);
    }
}

static void CSC_fpsec(int value, float fvalue) {
    CS_CutInfo->frames_per_second = fvalue;
}

static void CSC_lock_fog_on(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_LOCK_FOG;
}

static void CSC_lock_fog_off(int value, float fvalue) {
    if (CS_CutInfo->flags & CUTINFO_LOCK_FOG) {
        CS_CutInfo->flags ^= CUTINFO_LOCK_FOG;
    }
}

static void CSC_no_fog(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_NO_FOG;
}

static void CSC_translate(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_TRANSLATE;
}

static void CSC_world_draw_off(int value, float fvalue) {
    CS_CutInfo->flags &= ~CUTINFO_DRAW_WORLD;
}

static void CSC_in_game(int value, float fvalue) {
    CS_CutInfo->flags &= ~(CUTINFO_STOP_GAME | CUTINFO_DRAW_WORLD);
    CS_CutInfo->flags |= CUTINFO_IN_GAME;
}

static void CSC_blobshadow_alpha(int value, float fvalue) {
    if (value > 0xfe) {
        value = 0xfe;
    } else if (value < 0) {
        value = 0;
    }
    CS_CutInfo->blob_shadow_alpha = value;
}

static void CSC_blobshadow_fadenear(int value, float fvalue) {
    CS_CutInfo->blob_shadow_fade_near = value;
}

static void CSC_blobshadow_fadefar(int value, float fvalue) {
    CS_CutInfo->blob_shadow_fade_far = value;
}

static void CSC_reflect_range(int value, float fvalue) {
    CS_CutInfo->reflection_range = value;
}

static void CSC_render_group(int value, float fvalue) {
    CS_CutInfo->debris_render_group = value;
}

static void CSC_deb_page_level(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_DEB_PAGE_LEVEL;
}

static void CSC_deb_page_character(int value, float fvalue) {
    CS_CutInfo->flags = (CS_CutInfo->flags | CUTINFO_DEB_PAGE_LEVEL) ^ CUTINFO_DEB_PAGE_LEVEL;
}

static void CSC_snap_out(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_SNAP_OUT;
}

static void CSC_cam_only(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_CAM_ONLY;
}

static void CSC_wipe_out(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_WIPE_OUT;
}

static void CSC_new_mode(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_NEW_MODE;
}

static void CSC_replace_players(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_REPLACE_PLAYERS;
}

static void CSC_looping(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_LOOPING;
}

static void CSC_start_cam(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_START_CAM;
}

static void CSC_burnout_threshold(int value, float fvalue) {
    CS_CutInfo->burnout_threshold = CutAbsFloat(fvalue);
    CS_CutInfo->flags |= CUTINFO_BURNOUT;
}

static void CSC_burnout_intensity(int value, float fvalue) {
    CS_CutInfo->burnout_intensity = CutAbsFloat(fvalue);
    CS_CutInfo->flags |= CUTINFO_BURNOUT;
}

static void CSC_burnout_flare(int value, float fvalue) {
    CS_CutInfo->burnout_flare = CutAbsFloat(fvalue);
    CS_CutInfo->flags |= CUTINFO_BURNOUT;
}

static void CSC_go_through_door(int value, float fvalue) {
    char *text = (char *)value;
    char buffer[16];

    if (*text == '"') {
        if (ExtractConfigString(text + 1, buffer, 15, 0, 0, 0) > 0) {
            NuStrCpy(CS_CutInfo->door_name, buffer);
        }
    }
}

static void CSC_sfx(int value, float fvalue) {
    char *text = (char *)value;
    char buffer[48];

    if (*text == '"') {
        if (ExtractConfigString(text + 1, buffer, 47, 0, 0, 0) > 0) {
            CS_CutInfo->music_index = GetMusicIndex(buffer, g_unk03700444, -1);
        }
    }
}

static void CSC_goto_level(int value, float fvalue) {
    char *text = (char *)value;
    char buffer[48];

    if (*text == '"') {
        if (ExtractConfigString(text + 1, buffer, 47, 0, 0, 0) > 0) {
            int i;

            if (NuStrICmp("map", buffer) == 0) {
                CS_CutInfo->skip_level = LEVEL_MAP;
                return;
            }
            for (i = 0; CS_CutInfo->skip_level == -1 && i < MAX_LEVELS;) {
                if (NuStrICmp(LDataList[i].name, buffer) == 0) {
                    CS_CutInfo->skip_level = i;
                } else {
                    i++;
                }
            }
        }
    }
}

static void CSC_next_cut_scene(int value, float fvalue) {
    char *text = (char *)value;
    char buffer[32];

    if (*text == '"') {
        if (ExtractConfigString(text + 1, buffer, 31, 0, 0, 0) > 0) {
            NuStrCpy(CS_CutInfo->next_cutscene, buffer);
            CS_CutInfo->linked_audio = 1;
        }
    }
}

static void CSC_level_intro(int value, float fvalue) {
    CS_CutInfo->flags |= CUTINFO_LEVEL_INTRO;
}

static void CSC_nearclip(int value, float fvalue) {
    CS_CutInfo->camera_near_clip = CutAbsFloat(fvalue);
}

static void CSC_farclip(int value, float fvalue) {
    CS_CutInfo->camera_far_clip = abs(value);
}

static void CSC_hold_audio(int value, float fvalue) {
    CS_CutInfo->linked_audio = 1;
}

static CONFIGENTRY g_unk006436b8[] = {
    {"fpsec=", CSC_fpsec, CONFIG_FLOAT},
    {"lock_fog=on", CSC_lock_fog_on, CONFIG_NONE},
    {"lock_fog=off", CSC_lock_fog_off, CONFIG_NONE},
    {"no_fog", CSC_no_fog, CONFIG_NONE},
    {"translate", CSC_translate, CONFIG_FLOAT},
    {"world_draw_off", CSC_world_draw_off, CONFIG_NONE},
    {"in_game", CSC_in_game, CONFIG_NONE},
    {"blobshadow_alpha=", CSC_blobshadow_alpha, CONFIG_INT},
    {"blobshadow_fadenear=", CSC_blobshadow_fadenear, CONFIG_INT},
    {"blobshadow_fadefar=", CSC_blobshadow_fadefar, CONFIG_INT},
    {"reflect_range=", CSC_reflect_range, CONFIG_INT},
    {"render_group=", CSC_render_group, CONFIG_INT},
    {"deb_page=level", CSC_deb_page_level, CONFIG_NONE},
    {"deb_page=character", CSC_deb_page_character, CONFIG_NONE},
    {"snap_out", CSC_snap_out, CONFIG_NONE},
    {"wipe_out", CSC_wipe_out, CONFIG_NONE},
    {"new_mode", CSC_new_mode, CONFIG_NONE},
    {"cam_only", CSC_cam_only, CONFIG_NONE},
    {"replace_players", CSC_replace_players, CONFIG_NONE},
    {"burnout_threshold=", CSC_burnout_threshold, CONFIG_FLOAT},
    {"burnout_intensity=", CSC_burnout_intensity, CONFIG_FLOAT},
    {"burnout_flare=", CSC_burnout_flare, CONFIG_FLOAT},
    {"looping", CSC_looping, CONFIG_NONE},
    {"start_cam", CSC_start_cam, CONFIG_NONE},
    {"go_through_door=", CSC_go_through_door, CONFIG_TEXT},
    {"sfx=", CSC_sfx, CONFIG_TEXT},
    {"goto_level=", CSC_goto_level, CONFIG_TEXT},
    {"next_cut_scene=", CSC_next_cut_scene, CONFIG_TEXT},
    {"holdaudio", CSC_hold_audio, CONFIG_NONE},
    {"level_intro", CSC_level_intro, CONFIG_NONE},
    {"nearclip=", CSC_nearclip, CONFIG_FLOAT},
    {"farclip=", CSC_farclip, CONFIG_INT},
    {"nearclip_pc=", CSC_nearclip, CONFIG_FLOAT},
    {"farclip_pc=", CSC_farclip, CONFIG_INT},
    {NULL, NULL, CONFIG_NONE},
};
extern "C" {
    CUTSCENEPLAYERCLIP g_unk00643860[54] = {
        {0},         {4, 1},  {6, 2},   {10},     {16, 2},  {19},     {22, 1},  {25, 2},  {30},     {32, 1},  {34, 2},
        {39},        {44, 2}, {47},     {55, 1},  {54, 1},  {56, 2},  {59},     {64},     {73, 2},  {76},     {81, 2},
        {85},        {90, 1}, {91, 2},  {94},     {96, 1},  {98, 1},  {97, 2},  {111},    {115, 2}, {103},    {106, 1},
        {108, 2},    {118},   {123},    {125, 1}, {129, 1}, {130, 2}, {133},    {134, 1}, {135, 1}, {137, 2}, {140},
        {140, 2, 1}, {143},   {148, 2}, {163},    {164, 2}, {151},    {159, 1}, {160, 2}, {168},    {-1},
    };
}

static void ConfigureCutScene(CUTINFO *cut, char *path) {
    char buffer[0x8000];
    char filename[0x80];
    char name[0x20];
    CONFIGENTRY *entry;
    char *text;
    char *found;
    int length;
    int count;
    int i;
    float fvalue;
    int ints[8];
    float floats[4];

    NuStrCpy(filename, path);
    CS_CutInfo = cut;
    cut->blob_shadow_alpha = 0xff;
    cut->blob_shadow_fade_near = 0xff;
    cut->blob_shadow_fade_far = 0xff;
    cut->reflection_range = 0xff;
    cut->music_index = -1;
    cut->linked_audio = 0;
    cut->debris_render_group = 2;
    cut->skip_level = -1;
    cut->frames_per_second = 30.0f;
    cut->burnout_threshold = 1.0f;
    cut->burnout_intensity = 0.0f;
    cut->burnout_flare = 0.0f;
    cut->door_name[0] = '\0';
    cut->next_cutscene[0] = '\0';
    cut->flags = CUTINFO_STOP_GAME | CUTINFO_DRAW_WORLD;
    cut->camera_near_clip = 0.0f;
    cut->camera_far_clip = 0;
    for (i = 0; i < CUT_TEXANIMS; i++) {
        cut->texture_animations[i].index = -1;
    }
    for (i = 0; i < CUT_FADEFOGS; i++) {
        cut->fade_fog[i].value = 0.0f;
        cut->fade_fog[i].far_distance = 0.0f;
        cut->fade_fog[i].near_distance = 0.0f;
        cut->fade_fog[i].frame = 0.0f;
    }
    length = NuFileLoadBuffer(filename, buffer, sizeof(buffer));
    if (length) {
        buffer[length] = '\0';
        for (entry = g_unk006436b8; entry->name; entry++) {
            found = NuStrIStr(buffer, entry->name);
            if (found) {
                found += NuStrLen(entry->name);
                if (entry->type & CONFIG_TEXT) {
                    entry->func((int)found, 0.0f);
                } else if (entry->type & CONFIG_INT) {
                    if (IntFromString(found, &i)) {
                        entry->func(i, 0.0f);
                    }
                } else if (entry->type & CONFIG_FLOAT) {
                    if (FloatFromString(found, &fvalue)) {
                        entry->func(0, fvalue);
                    }
                } else {
                    entry->func(0, 0.0f);
                }
            }
        }
        NuStrCpy(name, "tex_anim=");
        length = NuStrLen(name);
        count = 0;
        for (found = NuStrIStr(buffer, name); found; found = NuStrIStr(found + length, name)) {
            if (ExtractMultipleInts(found + NuStrLen(name), ints, 2) == 2) {
                CS_CutInfo->texture_animations[count].index = ints[0];
                CS_CutInfo->texture_animations[count].frame = (float)ints[1];
                count++;
            }
        }
        text = buffer;
        NuStrCpy(name, "fadefog=");
        length = NuStrLen(name);
        count = 0;
        do {
            found = NuStrIStr(text, name);
            if (found == NULL) {
                break;
            }
            if (ExtractMultipleFloats(found + length, floats, 4) == 4) {
                CS_CutInfo->fade_fog[count].frame = floats[0];
                CS_CutInfo->fade_fog[count].near_distance = floats[1];
                CS_CutInfo->fade_fog[count].far_distance = floats[2];
                CS_CutInfo->fade_fog[count].value = floats[3];
                count++;
            }
            text += length;
        } while (count < CUT_FADEFOGS);
        if (CS_CutInfo->blob_shadow_fade_near > CS_CutInfo->blob_shadow_fade_far) {
            CS_CutInfo->blob_shadow_fade_near = CS_CutInfo->blob_shadow_fade_far;
        }
    }
}

extern "C" i32 ConfigureCutScenes(WORLDINFO *world, char *text) {
    char start_name[0x40];
    char cutscene_name[0x40];
    char end_name[0x40];
    char name[0x80];
    char lower[0x80];
    char path[0x80];
    CUTINFO *cut;
    char *start;
    char *end;
    char *next;
    char *found;
    char saved;
    int length;
    int extracted;
    int i;

    if (text == NULL || (FreePlay && !(world->current_level->flags & 0x20)) || MissionMode) {
        return 0;
    }
    CS_worldinfo = world;
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->cutscene_count = 0;
    cut = world->cutscenes;
    NuStrCpy(start_name, "cutscenes_start");
    NuStrCpy(end_name, "cutscenes_end");
    text = NuStrIStr(text, start_name);
    if (text) {
        start = text + NuStrLen(start_name);
        next = NuStrIStr(start, start_name);
        end = NuStrIStr(start, end_name);
        if (end && (next == NULL || next >= end)) {
            saved = *end;
            *end = '\0';
            NuStrCpy(cutscene_name, "cutscene=\"");
            length = NuStrLen(cutscene_name);
            while (world->cutscene_count < MAX_LEVEL_CUTSCENES) {
                found = NuStrIStr(start, cutscene_name);
                if (found == NULL) {
                    break;
                }
                extracted = ExtractConfigString(found + length, name, sizeof(name) - 1, 0, 0, 1);
                if (extracted > 0) {
                    NuStrLwr(lower, name);
                    if (lower[0] == 'c' && lower[1] == 'u' && lower[2] == 't' && lower[3] == '\\') {
                        NuStrCpy(lower, lower + 4);
                    }
                    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 63) & ~63;
                    NuStrCpy(path, "cut\\");
                    NuStrCat(path, lower);
                    NuStrCat(path, ".cu2");
                    cut->scene = NuGCutSceneLoad(path, &world->giz_buffer, &world->buffer_end, 0);
                    if (cut->scene == NULL) {
                        NuStrCpy(path, "cut\\");
                        NuStrCat(path, lower);
                        NuStrCat(path, ".cut");
                        cut->scene = NuGCutSceneLoad(path, &world->giz_buffer, &world->buffer_end, 0);
                    }
                    if (cut->scene) {
                        CS_CutInfo = cut;
                        for (i = NuStrLen(lower) - 1; i >= 0; i--) {
                            if (lower[i] == '\\') {
                                break;
                            }
                        }
                        if (i < 0) {
                            NuStrCpy(CS_CutInfo->name, lower);
                        } else {
                            NuStrCpy(CS_CutInfo->name, &lower[i + 1]);
                        }
                        NuStrCpy(path, "cut\\");
                        NuStrCat(path, lower);
                        NuStrCat(path, ".txt");
                        ConfigureCutScene(cut, path);
                        NuGCutSceneFixUp(cut->scene, world->current_gscn, NULL, world->page_pp);
                        NuGCutSceneFixUpExtra(cut->scene, g_unk0066a3c4);
                        cut->instance = instNuGCutSceneCreate(cut->scene, NULL, NULL, lower, &world->giz_buffer, 0);
                        if (cut->instance) {
                            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 15) & ~15;
                            cut->instance->rate = cut->frames_per_second * g_unk036f60b4;
                        }
                        cut++;
                        world->cutscene_count++;
                    }
                    start = found + length + extracted + 1;
                } else {
                    start += length;
                }
            }
            *end = saved;
        }
    }
    if (world->cutscene_count > 0) {
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 15) & ~15;
    }
    CheckOverflow(world);
    return 1;
}

extern "C" void StartCutScenePlayer(CUTSCENEPLAYERCLIP *clip) {
    NewLevelFromMenu(clip->level);
    CutScenePlayer = clip;
    FreePlay = NextArea_FreePlay = 0;
}

extern "C" i32 CanStartCutScenePlayer(CUTSCENEPLAYERCLIP *clip) {
    int area = LDataList[clip->level].area_index;
    int episode;

    if (area == -1) {
        return 0;
    }
    if (AData[area].flags & 2) {
        episode = AData[area].episode_index;
        if (episode != -1 && EpisodeComplete(episode, NULL)) {
            return episode + 2;
        }
        return 0;
    }
    return g_unk03710c9c[area].unknown_01 != 0;
}

extern "C" CUTINFO *NewCutScene(CUTINFO *cut, WORLDINFO *world, char *name) {
    if (cut == NULL) {
        if (world == NULL || name == NULL) {
            return NULL;
        }
        cut = FindCutScene(world, name);
    }
    if (cut != NULL && NewCutInfoCount < 8) {
        NewCutInfo[NewCutInfoCount++] = cut;
        return cut;
    }
    return NULL;
}

void UpdateCutScenes(i32 paused) {
    int active[MAX_LEVEL_CUTSCENES];
    CUTINFO *cut;
    CUTINFO *next;
    DOOR *door;
    int stop;
    int level;
    int found = 0;
    int i;

    CutInstEndCount = 0;
    CutInstEndStop = -1;
    CutInstEnd[0] = NULL;
    g_unk00662030 = 0;
    CUTSTOPGAME = 0;
    CUTCAMONLY = 0;
    CutStopInfo = NULL;
    CUTDRAWWORLD = 0;
    CUTTRANSLATE = 0;
    g_unk03713078 = 0;
    CUTLOCKFOG = 0;
    CUTNOFOG = 0;
    CUTSKIPLOCK = 0;
    cut = WORLD->cutscenes;
    for (stop = 0; stop < WORLD->cutscene_count; stop++, cut++) {
        if (cut->instance && cut->instance->is_playing) {
            if (cut->flags & CUTINFO_STOP_GAME) {
                SetStopCutFlags(cut);
                CutFrame++;
                found = 1;
                break;
            }
            if (cut->flags & CUTINFO_CAM_ONLY) {
                CUTCAMONLY = 1;
            }
        }
    }
    if (!found) {
        stop = -1;
        DebrisSetRenderGroup(1);
    }
    cut = WORLD->cutscenes;
    ACTIVECUTCOUNT = 0;
    for (i = 0; i < MAX_LEVEL_CUTSCENES; i++, cut++) {
        if (cut->instance) {
            if (cut->instance->is_playing) {
                active[i] = 1;
                cut->current_frame = cut->instance->cframe;
                if (stop != -1 && i != stop) {
                    cut->instance->rate = 0.0f;
                    instNuGCutScenePause(cut->instance, 1);
                    ACTIVECUTCOUNT++;
                } else {
                    if (!NOSOUND && !NOMUSIC && i == stop && cut->music_index != -1 && cut->instance->rate == 0.0f && cutaudiopaused &&
                        !PlayingCutMusic()) {
                        cut->instance->rate = 0.0f;
                        CutSceneWaiting = 1;
                    } else {
                        cut->instance->rate = cut->frames_per_second * FRAMETIME;
                        if (i == stop && CutSceneWaiting) {
                            CutSceneWaiting = 0;
                            cutaudiopaused = 0;
                        }
                    }
                    instNuGCutScenePause(cut->instance, 0);
                    UpdateCutTexAnims(cut);
                    ACTIVECUTCOUNT++;
                }
            } else {
                active[i] = 0;
            }
        }
    }
    NuGCutSceneSysUpdate(paused, 0, 1.0f);
    if (paused == 0) {
        cut = WORLD->cutscenes;
        for (i = 0; i < MAX_LEVEL_CUTSCENES; i++, cut++) {
            if (cut->instance && (stop == -1 || i != stop) && active[i] && instNuGCutSceneIsFinished(cut->instance) &&
                CutInstEndCount < 4) {
                CutInstEnd[CutInstEndCount] = cut->instance;
                CutInstEnd[CutInstEndCount]->is_playing = 1;
                CutInstEndCount++;
            }
        }
    }
    if (stop != -1) {
        cut = &WORLD->cutscenes[stop];
        ResetGameFog();
        if (instNuGCutSceneIsFinished(cut->instance)) {
            ResetCutTexAnims(cut);
            level = cut->skip_level;
            if (level != -1) {
                if (LDataList[level].area_index == AREA_HUB) {
                    if (CutScenePlayer) {
                        NewLevelFromMenu(LEVEL_MAP);
                        RenderHubFromCutscenePlayer = 1;
                    } else if (WORLD->area && (WORLD->area->flags & 2)) {
                        if (SuperStory) {
                            new_level = 0xb3;
                            g_unk0066b3c0 = 1;
                            g_unk0066b3e0 = 1;
                        } else {
                            new_level = 0xb2;
                            grab_screen_image = 1;
                            g_unk0066b3c0 = 1;
                            g_unk0066b3e0 = 1;
                            if (WORLD->area->episode_index != -1) {
                                g_unk00661be0 = WORLD->area->episode_index;
                            }
                        }
                    } else {
                        CompleteLevel(WORLD);
                    }
                } else if (CutScenePlayer && !(LDataList[level].flags & 0x20)) {
                    NewLevelFromMenu(LEVEL_MAP);
                    RenderHubFromCutscenePlayer = 1;
                } else {
                    new_level = level;
                }
                if (GAMEDEMO && new_level != -1 && (LDataList[new_level].flags & 0x40)) {
                    new_level = 0xb3;
                }
                grab_screen_image = 1;
                if (cut->flags & CUTINFO_SNAP_OUT) {
                    g_unk0066b3c4 = 1;
                }
                if (waiting_for_level != -1) {
                    cut_waiting_for_new_level = 1;
                    PauseGameCut();
                    NuSoundUpdate();
                    g_unk00643688 = 1;
                }
            } else {
                next = NewCutScene(NULL, WORLD, cut->next_cutscene);
                if (CutScenePlayer && next == NULL) {
                    NewLevelFromMenu(LEVEL_MAP);
                    RenderHubFromCutscenePlayer = 1;
                } else {
                    if (cut->flags & CUTINFO_NEW_MODE) {
                        grab_screen_image = 1;
                        new_mode = GameMode;
                    } else if (cut->door_name[0]) {
                        door = FindDoor(WORLD, cut->door_name);
                        if (door) {
                            GoThroughDoor(door, 1);
                        }
                    } else if (cut->flags & CUTINFO_WIPE_OUT) {
                        Fade = 1.0f;
                        g_unk0066b3c0 = 1;
                        grab_screen_image = 2;
                        g_unk0066b3b8 = -1.0f;
                        g_unk0066a37c = 1;
                        PlaySfx("WipeScreen", NULL);
                    }
                    if ((cut->flags & CUTINFO_START_CAM) && WORLD->start_cam_spline) {
                        g_unk00662030 = 1;
                    }
                }
            }
            CUTLOCKFOG = 0;
            CUTNOFOG = 0;
            if (CutInstEndCount < 4) {
                CutInstEndStop = CutInstEndCount;
                CutInstEnd[CutInstEndCount] = cut->instance;
                CutInstEnd[CutInstEndCount]->is_playing = 1;
                CutInstEndCount++;
            }
        }
    }
}
