// from saga-pc src/legoapi/cutscenes.cpp
#include "legoapi/cutscenes.h"
#include "legoapi/gameobject.h"
#include "legoapi/world.h"

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "nu2api/gamelib/gcutscn.h"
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

#define LEVEL_MAP 0xb0
#define MAX_LEVELS 0xb4

/* The names of the level's objects from LEVELOBJECT_REF_FIRST on are those of the reflections. */
#define LEVELOBJECT_REF_FIRST 0x38
#define LEVELOBJECT_REF_END 0x59

#define TERSURFACE_REFLECTIVE 2

typedef struct TERSURFACE_s {
    unsigned char unknown_00[6];
    unsigned char flags;
    unsigned char unknown_07;
} TERSURFACE;

typedef struct OBJTAB_s {
    char *name;
    int kind;
} OBJTAB;

/* An area: a group of levels (its other members are not known yet). */
typedef struct area_data_s {
    unsigned char unknown_00[0x2a];
    unsigned char flags; /* 0x2a */
    unsigned char unknown_2b[0xd];
    i8 episode; /* 0x38 */
    unsigned char unknown_39[0x33];
} AREADATA;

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
    extern TERSURFACE g_unk00645630[];
    extern OBJTAB g_unk00643c34[];
    extern LEVELDATA LDataList[MAX_LEVELS];
    extern CHARACTERDATA g_unk0063caf0[];
    extern GameObject_s *Player[8];
    extern int g_unk03735dc8;
    extern NUMTL *g_unk037106f4;
    extern unsigned char g_unk03710b2e;
    extern unsigned int g_unk006620f4;
    extern int g_unk0064bb5c;
    extern int g_unk0066a24c;
    extern int g_unk0066a250;
    extern int g_unk0066a39c;
    extern int g_unk0066a3c4;
    extern int g_unk03706254;
    extern float g_unk0064e5f8;
    extern int g_unk006620ec;
    extern int g_unk006620d0;
    extern unsigned char g_unk03735f0c;
    extern int g_unk03735c24;
    extern instNUGCUTSCENE *g_unk033abd4c;
    extern int nuvideo_global_vbcnt;
    extern AREADATA ADataList[];
    extern AREASAVE g_unk03710c9c[];
    extern int g_unk0066a248;
    extern float g_unk0066b3b8;
    extern int g_unk0066b3c0;
    extern int g_unk0066b3c4;
    extern int g_unk0066b3d8;
    extern int g_unk0066b3e0;
    extern int g_unk00661be0;
    extern int g_unk0066a37c;
    extern int g_unk0370798c;
    extern int g_unk03710f0c;
    extern int g_unk006439cc;
    void instNuGCutSceneServiceLoad(void);
    void CompleteLevel(WORLDINFO *world);
    void *FindDoor(WORLDINFO *world, char *name);
    void GoThroughDoor(void *door, int);

    float GameShadow(void *object, NUVEC *position, float height, int flags);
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
    float SeekLinearF(float current, float target, float step);
    void DebrisSetRenderGroup(int group);
    void ResetPanelPositions(void);
    void GameFog_Reset(void);
    void SetLevelLights(float scale);
    void ResetGameCamera(void *camera);
    void GameCameraMakeMiniCut(void *spline, float blend_in, float duration, float blend_out, float scale, int, int);
    void Draw3DObjectMtx(int object, NUMTX *mtx);
    void NewLevelFromMenu(int level);
    int EpisodeComplete(int episode, int);
    void CheckOverflow(WORLDINFO *world);
    void NuGCutSceneFixUpExtra(NUGCUTSCENE *cutscene, int);
    void NuSetCutSceneRigidPostRenderFn(NUCUTSCENERIGIDPOSTRENDER *fn);
    extern unsigned char g_unk03735ce0[];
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
            if (NuStrICmp(name, g_unk0063caf0[apicharsys->models[i].model_id].name) == 0) {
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

void CUT_DrawCharacter(instNUGCUTSCENE *icutscene, NUGCUTSCENE *cutscene, instNUGCUTCHAR *icutchar, NUGCUTCHAR *cutchar,
                       float current_frame, int paused);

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

    if (rigid->flags & CUTRIGID_REFLECTION) {
        if (NuVecDistSqr((NUVEC *)&mtx->_30, (NUVEC *)&g_unk03735dc8, NULL) < CutReflectRange2) {
            height = GameShadow(NULL, (NUVEC *)&mtx->_30, 5.0f, -1);
            if (height != 2000000.0f) {
                surface = ShadowInfo();
                if (surface >= 0 && surface <= 32 && (g_unk00645630[surface].flags & TERSURFACE_REFLECTIVE)) {
                    reflection = *mtx;
                    reflection._01 = -reflection._01;
                    reflection._11 = -reflection._11;
                    reflection._21 = -reflection._21;
                    reflection._31 = height - (reflection._31 - height);
                    special = NULL;
                    for (i = LEVELOBJECT_REF_FIRST; special == NULL && i < LEVELOBJECT_REF_END;) {
                        if (WORLD->level_objects[i].active && NuStrICmp(NuSpecialGetName(&irigid->special), g_unk00643c34[i].name) == 0) {
                            special = &WORLD->level_objects[i].special;
                        } else {
                            i++;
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
            g_unk006620f4 &= ~(1 << cut->texture_animations[i].index);
        }
    }
}

static void UpdateCutTexAnims(CUTINFO *cut) {
    int i;

    for (i = 0; i < CUT_TEXANIMS; i++) {
        if (cut->texture_animations[i].index != -1 && !(g_unk006620f4 & (1 << cut->texture_animations[i].index)) &&
            cut->instance->cframe >= cut->texture_animations[i].frame) {
            g_unk006620f4 |= 1 << cut->texture_animations[i].index;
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
        GameFog_Reset();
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
    if (g_unk006620ec && ((WORLD->current_level->flags & 0x20) || WORLD->level_progress == NULL || !(*(int *)WORLD->level_progress & 2))) {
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
    if (g_unk0064e5f8 == -0.1f && cut && (CutStopInfo != cut || !CutSceneWaiting || !cutaudiopaused)) {
        if (g_unk0066a39c) {
            return 0;
        }
    }
    return 0;
}

extern "C" void EndCutScenes(void) {
    int i;

    if (CutScenePlayer && g_unk0064bb5c == LEVEL_MAP) {
        return;
    }
    if (CutInstEndCount > 0) {
        for (i = 0; i < CutInstEndCount; i++) {
            instNuGCutSceneEnd(CutInstEnd[i]);
            if (i == CutInstEndStop) {
                CUTSTOPGAME = 0;
                CutStopInfo = NULL;
                ResetGameCamera(g_unk03735ce0);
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
        NuGCutSceneSysRender(g_unk006620d0);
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
    if (g_unk033abd4c) {
        instNuGCutSceneServiceLoad();
    }
}

extern "C" void Cut_BGLoadManager(void) {
    if (g_unk033abd4c && !stream_cut_issued) {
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

    if (text == NULL || (g_unk0066a24c && !(world->current_level->flags & 0x20)) || g_unk03706254) {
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
    g_unk0066a24c = g_unk0066a250 = 0;
}

extern "C" i32 CanStartCutScenePlayer(CUTSCENEPLAYERCLIP *clip) {
    int area = LDataList[clip->level].area_index;
    int episode;

    if (area == -1) {
        return 0;
    }
    if (ADataList[area].flags & 2) {
        episode = ADataList[area].episode;
        if (episode != -1 && EpisodeComplete(episode, 0)) {
            return episode + 2;
        }
        return 0;
    }
    return g_unk03710c9c[area].unknown_01 != 0;
}

extern "C" CUTINFO *NewCutScene(CUTINFO *cut, WORLDINFO *world, char *name, i32 unused_4) {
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
    void *door;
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
    g_unk03713080 = 0;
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
        GameFog_Reset();
        if (instNuGCutSceneIsFinished(cut->instance)) {
            ResetCutTexAnims(cut);
            level = cut->skip_level;
            if (level != -1) {
                if (LDataList[level].area_index == AREA_HUB) {
                    if (CutScenePlayer) {
                        NewLevelFromMenu(LEVEL_MAP);
                        RenderHubFromCutscenePlayer = 1;
                    } else if (WORLD->area && (WORLD->area->flags & 2)) {
                        if (g_unk0066a248) {
                            g_unk0064bb5c = 0xb3;
                            g_unk0066b3c0 = 1;
                            g_unk0066b3e0 = 1;
                        } else {
                            g_unk0064bb5c = 0xb2;
                            g_unk0066b3d8 = 1;
                            g_unk0066b3c0 = 1;
                            g_unk0066b3e0 = 1;
                            if (WORLD->area->episode != -1) {
                                g_unk00661be0 = WORLD->area->episode;
                            }
                        }
                    } else {
                        CompleteLevel(WORLD);
                    }
                } else if (CutScenePlayer && !(LDataList[level].flags & 0x20)) {
                    NewLevelFromMenu(LEVEL_MAP);
                    RenderHubFromCutscenePlayer = 1;
                } else {
                    g_unk0064bb5c = level;
                }
                if (g_unk0066a39c && g_unk0064bb5c != -1 && (LDataList[g_unk0064bb5c].flags & 0x40)) {
                    g_unk0064bb5c = 0xb3;
                }
                g_unk0066b3d8 = 1;
                if (cut->flags & CUTINFO_SNAP_OUT) {
                    g_unk0066b3c4 = 1;
                }
                if (g_unk0370798c != -1) {
                    cut_waiting_for_new_level = 1;
                    PauseGameCut();
                    NuSoundUpdate();
                    g_unk00643688 = 1;
                }
            } else {
                next = NewCutScene(NULL, WORLD, cut->next_cutscene, 0);
                if (CutScenePlayer && next == NULL) {
                    NewLevelFromMenu(LEVEL_MAP);
                    RenderHubFromCutscenePlayer = 1;
                } else {
                    if (cut->flags & CUTINFO_NEW_MODE) {
                        g_unk0066b3d8 = 1;
                        g_unk006439cc = g_unk03710f0c;
                    } else if (cut->door_name[0]) {
                        door = FindDoor(WORLD, cut->door_name);
                        if (door) {
                            GoThroughDoor(door, 1);
                        }
                    } else if (cut->flags & CUTINFO_WIPE_OUT) {
                        g_unk0064e5f8 = 1.0f;
                        g_unk0066b3c0 = 1;
                        g_unk0066b3d8 = 2;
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
