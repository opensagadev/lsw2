// from saga-pc src/legogame/levels.cpp
#include "legogame/levels.h"
#include "legoapi/spinners.h"
#include "legoapi/world.h"
#include "legoapi/levels.h"
#include "gameapi/gamelib/apiobject.h"

#include "legoapi/bolts.h"
#include "legoapi/cheats.h"
#include "legoapi/cutscenes.h"
#include "legoapi/doors.h"
#include "legoapi/gameanim.h"
#include "legoapi/audio.h"
#include "legoapi/fx.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizmo.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/gizturret.h"
#include "legoapi/minitroopers.h"
#include "legoapi/screen.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/tubes.h"
#include "legogame/collection.h"
#include "legogame/game.h"
#include "legogame/move.h"
#include "legogame/game_obj.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/gizbombgen.h"
#include "legogame/gizmopickup.h"
#include "legogame/panel.h"
#include "legogame/torpedo.h"

#include <stdio.h>
#include <string.h>

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"

    void NuSpecialUpdate(NUHSPECIAL *special);

    extern float FRAMETIME;
    extern int HIGHGAMEOBJECT;
    extern int grab_screen_image;
    extern int waiting_for_level;
    extern int waiting_for_new_level;
    extern CHARACTERDATA CDataList[];

    void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char red, unsigned char green, unsigned char blue);
    GAMEOBJECT *GetNamedGameObject(AISYS *system, char *name);
    GAMEOBJECT *ActivateCharacter(char *name, int unknown_1, int unknown_2);
    void DeactivateCharacter(char *name);
    int CanPullLevers(int character);
    void FUN_00430680(GIZFORCE *force);
    void NewPickupDebris(int pickup);
    void CompleteLevel(WORLDINFO *world);

    extern u16 g_unk03707530[8];    /* the angle of each player at the start */
    extern NUVEC *g_unk037079a0[8]; /* the position of each player at the start */
    extern float DoubleScoreTime;
    extern int g_unk0066a2b0;
    extern int g_unk0066b3c4;
    extern int g_unk006439cc;
    extern int drawn_minipieces;
    extern int g_unk0066a32c; /* every area of the episodes is complete */
    extern i16 g_unk0064c830[22];
    extern int g_unk03707784; /* the area to go to */
    extern NUGSCN *g_unk0066a3d0;
    extern NUGSCN *vehicle_scene;
    extern GAMESAVE g_unk03711140; /* Game as it was when the area started */
    extern struct APICHARACTERMODELLIST_s *g_unk0066a334;

    void PlaySfxAndSetVolume(char *name, NUVEC *position, float volume);
    void NuVecSurfaceNormal(NUVEC *normal, NUVEC *a, NUVEC *b, NUVEC *c);
    void Customise_DumpAccessories(void);
    void DumpIconScenes(void);
    void DumpCharacterScenes_Area(void);
    void StoreProgressAICharacter(void);
    void StoreProgressPickups(WORLDINFO *world);
    void StoreProgressPushblocks(WORLDINFO *world);
    void FUN_0042f310(WORLDINFO *world);
    void FUN_004dade0(WORLDINFO *world);
    void BuildIts_StoreProgress(WORLDINFO *world);
    void Grabber_StoreProgress(WORLDINFO *world);
}

extern int g_unk0066b3e4;

extern PLAYERCHARACTERCONFIG g_unk037135c0[];
extern i16 g_unk00641c78[];
int GetMenuID(void);
extern i16 FreePlayPlayers[];

/* Where a narrow part of a level ends. */
typedef struct NARROWSOCK {
    i16 level;
    i16 sock_index;
    float distance;
} NARROWSOCK;

/* The TIE fighters that chase the player through the trench of the Death Star. */
typedef struct TRENCHRUN {
    GAMEOBJECT *objects[3];
    NUVEC position;
    int midtro_played;
    float spawn_timer;
} TRENCHRUN;

/* A cannon with a trooper in it, and the obstacle that it guards. */
typedef struct TROOPERCANNON {
    OBSTACLE *obstacle;
    GIZBUILDIT *buildit;
    GAMEOBJECT *object;
} TROOPERCANNON;

/* A rock that turns in space. */
typedef struct ASTEROID {
    NUHSPECIAL special;
    BLOWNUP *blown_up;
    i16 rotation_speed_x;
    i16 rotation_speed_y;
    unsigned char activated;
} ASTEROID;

/* An object that a level waits for to be blown up. */
typedef union LEVBLOWUP {
    BLOWNUP *blown_up;
    GIZFORCEBLOWUP *force;
} LEVBLOWUP;

/* A radio of the palace, that plays once its obstacle is done. */
typedef struct RADIO {
    OBSTACLE *obstacle;
    NUHSPECIAL special;
    int state; /* 0: off, 1: playing, 2: it has played */
    float timer;
} RADIO;

/* The dance floor of the sail barge. */
typedef struct SARLACC_DISCO {
    AIAREA *area;
    NUHSPECIAL off[16];
    NUHSPECIAL flash[16];
    NUHSPECIAL select[16];
    NUHSPECIAL on[16];
    NUHSPECIAL finish[16];
    OBSTACLE *off_obstacle;
    OBSTACLE *on_obstacle;
    signed char panel_state[16]; /* 0: off, 1: it flashes, 2: a player stands on it, 3: on, 4: the floor is done */
    signed char count;
    signed char phase; /* 0: waits, 1: the game is on, 2: done */

    union {
        struct {
            signed char first_panel;
            signed char second_panel;
        };

        signed char panels[2];
    };

    float timer;
    float initial_height;
    float height;
    float radio_timer;
    AIMESSAGE *help_message;
    AIMESSAGE *complete_message;
    AIMESSAGE *state_message;
    NUVEC *last_selected_position;
} SARLACC_DISCO;

/* What is kept of a bonus character with a minikit. */
typedef struct BONUS_MINIKIT_SAVE {
    unsigned char unknown_00[3];
    unsigned char complete;
    unsigned char unknown_04[4];
} BONUS_MINIKIT_SAVE;

void StartTurn(GAMEOBJECT *object);

extern "C" {
    extern int FreePlayCharacterCount;
    extern APICHARACTERMODELLIST FreePlayCharacters[0x31];
    extern int g_unk03707524;
    extern int g_unk03707760;
    extern int g_unk0066a258;
    extern int makefreeplaymodellist;
    extern unsigned char g_unk006439d2;
    extern i16 g_unk0064c830[22];
    extern BONUS_MINIKIT_SAVE g_unk03711030[22];
    extern GAMESAVE Old_Game;

    int Collected(int character);
    void CollectDemoCharacters(void);
    void Move_DEFAULT(GAMEOBJECT *object);
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    int InsideLineXZ(float x, float z, float x0, float z0, float x1, float z1);
    int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock);
    void NuLgtLaser(int texture, float width, float unknown_1, float unknown_2, NUVEC *position, NUVEC *direction, int colour,
                    float unknown_3, float length);
    float VehicleTurnOrLoopOffset(GAMEOBJECT *object);
    void APIObjectVelocities(GAMEOBJECT *object);

    extern int g_unk0064bb68;
    extern int g_unk0066a264;
    extern float g_unk00646520;
    extern float g_unk00646524;
    extern float g_unk00646528;
    extern float g_unk0064652c;
    extern float TrenchLaneOffset;
    extern float TrenchBaseHeight;
    extern float TrenchVerticalOffset;
    extern float TrenchLateralOffset;
    extern float TrenchSeekX;
    extern float TrenchSeekY;
    extern float TrenchSeekZ;
    extern float TrenchRollScale;
    extern float TrenchSpawnDistance;
    extern float TrenchSpawnHeight;
    extern float TrenchMaxHeightMove;
    extern float TURNTIME;
    extern float VehicleLoopTime;
    extern NARROWSOCK g_unk0063c138;
    void BuildIt_Finish(GIZBUILDIT *buildit);
    void AddMiscPickups(NUVEC *position, int unknown_1, int unknown_2, int unknown_3);
    int FindPlatInst(int instance);
    void KillBossCompleteLevel(int character, int lock, float time);
    void KillBossNewLevel(int character, int lock, float time, int level);
    extern int g_unk00669e3c;
    extern int g_unk00669dec;
    extern int g_unk0370778c;
    extern unsigned char g_unk0370e4e0[3];
    extern float g_unk00646644;
    extern float g_unk00646648;
    extern float g_unk0064664c;
    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);
    extern int g_unk0066a284;
    extern float g_unk00646660;
    extern float g_unk00646664;
    extern float g_unk00646668;
    extern float g_unk0064666c;
    extern float g_unk00646670;
    extern float g_unk00646674;
    extern unsigned char g_unk00669c7c;
    extern float g_unk0066a288;
    extern float g_unk00646694;
    extern float g_unk00646698;
    extern float g_unk00669db0;
    void KillBossPlayCutScene(int character, int lock, float time, char *cutscene);
    extern int g_unk00660c44;
    extern u64 g_unk037078e8;
    extern u64 g_unk03707758;
    extern unsigned char LevSfxFlag[12];
    extern unsigned char g_unk00643aae;
    extern int g_unk0066abd8;
    extern float g_unk0064ceec;
    extern float g_unk0064cef0;
    extern float g_unk0064cef4;
    extern float g_unk0064cef8;
    extern int g_unk0066ac84;
    extern int g_unk0066a2a0;
    extern TROOPERCANNON troopercannons[4];
    extern ASTEROID asteroids[4];
    extern int nasteroids;
    extern ASTEROID finalAsteroids[8];
    extern int maxrotspd[3];
    extern LEVBLOWUP LevBlowUp[8];
    extern unsigned char drawLights;
    extern float spotLightA_yrot[2];
    extern float spotLightA_zrot[2];
    extern float spotLightB_yrot[2];
    extern float spotLightB_zrot[2];
    extern int g_unk037075cc;
    extern int g_unk0370799c;
    extern TRENCHRUN trenchrun;
    void TurnCheatsOff(int unknown);
    int IsSRHacked1(void);
    void InitLevVehicle(int character, char *name);
    void PartCollide_3D(PART *part);

    void BuildIt_SetToEnd(GIZBUILDIT *buildit);
    void LevChatterSfx(char *name, NUVEC *position);
    extern int g_unk0064bb64;
    extern TUBE *g_unk03706590[3];
    extern float g_unk0066a25c;
    extern float g_unk00669c78;
    extern int g_unk00669da4[2];
    extern unsigned char g_unk037072e0[4];
    extern NUGSPLINE *g_unk03707ac0;
    extern float LevAlpha;
    extern float TitlesAlpha;
    extern float newgamealpha;
    extern NUMTX LevMtx;
    extern NUVEC TitlesStartPosition;
    extern int PlayerID[2];
    extern int g_unk03707768;
    extern NUVEC g_unk00646424[2];
    extern NUVEC g_unk0064643c;
    extern float g_unk00646448;
    extern ADDPART Default_ADDPART;
    extern GIZBUILDIT *LevBuildIt[8];
    extern AILOCATOR *g_unk0370e06c[2];
    extern NUINSTANIM *g_unk00669d84;
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
    extern NUVEC v000;
    extern int objhitobj_noimpactsfx;
    extern int g_unk00669ac0;
    extern int g_unk0066a380; /* no creatures are made */
    extern int newgamecam;
    extern unsigned char g_unk03735f0c;
    extern int PLAYERCOUNT;
    extern int new_level;
    extern float Fade;
    extern int memcard_autosaveenabled;
    extern int memcard_autosavedisabled;
    extern int apisave_6c956c;
    extern float apisave_6c9570;
    extern float apisave_6c9574;
    extern int g_unk036f60d0;
    extern int pause_i_pad;
    extern int GameMenuLevel;
    void PauseGame(int index);
    int PlayersDropInOut(void);
    int NuPadRead(NUPAD *pad, int unknown);
    int IsSRHacked4(void);
    int OnOrInsidePlane(NUVEC *point, NUVEC *plane_point, NUVEC *plane_normal, NUVEC *corrected_point, float normal_offset,
                        float *distance);
    void PlaySfxAndSetPitch(char *name, NUVEC *position, float pitch);
}

#define CHARACTER_PROBEDROID 0x29
#define CHARACTER_SPEEDERBIKE_SNOW 0x1a
#define CHARACTER_ATAT 0x2a
#define CHARACTER_ATST 0xa0
#define CHARACTER_ATST_LOWRES 0xe1

static unsigned char minikitCounter_A;
static unsigned char minikitCounter_C;

/* The walkers and probes of one kind that the battle sends together. */
typedef struct MELEE_WAVE {
    i16 character_id;              /* 0x00 */
    GAMEOBJECT *creatures[4];      /* 0x04 */
    unsigned char remaining_count; /* 0x14 */
    unsigned char initial_count;   /* 0x15 */
    unsigned char active_count;    /* 0x16 */
    char name[0x11];               /* 0x17, of the script */
} MELEE_WAVE;

typedef struct HOTHBATTLE_MELEE {
    MELEE_WAVE waves[4];
    GAMEOBJECT *background_creatures[6]; /* 0xa0 */
    unsigned char creature_count;        /* 0xb8 */
} HOTHBATTLE_MELEE;

static HOTHBATTLE_MELEE melee;
static float slowDownTimer[2];
static float HothBattleEPanelAlpha[16];
static unsigned char g_unk00669c58; /* the wave that is on */
static unsigned char g_unk00669c59; /* the next wave has to be set up */
static unsigned char g_unk00669c5a;
static float g_unk00669c5c;
static BOMBGENERATOR *g_unk00669c60;
static unsigned char g_unk006463b8 = 1;   /* the wave that comes next */
static signed char g_unk006463b9 = -1;    /* how far the change to the next wave is, -1 for none */
static int g_unk006463bc = 1000;          /* how far from the players the fire is drawn, squared */
static GIZFORCEBLOWUP *g_unk00669b10[16]; /* the turrets of the star destroyers */
static OBSTACLE *g_unk00669b08;
static NUHSPECIAL g_unk0370fd60[8];
static float runningTotalPos;
static SPLINEPOS fireSplinePos;
static SPLINEPOS fireBackPos;
static float fireSpeedScale;
static float FireDeltaPosition;

extern "C" void ResetMinikitCounter(void) {
    minikitCounter_C = 0;
    minikitCounter_A = 0;
}

extern "C" void IncrementMinikitCounter(GAMEOBJECT *object) {
    NUVEC average;
    NUVEC position;
    NUVEC camera;
    GIZFORCE *force;
    int index;
    u16 bit;
    AveragePlayerPos(&average, NULL);
    if (WORLD->level_idx == 0x44) {
        force = FindForceObject(WORLD, NULL, &LevHSpecial[10]);
        index = -1;
        FindForceBlowUp(WORLD, force, NULL, &index);
        if (index != -1) {
            bit = 1 << index;
            if ((WORLD->level_progress->minikits_taken & bit) == 0 && ((u16)Game.level_save[WORLD->level_idx] & bit) == 0 &&
                minikitCounter_A < 10) {
                minikitCounter_A++;
                if (minikitCounter_A == 10) {
                    position.x = -53.0f;
                    position.y = 0.24f;
                    position.z = -302.19f;
                    camera.x = 0.0f;
                    camera.y = 0.0f;
                    camera.z = 10.0f;
                    NuVecRotateX(&camera, &camera, -0xe38);
                    NuVecRotateY(&camera, &camera, -0x2000);
                    NuVecAdd(&camera, &camera, &position);
                    GameCameraMakeMiniCut2(&camera, &position, 0.0f, 4.0f, 0.0f, 0.0f, 0, 0);
                    NuSpecialSetVisibility(&LevHSpecial[10], 1);
                    AddGameMsgCount(&position, minikitCounter_A, 10, 200, 100, 30);
                } else {
                    AddGameMsgCount(&average, minikitCounter_A, 10, 200, 100, 30);
                }
            }
        }
    } else if (WORLD->level_idx == 0x46) {
        force = FindForceObject(WORLD, NULL, &LevHSpecial[10]);
        index = -1;
        FindForceBlowUp(WORLD, force, NULL, &index);
        if (index != -1) {
            bit = 1 << index;
            if ((WORLD->level_progress->minikits_taken & bit) == 0 && ((u16)Game.level_save[WORLD->level_idx] & bit) == 0 &&
                minikitCounter_C < 10) {
                minikitCounter_C++;
                if (minikitCounter_C == 10) {
                    position.x = 37.33f;
                    position.y = -0.56f;
                    position.z = -59.33f;
                    camera.x = 0.0f;
                    camera.y = 0.0f;
                    camera.z = 25.0f;
                    NuVecRotateX(&camera, &camera, -0x1555);
                    NuVecRotateY(&camera, &camera, -0x871c);
                    NuVecAdd(&camera, &camera, &position);
                    GameCameraMakeMiniCut2(&camera, &position, 0.0f, 4.0f, 0.0f, 0.0f, 0, 0);
                    NuSpecialSetVisibility(&LevHSpecial[10], 1);
                    AddGameMsgCount(&position, minikitCounter_C, 10, 200, 100, 30);
                } else {
                    AddGameMsgCount(&average, minikitCounter_C, 10, 200, 100, 30);
                }
            }
        }
    }
}

void HothBattleA_Init(WORLDINFO *world) {
    int count;
    LevForceObj[0] = FindForceObject(world, "main_gate", NULL);
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "mini_pop", 1);
    NuSpecialSetVisibility(&LevHSpecial[10], 0);
    InitMiniSnowTroopers(world);
    count = NuSpecialFind(world->current_gscn, &LevHSpecial[0], "minifig_1_1", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[1], "minifig_1_2", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[2], "minifig_1_3", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[3], "minifig_2_1", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[4], "minifig_2_2", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[5], "minifig_2_3", 1);
    if (count == 6) {
        hothtroopers = LevHSpecial;
    }
}

void HothBattleA_Reset(WORLDINFO *world) {
    GIZFORCE *force;
    int index;
    u16 bit;
    force = FindForceObject(WORLD, NULL, &LevHSpecial[10]);
    index = -1;
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "mini_pop", 1);
    FindForceBlowUp(WORLD, force, NULL, &index);
    if (index != -1) {
        bit = 1 << index;
        if (minikitCounter_A == 10 && (WORLD->level_progress->minikits_taken & bit) == 0 &&
            ((u16)Game.level_save[WORLD->level_idx] & bit) == 0) {
            NuSpecialSetVisibility(&LevHSpecial[10], 1);
        } else {
            NuSpecialSetVisibility(&LevHSpecial[10], 0);
        }
    }
}

void HothBattleA_Update(WORLDINFO *world) {
    UpdateMiniSnowTroopers(world);
}

void HothBattleA_Draw(WORLDINFO *world) {
    DrawMiniSnowTroopers(world);
}

void HothBattleB_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "snow_ball_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "snow_ball_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "snow_ball_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "snow_ball_4", 1);
}

void HothBattleC_Init(WORLDINFO *world) {
    int direction;
    int count;
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "BombGen_ATAT_Killed", NULL);
    LevPathCnx[0] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "ice_a", "ice_b", &direction);
    LevForceObj[0] = FindForceObject(world, "main_gate3", NULL);
    LevForceObj[1] = FindForceObject(world, "ice_wall_null", NULL);
    NuSpecialFind(world->current_gscn, &LevHSpecial[9], "ice_wall_null", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "mini_pop", 1);
    NuSpecialSetVisibility(&LevHSpecial[10], 0);
    InitMiniSnowTroopers(world);
    count = NuSpecialFind(world->current_gscn, &LevHSpecial[0], "minifig_1_1", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[1], "minifig_1_2", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[2], "minifig_1_3", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[3], "minifig_2_1", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[4], "minifig_2_2", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[5], "minifig_2_3", 1);
    if (count == 6) {
        hothtroopers = LevHSpecial;
    }
}

void HothBattleC_Reset(WORLDINFO *world) {
    GIZFORCE *force;
    int index;
    u16 bit;
    force = FindForceObject(WORLD, NULL, &LevHSpecial[10]);
    index = -1;
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "mini_pop", 1);
    g_unk00669c60 = FindBombGenerator(world->bomb_generators, "bomb_generator", -1);
    FindForceBlowUp(WORLD, force, NULL, &index);
    if (index != -1) {
        bit = 1 << index;
        if (minikitCounter_C == 10 && (WORLD->level_progress->minikits_taken & bit) == 0 &&
            ((u16)Game.level_save[WORLD->level_idx] & bit) == 0) {
            NuSpecialSetVisibility(&LevHSpecial[10], 1);
        } else {
            NuSpecialSetVisibility(&LevHSpecial[10], 0);
        }
    }
}

void HothBattleC_Update(WORLDINFO *world) {
    if (g_unk00669c60 != NULL && !g_unk00669c60->active && LevAIMessage[0] != NULL && LevAIMessage[0]->val > 0.0f) {
        g_unk00669c60->active = 1;
    }
    if (LevForceObj[0] != NULL &&
        (NuSpecialGetVisibilityFn(&LevForceObj[0]->special) != 0 || NuSpecialGetVisibilityFn(&LevHSpecial[9]) != 0)) {
        LevPathCnx[0]->flags[0] |= 0x80000000;
        LevPathCnx[0]->flags[1] |= 0x80000000;
    } else {
        LevPathCnx[0]->flags[0] &= ~0x80000000;
        LevPathCnx[0]->flags[1] &= ~0x80000000;
    }
    UpdateMiniSnowTroopers(world);
}

void HothBattleC_AlwaysUpdate(WORLDINFO *world) {
    float distance = 1.0e9f;
    StreamingDoorOverride(0x44, 1.0e9f, &distance);
    StreamingDoorOverride(0x47, distance, &distance);
    StreamingDoorOverride(0x48, distance, &distance);
}

void HothBattleE_Panel(WORLDINFO *world) {
    i16 targets[16];
    char defeated[16];
    int count;
    int i;
    if (MiniCutCam == 0) {
        count = 0;
        switch (g_unk00669c58) {
            case 1:
            case 2:
                for (i = 0; i < melee.waves[0].initial_count; i++) {
                    if (i == melee.waves[0].initial_count / 2 + 1) {
                        targets[count] = -1;
                        defeated[count] = 0;
                        count++;
                        targets[count] = melee.waves[0].character_id;
                        defeated[count] = i >= melee.waves[0].remaining_count;
                        count++;
                    } else {
                        defeated[count] = i >= melee.waves[0].remaining_count;
                        targets[count] = melee.waves[0].character_id;
                        count++;
                    }
                }
                break;
            case 3:
                for (i = 0; i < melee.waves[0].initial_count; i++) {
                    targets[count] = melee.waves[0].character_id;
                    defeated[count] = i >= melee.waves[0].remaining_count;
                    count++;
                }
                break;
            case 4:
                targets[count] = melee.waves[2].character_id;
                defeated[count] = melee.waves[2].remaining_count <= 0;
                count++;
                for (i = 0; i < melee.waves[0].initial_count; i++) {
                    targets[count] = melee.waves[0].character_id;
                    defeated[count] = i >= melee.waves[0].remaining_count;
                    count++;
                }
                targets[count++] = -1;
                for (i = 0; i < melee.waves[1].initial_count; i++) {
                    targets[count] = melee.waves[1].character_id;
                    defeated[count] = i >= melee.waves[1].remaining_count;
                    count++;
                }
                break;
        }
        for (i = 0; i < count; i++) {
            if (targets[count] != -1 && defeated[i]) {
                HothBattleEPanelAlpha[i] = SeekLinearF(HothBattleEPanelAlpha[i], 0.4f, 0.1f);
            } else {
                HothBattleEPanelAlpha[i] = 1.0f;
            }
        }
        DrawMeleeTargetsRows(targets, (int)defeated, HothBattleEPanelAlpha, count);
    }
}

extern "C" int isHothBattleWaveCreature(GAMEOBJECT *object) {
    int wave;
    int i;
    for (wave = 0; wave < 4; wave++) {
        for (i = 0; i < 4; i++) {
            if (object == melee.waves[wave].creatures[i]) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" AILOCATOR *getSpawnLocator(float clip_radius, char *name) {
    AILOCATOR *locators[32];
    int count = 0;
    int i;
    AILOCATORGROUP *group = AILocatorGroupSysFindGroup(WORLD->locator_groups, name);
    if (group != NULL) {
        AILocatorGroup_CheckLocatorsStillAssigned(group);
        for (i = 0; i < group->count && count < 32; i++) {
            if (group->owners[i] == 0xff) {
                locators[count++] = group->locators[i];
            }
        }
        return LocalGetRandomLocator(locators, count, clip_radius, &player->collision_position, 1.0e9f, 0);
    }
    return NULL;
}

void AsteroidChase_D_Init(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    GIZFORCE *force;
    GIZTURRET *turret;
    char name[16];
    int model;
    int i;
    g_unk00669b08 = NULL;
    memset(&melee, 0, sizeof(melee));
    memset(g_unk00669b10, 0, 0x20);
    memset(g_unk0370fd60, 0, 0x60);
    memset(g_unk0370fd60, 0, 0x30);
    NuSpecialFind(WORLD->current_gscn, &g_unk0370fd60[0], "rebelcruiser2", 0);
    NuSpecialFind(WORLD->current_gscn, &g_unk0370fd60[1], "transport3", 0);
    NuSpecialFind(WORLD->current_gscn, &g_unk0370fd60[2], "transport2", 0);
    NuSpecialFind(WORLD->current_gscn, &g_unk0370fd60[4], "transport1", 0);
    NuSpecialFind(WORLD->current_gscn, &g_unk0370fd60[5], "rebelcruiser1", 0);
    NuSpecialFind(WORLD->current_gscn, &g_unk0370fd60[6], "transport4", 0);
    for (i = 0; i < 16; i++) {
        sprintf(name, "star%dturret%d", i / 4u + 1, i % 4u + 1);
        force = FindForceObject(world, name, NULL);
        if (force != NULL) {
            blowup = FindForceBlowUp(WORLD, force, NULL, NULL);
            if (blowup != NULL) {
                g_unk00669b10[melee.waves[0].remaining_count] = blowup;
                melee.waves[0].remaining_count++;
                turret = FindTurretByHSpecial(WORLD->turret_sys, &force->special, NULL);
                if (turret != NULL) {
                    turret->unknown_b4 = 0.5f;
                }
            }
        }
    }
    model = 0x2a;
    DrawMeleeTargetsNumber((i16 *)&model, (char *)&melee.waves[0].remaining_count, 1, 1);
    g_unk006463b9 = 0;
}

void AsteroidChase_D_Update(WORLDINFO *world) {
    GIZTURRET *turret;
    OBSTACLE *obstacle;
    int group = -1;
    int gone = 0;
    int i;
    if (g_unk006463b9 == 0 && MiniCutCam != 0) {
        g_unk006463b9 = 1;
    }
    if (g_unk006463b9 == 1 && MiniCutCam == 0) {
        for (i = 0; i < 16; i++) {
            turret = FindTurretByHSpecial(WORLD->turret_sys, &g_unk00669b10[i]->force->special, NULL);
            if (turret != NULL) {
                turret->unknown_b4 = 2.0f;
            }
        }
        g_unk006463b9 = 2;
    }
    for (i = 0; i < 16; i++) {
        if ((i & 3) == 0) {
            group++;
            gone = 0;
        }
        if (g_unk00669b10[i] != NULL && NuSpecialGetVisibilityFn(&g_unk00669b10[i]->force->special) == 0) {
            melee.waves[0].remaining_count--;
            g_unk00669b10[i] = NULL;
        }
        if (g_unk00669b10[i] == NULL) {
            gone++;
        }
        if (gone == 4) {
            obstacle = NULL;
            switch (group) {
                case 0:
                    obstacle = Obstacle_Find(world, "escape4a");
                    break;
                case 1:
                    if (NuFloatRand(&GAMERAND) > 0.5f) {
                        obstacle = Obstacle_Find(world, "escape3a");
                    } else {
                        obstacle = Obstacle_Find(world, "escape3b");
                    }
                    break;
                case 2:
                    obstacle = Obstacle_Find(world, "escape2a");
                    break;
                case 3:
                    if (NuFloatRand(&GAMERAND) > 0.5f) {
                        obstacle = Obstacle_Find(world, "escape1a");
                    } else {
                        obstacle = Obstacle_Find(world, "escape1b");
                    }
                    break;
            }
            if (g_unk00669c5c <= 0.0f && Obstacle_AtStart(obstacle) != 0) {
                Obstacle_PlayForwards(NULL, obstacle, 0, 0);
                g_unk00669b08 = obstacle;
                g_unk00669c5c = 2.0f;
                LevTime[0] = 0.0f;
            }
        }
    }
    if (g_unk00669c5c > 0.0f) {
        g_unk00669c5c -= FRAMETIME;
    }
    if (melee.waves[0].remaining_count == 0) {
        LevTime[0] += FRAMETIME;
        if (g_unk00669c5c <= 0.0f && LevTime[0] >= 12.0f) {
            GoToNewLevel(FreePlay != 0 ? 0x57 : 0x5a);
        }
    }
}

void AsteroidChase_D_Panel(WORLDINFO *world) {
    int model = -2;
    DrawMeleeTargetsNumber((i16 *)&model, (char *)&melee.waves[0].remaining_count, 1, 0);
}

void DeathStar2BattleFire_Init(WORLDINFO *world) {
    g_unk03707ac0 = NuSplineFind(world->current_gscn, "fire");
    NuSpecialFind(WORLD->current_gscn, &LevHSpecial[0], "fire_cube", 0);
    InitSplinePosition(&fireSplinePos, g_unk03707ac0, 0.0f, 0);
    InitSplinePosition(&fireBackPos, g_unk03707ac0, 0.0f, 0);
    runningTotalPos = 0.0f;
    fireSpeedScale = 1.0f;
}

void DeathStar2BattleFire_Update(WORLDINFO *world) {
    u16 yaw = 0;
    u16 pitch = 0;
    NUVEC point = v000;
    NUMTX matrix;
    NUVEC difference;
    float choice;
    float nearest_distance = 1.0e9f;
    GAMEOBJECT *nearest = NULL;
    int effect;
    int i;
    int no_hurt;
    FireDeltaPosition = Player[0]->character_data->game_character->run_speed * 1.25f;
    choice = NuFloatRand(&GAMERAND) * 4.0f;
    if (choice < 1.0f) {
        effect = 31;
    } else if (choice < 2.0f) {
        effect = 46;
    } else if (choice < 3.0f) {
        effect = 33;
    } else {
        effect = 34;
    }
    PointAlongSpline(g_unk03707ac0, fireSplinePos.along + NuFloatRand(&GAMERAND) * 0.1f, &point, &yaw, &pitch, 0);
    AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[effect].effect, &point, 90, FRAMETIME, qrand(), qrand(), 0);
    NuMtxSetIdentity(&matrix);
    PointAlongSpline(g_unk03707ac0, fireSplinePos.along, &point, &yaw, &pitch, 0);
    NuMtxPreRotateY(&matrix, yaw);
    NuMtxTranslate(&matrix, &fireSplinePos.position);
    if (fireSplinePos.along < 1.0f) {
        NuSpecialSetDrawMtx(&LevHSpecial[0], &matrix);
    } else {
        NuSpecialSetVisibility(&LevHSpecial[0], 0);
    }
    if (fireBackPos.along <= 0.0f) {
        fireBackPos = fireSplinePos;
    }
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL && (Player[i]->player.flags_e20 & 0x40) == 0) {
            NuVecSub(&difference, &Player[i]->position, &fireSplinePos.position);
            NuVecRotateY(&difference, &difference, -yaw);
            if (difference.z < nearest_distance) {
                nearest_distance = difference.z;
                if (difference.z < 0.0f) {
                    nearest = Player[i];
                }
            }
            if (difference.z < 0.0f) {
                no_hurt = g_unk00669ac0;
                if (Player[i]->dead) {
                    fireSpeedScale = 0.2f;
                }
                AddVariableShotDebrisEffectTimed3(world->game_debris_sys->entries[112].effect, &nearest->position, &nearest->velocity, 40,
                                                  FRAMETIME, NULL, 0);
                g_unk00669ac0 = 1;
                objhitobj_noimpactsfx = 1;
                ObjHitObj(NULL, Player[i], 1, 0);
                g_unk00669ac0 = no_hurt;
            }
        }
    }
    if (fireSpeedScale < 1.0f && nearest == NULL) {
        fireSpeedScale += FRAMETIME * (1.0f / 3.0f);
    } else if (fireSpeedScale == 0.2f && nearest != NULL) {
        fireSpeedScale = 0.2f;
    } else if (nearest_distance > 10.0f) {
        fireSpeedScale = 1.75f;
    } else {
        fireSpeedScale = 1.0f;
    }
    if (WORLD->level_idx == 0x9c || LevelTimer.time_elapsed > 0.5f) {
        MoveSplinePosition(&fireSplinePos, fireSpeedScale * (FRAMETIME * FireDeltaPosition));
    }
    MoveSplinePosition(&fireBackPos, -(FRAMETIME * FireDeltaPosition));
    if (NuFloatRand(&GAMERAND) > 0.95f) {
        switch ((int)(NuFloatRand(&GAMERAND) * 3.0f)) {
            case 0:
                PlaySfx("exp_asteroid", &fireSplinePos.position);
                break;
            case 1:
                PlaySfx("explode_SDest", &fireSplinePos.position);
                break;
            case 2:
                PlaySfx("explode_SDG", &fireSplinePos.position);
                break;
            default:
                PlaySfx("exp_asteroid", &fireSplinePos.position);
                break;
        }
    }
    PlaySfx("env_lantern_lp", &fireSplinePos.position);
}

void DeathStar2BattleFire_Draw(WORLDINFO *world) {
    NUMTX matrix;
    NUVEC point = v000;
    NUVEC average;
    NUVEC delta;
    SPLINEPOS position;
    float distance;
    u16 yaw = 0;
    u16 pitch = 0;
    position = fireSplinePos;
    while (position.along > 0.0f) {
        NuMtxSetIdentity(&matrix);
        PointAlongSpline(g_unk03707ac0, position.along, &point, &yaw, &pitch, 0);
        AveragePlayerPos(&average, NULL);
        delta.x = point.x - average.x;
        delta.y = point.y - average.y;
        delta.z = point.z - average.z;
        distance = NuVecMagSqr(&delta);
        if (distance < g_unk006463bc) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[118].effect, &point, 33, FRAMETIME, pitch, yaw, 0);
        }
        MoveSplinePosition(&position, -40.0f);
    }
    position = fireBackPos;
    while (position.along < fireSplinePos.along) {
        NuMtxSetIdentity(&matrix);
        PointAlongSpline(g_unk03707ac0, position.along, &point, &yaw, &pitch, 0);
        AveragePlayerPos(&average, NULL);
        delta.x = point.x - average.x;
        delta.y = point.y - average.y;
        delta.z = point.z - average.z;
        distance = NuVecMagSqr(&delta);
        if (distance < g_unk006463bc) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[118].effect, &point, 67, FRAMETIME, pitch, yaw, 0);
        }
        MoveSplinePosition(&position, 40.0f);
    }
    position = fireBackPos;
    while (position.along > 0.0f) {
        NuMtxSetIdentity(&matrix);
        PointAlongSpline(g_unk03707ac0, position.along, &point, &yaw, &pitch, 0);
        AveragePlayerPos(&average, NULL);
        delta.x = point.x - average.x;
        delta.y = point.y - average.y;
        delta.z = point.z - average.z;
        distance = NuVecMagSqr(&delta);
        if (distance < g_unk006463bc) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[118].effect, &point, 33, FRAMETIME, pitch, yaw, 0);
        }
        MoveSplinePosition(&position, -40.0f);
    }
}

extern "C" void setCollision_SlowDownMul(GAMEOBJECT *object) {
    if (object != NULL && (object->player_index == 0 || object->player_index == 1)) {
        object->velocity = v000;
        slowDownTimer[object->player_index] = 3.0f;
    }
}

extern "C" float getCollision_SlowDownMul(GAMEOBJECT *object) {
    if (object != NULL && (object->player_index == 0 || object->player_index == 1)) {
        slowDownTimer[object->player_index] -= FRAMETIME;
        if (slowDownTimer[object->player_index] < 0.0f) {
            slowDownTimer[object->player_index] = 0.0f;
        }
        return (3.0f - slowDownTimer[object->player_index]) * (1.0f / 3.0f);
    }
    return 1.0f;
}

GAMEOBJECT *GetATSTList(int *count) {
    int i;
    for (i = 0; i < melee.creature_count; i++) {
        if (melee.waves[i].character_id == CHARACTER_ATST) {
            *count = 4;
            return melee.waves[i].creatures[0];
        }
    }
    *count = 6;
    return melee.background_creatures[0];
}

extern "C" GAMEOBJECT *NearestATST(MINITROOPERTEAM *team, float *distance) {
    GAMEOBJECT *list;
    GAMEOBJECT *object;
    GAMEOBJECT *nearest = NULL;
    float best = 1.0e9f;
    float squared;
    float x;
    float z;
    int count;
    int i;
    if (Level == 0x48) {
        list = GetATSTList(&count);
        if (list != NULL) {
            *distance = 1.0e9f;
            for (i = 0; i < count; i++) {
                x = list[i].collision_position.x - team->position.x;
                z = list[i].collision_position.z - team->position.z;
                squared = x * x + z * z;
                if (squared < best) {
                    best = squared;
                    nearest = &list[i];
                }
            }
        }
    } else {
        *distance = 1.0e9f;
        object = Obj;
        for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
            if (object->id == CHARACTER_ATST_LOWRES && !(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                x = object->collision_position.x - team->position.x;
                z = object->collision_position.z - team->position.z;
                squared = x * x + z * z;
                if (squared < best) {
                    best = squared;
                    nearest = object;
                }
            }
        }
    }
    *distance = best;
    return nearest;
}

extern "C" void HothBattle_ManageBackgroundCreatures(void) {
    unsigned char types = 0;
    AILOCATORGROUP *group = AILocatorGroupSysFindGroup(WORLD->locator_groups, "spawn");
    AILOCATOR *spawn;
    GAMEOBJECT *object;
    float radius;
    int last;
    int i;
    if (g_unk0066a380 != 0) {
        return;
    }
    for (i = 0; i < melee.creature_count; i++) {
        if (melee.waves[i].character_id == CHARACTER_PROBEDROID) {
            types |= 1;
        } else if (melee.waves[i].character_id == CHARACTER_SPEEDERBIKE_SNOW) {
            types |= 2;
        } else if (melee.waves[i].character_id == CHARACTER_ATST_LOWRES) {
            types |= 4;
        } else if (melee.waves[i].character_id == CHARACTER_ATAT) {
            types |= 8;
        }
    }
    radius = apicharsys->char_data[CHARACTER_PROBEDROID].collision_radius;
    while (aicreature_sets_alive[0] < 5 && (types & 1) == 0) {
        spawn = getSpawnLocator(radius, "spawn");
        if (spawn == NULL) {
            return;
        }
        object = AddDynamicCreature(CHARACTER_PROBEDROID, &spawn->pos, spawn->roty, "Probe", &spawn->pathinfo, NULL, 1, NULL, NULL, 0, 1);
        if (object == NULL) {
            break;
        }
        object->can_shoot_obstructions = 1;
        for (i = 0; i < group->count; i++) {
            if (group->locators[i] == spawn) {
                object->ai_packet.locator = group->locators[i];
                group->owners[i] = object->object_id;
                break;
            }
        }
    }
    last = -1;
    for (i = 5; i >= 0; i--) {
        object = melee.background_creatures[i];
        if (object != NULL) {
            if ((object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && object->dead == 0 && object->creature_set == 3) {
                if (last == -1) {
                    last = i;
                }
            } else if (last == -1) {
                melee.background_creatures[i] = NULL;
            } else {
                melee.background_creatures[i] = melee.background_creatures[last];
                melee.background_creatures[last] = NULL;
                last--;
            }
        }
    }
    radius = apicharsys->char_data[CHARACTER_ATST_LOWRES].collision_radius * 2.0f;
    while (aicreature_sets_alive[2] < 6 && (types & 4) == 0) {
        spawn = getSpawnLocator(radius, "spawn");
        if (spawn == NULL) {
            return;
        }
        melee.background_creatures[last + 1] =
            AddDynamicCreature(CHARACTER_ATST_LOWRES, &spawn->pos, spawn->roty, "rider", &spawn->pathinfo, NULL, 1, NULL, NULL, 0, 3);
        if (melee.background_creatures[last + 1] == NULL) {
            return;
        }
        melee.background_creatures[last + 1]->can_shoot_obstructions = 1;
        for (i = 0; i < group->count && melee.background_creatures[last + 1] != NULL; i++) {
            if (group->locators[i] == spawn) {
                melee.background_creatures[last + 1]->ai_packet.locator = group->locators[i];
                group->owners[i] = melee.background_creatures[last + 1]->object_id;
                break;
            }
        }
        last++;
    }
}

extern "C" int SpawnMeleeCreatureType(int type) {
    int index;
    int slot;
    int attempts;
    float radius;
    AILOCATOR *locator;
    GAMEOBJECT *object;
    NUVEC offset;
    radius = apicharsys->char_data[melee.waves[type].character_id].collision_radius;
    for (index = 0; index < melee.waves[type].active_count; index++) {
        if (melee.waves[type].character_id != CHARACTER_ATAT && melee.waves[type].creatures[index] != NULL &&
            melee.waves[type].creatures[index]->offscreen_time > 5.0f) {
            KillGameObject(melee.waves[type].creatures[index], 4);
            melee.waves[type].creatures[index] = NULL;
            melee.waves[type].active_count--;
        }
    }
    while (melee.waves[type].remaining_count > melee.waves[type].active_count && melee.waves[type].active_count < 4) {
        attempts = 50;
        slot = -1;
        locator = NULL;
        for (index = 0; index < 4 && slot == -1; index++) {
            if (melee.waves[type].creatures[index] == NULL) {
                slot = index;
            }
        }
        if (slot == -1) {
            return 0;
        }
        if (melee.waves[type].character_id == CHARACTER_ATAT) {
            if (melee.waves[type].active_count == 0) {
                object = GetNamedGameObject(WORLD->ai_sys, "ATAT_EDIT");
                melee.waves[type].creatures[slot] = object;
                if (object != NULL && object->dead == 0 && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
                    melee.waves[type].active_count++;
                    continue;
                }
                melee.waves[type].creatures[slot] = NULL;
            }
            locator = NULL;
        }
        while (locator == NULL && attempts > 0) {
            attempts--;
            locator = getSpawnLocator(5.0f, "spawn");
            if (locator != NULL) {
                if ((OnOrInsidePlane(&locator->pos, &g_unk03735c40[1].point, &g_unk03735c40[1].normal, NULL, 0.5f, NULL) != 0 &&
                     OnOrInsidePlane(&locator->pos, &g_unk03735c40[2].point, &g_unk03735c40[2].normal, NULL, 0.5f, NULL) != 0) ||
                    (OnOrInsidePlane(&locator->pos, &g_unk03735c40[1].point, &g_unk03735c40[1].normal, NULL, 2.5f, NULL) == 0 &&
                     OnOrInsidePlane(&locator->pos, &g_unk03735c40[2].point, &g_unk03735c40[2].normal, NULL, 2.5f, NULL) == 0)) {
                    locator = NULL;
                }
            }
        }
        if (locator == NULL) {
            return 0;
        }
        offset.y = offset.z = 0.0f;
        offset.x = (NuFloatRand(&GAMERAND) + 1.0f) * radius * 8.0f;
        NuVecRotateY(&offset, &offset, qrand());
        NuVecAdd(&offset, &offset, &locator->pos);
        if (melee.waves[type].character_id == CHARACTER_ATAT) {
            object = AddDynamicCreature(melee.waves[type].character_id, &locator->pos, locator->roty, melee.waves[type].name,
                                        &locator->pathinfo, NULL, 1, NULL, NULL, 0, 0);
        } else {
            object = AddDynamicCreature(melee.waves[type].character_id, &offset, locator->roty, melee.waves[type].name, &locator->pathinfo,
                                        NULL, 1, NULL, NULL, 0, 0);
        }
        if (object == NULL) {
            return 0;
        }
        melee.waves[type].creatures[slot] = object;
        melee.waves[type].active_count++;
        object->ai_packet.locator = locator;
    }
    return 1;
}

void HothBattleE_Init(WORLDINFO *world) {
    int count;
    InitMiniSnowTroopers(world);
    memset(&melee, 0, sizeof(melee));
    g_unk00669c58 = 0;
    g_unk006463b8 = 0;
    g_unk00669c59 = 1;
    g_unk00669c5a = 0;
    g_unk006463b9 = -1;
    g_unk00669c5c = 0.0f;
    count = NuSpecialFind(world->current_gscn, &LevHSpecial[0], "minifig_1_1", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[1], "minifig_1_2", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[2], "minifig_1_3", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[3], "minifig_2_1", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[4], "minifig_2_2", 1);
    count += NuSpecialFind(world->current_gscn, &LevHSpecial[5], "minifig_2_3", 1);
    if (count == 6) {
        hothtroopers = LevHSpecial;
    }
    HothBattle_ManageBackgroundCreatures();
}

extern "C" int HothBattle_StartNewWave(void) {
    i16 models[4];
    char counts[4];
    int type;
    if (g_unk00669c59 != 0) {
        switch (g_unk006463b8) {
            case 1:
                melee.waves[0].character_id = CHARACTER_PROBEDROID;
                melee.waves[0].initial_count = melee.waves[0].remaining_count = 11;
                NuStrCpy(melee.waves[0].name, "Probe");
                melee.creature_count = 1;
                break;
            case 2:
                melee.waves[0].character_id = CHARACTER_ATST_LOWRES;
                melee.waves[0].initial_count = melee.waves[0].remaining_count = 11;
                NuStrCpy(melee.waves[0].name, "rider");
                melee.creature_count = 1;
                break;
            case 3:
                melee.waves[0].character_id = CHARACTER_ATAT;
                melee.waves[0].initial_count = melee.waves[0].remaining_count = 2;
                NuStrCpy(melee.waves[0].name, "ATAT");
                melee.creature_count = 1;
                break;
            case 4:
                melee.waves[0].character_id = CHARACTER_PROBEDROID;
                melee.waves[0].initial_count = melee.waves[0].remaining_count = 4;
                NuStrCpy(melee.waves[0].name, "Probe");
                melee.waves[1].character_id = CHARACTER_ATST_LOWRES;
                melee.waves[1].initial_count = melee.waves[1].remaining_count = 6;
                NuStrCpy(melee.waves[1].name, "rider");
                melee.waves[2].character_id = CHARACTER_ATAT;
                melee.waves[2].initial_count = melee.waves[2].remaining_count = 1;
                NuStrCpy(melee.waves[2].name, "ATAT");
                melee.creature_count = 3;
                break;
        }
    }
    g_unk00669c59 = 0;
    if (MiniCutCam != 0) {
        return 0;
    }
    for (type = 0; type < melee.creature_count; type++) {
        models[type] = melee.waves[type].character_id;
        counts[type] = melee.waves[type].remaining_count;
        SpawnMeleeCreatureType(type);
    }
    return 1;
}

extern "C" void HothBattleE_UpdateWave(void) {
    int pending = 0;
    int type;
    int wave;
    int i;
    char state[16];
    GAMEOBJECT *object;
    AIANTINODE *node;
    int count;
    if (g_unk00669c58 != g_unk006463b8) {
        if (g_unk006463b9 == -1) {
            if (g_unk00669c5c < 5.0f && g_unk006463b8 != 1) {
                g_unk00669c5c += FRAMETIME;
                return;
            }
            if (g_unk006463b8 == 5) {
                memset(&melee, 0, sizeof(melee));
                if (IsSRHacked4() != 0) {
                    g_unk00669c58 = 0;
                    g_unk006463b8 = 1;
                    return;
                }
                if (FreePlay != 0) {
                    CompleteLevel(WORLD);
                } else {
                    GoToNewLevel(0x49);
                }
            }
            g_unk00669c5c = 0.0f;
            sprintf(state, "CamCut_%d", g_unk006463b8);
            if (AIScriptSetBaseScriptStateByName(&WORLD->script_processors[0], state) != 0) {
                AIScriptProcess(WORLD->ai_sys, NULL, NULL, &WORLD->script_processors[0], FRAMETIME);
            }
            g_unk006463b9 = 0;
            g_unk00669c5c = 0.0f;
            g_unk00669c59 = 1;
            pending = 1;
        } else if (g_unk006463b9 == 0) {
            if (MiniCutCam != 0) {
                g_unk006463b9 = 1;
            }
        } else if (g_unk006463b9 > 0) {
            if (MiniCutCam == 0) {
                if (g_unk006463b9 == 1) {
                    object = Obj;
                    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
                        if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                            (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && object->id != CHARACTER_ATAT &&
                            object->player_index == -1 && (object->character_data->model_flags & 4) != 0) {
                            KillGameObject(object, 4);
                        }
                    }
                    memset(melee.background_creatures, 0, sizeof(melee.background_creatures));
                    g_unk006463b9 = 2;
                }
                if (HothBattle_StartNewWave() == 0) {
                    return;
                }
                g_unk006463b9 = -1;
                g_unk00669c58 = g_unk006463b8;
                pending = 1;
            }
        }
    }
    for (type = 0; type < melee.creature_count; type++) {
        SpawnMeleeCreatureType(type);
    }
    HothBattle_ManageBackgroundCreatures();
    if (g_unk00669c58 == 3 && melee.waves[0].creatures[0] != NULL && melee.waves[0].creatures[1] != NULL) {
        node = AIAntinodeCreateSingleFrame(&melee.waves[0].creatures[0]->position, melee.waves[0].creatures[type]->bounds_radius * 3.0f);
        node->ignore_mask = ~(1 << melee.waves[0].creatures[1]->object_id);
        node = AIAntinodeCreateSingleFrame(&melee.waves[0].creatures[1]->position, melee.waves[0].creatures[type]->bounds_radius * 3.0f);
        node->ignore_mask = ~(1 << melee.waves[0].creatures[0]->object_id);
    }
    for (wave = 0; wave < 4; wave++) {
        count = 0;
        for (i = 0; i < 4; i++) {
            object = melee.waves[wave].creatures[i];
            if (object != NULL) {
                if ((object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && object->dead == 0) {
                    count++;
                } else {
                    melee.waves[wave].active_count--;
                    melee.waves[wave].remaining_count--;
                    melee.waves[wave].creatures[i] = NULL;
                    PlaySfxAndSetPitch("TrueJedi_100pc", NULL, 1.5f);
                }
            }
        }
        if (melee.waves[wave].active_count != count) {
            melee.waves[wave].active_count = count;
        }
        if (melee.waves[wave].remaining_count > 0) {
            pending = 1;
        }
    }
    if (MiniCutCam == 0 && pending == 0 && g_unk0066a380 == 0 && g_unk006463b8 == g_unk00669c58) {
        g_unk006463b8++;
    }
}

void HothBattleE_Update(WORLDINFO *world) {
    UpdateMiniSnowTroopers(world);
    HothBattleE_UpdateWave();
}

GAMEPAD GamePad[64];
static NUPAD *g_unk00669c68; /* the pad that was read last */
static int g_unk00669c6c;    /* the pads are read in any state of the game */
static unsigned char g_unk00669c70;
static float g_unk0370fd00[2];
static u16 g_unk0370fd08[2];
static float g_unk0370fd10[2];
static u16 g_unk0370e4e8[2];

void ClearGamePadDB(void) {
    GamePad[0].bound_pad->paddata_db = 0;
    GamePad[1].bound_pad->paddata_db = 0;
}

extern "C" void InitPads(void) {
    memset(GamePad, 0, sizeof(GamePad));
}

extern "C" int NoPad(int index, int ready) {
    int menu;
    if ((ready != 0 && !GamePad[index].input_ready) || GamePad[index].bound_pad->valid) {
        return 0;
    }
    menu = GetMenuID();
    if (menu == 2 || menu == 0x10) {
        return 0;
    }
    return 1;
}

extern "C" int ReadPad(int port) {
    GAMEPAD *gamepad = &GamePad[port];
    NUPAD *pad = gamepad->bound_pad;
    int mode;
    float x;
    float y;
    if (newgamecam != 0) {
        mode = 1;
    } else if (WORLD != NULL && WORLD->area_index == 0x1c && g_unk03735f0c == 4) {
        mode = 1;
    } else if (g_unk00669c6c != 0 || WORLD == NULL || WORLD->level_idx == 0xb1 || WORLD->level_idx == 0xb3 ||
               (WORLD->current_level != NULL && (WORLD->current_level->flags & LEVEL_STATUS) != 0) || WORLD->level_idx == 0xb2) {
        mode = 2;
    } else {
        mode = 1;
        if (port < PLAYERCOUNT && Player[port] != NULL) {
            mode = 2;
            if (!(Player[port]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                mode = 3;
            }
        }
    }
    gamepad->left_held = 0;
    gamepad->left_pressed = 0;
    gamepad->right_held = 0;
    gamepad->right_pressed = 0;
    gamepad->buttons_held = 0;
    gamepad->buttons_pressed = 0;
    if (pad == NULL || NuPadRead(pad, 0) == 0) {
        if (mode != 1) {
            mode = 0;
        }
    } else if (mode != 1) {
        if (mode == 3) {
            gamepad->buttons_pressed |= pad->paddata_db & PADBIT_START;
        } else {
            gamepad->left_held = 0;
            x = pad->l_alg_x - 127.5f;
            if (x < -85.0f) {
                gamepad->left_held = PADBIT_LEFT;
            } else if (x > 85.0f) {
                gamepad->left_held = PADBIT_RIGHT;
            }
            y = pad->l_alg_y - 127.5f;
            if (y < -85.0f) {
                gamepad->left_held |= PADBIT_UP;
            } else if (y > 85.0f) {
                gamepad->left_held |= PADBIT_DOWN;
            }
            gamepad->left_pressed = (gamepad->left_previous ^ gamepad->left_held) & gamepad->left_held;
            gamepad->left_previous = gamepad->left_held;
            gamepad->right_held = 0;
            x = pad->r_alg_x - 127.5f;
            if (x < -85.0f) {
                gamepad->right_held = PADBIT_LEFT;
            } else if (x > 85.0f) {
                gamepad->right_held = PADBIT_RIGHT;
            }
            y = pad->r_alg_y - 127.5f;
            if (y < -85.0f) {
                gamepad->right_held |= PADBIT_UP;
            } else if (y > 85.0f) {
                gamepad->right_held |= PADBIT_DOWN;
            }
            gamepad->right_pressed = (gamepad->right_previous ^ gamepad->right_held) & gamepad->right_held;
            gamepad->right_previous = gamepad->right_held;
            gamepad->input_ready = 1;
            gamepad->buttons_held = pad->paddata;
            gamepad->buttons_pressed = pad->paddata_db;
            g_unk00669c68 = gamepad->bound_pad;
        }
    }
    return mode;
}

extern "C" void ReadPads(void) {
    int port;
    for (port = 0; port < 2; port++) {
        ReadPad(port);
    }
    g_unk00669c6c = 0;
}

/* Pauses the game when the pad of a player is gone. */
static void FUN_00467e50(int index) {
    if (Paused == 0 && NoPad(index, 1) != 0 && g_unk006439cc == -1 && new_level == -1 && Fade == -0.1f && editor_active == 0 &&
        newgamecam == 0 && MiniCutCam == 0 && (WORLD->area_index != 0x1c || g_unk03735f0c != 4) &&
        (WORLD->area == NULL || (WORLD->area->flags & 2) == 0) &&
        (WORLD->current_level == NULL || (WORLD->current_level->flags & 0x20) == 0) && GetMenuID() == -1 &&
        (CUTSTOPGAME == 0 || CutSkippable(CutStopInfo) != 0) && CutSceneWaiting == 0) {
        PauseGame(index);
    }
}

extern "C" void DoInput(void) {
    int mode[2];
    int changed;
    int i;
    NUPAD *pad;
    GAMEOBJECT *object;
    if (memcard_autosaveenabled != 0 && memcard_autosavedisabled != 0 && (WORLD->area == NULL || (WORLD->area->flags & 2) == 0) &&
        g_unk006439cc == -1 && new_level == -1 && Fade == -0.1f && editor_active == 0 && newgamecam == 0 &&
        (WORLD->area_index != 0x1c || g_unk03735f0c != 4) && (CUTSTOPGAME == 0 || CutSkippable(CutStopInfo) != 0) && MiniCutCam == 0 &&
        CutSceneWaiting == 0) {
        if (GameMenu[GameMenuLevel].menu != -1 && MenuInMemoryCard() == 0) {
            NewMenu(0x3f3, 0, -1);
        } else if (Paused == 0) {
            for (i = 0; i < 2; i++) {
                if (Player[i] != NULL && (Player[i]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                    PauseGame(i);
                    break;
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        mode[i] = ReadPad(i);
    }
    changed = PlayersDropInOut();
    for (i = 0; i < 2; i++) {
        object = Player[i];
        pad = GamePad[i].bound_pad;
        if (newgamecam != 0 || (WORLD != NULL && WORLD->area_index == 0x1c && g_unk03735f0c == 4)) {
            continue;
        }
        if (mode[i] == 0 || mode[i] == 1) {
            if (object != NULL && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && MiniCutCam == 0) {
                FUN_00467e50(i);
            }
        } else if (changed == 0) {
            if (object != NULL && (!(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || object->player.character_context == 0x24)) {
                continue;
            }
            if ((pad->paddata_db & PADBIT_START) && object != NULL && g_unk006439cc == -1 && new_level == -1 && Fade == -0.1f &&
                editor_active == 0 && GameTimer.time_elapsed > 0.0f && WORLD->level_idx != 0xb1) {
                if (Paused == 0 && GameMenu[GameMenuLevel].menu == -1 && CutSceneWaiting == 0 &&
                    (CUTSTOPGAME == 0 || CutSkippable(CutStopInfo) != 0) && MiniCutCam == 0 && apisave_6c956c == 0 &&
                    !(apisave_6c9574 > 0.0f) && !(apisave_6c9570 > 0.0f) && g_unk036f60d0 > 0) {
                    PauseGame(i);
                    changed = 1;
                } else if (Paused != 0 && (pause_i_pad == -1 || i == pause_i_pad) && g_unk00669c70 == 0) {
                    ResumeGame(1);
                    RestoreOptions();
                }
            }
        }
    }
}

extern "C" float PadRotate(GAMEOBJECT *object) {
    GAMEPAD *pad;
    int index;
    int current_delta;
    int previous_delta;
    float turn;
    if (object == Player[0]) {
        index = 0;
    } else if (object == Player[1]) {
        index = 1;
    } else {
        return 0.0f;
    }
    pad = object->player.pad;
    if (pad->input_magnitude != 0.0f && g_unk0370fd10[index] != 0.0f && g_unk0370fd00[index] != 0.0f) {
        current_delta = RotDiff(g_unk0370e4e8[index], pad->input_angle);
        previous_delta = RotDiff(g_unk0370fd08[index], g_unk0370e4e8[index]);
        if ((current_delta < 0 && previous_delta < 0 && current_delta > -0x2000 && previous_delta > -0x2000) ||
            (current_delta > 0 && previous_delta > 0 && current_delta < 0x2000 && previous_delta < 0x2000)) {
            turn = current_delta * (1.0f / 65536.0f);
            return turn / FRAMETIME;
        }
    }
    return 0.0f;
}

void GenericForceFieldSfxUpdate(NUHSPECIAL *special, unsigned char *off) {
    NUVEC *position;
    if (*off == 0 && NuSpecialExistsFn(special) != 0) {
        position = NuSpecialGetDrawPos(special);
        if (NuSpecialGetVisibilityFn(special) != 0) {
            PlaySfx("ffield", position);
        } else {
            PlaySfx("ffieldoff", position);
            *off = 1;
        }
    }
}

/* Marks the chains that are done already when the room is entered. */
static void FUN_00468420(void) {
    unsigned char done = 0;
    int index;
    LevChainCounterDone = done;
    for (index = 0; index < LevChainCounterCount; index++) {
        if (WORLD->chain_phase[LevChainCounter[index].chain] >= LevChainCounter[index].phase) {
            LevChainCounter[index].done = 1;
            done++;
        } else {
            LevChainCounter[index].done = 0;
        }
    }
    LevChainCounterDone = done;
}

static void LevUpdateChainCounter(int red, int green, int blue, int pickup) {
    int index;
    OBSTACLE *obstacle;
    if ((pickup == -1 || LevPickup[pickup] == 0) && LevChainCounterDone < LevChainCounterCount) {
        for (index = 0; index < LevChainCounterCount; index++) {
            if (LevChainCounter[index].done == 0 && WORLD->chain_phase[LevChainCounter[index].chain] >= LevChainCounter[index].phase) {
                LevChainCounterDone++;
                obstacle = LevGizObst[LevChainCounter[index].obstacle];
                LevChainCounter[index].done = 1;
                if (obstacle != NULL) {
                    AddGameMsgCount(&obstacle->position, LevChainCounterDone, LevChainCounterCount, red, green, blue);
                }
            }
        }
    }
}

extern "C" GAMEOBJECT *PlatIDBelongsToLevVehicle(int platform) {
    int index;
    for (index = 0; index < LevVehicleCount; index++) {
        if (LevVehicle[index].object != NULL && LevVehicle[index].platform == platform) {
            return LevVehicle[index].object;
        }
    }
    return NULL;
}

extern "C" void ResetLevVehicleHSpecials(void) {
    GAMEOBJECT *object = Obj;
    int index;
    for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
        if (object->flags_1fc_bit_0) {
            object->level_object_index = -1;
        }
    }
    for (index = 0; index < LevVehicleCount; index++) {
        LevVehicle[index].object = NULL;
        if (LevVehicle[index].character != -1 && LevVehicle[index].platform != -1) {
            object = FindGameObject(LevVehicle[index].character, 0, 1, 0, 1);
            if (object != NULL) {
                object->level_object_index = LevVehicle[index].platform;
                LevVehicle[index].object = object;
            }
        }
    }
}

extern "C" void UpdateLevVehicleHSpecials(void) {
    LEVVEHICLE *vehicle;
    GAMEOBJECT *object;
    NUMTX *matrix;
    float bounce;
    int visible;
    int index;
    int other;
    for (index = 0; index < LevVehicleCount; index++) {
        vehicle = &LevVehicle[index];
        if (vehicle->character != -1) {
            object = Obj;
            visible = 0;
            for (other = 0; other < HIGHGAMEOBJECT; other++, object++) {
                if (object->flags_1fc_bit_0 && object->character && object->dead == 0 && object->level_object_index == vehicle->platform) {
                    matrix = NuSpecialGetDrawMtx(&vehicle->special);
                    if (matrix != NULL) {
                        *matrix = object->transform;
                        bounce = GameTimer.time_elapsed * 2.0f;
                        if (bounce < 1.0f) {
                            matrix->_31 -= 1.0f - bounce;
                        }
                        NuSpecialUpdate(&vehicle->special);
                    }
                    visible = 1;
                    break;
                }
            }
            NuSpecialSetVisibility(&vehicle->special, visible);
        }
    }
}

extern "C" void InitLevChainChar(int chain, char *name) {
    if (LevChainCharCount < 3 && NuStrLen(name) < 0x1f) {
        LevChainChar[LevChainCharCount].chain = chain;
        NuStrCpy(LevChainChar[LevChainCharCount].name, name);
        LevChainCharCount++;
    }
}

extern "C" void ResetUpdateLevChainChars(void) {
    GAMEOBJECT *object;
    int index;
    for (index = 0; index < LevChainCharCount; index++) {
        if (ObstacleChain_GetPhase(WORLD, LevChainChar[index].chain) != -1) {
            object = GetNamedGameObject(WORLD->ai_sys, LevChainChar[index].name);
            if (object != NULL && (((u64)1 << object->ai_packet.creatdataix) & WORLD->level_progress->activated_creatures) == 0) {
                DeactivateCharacter(LevChainChar[index].name);
            }
        }
    }
}

extern "C" int UpdateLevChainChar(int chain) {
    GAMEOBJECT *object;
    OBSTACLE *obstacle;
    NUHSPECIAL special;
    NUVEC position;
    int index;
    for (index = 0; index < LevChainCharCount; index++) {
        if (LevChainChar[index].chain == chain) {
            object = GetNamedGameObject(WORLD->ai_sys, LevChainChar[index].name);
            if (object != NULL && (((u64)1 << object->ai_packet.creatdataix) & WORLD->level_progress->activated_creatures) == 0) {
                object = ActivateCharacter(LevChainChar[index].name, 0, 0);
                if (object != NULL) {
                    WORLD->level_progress->activated_creatures |= (u64)1 << object->ai_packet.creatdataix;
                }
            }
            switch (WORLD->level_idx) {
                case 0x60:
                    obstacle = Obstacle_Find(WORLD, "Tractor_done");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "Trailer_Ramp");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 1);
                    }
                    break;
                case 0xf:
                    if (object != NULL) {
                        if (chain != 0x32) {
                            NuSpecialFind(WORLD->current_gscn, &special, "speeder_move01", 1);
                        } else {
                            NuSpecialFind(WORLD->current_gscn, &special, "speeder_move02", 1);
                        }
                        position = *(NUVEC *)&NuSpecialGetDrawMtx(&special)->_30;
                        object->position = position;
                        object->ai_update_position = position;
                        object->velocity.y = 0.0f;
                    }
                    break;
                case 3:
                    obstacle = Obstacle_Find(WORLD, "van_end1");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "van_end2");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "van_end3");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "van_end4");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    break;
            }
            return 1;
        }
    }
    return 0;
}

extern "C" int FindLevel(char *name, int area) {
    int index;
    if (NuStrICmp(name, "map") == 0) {
        return area != -1 ? -1 : 0xb0;
    }
    for (index = 0; index < 180; index++) {
        if ((area == -1 || LDataList[index].area_index == area) && NuStrICmp(LDataList[index].name, name) == 0) {
            return index;
        }
    }
    return -1;
}

extern "C" int IsCategory(GAMEOBJECT *object, int category) {
    if ((object->character_data->model_flags & CharCategory[category].model_flags) == CharCategory[category].model_flags &&
        object->id != 0xa2 && object->id != 0xa3 &&
        ((CharCategory[category].model_flags & CHARACTER_MODEL_JEDI) == 0 ||
         (object->id != 0x37 && object->id != 0x3b && object->id != 0xbd))) {
        return 1;
    }
    return 0;
}

static int FUN_00468b30(int character) {
    if (character == 0x7c) {
        return 0;
    }
    if ((g_unk037135c0[character].flags & CHARACTER_GAME_ALREADY_GOT_HAT) != 0) {
        return 0;
    }
    if (CanPullLevers(character) != 0) {
        return 1;
    }
    return 0;
}

/* Whether a character of the list is of the kind (and can pull levers). */
static int InModelListFlags(APICHARACTERMODELLIST *list, unsigned int flags, int levers) {
    int id;
    int collection;
    if (list != NULL) {
        for (; list->model_id != -1; list++) {
            if (Collected(list->model_id) != 0) {
                id = list->model_id;
                if ((CDataList[id].model_flags & flags) == flags && id != 0xa2 && id != 0xa3) {
                    collection = g_unk037135c0[id].collect_index;
                    if ((collection == -1 || MasterCollection.items[collection].kind != 4) &&
                        ((flags & CHARACTER_MODEL_JEDI) == 0 || (id != 0x37 && id != 0x3b && id != 0xbd)) &&
                        (levers == 0 || FUN_00468b30(id) != 0)) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* A character of the kind that the player has, at random; -1 without one. */
static int RandomIDFromFlags(unsigned int flags, int levers, APICHARACTERMODELLIST *list) {
    int ids[CHARCOUNT];
    int count = 0;
    int id;
    int collected;
    int collection;
    for (id = 0; id < CHARCOUNT; id++) {
        if (list != NULL && InModelList(list, id, NULL) != 0) {
            continue;
        }
        if (CDataList[id].game_character == &g_unk0063c9d0 || CDataList[id].move_fn == Move_DEFAULT) {
            continue;
        }
        if ((CDataList[id].model_flags & flags) != flags && ((flags & CHARACTER_MODEL_BOUNTY_HUNTER) == 0 || id != 0x7c)) {
            continue;
        }
        collected = Collected(id);
        if (collected == 0) {
            continue;
        }
        if (collected == 4 && (Old_Game.header_00 != 0 || g_unk006439d2 == 0)) {
            continue;
        }
        if (id == 0xa2 || id == 0xa3) {
            continue;
        }
        collection = g_unk037135c0[id].collect_index;
        if (collection != -1 && MasterCollection.items[collection].kind == 4) {
            continue;
        }
        if ((flags & CHARACTER_MODEL_JEDI) != 0 && (id == 0x37 || id == 0x3b || id == 0xbd)) {
            continue;
        }
        if (levers != 0 && FUN_00468b30(id) == 0) {
            continue;
        }
        ids[count++] = id;
    }
    if (count > 0) {
        if (count > 1) {
            return ids[qrand() / (0xffff / count + 1)];
        }
        return ids[0];
    }
    return -1;
}

/* The vehicles that the player has; the first two of them also on their own. */
extern "C" int GetVehicleIDs(i16 *ids, int *first, int *second) {
    int count = 0;
    int index;
    int id;
    if (first != NULL) {
        *first = -1;
    }
    if (second != NULL) {
        *second = -1;
    }
    for (index = 0; index < MasterCollection.grid_count; index++) {
        id = MasterCollection.items[index].id;
        if ((CDataList[id].model_flags & (CHARACTER_MODEL_MINIKIT | CHARACTER_MODEL_VEHICLE)) == CHARACTER_MODEL_VEHICLE &&
            Collected(id) != 0) {
            ids[count] = id;
            count++;
            if (first != NULL) {
                if (*first == -1) {
                    *first = id;
                } else if (second != NULL && *second == -1) {
                    *second = id;
                }
            }
        }
    }
    return count;
}

/* The minikits of the areas that the player has (or all of them), then those of the bonus characters. */
extern "C" int GetMiniKitIDs(int all, i16 *ids, int *area, int *first, int *second) {
    int count = 0;
    int areas = 0;
    int index;
    int id;
    if (area != NULL) {
        *area = -1;
    }
    if (first != NULL) {
        *first = -1;
    }
    if (second != NULL) {
        *second = -1;
    }
    for (index = 0; index < 29; index++) {
        id = AData[index].minikit_id;
        if (id != -1 && (all != 0 || Game.area_save[index].minikit_complete != 0)) {
            areas++;
            if (ids != NULL) {
                ids[count++] = id;
            }
            if (area != NULL && *area == -1) {
                *area = index;
            }
            if (first != NULL) {
                if (*first == -1) {
                    *first = id;
                } else if (second != NULL && *second == -1) {
                    *second = id;
                }
            }
        }
    }
    if (ids != NULL) {
        for (index = 0; index < 22; index++) {
            id = g_unk0064c830[index];
            if (id != -1 && (all != 0 || g_unk03711030[index].complete != 0)) {
                ids[count++] = id;
            }
        }
        ids[count] = -1;
    }
    return areas;
}

/* Adds a character to the ones of the area. */
static int FUN_00468f90(int character) {
    int index;
    if (character != -1 && FreePlayCharacterCount < 0x30) {
        if (FreePlayCharacterCount < 2) {
            FreePlayPlayers[FreePlayCharacterCount] = character;
        }
        for (index = 0; index < FreePlayCharacterCount; index++) {
            if (FreePlayCharacters[index].model_id == character) {
                return 0;
            }
        }
        FreePlayCharacters[FreePlayCharacterCount].model_id = character;
        FreePlayCharacters[FreePlayCharacterCount].count = 1;
        FreePlayCharacterCount++;
        FreePlayCharacters[FreePlayCharacterCount].model_id = -1;
        return 1;
    }
    return 0;
}

/* The characters that the players can change to in free play: the two chosen ones, what the area adds, and one of each
 * category that is still missing. */
extern "C" void MakeFreePlayModelList(int character_1, int character_2, int area) {
    int characters[2];
    i16 minikits[0xe8];
    unsigned int flags;
    i16 *extra;
    int index;
    int id;
    int found;
    FreePlayCharacterCount = 0;
    g_unk03707524 = 0;
    g_unk03707760 = 0;
    if (character_1 == -1) {
        character_1 = -1;
        character_2 = -1;
    }
    characters[0] = character_1;
    characters[1] = character_2;
    if (GAMEDEMO != 0) {
        CollectDemoCharacters();
    }
    flags = AData[area].flags;
    if ((flags & 5) == 5) {
        for (index = 0; index < 2; index++) {
            if (characters[index] != -1) {
                FUN_00468f90(characters[index]);
            }
        }
        GetMiniKitIDs(makefreeplaymodellist, minikits, NULL, NULL, NULL);
        for (index = 0; minikits[index] != -1; index++) {
            FUN_00468f90(minikits[index]);
        }
        if (g_unk0066a258 != 0 || FreePlayCharacterCount == 1) {
            FreePlayPlayers[1] = FreePlayPlayers[0];
        }
        FreePlayPlayers[2] = -1;
    } else if (GAMEDEMO != 0) {
        FUN_00468f90(0xa2);
        FUN_00468f90(0xa3);
        FreePlayPlayers[0] = 0xa2;
        FreePlayCharacterCount = 2;
        FreePlayPlayers[1] = FreePlayPlayers[0];
        FreePlayPlayers[2] = -1;
    } else {
        for (index = 0; index < 2; index++) {
            id = characters[index];
            if (id == -1 && Player[index] != NULL) {
                id = Player[index]->id;
            }
            FUN_00468f90(id);
        }
        if (g_unk0066a258 != 0 || FreePlayCharacterCount == 1) {
            FreePlayPlayers[1] = FreePlayPlayers[0];
            FreePlayPlayers[2] = -1;
        } else {
            FreePlayPlayers[FreePlayCharacterCount] = -1;
        }
    }
    if (area != -1 && AData[area].free_play_characters != NULL) {
        for (extra = AData[area].free_play_characters; *extra != -1; extra++) {
            FUN_00468f90(*extra);
            g_unk03707524++;
        }
    }
    if ((flags & 1) != 0) {
        if ((flags & 4) != 0) {
            if (FreePlayPlayers[1] == -1 || (CDataList[FreePlayPlayers[1]].model_flags & CHARACTER_MODEL_MINIKIT) == 0) {
                FreePlayPlayers[1] = FreePlayPlayers[0];
            }
        } else {
            int vehicles[32] = {0x1f, 0x22, 0x1b, 0x21, 0x20, 0x7b, 0xb1, 0xcc, 0xc1, 6, -1};
            for (index = 0; vehicles[index] != -1; index++) {
                if (Collected(vehicles[index]) != 0 && FUN_00468f90(vehicles[index]) != 0) {
                    g_unk03707760++;
                }
            }
            if (g_unk0066a258 != 0) {
                FreePlayPlayers[1] = FreePlayPlayers[0];
            }
        }
        g_unk0066a258 = 0;
    } else {
        g_unk0066a258 = 0;
        if (GAMEDEMO != 0) {
            for (extra = g_unk00641c78; *extra != -1; extra++) {
                FUN_00468f90(*extra);
                g_unk03707760++;
            }
        } else {
            found = 0;
            for (index = 0; index < 8; index++) {
                if (InModelListFlags(FreePlayCharacters, CharCategory[index].model_flags, 0) == 0) {
                    id = -1;
                    if (found == 0) {
                        id = RandomIDFromFlags(CharCategory[index].model_flags, 1, NULL);
                        if (id != -1) {
                            found = 1;
                        }
                    }
                    if (id == -1) {
                        id = RandomIDFromFlags(CharCategory[index].model_flags, 0, NULL);
                    }
                    if (id != -1) {
                        FUN_00468f90(id);
                        g_unk03707760++;
                    }
                }
            }
            if (InModelListFlags(FreePlayCharacters, CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_ZIPUP, 1) == 0) {
                id = RandomIDFromFlags(CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_ZIPUP, 1, FreePlayCharacters);
                if (id != -1) {
                    FUN_00468f90(id);
                    g_unk03707760++;
                }
            }
        }
    }
}

extern "C" int FindStatusLevel(AREA_DATA *area) {
    int index;
    int level;
    if (area != NULL) {
        level = -1;
        for (index = 0; index < area->level_count; index++) {
            level = area->levels[index];
            if ((LDataList[level].flags & LEVEL_STATUS) != 0) {
                return level;
            }
        }
        if (level != -1) {
            return level;
        }
    }
    return 0xb3;
}

extern "C" void GoToNewLevel(int level) {
    new_level = level;
    grab_screen_image = 1;
    if (waiting_for_level != -1) {
        waiting_for_new_level = 1;
    }
}

static int FUN_00469520(int first, int count) {
    int index;
    for (index = first; count > 0; index++, count--) {
        if (LevForceObj[index] == NULL || (LevForceObj[index]->flags & 0x101) == 0) {
            return 0;
        }
    }
    return 1;
}

static int FinishForce(int lock, int first, int count, float time) {
    int index;
    switch (LevFlag[lock]) {
        case 0:
            if (FUN_00469520(first, count) == 0) {
                return 0;
            }
            for (index = 0; index < count; index++) {
                FUN_00430680(LevForceObj[first + index]);
            }
            if (time <= 0.0f) {
                break;
            }
            LevFlag[lock] = 1;
            return 0;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= time) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    LevFlag[lock] = 2;
    return 1;
}

extern "C" void SetLevPickupFlag(int index) {
    if (index >= 0 && index < 128) {
        LevPickup[index] = 1;
        NewPickupDebris(index);
    }
}

int LevObstFinished(int first, int count, int unknown) {
    for (; count > 0; count--, first++) {
        if (LevGizObst[first] == NULL) {
            return 0;
        }
        if (unknown == 0 || !LevGizObst[first]->unknown_8b_4) {
            if (GameAnimSet_IsAnimationFinished(LevGizObst[first]->anim_set, 0) == 0) {
                if (LevGizObst[first]->chain == -1 || WORLD->chain_phase[LevGizObst[first]->chain] <= LevGizObst[first]->chain) {
                    return 0;
                }
                return 1;
            }
        }
    }
    return 1;
}

static int FinishObst(int lock, int first, int count, float time) {
    switch (LevFlag[lock]) {
        case 0:
            if (LevObstFinished(first, count, 0) == 0) {
                return 0;
            }
            if (time <= 0.0f) {
                break;
            }
            LevFlag[lock] = 1;
            return 0;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= time) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    LevFlag[lock] = 2;
    return 1;
}

extern "C" void FinishObstCompleteLevel(int lock, int first, int count, float time) {
    if (FinishObst(lock, first, count, time) != 0) {
        CompleteLevel(WORLD);
    }
}

extern "C" void FinishObstPlayCutScene(int lock, int first, int count, float time, char *cutscene) {
    if (FinishObst(lock, first, count, time) != 0) {
        NewCutScene(NULL, WORLD, cutscene);
    }
}

static void FinishObstNewLevel(int lock, int first, int count, float time, int level) {
    if (FinishObst(lock, first, count, time) != 0) {
        GoToNewLevel(level);
    }
}

extern "C" int KillBoss(int character, int lock, float time) {
    GAMEOBJECT *object;
    switch (LevFlag[lock]) {
        case 0:
            object = FindGameObject(character, 1, 1, 1, 0);
            if (object == NULL || !object->unknown_dcc_24 || (object->dead == 0 && object->current_hp != 0)) {
                return 0;
            }
            if (time <= 0.0f) {
                break;
            }
            LevFlag[lock] = 1;
            return 0;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= time) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    LevFlag[lock] = 2;
    return 1;
}

/* Chooses which level is behind the door line of the level: the side of it that the position (or the players) is on. */
static int FindDoorTo(NUVEC *position, int level_1, int level_2) {
    NUGSPLINE *line;
    NUVEC *points;
    NUVEC pos;
    line = WORLD->door_line;
    if (line != NULL) {
        if (position != NULL) {
            pos = *position;
        } else if (AveragePlayerPos(&pos, 0) == 0) {
            return 0;
        }
        points = (NUVEC *)line->pts;
        if (InsideLineXZ(pos.x, pos.z, points[0].x, points[0].z, points[1].x, points[1].z) != 0) {
            g_unk0064bb64 = level_1;
            return 1;
        }
        g_unk0064bb64 = level_2;
        return 1;
    }
    return 0;
}

void Titles_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "title", 1);
    LevAlpha = 1.0f;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        LevMtx = *NuSpecialGetDrawMtx(&LevHSpecial[0]);
        NuSpecialSetVisibility(&LevHSpecial[0], 0);
        TitlesStartPosition.x = LevMtx._30;
        TitlesStartPosition.y = 0.0f;
        TitlesStartPosition.z = LevMtx._32 - 0.5f;
    }
    TitlesAlpha = 1.0f;
    if (GAMEDEMO != 0) {
        GAMEDEMO = 1;
    }
    TurnCheatsOff(0);
    if (GAMEDEMO == 0) {
        PlayerID[0] = 0x12;
        PlayerID[1] = 0xca;
    }
}

void Titles_Update(WORLDINFO *world) {
    float target;
    int menu;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        menu = GetMenuID();
        if (menu == -1 || menu == 0 || menu == 2 || menu == 5) {
            target = 1.0f;
        } else {
            target = 0.0f;
        }
        LevAlpha = SeekLinearF(LevAlpha, target, FRAMETIME + FRAMETIME);
    }
    TitlesAlpha = SeekLinearF(TitlesAlpha, 1.0f, FRAMETIME + FRAMETIME);
}

void Titles_Draw(WORLDINFO *world) {
    NUMTX matrix;
    float scale;
    float angle;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && LevAlpha > 0.0f) {
        matrix = LevMtx;
        if (GameTimer.time_elapsed < 4.0f) {
            scale = GameTimer.time_elapsed * 0.25f;
            scale = NU_SIN_LUT((int)(scale * 16384.0f));
            matrix._30 = (LevMtx._30 - TitlesStartPosition.x) * scale + TitlesStartPosition.x;
            matrix._31 = (LevMtx._31 - TitlesStartPosition.y) * scale + TitlesStartPosition.y;
            matrix._32 = (LevMtx._32 - TitlesStartPosition.z) * scale + TitlesStartPosition.z;
        }
        angle = LevAlpha * 16384.0f;
        NuSpecialDrawAtAlpha(&LevHSpecial[0], &matrix, (1.0f - NU_SIN_LUT((int)(angle + 16384.0f))) * newgamealpha * TitlesAlpha);
    }
}

void BlockadeRunnerA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "main_door");
}

static void AddLevChainCounter(int chain, int phase, int obstacle) {
    if (LevChainCounterCount < 4) {
        LevChainCounter[LevChainCounterCount].chain = chain;
        LevChainCounter[LevChainCounterCount].phase = phase;
        LevChainCounter[LevChainCounterCount].obstacle = obstacle;
        LevChainCounterCount++;
    }
}

void BlockadeRunnerB_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "berry");
    LevGizObst[1] = Obstacle_Find(world, "berry_01");
    LevGizObst[2] = Obstacle_Find(world, "berry_02");
    LevGizObst[3] = Obstacle_Find(world, "berry_03");
    AddLevChainCounter(6, 1, 1);
    AddLevChainCounter(7, 1, 2);
    AddLevChainCounter(8, 1, 3);
    InitLevChainChar(0x1c, "towncar_1");
    LevForceObj[0] = FindForceObject(world, "t_small_01_pop", 0);
    LevForceObj[10] = FindForceObject(world, "arm_pop_1_h1", 0);
    LevForceObj[11] = FindForceObject(world, "arm_pop_1_h2", 0);
    LevForceObj[12] = FindForceObject(world, "arm_pop_1_h3", 0);
    LevForceObj[13] = FindForceObject(world, "arm_pop_1_h4", 0);
    LevForceObj[14] = FindForceObject(world, "arm_pop_1_h5", 0);
    LevForceObj[15] = FindForceObject(world, "arm_pop_2_h1", 0);
    LevForceObj[16] = FindForceObject(world, "arm_pop_2_h2", 0);
    LevForceObj[17] = FindForceObject(world, "arm_pop_2_h3", 0);
    LevForceObj[18] = FindForceObject(world, "arm_pop_2_h4", 0);
    LevForceObj[19] = FindForceObject(world, "arm_pop_2_h5", 0);
}

void BlockadeRunnerB_Reset(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    int arm;
    int first = 10;
    int index;
    int part;
    FUN_00468420();
    for (arm = 0; arm < 2; arm++, first += 5) {
        if (FUN_00469520(first, 5) != 0) {
            for (index = 0; index < 5; index++) {
                if (LevForceObj[first + index] != NULL && FindForceBlowUp(world, LevForceObj[first + index], NULL, NULL) != NULL) {
                    LevForceObj[first + index]->flags |= 0x101;
                    BlowUpForceObject(LevForceObj[first + index], 0, -1);
                    NuSpecialSetVisibility(&LevForceObj[first + index]->special, 0);
                }
            }
        } else if (world->chain_phase[4 + arm] == 1) {
            for (index = 0; index < 5; index++) {
                if (LevForceObj[first + index] != NULL) {
                    blowup = FindForceBlowUp(world, LevForceObj[first + index], NULL, NULL);
                    if (blowup != NULL) {
                        ResetForceObjectSingle(LevForceObj[first + index], 1);
                        for (part = 0; part < blowup->part_count; part++) {
                            if ((blowup->parts[part].flags & 2) != 0) {
                                NuSpecialSetVisibility(&blowup->parts[part].special, 0);
                            }
                        }
                        NuSpecialSetVisibility(&LevForceObj[first + index]->special, index == 0);
                    }
                }
            }
        }
    }
}

void BlockadeRunnerB_Update(WORLDINFO *world) {
    LevUpdateChainCounter(0x7f, 0, 0xff, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    if (LevPickup[2] == 0 && FUN_00469520(0, 1) != 0) {
        SetLevPickupFlag(2);
    }
}

void BlockadeRunnerC_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "car_ramp");
    LevGizObst[1] = Obstacle_Find(world, "C3PO_door1");
}

void BlockadeRunnerC_Update(WORLDINFO *world) {
    if (LevPickup[4] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(4);
    }
    if (g_unk03707768 == 0) {
        if (FreePlay != 0 || (player != NULL && player->sock_index == 1) || (player2 != NULL && player2->sock_index == 1)) {
            g_unk03707768 = 1;
        }
    }
}

void BlockadeRunnerD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "C3PO_door1");
    LevGizObst[1] = Obstacle_Find(world, "C3PO_door2");
    LevGizObst[2] = Obstacle_Find(world, "R2_door5");
    LevGizObst[3] = Obstacle_Find(world, "flower_01");
    LevGizObst[4] = Obstacle_Find(world, "flower_02");
    LevGizObst[5] = Obstacle_Find(world, "flower_03");
    AddLevChainCounter(0xb, 1, 3);
    AddLevChainCounter(0xc, 1, 4);
    AddLevChainCounter(0xd, 1, 5);
    LevGizObst[6] = Obstacle_Find(world, "flower");
    LevGizObst[7] = Obstacle_Find(world, "bath");
}

static void PartKill_EjectedCreature(PART *part, int mode) {
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGamePart[index] == part) {
            if (LevGameObject[index] != NULL) {
                KillGameObject(LevGameObject[index], 4);
                LevGameObject[index] = NULL;
            }
            LevGamePart[index] = NULL;
        }
    }
}

static int PartKill_DrawCreature(PART *part) {
    return 0;
}

/* Throws a trooper out of one of the two doors, as a part that a creature moves with. */
static void BlockadeRunnerD_EjectCreature(int door) {
    int characters[4] = {0xf, 0x2b, 0xf, 0x30};
    ADDPART ap;
    NUMTX matrix;
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGamePart[index] == NULL) {
            NuMtxSetTranslation(&matrix, &g_unk00646424[door]);
            LevGameObject[index] =
                AddDynamicCreature(characters[qrand() / 0x4000], &g_unk00646424[door], 0, "default", NULL, NULL, 0, NULL, NULL, 0, 0);
            if (LevGameObject[index] != NULL) {
                LevGameObject[index]->bolts_dont_get_deflected_back = 1;
                LevGameObject[index]->ai_packet.anim_override[0] = 0x8e;
                LevGameObject[index]->ai_packet.anim_override[1] = 5;
                LevGameObject[index]->flags_ef0 |= 0x800000;
                ap = Default_ADDPART;
                ap.mtx = &matrix;
                ap.mom = &g_unk0064643c;
                ap.radius = 0.15f;
                ap.collide_radius = 0.15f;
                ap.gravity = 0.0f;
                ap.hspecial = &WORLD->level_objects[537].special;
                ap.flags = 0x8698;
                ap.CollideFn = PartCollide_3D;
                ap.KillFn = PartKill_EjectedCreature;
                ap.DrawFn = PartKill_DrawCreature;
                ap.frametime = FRAMETIME;
                LevGamePart[index] = AddPart(&ap);
                LevGamePart[index]->life = 30.0f;
                if (LevGamePart[index] == NULL) {
                    KillGameObject(LevGameObject[index], 4);
                    LevGameObject[index] = NULL;
                }
                return;
            }
        }
    }
}

void BlockadeRunnerD_Update(WORLDINFO *world) {
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGameObject[index] != NULL && LevGamePart[index] != NULL) {
            if (LevGamePart[index]->active) {
                LevGameObject[index]->movement_mode = 4;
                LevGameObject[index]->transform = LevGamePart[index]->mtx;
                LevGameObject[index]->position = *(NUVEC *)&LevGameObject[index]->transform._30;
            }
            if (!LevGamePart[index]->active || LevGamePart[index]->KillFn != PartKill_EjectedCreature) {
                KillGameObject(LevGameObject[index], 4);
                LevGameObject[index] = NULL;
            }
        }
    }
    for (index = 0; index < 2; index++) {
        if (LevGizObst[index] != NULL && LevGizObst[index]->anim_set != NULL) {
            switch (LevFlag[index]) {
                case 0:
                    if (GameAnimSet_Playing(LevGizObst[index]->anim_set) != 0) {
                        LevFlag[index] = 1;
                    }
                    break;
                case 1:
                    if (GameAnimSet_GetCurrentFrame(LevGizObst[index]->anim_set, 0) > g_unk00646448) {
                        LevFlag[index] = 2;
                        BlockadeRunnerD_EjectCreature(index);
                    }
                    break;
                case 2:
                    if (GameAnimSet_GetState(LevGizObst[index]->anim_set) == 0) {
                        LevFlag[index] = 0;
                    }
                    break;
            }
        }
    }
    LevUpdateChainCounter(0, 0xff, 0, 3);
    if (LevPickup[3] == 0 && LevObstFinished(6, 1, 0) != 0) {
        SetLevPickupFlag(3);
    }
    if (FreePlay != 0) {
        FinishObstCompleteLevel(2, 2, 1, 1.0f);
    } else {
        FinishObstNewLevel(2, 2, 1, 1.0f, 6);
    }
    if (LevPickup[20] == 0 && LevObstFinished(7, 1, 0) != 0) {
        SetLevPickupFlag(20);
    }
}

void Tatooine_BlownUpBlowUp(BLOWNUP *blown_up) {
    if (blown_up != NULL && blown_up->blowup != NULL && NuStrIStr(blown_up->blowup->name, "womp_gen") != NULL) {
        AddDynamicCreature(0xa1, &blown_up->blowup->position, 0, "spawned_womprat", NULL, NULL, 1, NULL, NULL, 0, 0);
    }
}

void TatooineA_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "pipes_blow_01", 1);
    LevFlag[0] = 0;
}

void TatooineA_Update(WORLDINFO *world) {
    if (NuSpecialGetVisibilityFn(&LevHSpecial[10]) != 0) {
        PlaySfx("env_shower_lp", NuSpecialGetDrawPos(&LevHSpecial[10]));
    }
}

void TatooineDInit(WORLDINFO *world) {
    char *names[7] = {"force_stack_01", "force_stack_02", "platform_01", "platform_02", "platform_03", "zipplat01", NULL};
    int direction;
    int index;
    for (index = 0; index < 88 && names[index] != NULL; index++) {
        NuSpecialFind(world->current_gscn, &LevHSpecial[index], names[index], 1);
    }
    LevForceObj[0] = FindForceObject(world, "chute_null", 0);
    LevPathCnx[0] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat1_a", "plat1_b", &direction);
    LevPathCnx[1] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat2_a", "plat2_b", &direction);
    LevPathCnx[2] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat3_a", "plat3_b", &direction);
    LevPathCnx[3] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat4_a", "plat4_b", &direction);
    LevPathCnx[4] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat4_b", "plat4_c", &direction);
    LevPathCnx[5] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat4_a", "plat4_d", &direction);
    LevPathCnx[6] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat5_a", "plat5_b", &direction);
    LevPathCnx[7] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat6_a", "plat6_b", &direction);
    LevBuildIt[0] = BuildIt_Find(world, "zip2_build");
    LevGizObst[0] = Obstacle_Find(world, "start_lift");
}

void TatooineDUpdate(WORLDINFO *world) {
    int done[88];
    NUINSTANIM *instance;
    NUANIMDATA *anim;
    int index;
    int open;
    if (IsSRHacked1() != 0 && world->chain_phase[6] > 0) {
        ObstacleChain_SetPhase(world, 6, 0, 0);
    }
    for (index = 0; index < 88 && NuSpecialExistsFn(&LevHSpecial[index]) != 0; index++) {
        done[index] = 0;
        instance = NuSpecialGetInstAnim(&LevHSpecial[index]);
        if (instance != NULL) {
            anim = world->current_gscn->instanimdata[instance->anim_ix];
            if (anim != NULL && NuAnimEndFrameOld(anim) <= instance->ltime) {
                done[index] = 1;
            }
        }
    }
    if (LevGizObst[0] != NULL && Obstacle_Finished(LevGizObst[0]) != 0) {
        done[6] = 1;
    }
    if (LevBuildIt[0] != NULL && LevBuildIt[0]->complete != 0) {
        done[7] = 1;
    }
    for (index = 0; index < 16; index++) {
        if (LevPathCnx[index] == NULL) {
            return;
        }
        open = 0;
        switch (index) {
            case 0:
                if (done[0] != 0 && done[1] != 0) {
                    open = 1;
                }
                break;
            case 1:
                if (done[0] != 0 && done[1] != 0 && done[3] != 0) {
                    open = 1;
                }
                break;
            case 2:
                if (done[2] != 0 && done[3] != 0) {
                    open = 1;
                }
                break;
            case 3:
                if (done[2] != 0 && done[5] != 0) {
                    open = 1;
                }
                break;
            case 4:
                if (done[4] != 0 && done[5] != 0) {
                    open = 1;
                }
                break;
            case 5:
                if (done[2] != 0 && done[7] != 0) {
                    open = 1;
                }
                break;
            case 6:
                if (done[4] != 0 && done[6] != 0) {
                    open = 1;
                }
                break;
            case 7:
                if (done[6] != 0) {
                    open = 1;
                }
                break;
        }
        if (open != 0) {
            LevPathCnx[index]->flags[0] &= 0x7fffffff;
            LevPathCnx[index]->flags[1] &= 0x7fffffff;
        } else {
            LevPathCnx[index]->flags[0] |= 0x80000000;
            LevPathCnx[index]->flags[1] |= 0x80000000;
        }
    }
}

void TatooineE_Init(WORLDINFO *world) {
    InitLevVehicle(0xa, "landspeeder_terr");
    InitLevChainChar(0x31, "speeder_1");
    InitLevVehicle(0xa, "landspeeder2_terr");
    InitLevChainChar(0x32, "speeder_2");
    LevForceObj[0] = FindForceObject(WORLD, "mower_final", 0);
    if (LevForceObj[0] != NULL) {
        g_unk00669d84 = NuSpecialGetInstAnim(&LevForceObj[0]->special);
    }
    LevGizObst[0] = Obstacle_Find(world, "end_loader");
    g_unk0370e06c[0] = AIPathFindLocator(world->ai_sys, "SpeederReset");
}

void TatooineE_Reset(WORLDINFO *world) {
    GAMEOBJECT *object = FindGameObject(0xa, 0, 1, 1, 0);
    NUVEC *position;
    if (object != NULL && g_unk0370e06c[0] != NULL) {
        position = &g_unk0370e06c[0]->pos;
        object->position = *position;
        object->ai_update_position = *position;
    }
}

void TatooineBInit(WORLDINFO *world) {
    char name[32];
    int found = 0;
    int index;
    int obstacle;
    int special;
    int force;
    LevSfxId[0] = GetSfxId("conveyorlp");
    for (index = 0; index < world->tube_count; index++) {
        if (NuStrCmp(world->tubes[index].name, "tube1") == 0) {
            g_unk03706590[0] = &world->tubes[index];
            found++;
        } else if (NuStrCmp(world->tubes[index].name, "tube2") == 0) {
            g_unk03706590[1] = &world->tubes[index];
            found++;
        } else if (NuStrCmp(world->tubes[index].name, "tube3") == 0) {
            g_unk03706590[2] = &world->tubes[index];
            found++;
        }
        if (found == 3) {
            break;
        }
    }
    obstacle = 0;
    LevGizObst[obstacle++] = Obstacle_Find(world, "R2_opendoor2");
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_t%d", index);
        LevGizObst[obstacle++] = Obstacle_Find(world, name);
    }
    memset(name, 0, sizeof(name));
    for (index = 0; index < 5; index++) {
        sprintf(name, "corrlight_0%d", index + 1);
        LevGizObst[obstacle++] = Obstacle_Find(world, name);
    }
    LevGizObst[obstacle++] = Obstacle_Find(world, "r2_cover");
    if (LevGizObst[obstacle - 1] != NULL) {
        Obstacle_SetToStart(LevGizObst[obstacle - 1]);
        Obstacle_Lock(NULL, LevGizObst[obstacle - 1]);
    }
    LevGizObst[obstacle++] = Obstacle_Find(world, "R2_pan2");
    LevGizObst[obstacle++] = Obstacle_Find(world, "main_gate_open");
    LevGizObst[obstacle] = Obstacle_Find(world, "mgate_handle1c");
    LevGizObst[obstacle + 1] = Obstacle_Find(world, "mgate_handle2c");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "repulsor1", 1);
    g_unk0066a25c = NuSpecialGetDrawMtx(&LevHSpecial[0])->_31;
    for (index = 1; index <= 3; index++) {
        sprintf(name, "cage%d_greenlight", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[index], name, 1);
    }
    for (index = 1; index <= 3; index++) {
        sprintf(name, "cage%d_redlight", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[3 + index], name, 1);
    }
    NuSpecialSetVisibility(&LevHSpecial[1], 0);
    NuSpecialSetVisibility(&LevHSpecial[2], 0);
    NuSpecialSetVisibility(&LevHSpecial[3], 0);
    NuSpecialSetVisibility(&LevHSpecial[4], 1);
    NuSpecialSetVisibility(&LevHSpecial[5], 1);
    NuSpecialSetVisibility(&LevHSpecial[6], 1);
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_so%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[6 + index], name, 1);
    }
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_sp%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[14 + index], name, 1);
    }
    sprintf(name, "repulsorlights");
    NuSpecialFind(world->current_gscn, &LevHSpecial[23], name, 1);
    sprintf(name, "repulsor_particle");
    NuSpecialFind(world->current_gscn, &LevHSpecial[24], name, 1);
    special = 25;
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_t%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    g_unk037072e0[0] = 0;
    g_unk037072e0[1] = 0;
    g_unk037072e0[2] = 0;
    g_unk037072e0[3] = 0;
    force = 0;
    for (index = 1; index < 6; index++) {
        sprintf(name, "wallmachine%d_handle", index);
        LevForceObj[force++] = FindForceObject(world, name, 0);
        g_unk037072e0[0]++;
    }
    for (index = 7; index < 12; index++) {
        sprintf(name, "wallmachine%d_handle", index);
        LevForceObj[force++] = FindForceObject(world, name, 0);
        g_unk037072e0[0]++;
    }
    if (NuSpecialFind(world->current_gscn, &LevHSpecial[special], "df_floorgrate_01", 1) != 0) {
        g_unk00669da4[0] = special++;
    } else {
        g_unk00669da4[0] = -1;
    }
    found = NuSpecialFind(world->current_gscn, &LevHSpecial[special], "df_floorgrate_03", 1);
    g_unk00669da4[1] = special;
    if (found == 0) {
        g_unk00669da4[1] = -1;
    }
    LevFlag[0] = 0;
    LevFlag[1] = 0;
    g_unk03707ac0 = NuSplineFind(world->current_gscn, "r2_switch_lineup2");
    g_unk00669c78 = g_unk0066a25c;
    LevTime[0] = 0.0f;
}

void MosEisleyA_Init(WORLDINFO *world) {
    InitLevVehicle(0xa, "speeder_terrain");
    LevGizObst[0] = Obstacle_Find(world, "carrot");
    LevGizObst[1] = Obstacle_Find(world, "water");
    LevGizObst[2] = Obstacle_Find(world, "carrot1");
    LevGizObst[3] = Obstacle_Find(world, "carrot2");
    LevGizObst[4] = Obstacle_Find(world, "carrot3");
    AddLevChainCounter(8, 2, 3);
    AddLevChainCounter(0xc, 2, 4);
    AddLevChainCounter(0xf, 2, 2);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "water", 1);
    LevFlag[0] = 1;
}

void BlockadeRunnerD_Reset(WORLDINFO *world) {
    FUN_00468420();
}

void MosEisleyA_Update(WORLDINFO *world) {
    LevUpdateChainCounter(0xff, 0x7f, 0, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    if (LevPickup[3] == 0 && LevObstFinished(1, 1, 0) != 0) {
        SetLevPickupFlag(3);
    }
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
        if (NuSpecialGetInstAnim(&LevHSpecial[0])->playing) {
            LevFlag[0] = 0;
        } else if (LevFlag[0] != 0) {
            PlaySfx("env_jacuzzi_lp", NuSpecialGetPos(&LevHSpecial[0]));
        }
    }
}

void MosEisleyB_Init(WORLDINFO *world) {
    InitLevVehicle(0xa, "speeder_terrain");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "land_speeder_terrain1", 1);
    LevGizObst[0] = Obstacle_Find(world, "car_wash");
}

void MosEisleyC_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "spark1", 0);
    LevForceObj[1] = FindForceObject(world, "spark2", 0);
    LevForceObj[2] = FindForceObject(world, "spark3", 0);
    LevForceObj[3] = FindForceObject(world, "spark4", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "force_field", 1);
    LevFlag[0] = 1;
    LevFlag[1] = 0;
}

/* The droid beam hums between the generators that still work. */
void MosEisleyC_Update(WORLDINFO *world) {
    NUVEC position = v000;
    NUVEC size;
    NUINSTANIM *instance;
    NUMTX *matrix;
    int count = 0;
    int found = 0;
    float scale;
    if (LevForceObj[0] != NULL && (LevForceObj[0]->flags & 0x100) == 0) {
        position.x += LevForceObj[0]->position.x;
        position.y += LevForceObj[0]->position.y;
        position.z += LevForceObj[0]->position.z;
        count++;
        found = 1;
    }
    if (LevForceObj[1] != NULL && (LevForceObj[1]->flags & 0x100) == 0) {
        position.x += LevForceObj[1]->position.x;
        position.y += LevForceObj[1]->position.y;
        position.z += LevForceObj[1]->position.z;
        count++;
        found = 1;
    }
    if (LevForceObj[2] != NULL && (LevForceObj[2]->flags & 0x100) == 0) {
        position.x += LevForceObj[2]->position.x;
        position.y += LevForceObj[2]->position.y;
        position.z += LevForceObj[2]->position.z;
        count++;
        found = 1;
    }
    if (LevForceObj[3] != NULL && (LevForceObj[3]->flags & 0x100) == 0) {
        position.x += LevForceObj[3]->position.x;
        position.y += LevForceObj[3]->position.y;
        position.z += LevForceObj[3]->position.z;
        count++;
        found = 1;
    }
    if (found != 0) {
        scale = 1.0f / count;
        position.x *= scale;
        position.y *= scale;
        position.z *= scale;
        PlaySfx("Droid_BeamLp", &position);
    }
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        instance = NuSpecialGetInstAnim(&LevHSpecial[0]);
        if (instance != NULL) {
            matrix = NuSpecialGetDrawMtx(&LevHSpecial[0]);
            if (instance->playing && LevFlag[1] == 0) {
                PlaySfx("FFieldOff", (NUVEC *)&matrix->_30);
                LevFlag[1] = 1;
            }
            if (LevFlag[0] != 0) {
                size = *(NUVEC *)&matrix->_20;
                if (size.x <= 0.1f && size.y <= 0.1f && size.z <= 0.1f) {
                    LevFlag[0] = 0;
                }
                PlaySfx("FField", (NUVEC *)&matrix->_30);
            }
        }
    }
}

void MosEisleyD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "turnip");
    LevGizObst[1] = Obstacle_Find(world, "turnip1");
    LevGizObst[2] = Obstacle_Find(world, "turnip2");
    LevGizObst[3] = Obstacle_Find(world, "turnip3");
    AddLevChainCounter(8, 2, 2);
    AddLevChainCounter(0xc, 2, 1);
    AddLevChainCounter(0xf, 2, 3);
    LevArea[0] = AISysFindArea(WORLD->ai_sys, "Hangar");
    LevForceObj[0] = FindForceObject(world, "poo_01", 0);
    LevForceObj[1] = FindForceObject(world, "poo_02", 0);
    LevForceObj[2] = FindForceObject(world, "poo_03", 0);
    LevForceObj[3] = FindForceObject(world, "poo_06", 0);
    LevForceObj[4] = FindForceObject(world, "poo_09", 0);
    LevForceObj[5] = FindForceObject(world, "poo_11", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "poo_01_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "poo_02_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "poo_03_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "poo_06_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "poo_09_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "poo_11_flower", 1);
}

void MosEisleyD_Reset(WORLDINFO *world) {
    FUN_00468420();
    LevGameObject[0] = FindGameObject(0xa6, 0x400, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
}

void MosEisleyD_Update(WORLDINFO *world) {
    int index;
    LevUpdateChainCounter(0xbf, 0x7f, 0x3f, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    for (index = 0; index < 6; index++) {
        if (NuSpecialGetVisibilityFn(&LevForceObj[index]->special) == 0) {
            NuSpecialSetVisibility(&LevHSpecial[index], 1);
        }
    }
}

void MosEisleyD_Panel(WORLDINFO *world) {
    if (LevGameObject[0] != NULL && LevGameObject[0]->dead == 0 && LevGameObject[0]->current_hp != 0 && LevAIMessage[0] != NULL &&
        LevAIMessage[0]->val == 1.0f) {
        DrawBossHitPoints(LevGameObject[0]);
    }
}

void MosEisleyE_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "force_1_1", 0);
}

void MosEisleyE_Reset(WORLDINFO *world) {
    texanimbits &= ~2;
}

void MosEisleyE_Update(WORLDINFO *world) {
    if ((texanimbits & 2) == 0 && FUN_00469520(0, 1) != 0) {
        texanimbits |= 2;
    }
}

/* Gives a node of the path its place anew when what it stands on turns, and opens or closes its connections by their length. */
static void Local_AIPathNodeMoved(AIPATH *path, AIPATHNODE *node, int moved) {
    NUVEC delta;
    AIPATHNODE *other;
    AIPATHCNX *cnx;
    int node_index;
    int index;
    if (moved != 0) {
        node_index = node - path->nodes;
        node->miny = node->dminy + node->p.y;
        node->maxy = node->dmaxy + node->p.y;
        for (index = 0; index < node->ncnx; index++) {
            cnx = node->cnxs[index];
            if (cnx->ix[0] == node_index) {
                other = &path->nodes[cnx->ix[1]];
                cnx->xzdist = NuVecXZDist(&other->p, &node->p, &delta);
                cnx->roty = (int)(NuAtan2(delta.x, delta.z) * 10430.378f);
            } else {
                other = &path->nodes[cnx->ix[0]];
                cnx->xzdist = NuVecXZDist(&node->p, &other->p, &delta);
                cnx->roty = (int)(NuAtan2(delta.x, delta.z) * 10430.378f);
            }
            if (cnx->max_xzdist != 0.0f) {
                if (other->r + node->r + cnx->max_xzdist < cnx->xzdist) {
                    cnx->flags[0] |= 0x8000000;
                    cnx->flags[1] |= 0x8000000;
                } else {
                    cnx->flags[0] &= ~0x8000000;
                    cnx->flags[1] &= ~0x8000000;
                }
            }
        }
        node->flags |= 2;
    } else {
        node->flags &= ~2;
    }
}

void DeathStarRescueA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "minikit_arm");
}

void DeathStarRescueA_Update(WORLDINFO *world) {
    if (LevPickup[0] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(0);
    }
}

void DeathStarRescueB_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "reactor_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "reactor_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "reactor_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "reactor_4", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "reactor_5", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "reactor_6", 1);
    LevFlag[0] = LevFlag[1] = LevFlag[2] = LevFlag[3] = LevFlag[4] = LevFlag[5] = 0;
    LevSfxId[0] = GetSfxId("env_tractorbeam_lp");
    LevSfxId[1] = GetSfxId("env_tractorbeam_off");
}

void DeathStarRescueB_Update(WORLDINFO *world) {
    NUINSTANIM *instance;
    NUANIMDATA *anim;
    NUVEC *position;
    int finished;
    int index;
    if (LevPickup[0] == 0 && world->chain_phase[3] == 1) {
        SetLevPickupFlag(0);
    }
    for (index = 0; index < 6; index++) {
        if (LevFlag[index] == 0) {
            position = NuSpecialGetDrawPos(&LevHSpecial[index]);
            instance = NuSpecialGetInstAnim(&LevHSpecial[index]);
            if (instance != NULL) {
                anim = world->current_gscn->instanimdata[instance->anim_ix];
                finished = NuAnimEndFrameOld(anim) <= instance->ltime;
                PlaySfxByIdAndSetVolume(LevSfxId[0], position, 0.25f);
                if (finished != 0) {
                    PlaySfxByIdAndSetVolume(LevSfxId[1], NULL, 0.4f);
                    LevFlag[index] = 1;
                }
            }
        }
    }
}

void DeathStarRescueC_Init(WORLDINFO *world) {
    char name[32];
    int direction;
    int index;
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "FixIt_bridge_spin", 1);
    LevPathNode[0] = AIPathFindNode(world->ai_sys, NULL, "bridge_a");
    LevPathNode[1] = AIPathFindNode(world->ai_sys, NULL, "bridge_b");
    LevPathNode[2] = AIPathFindNode(world->ai_sys, NULL, "plat_a");
    LevPathNode[3] = AIPathFindNode(world->ai_sys, NULL, "plat_b");
    LevPathCnx[0] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "bridge_b", "plat_a", &direction);
    LevPathCnx[1] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "bridge_b", "plat_b", &direction);
    LevGizObst[0] = Obstacle_Find(world, "plasma");
    LevGizObst[1] = Obstacle_Find(world, "forcefield");
    for (index = 0; index < 8; index++) {
        sprintf(name, "phone_%i", index + 1);
        NuSpecialFind(world->current_gscn, &LevHSpecial[10 + index], name, 1);
    }
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "force_dummy", 1);
    LevFlag[0] = 0;
    LevBuildIt[0] = BuildIt_Find(world, "leftpanel");
    LevBuildIt[1] = BuildIt_Find(world, "rightpanel");
}

void DeathStarRescueC_Reset(WORLDINFO *world) {
    if (LevBuildIt[0] != NULL && LevBuildIt[0]->complete == 2) {
        BuildIt_SetToEnd(LevBuildIt[0]);
    }
    if (LevBuildIt[1] != NULL && LevBuildIt[1]->complete == 2) {
        BuildIt_SetToEnd(LevBuildIt[1]);
    }
    if (CutScenePlayer != NULL && NuSpecialExistsFn(&LevHSpecial[1]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[1], 0);
    }
}

void DeathStarRescueC_Update(WORLDINFO *world) {
    NUVEC direction = {0.0f, 0.0f, 1.0f};
    NUVEC old;
    NUVEC offset;
    int angle;
    int moved;
    int state;
    int limited;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && LevPathNode[0] != NULL && LevPathNode[1] != NULL && LevPathNode[2] != NULL &&
        LevPathNode[3] != NULL && LevPathCnx[0] != NULL && LevPathCnx[1] != NULL) {
        NuVecMtxRotate(&direction, &direction, NuSpecialGetDrawMtx(&LevHSpecial[0]));
        angle = NuAngAdd((int)(NuAtan2(direction.x, direction.z) * 10430.378f), -0x16a8);
        old = LevPathNode[0]->p;
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 0.8f;
        NuVecRotateY(&offset, &offset, angle);
        NuVecAdd(&LevPathNode[0]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        moved = old.x != LevPathNode[0]->p.x || old.y != LevPathNode[0]->p.y || old.z != LevPathNode[0]->p.z;
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[0], moved);
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 2.68f;
        NuVecRotateY(&offset, &offset, angle);
        NuVecAdd(&LevPathNode[1]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[1], moved);
        if (angle > -0x38f) {
            limited = -0x11c7;
            state = 2;
        } else if (angle > -0x11c7) {
            limited = -0x11c7;
            state = 1;
        } else {
            limited = angle;
            state = 0;
        }
        switch (state) {
            case 0:
                LevPathCnx[0]->flags[0] &= 0x7fffffff;
                LevPathCnx[0]->flags[1] &= 0x7fffffff;
                LevPathCnx[0]->flags[0] &= ~1;
                LevPathCnx[0]->flags[1] &= ~1;
                break;
            case 1:
                LevPathCnx[0]->flags[0] &= 0x7fffffff;
                LevPathCnx[0]->flags[1] &= 0x7fffffff;
                LevPathCnx[0]->flags[0] |= 1;
                LevPathCnx[0]->flags[1] |= 1;
                break;
            case 2:
                LevPathCnx[0]->flags[0] |= 0x80000000;
                LevPathCnx[0]->flags[1] |= 0x80000000;
                break;
        }
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 3.2f;
        NuVecRotateY(&offset, &offset, limited);
        NuVecAdd(&LevPathNode[2]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[2], moved);
        if (angle < 0x2aab) {
            limited = 0x38e3;
            state = 2;
        } else if (angle < 0x38e3) {
            limited = 0x38e3;
            state = 1;
        } else {
            limited = angle;
            state = 0;
        }
        switch (state) {
            case 0:
                LevPathCnx[1]->flags[0] &= 0x7fffffff;
                LevPathCnx[1]->flags[1] &= 0x7fffffff;
                LevPathCnx[1]->flags[0] &= ~1;
                LevPathCnx[1]->flags[1] &= ~1;
                break;
            case 1:
                LevPathCnx[1]->flags[0] &= 0x7fffffff;
                LevPathCnx[1]->flags[1] &= 0x7fffffff;
                LevPathCnx[1]->flags[0] |= 1;
                LevPathCnx[1]->flags[1] |= 1;
                break;
            case 2:
                LevPathCnx[1]->flags[0] |= 0x80000000;
                LevPathCnx[1]->flags[1] |= 0x80000000;
                break;
        }
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 3.2f;
        NuVecRotateY(&offset, &offset, limited);
        NuVecAdd(&LevPathNode[3]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[3], moved);
    }
    if (LevPickup[0] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(0);
    }
    if (FinishObst(0, 1, 1, 1.0f) != 0) {
        if (FreePlay != 0) {
            CompleteLevel(world);
        } else {
            NewCutScene(NULL, world, "deathstarrescue_outro");
        }
    }
    if (LevFlag[0] == 0) {
        if (NuSpecialExistsFn(&LevHSpecial[1]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[1]) != 0) {
            PlaySfx("ffield", NuSpecialGetDrawPos(&LevHSpecial[1]));
        } else {
            LevFlag[0] = 1;
        }
    }
}

void DeathStarRescueE_Reset(WORLDINFO *world) {
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "NumTiesShot", NULL);
    LevForceObj[0] = FindForceObject(world, "tie_coins", 0);
}

void DeathStarRescueE_Update(WORLDINFO *world) {
    if (LevAIMessage[0] != NULL && LevAIMessage[0]->val >= 10.0f && LevForceObj[0] != NULL && (LevForceObj[0]->flags & 0x101) == 0) {
        BlowUpForceObject(LevForceObj[0], 1, -1);
    }
}

void DeathStarEscapeC_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "berry_trigger");
    LevGizObst[1] = Obstacle_Find(world, "berry_02");
    LevGizObst[2] = Obstacle_Find(world, "berry_03");
    LevGizObst[3] = Obstacle_Find(world, "berry_01");
    AddLevChainCounter(0x12, 1, 1);
    AddLevChainCounter(0x13, 1, 2);
    AddLevChainCounter(0x14, 1, 3);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "lift_laser_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "lift_laser_2", 1);
    LevFlag[0] = 0;
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "door_push", 1);
    LevPathCnx[0] =
        AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "droid_rescue_a", "droid_rescue_b", &LevPathCnxDir);
}

void DeathStarEscapeC_Reset(WORLDINFO *world) {
    FUN_00468420();
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "RescuedDroids", NULL);
}

void DeathStarEscapeC_Update(WORLDINFO *world) {
    NUVEC middle;
    NUVEC other;
    NUVEC *position;
    LevUpdateChainCounter(0x7f, 0, 0xff, 2);
    if (LevPickup[2] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(2);
    }
    if (LevFlag[0] == 0) {
        middle = *NuSpecialGetDrawPos(&LevHSpecial[0]);
        other = *NuSpecialGetDrawPos(&LevHSpecial[1]);
        middle.x += other.x;
        middle.y += other.y;
        middle.z += other.z;
        middle.x *= 0.5f;
        middle.y *= 0.5f;
        middle.z *= 0.5f;
        if (NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[1]) != 0) {
            PlaySfx("ffield", &middle);
        } else {
            PlaySfx("ffieldoff", &middle);
            LevFlag[0] = 1;
        }
    }
    if (LevPathCnx[0] != NULL) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[2]) != 0) {
            position = NuSpecialGetDrawPos(&LevHSpecial[2]);
            if (position != NULL && position->x < 77.25f) {
                LevPathCnx[0]->flags[0] &= 0x7fffffff;
                LevPathCnx[0]->flags[1] &= 0x7fffffff;
                if (LevAIMessage[0] != NULL) {
                    LevAIMessage[0]->val = 1.0f;
                }
                return;
            }
        }
        LevPathCnx[0]->flags[0] |= 0x80000000;
        LevPathCnx[0]->flags[1] |= 0x80000000;
    }
}

void DeathStarEscapeD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "fridge");
    LevPickup[0] = 0;
}

void DeathStarEscapeD_Update(WORLDINFO *world) {
    NUVEC position;
    float random;
    random = qrand() * (1.0f / 65535.0f);
    position.x = random * 4.0f + 32.5f;
    position.y = -5.5f;
    random = qrand() * (1.0f / 65535.0f);
    position.z = random * 4.0f + 12.5f;
    LevChatterSfx("Dianoga_Groan", &position);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
}

void DeathStarEscapeA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "hooklever1");
    LevGizObst[1] = Obstacle_Find(world, "hookcrane1");
    LevGizObst[2] = Obstacle_Find(world, "hooklever2");
    LevGizObst[3] = Obstacle_Find(world, "hookcrane2");
    LevGizObst[4] = Obstacle_Find(world, "hooklever3");
    LevGizObst[5] = Obstacle_Find(world, "hookcrane3");
}

void DeathStarEscapeA_Reset(WORLDINFO *world) {
    u64 creatures = 0;
    int index;
    Spinners_Reset(world);
    switch (world->chain_phase[0]) {
        case 0:
            Obstacle_Reset(world, LevGizObst[0], 0, 0);
            Obstacle_Reset(world, LevGizObst[1], 0, 0);
            break;
        case 1:
            Obstacle_Reset(world, LevGizObst[2], 0, 0);
            Obstacle_Reset(world, LevGizObst[3], 0, 0);
            break;
        case 2:
            Obstacle_Reset(world, LevGizObst[4], 0, 0);
            Obstacle_Reset(world, LevGizObst[5], 0, 0);
            break;
    }
    for (index = 0; index < HIGHGAMEOBJECT; index++) {
        if (Obj[index].id == 0x9c) {
            creatures |= 1 << index;
        }
    }
}

/* The Dianoga groans somewhere in the water of the trash compactor. */
void DeathStarEscapeA_Update(WORLDINFO *world) {
    NUVEC position;
    float random;
    if (GameCam[0].sock == 2) {
        random = qrand() * (1.0f / 65535.0f);
        position.x = random * 2.0f + 36.5f;
        position.y = -5.5f;
        random = qrand() * (1.0f / 65535.0f);
        position.z = random * 2.0f + 8.5f;
        LevChatterSfx("Dianoga_Groan", &position);
    }
}

void DeathStarEscapeB_Init(WORLDINFO *world) {
    NUINSTANIM *instance[2];
    NUANIMDATA *anim[2];
    int index;
    LevForceObj[0] = FindForceObject(world, "blowup_clean_1", 0);
    LevForceObj[1] = FindForceObject(world, "blowup_clean_2", 0);
    LevForceObj[2] = FindForceObject(world, "blowup_clean_3", 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "WindowClean", NULL);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "lift_up", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "lift_down", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "sponge", 1);
    fakeanimendframe[0] = 0.0f;
    for (index = 0; index < 2; index++) {
        instance[index] = NuSpecialGetInstAnim(&LevHSpecial[index]);
        if (instance[index] != NULL) {
            anim[index] = LevHSpecial[index].scene->instanimdata[instance[index]->anim_ix];
            if (anim[index] != NULL) {
                fakeanimendframe[0] += NuAnimEndFrameOld(anim[index]);
            }
        }
    }
}

void DeathStarEscapeB_Update(WORLDINFO *world) {
    NUINSTANIM *instance[2] = {NULL, NULL};
    NUANIMDATA *anim[2] = {NULL, NULL};
    int index;
    if (LevPickup[1] == 0 && FUN_00469520(0, 3) != 0) {
        SetLevPickupFlag(1);
    }
    if (LevGameObject[0] == NULL && LevAIMessage[0]->val == 0.0f) {
        LevGameObject[0] = GetNamedGameObject(world->ai_sys, "WASHER_1");
        LevGameObject[1] = GetNamedGameObject(world->ai_sys, "WASHER_2");
    }
    for (index = 0; index < 2; index++) {
        instance[index] = NuSpecialGetInstAnim(&LevHSpecial[index]);
        if (instance[index] != NULL) {
            anim[index] = LevHSpecial[index].scene->instanimdata[instance[index]->anim_ix];
        }
    }
    if (anim[0] != NULL && anim[1] != NULL) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
            fakeanimframe[0] = instance[0]->ltime;
        } else if (NuSpecialGetVisibilityFn(&LevHSpecial[1]) != 0) {
            fakeanimframe[0] = NuAnimEndFrameOld(anim[0]) + instance[1]->ltime;
        } else {
            fakeanimframe[0] = 0.0f;
        }
    }
}

void DeathStarEscapeB_Draw(WORLDINFO *world) {
    NUMTX matrix;
    if (LevGameObject[0] != NULL && LevAIMessage[0]->val == 0.0f) {
        matrix = LevGameObject[0]->player.locator_matrices[1];
        NuSpecialDrawAt(&LevHSpecial[2], &matrix);
        matrix = LevGameObject[1]->player.locator_matrices[1];
        NuSpecialDrawAt(&LevHSpecial[2], &matrix);
    }
}

void DeathStarEscapeB_AlwaysUpdate(WORLDINFO *world) {
    NUVEC position;
    SOCKPOSITION sock;
    if (AveragePlayerPos(&position, &sock) != 0 && sock.sock_index != -1) {
        if (sock.sock_index < 6) {
            g_unk0064bb68 = 0x28;
        } else if (sock.sock_index > 6) {
            g_unk0064bb68 = 0x2a;
        }
    }
}

void DeathStarBattleAInit(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "barrier01", 0);
    LevForceObj[1] = FindForceObject(world, "barrier02", 0);
    LevForceObj[2] = FindForceObject(world, "barrier03", 0);
    LevForceObj[3] = FindForceObject(world, "barrier04", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "laser_gate_1_dummy", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "laser_gate_2_a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "laser_gate_1_dummy", 1);
    LevFlag[0] = 0;
    LevFlag[1] = 0;
}

static void ForceFieldSfxUpdate(NUHSPECIAL *special, unsigned char *off) {
    if (*off == 0) {
        if (NuSpecialGetVisibilityFn(special) != 0) {
            PlaySfx("ffield", NuSpecialGetDrawPos(special));
        } else {
            PlaySfx("ffieldoff", NuSpecialGetDrawPos(special));
            *off = 1;
        }
    }
}

void DeathStarBattleAUpdate(WORLDINFO *world) {
    int index;
    for (index = 0; index < 2; index++) {
        ForceFieldSfxUpdate(&LevHSpecial[index], &LevFlag[index]);
    }
}

void DeathStarBattleBInit(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "gen5", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "gen1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "gen6", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "gen2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "gen7", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "gen3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "gen8", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[7], "gen4", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "laser_gate_2_a", 1);
    LevForceObj[0] = FindForceObject(world, "barrier01", 0);
    LevForceObj[1] = FindForceObject(world, "barrier02", 0);
    LevForceObj[2] = FindForceObject(world, "barrier03", 0);
    LevForceObj[3] = FindForceObject(world, "barrier04", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "laser_gate_2_dummy", 1);
    LevFlag[0] = 0;
}

/* Draws a beam between each two generators that are still there. */
void DeathStarBattleBUpdate(WORLDINFO *world) {
    NUVEC start;
    NUVEC end;
    NUVEC delta;
    float length;
    int index;
    ForceFieldSfxUpdate(&LevHSpecial[8], &LevFlag[0]);
    for (index = 0; index < 8; index += 2) {
        if (NuSpecialExistsFn(&LevHSpecial[index]) != 0 && NuSpecialExistsFn(&LevHSpecial[index + 1]) != 0 &&
            NuSpecialGetVisibilityFn(&LevHSpecial[index]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[index + 1]) != 0) {
            start = *NuSpecialGetDrawPos(&LevHSpecial[index]);
            end = *NuSpecialGetDrawPos(&LevHSpecial[index + 1]);
            length = NuVecDist(&end, &start, &delta);
            NuLgtLaser(g_unk0066a264, g_unk00646520, g_unk00646524, g_unk00646528, &start, &delta, 0xff808040, g_unk0064652c, length);
        }
    }
}

void DeathStarBattleCInit(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "barrier01", 0);
    LevForceObj[1] = FindForceObject(world, "barrier02", 0);
    LevForceObj[2] = FindForceObject(world, "barrier03", 0);
    LevForceObj[3] = FindForceObject(world, "barrier04", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "laser_gate_3_dummy", 1);
    LevFlag[0] = 0;
}

void DeathStarBattleCUpdate(WORLDINFO *world) {
    ForceFieldSfxUpdate(&LevHSpecial[8], &LevFlag[0]);
}

/* How a TIE fighter of the trench run flies: beside the player, in its lane. */
static void TrenchMove(GAMEOBJECT *object) {
    NUVEC target;
    GAMEPAD *pad;
    float input_magnitude;
    float phase;
    float edge;
    int roll;
    u16 input_angle;
    pad = object->player.pad;
    object->start_position = object->position;
    object->initial_position = object->collision_position;
    object->previous_ground_flags = object->ground_flags;
    object->previous_floor_height = object->floor_height;
    input_magnitude = pad->input_magnitude;
    input_angle = pad->input_angle;
    pad->previous_input_magnitude = input_magnitude;
    pad->previous_input_angle = input_angle;
    object->previous_movement_angle = object->movement_angle;
    object->movement_mode = 0;
    object->flags_ef0 &= ~0x800;
    if (object->model_draw_result != 0) {
        object->offscreen_time = 0.0f;
    } else {
        object->offscreen_time = FRAMETIME + object->offscreen_time;
    }
    if (object->player.character_context == 0x2c) {
        object->player.turn_braking = FRAMETIME + object->player.turn_braking;
    }
    if (object->player.character_context != 0x2b) {
        if ((object->movement_facing_angle > 0x8000) != (player->movement_facing_angle > 0x8000)) {
            StartTurn(object);
        } else if (player->player.character_context == 0x2b && player->player.context_timer < TURNTIME * 0.5f) {
            StartTurn(object);
        } else if (object->player.character_context != 0x37 && player->player.character_context == 0x37 &&
                   player->player.context_timer < VehicleLoopTime * 0.75f) {
            object->player.character_context = player->player.character_context;
            object->player.context_animation = 1;
            object->player.context_duration = VehicleLoopTime;
            object->player.context_timer = VehicleLoopTime;
        }
    }
    if (object->player.character_context == 0x2b) {
        phase = object->player.context_timer / TURNTIME;
        if (object->movement_facing_angle > 0x8000) {
            edge = -TrenchLaneOffset;
            target.x = (1.0f - phase) * edge + phase * TrenchLaneOffset;
        } else {
            edge = -TrenchLaneOffset;
            target.x = (1.0f - phase) * TrenchLaneOffset + phase * edge;
        }
        target.x = trenchrun.position.x + target.x;
    } else if (object->movement_facing_angle > 0x8000) {
        target.x = trenchrun.position.x + TrenchLaneOffset;
    } else {
        target.x = trenchrun.position.x - TrenchLaneOffset;
    }
    object->position.x = SeekValF(object->position.x, target.x, TrenchSeekX);
    target.y = VehicleTurnOrLoopOffset(object) + object->movement_spline_offset.y + trenchrun.position.y;
    if (target.y - object->position.y > TrenchMaxHeightMove) {
        target.y = TrenchMaxHeightMove + object->position.y;
    }
    object->position.y = SeekValF(object->position.y, target.y, TrenchSeekY);
    target.z = trenchrun.position.z + object->movement_spline_offset.z;
    object->position.z = SeekValF(object->position.z, target.z, TrenchSeekZ);
    NuVecSub(&object->velocity, &object->position, &object->start_position);
    NuVecScale(&object->velocity, &object->velocity, 1.0f / FRAMETIME);
    if ((object->character_data->game_character->flags & CHARACTER_GAME_BANKING) != 0) {
        if (object->player.character_context != 0x2b && object->player.character_context != 0x37 &&
            object->player.character_context != 0x3c) {
            roll = (int)(TrenchRollScale * object->velocity.z);
        } else {
            roll = 0;
        }
        if (player->movement_facing_angle < 0x8000) {
            roll = -roll;
        }
        if (roll < -0x10000) {
            roll = -0x10000;
        } else if (roll > 0x10000) {
            roll = 0x10000;
        }
        roll /= 4;
        if (roll < -0x2000) {
            roll = -0x2000;
        } else if (roll > 0x2000) {
            roll = 0x2000;
        }
        object->player.movement_lean_angle = SeekRot(object->player.movement_lean_angle, roll, 8.0f);
    }
    APIObjectVelocities(object);
    GameObjectOrigin(object);
}

void DeathStarBattleDInit(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "exhaust", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "port_laser_1", 1);
    LevFlag[4] = 0;
}

void DeathStarBattleDReset(WORLDINFO *world) {
    memset(&trenchrun, 0, sizeof(trenchrun));
}

static void TrenchKilledCallback(GAMEOBJECT *object) {
    int index;
    for (index = 0; index < 3; index++) {
        if (trenchrun.objects[index] == object) {
            trenchrun.objects[index] = NULL;
            return;
        }
    }
}

void DeathStarBattleDUpdate(WORLDINFO *world) {
    GAMEOBJECT *ship;
    NUVEC spawn;
    NUVEC offset;
    float lower;
    float upper;
    int index;
    int model;
    if (FreePlay != 0) {
        if (FinishForce(0, 0, 1, 3.0f) != 0) {
            CompleteLevel(WORLD);
        }
    } else if (FinishForce(0, 0, 1, 3.0f) != 0) {
        GoToNewLevel(0x38);
    }
    trenchrun.position.x = player->collision_position.x;
    trenchrun.position.y = TrenchBaseHeight;
    if (player->collision_position.x < -500.0f) {
        trenchrun.position.y = TrenchSpawnHeight + TrenchBaseHeight;
        if (trenchrun.midtro_played == 0) {
            for (index = 0; index < 3; index++) {
                if (trenchrun.objects[index] != NULL) {
                    KillGameObject(trenchrun.objects[index], 4);
                    trenchrun.objects[index] = NULL;
                }
            }
            NewCutScene(NULL, world, "deathstarbattle_midtro_ingame");
            trenchrun.midtro_played = 1;
        }
    }
    trenchrun.position.z = player->collision_position.z;
    lower = trenchrun.objects[0] != NULL ? 62.0f : 60.0f;
    upper = trenchrun.objects[2] != NULL ? 70.0f : 72.0f;
    if (trenchrun.position.z < lower) {
        trenchrun.position.z = lower;
    } else if (trenchrun.position.z > upper) {
        trenchrun.position.z = upper;
    }
    if (aicreature_sets_alive[0] == 0) {
        trenchrun.spawn_timer -= FRAMETIME;
        if (trenchrun.spawn_timer <= 0.0f) {
            trenchrun.spawn_timer = 5.0f;
            for (index = 0; index < 3; index++) {
                spawn.x = TrenchSpawnDistance + player->collision_position.x;
                spawn.y = TrenchSpawnHeight + player->collision_position.y;
                spawn.z = player->collision_position.z;
                offset.x = 0.0f;
                offset.y = 0.0f;
                offset.z = 0.0f;
                switch (index) {
                    case 0:
                        offset.z = TrenchLateralOffset;
                        break;
                    case 1:
                        offset.y = TrenchVerticalOffset;
                        break;
                    case 2:
                        offset.z = -TrenchLateralOffset;
                        break;
                }
                NuVecAdd(&spawn, &spawn, &offset);
                if (trenchrun.midtro_played == 0 && index == 1) {
                    model = 0xb1;
                } else {
                    model = 0x20;
                }
                ship = AddDynamicCreature(model, &spawn, 0xc000, "TrenchBaddie", &player->ai_packet.pathinfo, NULL, 0, NULL, NULL, 0, 1);
                if (ship != NULL) {
                    ship->tag_object_callback = TrenchKilledCallback;
                    ship->ai_packet.dont_avoid_mask = -1;
                    ship->move_override = TrenchMove;
                    trenchrun.objects[index] = ship;
                    ship->movement_spline_offset = offset;
                }
            }
        }
    }
    ForceFieldSfxUpdate(&LevHSpecial[0], &LevFlag[4]);
}

/* Whether a torpedo can hit the exhaust port: the barrier is gone and a player at the end of the trench has one. */
int DeathStarShieldDown(void) {
    if (FUN_00469520(0, 1) != 0) {
        return 1;
    }
    if (WORLD->chain_phase[0x13] == WORLD->chain_phase_count[0x13] - 1) {
        if (Player[0] != NULL &&
            !(Player[0]->player.in_narrow_socket && WORLD->level_idx == 0x36 && Player[0]->sock_index == g_unk0063c138.sock_index &&
              Player[0]->sock_position.distance < g_unk0063c138.distance)) {
            if (Player[0]->player.torpedo != NULL &&
                (Player[0]->player.torpedo->count > 0 || (Player[0]->player.torpedo->flags & 2) != 0)) {
                return 1;
            }
        }
        if (Player[1] != NULL &&
            !(Player[1]->player.in_narrow_socket && WORLD->level_idx == 0x36 && Player[1]->sock_index == g_unk0063c138.sock_index &&
              Player[1]->sock_position.distance < g_unk0063c138.distance)) {
            if (Player[1]->player.torpedo != NULL &&
                (Player[1]->player.torpedo->count > 0 || (Player[1]->player.torpedo->flags & 2) != 0)) {
                return 1;
            }
        }
    }
    return 0;
}

/* Lets the obstacle under a trooper's cannon go on when the trooper is killed. */
static void KilledTrooperCannon(GAMEOBJECT *object) {
    int phase;
    int index;
    for (index = 0; index < 4; index++) {
        if (troopercannons[index].object == object) {
            phase = ObstacleChain_GetPhase(WORLD, troopercannons[index].obstacle->chain);
            ObstacleChain_SetPhase(WORLD, troopercannons[index].obstacle->chain, phase + 1, 0);
            WORLD->level_progress->destroyed_trooper_cannon_mask |= 1 << index;
            return;
        }
    }
}

void InitTrooperCannons(WORLDINFO *world) {
    memset(troopercannons, 0, sizeof(troopercannons));
}

void ResetTrooperCannons(WORLDINFO *world, int trooper_id) {
    char name[32];
    GAMEOBJECT *trooper;
    int index = 0;
    int cannon;
    for (cannon = 0; cannon < 4; cannon++) {
        sprintf(name, "T_cannon_pop%d", cannon + 1);
        troopercannons[index].obstacle = Obstacle_Find(world, name);
        sprintf(name, "trooper_cannon%d", cannon + 1);
        troopercannons[index].buildit = BuildIt_Find(world, name);
        if (troopercannons[index].buildit != NULL) {
            troopercannons[index].object = GetNamedGameObject(world->ai_sys, troopercannons[index].buildit->character);
        }
        if (troopercannons[index].obstacle != NULL && troopercannons[index].buildit != NULL && troopercannons[index].object != NULL) {
            if ((world->level_progress->destroyed_trooper_cannon_mask & (1 << cannon)) == 0) {
                BuildIt_Finish(troopercannons[index].buildit);
                ActivateCharacter(troopercannons[index].buildit->character, 0, 0);
                AddGameDebris(world->game_debris_sys, 0x59, &troopercannons[index].object->collision_position);
                trooper = AddDynamicCreature(trooper_id, &troopercannons[index].object->collision_position,
                                             troopercannons[index].object->movement_angle, "CannonTrooper",
                                             &troopercannons[index].object->ai_packet.pathinfo, NULL, 0, NULL, NULL, 0, 0);
                if (trooper != NULL) {
                    TakeOverGameObject(trooper, troopercannons[index].object, 0, 1);
                }
            }
            index++;
        } else {
            memset(&troopercannons[index], 0, sizeof(troopercannons[index]));
        }
    }
}

void UpdateTrooperCannons(WORLDINFO *world) {
    int index;
    for (index = 0; index < 4; index++) {
        if (troopercannons[index].obstacle == NULL) {
            break;
        }
        if (troopercannons[index].object->player.rider != NULL) {
            if (troopercannons[index].object->player.rider->tag_object_callback == NULL) {
                troopercannons[index].object->player.rider->tag_object_callback = KilledTrooperCannon;
            }
        } else if (troopercannons[index].object->tag_object_callback == NULL) {
            troopercannons[index].object->tag_object_callback = KilledTrooperCannon;
        }
    }
}

void HothEscapeA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "miniscreen1");
    LevGizObst[1] = Obstacle_Find(world, "miniscreen2");
    LevGizObst[2] = Obstacle_Find(world, "miniscreen3");
    LevGizObst[3] = Obstacle_Find(world, "miniscreen4");
    InitTrooperCannons(world);
    LevGizObst[4] = Obstacle_Find(world, "pads");
    LevGizObst[5] = Obstacle_Find(world, "pad_1");
    LevGizObst[6] = Obstacle_Find(world, "pad_2");
    LevGizObst[7] = Obstacle_Find(world, "pad_3");
    LevGizObst[8] = Obstacle_Find(world, "pad_4");
    LevForceObj[0] = FindForceObject(world, "door_fall_pop", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "heater_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "heater_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "heater_4", 1);
    LevFlag[0] = 0;
    LevFlag[1] = 0;
    LevFlag[2] = 0;
    LevFlag[3] = 0;
}

void HothEscapeA_Reset(WORLDINFO *world) {
    LevPickup[1] = LevObstFinished(0, 4, 0);
    ResetTrooperCannons(world, 0x28);
    g_unk0370e06c[0] = AIPathFindLocator(world->ai_sys, "skeleton_1");
    g_unk0370e06c[1] = AIPathFindLocator(world->ai_sys, "skeleton_2");
}

void HothEscapeA_Update(WORLDINFO *world) {
    OBSTACLE *obstacle;
    int taken;
    int locator;
    int index;
    if (LevPickup[1] == 0 && LevObstFinished(0, 4, 0) != 0) {
        SetLevPickupFlag(1);
    }
    UpdateTrooperCannons(world);
    if (LevPickup[2] == 0 && LevObstFinished(4, 1, 0) != 0) {
        SetLevPickupFlag(2);
    }
    if (g_unk0370e06c[0] != NULL && g_unk0370e06c[1] != NULL) {
        taken = 0;
        if (LevGizObst[5] != NULL && LevGizObst[5]->opened_by != NULL && !LevGizObst[5]->opened_by->creature) {
            taken |= 1 << 5;
        }
        if (LevGizObst[6] != NULL && LevGizObst[6]->opened_by != NULL && !LevGizObst[6]->opened_by->creature) {
            taken |= 1 << 6;
        }
        if (LevGizObst[7] != NULL && LevGizObst[7]->opened_by != NULL && !LevGizObst[7]->opened_by->creature) {
            taken |= 1 << 7;
        }
        if (LevGizObst[8] != NULL && LevGizObst[8]->opened_by != NULL && !LevGizObst[8]->opened_by->creature) {
            taken |= 1 << 8;
        }
        if (taken != 0) {
            locator = 0;
            for (index = 5; index < 9; index++) {
                obstacle = LevGizObst[index];
                if (obstacle != NULL && (taken & (1 << index)) == 0) {
                    if (g_unk0370e06c[locator] == NULL) {
                        break;
                    }
                    g_unk0370e06c[locator]->pos = obstacle->position;
                    locator++;
                    if (locator >= 2) {
                        break;
                    }
                }
            }
        }
    }
    if (NuSpecialGetVisibilityFn(&LevForceObj[0]->special) != 0 && LevFlag[0] == 0) {
        PlaySfx("ThermalDet_Beep", NuSpecialGetDrawPos(&LevForceObj[0]->special));
        LevFlag[0] = 1;
    }
    for (index = 1; index < 3; index++) {
        if (LevFlag[index] == 0 && NuSpecialGetVisibilityFn(&LevHSpecial[index]) != 0) {
            PlaySfx("env_padLight_on", NuSpecialGetDrawPos(&LevHSpecial[index]));
            LevFlag[index] = 1;
        }
    }
}

void HothEscapeB_Init(WORLDINFO *world) {
    InitTrooperCannons(world);
    InitLevVehicle(0xc6, "snow_mob_terrain");
    LevBuildIt[0] = BuildIt_Find(world, "minikit_build");
}

void HothEscapeB_Reset(WORLDINFO *world) {
    g_unk0370e06c[0] = AIPathFindLocator(world->ai_sys, "snow_mob");
    LevGameObject[0] = GetNamedGameObject(world->ai_sys, "snowmob_1");
    LevGameObject[1] = FindGameObject(7, 0, 1, 0, 0);
    LevGizObst[0] = Obstacle_Find(world, "fan_1");
    LevGizObst[1] = Obstacle_Find(world, "fan_2");
    ResetTrooperCannons(world, 0x28);
}

void HothEscapeB_Update(WORLDINFO *world) {
    UpdateTrooperCannons(world);
    if (g_unk0370e06c[0] != NULL && LevGameObject[0] != NULL) {
        g_unk0370e06c[0]->pos = *(NUVEC *)&LevGameObject[0]->player.locator_matrices[1]._30;
    }
    if (LevPickup[1] == 0 && LevBuildIt[0] != NULL && LevBuildIt[0]->complete == 2) {
        SetLevPickupFlag(1);
    }
}

void HothEscapeC_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "dep_lever1_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "dep_lever1_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "dep_lever1_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "dep_lever2_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[11], "dep_lever2_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[12], "dep_lever2_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "pad_green_1_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "pad_green_1_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "pad_green_1_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "pad_green_1_4", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[13], "pad_red_1_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[14], "pad_red_1_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[15], "pad_red_1_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[16], "pad_red_1_4", 1);
    LevFlag[0] = 0;
    LevFlag[1] = 0;
    LevFlag[2] = 0;
    LevFlag[3] = 0;
    InitTrooperCannons(world);
}

void HothEscapeC_Update(WORLDINFO *world) {
    NUINSTANIM *instance;
    int phase;
    int index;
    phase = world->chain_phase[9];
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[0], phase == 0 || phase == 1 ? 1 : 0);
    }
    if (NuSpecialExistsFn(&LevHSpecial[1]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[1], phase == 2 || phase == 3 ? 1 : 0);
    }
    if (NuSpecialExistsFn(&LevHSpecial[2]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[2], phase == 4 || phase == 5 ? 1 : 0);
    }
    phase = world->chain_phase[10];
    if (NuSpecialExistsFn(&LevHSpecial[10]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[10], phase == 0 || phase == 1 ? 1 : 0);
    }
    if (NuSpecialExistsFn(&LevHSpecial[10]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[11], phase == 2 || phase == 3 ? 1 : 0);
    }
    if (NuSpecialExistsFn(&LevHSpecial[12]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[12], phase == 4 || phase == 5 ? 1 : 0);
    }
    UpdateTrooperCannons(world);
    for (index = 0; index < 4; index++) {
        instance = NuSpecialGetInstAnim(&LevHSpecial[3 + index]);
        if (LevFlag[index] == 0) {
            if (instance->ltime > 1.0f) {
                PlaySfx("env_padLight_on", NuSpecialGetDrawPos(&LevHSpecial[3 + index]));
                LevFlag[index] = 1;
            }
        } else if (instance->ltime == 1.0f) {
            LevFlag[index] = 0;
        }
    }
}

void HothEscapeC_Reset(WORLDINFO *world) {
    ResetTrooperCannons(world, 0x28);
}

void HothEscapeD_Update(WORLDINFO *world) {
    UpdateTrooperCannons(world);
}

static void AsteroidChase_FindAsteroidShards(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "small_pop_bit1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "small_pop_bit2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "small_pop_bit3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "small_pop_bit4", 1);
}

void FUN_0046edc0(WORLDINFO *world) {
    NUHSPECIAL specials[128];
    ASTEROID *asteroid;
    char *name;
    int count;
    int index;
    int blowup;
    BLOWNUP *blown_up;
    int type;
    int speed;
    int step;
    nasteroids = 0;
    count = NuSpecialFindMulti(world->current_gscn, specials, "asteroid", 128, 0);
    for (index = 0; index < count; index++) {
        asteroid = &asteroids[nasteroids];
        asteroid->special = specials[index];
        name = NuSpecialGetName(&asteroid->special);
        type = 0;
        if (name != NULL && NuStrIStr(name, "asteroid_a") == NULL) {
            if (NuStrIStr(name, "asteroid_pop") != NULL) {
                type = 0;
            } else if (NuStrIStr(name, "asteroid_b") != NULL) {
                type = 1;
            } else if (NuStrIStr(name, "asteroid_c") != NULL) {
                type = 2;
            }
        }
        for (blowup = 0; blowup < WORLD->blownup_count; blowup++) {
            blown_up = world->blownups[blowup];
            if (NuSpecialCompare(&blown_up->blowup->special, &asteroid->special) != 0) {
                asteroid->blown_up = blown_up;
            }
        }
        speed = maxrotspd[type];
        step = 0xffff / (speed * 2) + 1;
        asteroid->rotation_speed_x = speed - qrand() / step;
        asteroid->rotation_speed_y = speed - qrand() / step;
        nasteroids++;
    }
}

void UpdateAsteroids(void) {
    ASTEROID *asteroid;
    NUMTX *matrix;
    int index;
    for (index = 0; index < nasteroids; index++) {
        asteroid = &asteroids[index];
        if (NuSpecialGetVisibilityFn(&asteroid->special) != 0) {
            asteroid->activated = 0;
            matrix = NuSpecialGetDrawMtx(&asteroid->special);
            if (matrix != NULL) {
                NuMtxPreRotateX(matrix, (int)(asteroid->rotation_speed_x * FRAMETIME));
                NuMtxPreRotateY(matrix, (int)(asteroid->rotation_speed_x * FRAMETIME));
                NuSpecialUpdate(&asteroid->special);
            }
        } else if (asteroid->activated == 0) {
            asteroid->activated = 1;
            asteroid->blown_up->blowup->type->score = 0;
        }
    }
}

static void DrawFalconSpotLights(GAMEOBJECT *object) {
    NUMTX matrix;
    if ((object->player_slot != 0 && object->player_slot != 1) || object->id != 0x21 || WORLD->level_objects[0x21f].active == 0) {
        return;
    }
    if (object->character_model->points_of_interest[4] != NULL) {
        matrix = object->player.locator_matrices[4];
        NuSpecialDrawAt(&WORLD->level_objects[0x21f].special, &matrix);
    }
    spotLightA_yrot[object->player_index] += FRAMETIME * 0.2f;
    if (spotLightA_yrot[object->player_index] > 1.0f) {
        spotLightA_yrot[object->player_index] -= 1.0f;
    }
    spotLightA_zrot[object->player_index] += FRAMETIME * 0.2f;
    if (spotLightA_zrot[object->player_index] > 1.0f) {
        spotLightA_zrot[object->player_index] -= 1.0f;
    }
    if (object->character_model->points_of_interest[5] != NULL) {
        matrix = object->player.locator_matrices[5];
        NuSpecialDrawAt(&WORLD->level_objects[0x21f].special, &matrix);
    }
    spotLightB_yrot[object->player_index] += FRAMETIME * 0.2f;
    if (spotLightB_yrot[object->player_index] > 1.0f) {
        spotLightB_yrot[object->player_index] -= 1.0f;
    }
    spotLightB_zrot[object->player_index] += FRAMETIME * 0.2f;
    if (spotLightB_zrot[object->player_index] > 1.0f) {
        spotLightB_zrot[object->player_index] -= 1.0f;
    }
}

void AsteroidChaseA_Init(WORLDINFO *world) {
    AsteroidChase_FindAsteroidShards(world);
    g_unk037075cc = 2;
    g_unk0370799c = 0;
    LevGizObst[0] = Obstacle_Find(world, "laser1_off");
    LevGizObst[1] = Obstacle_Find(world, "laser2_off");
    LevFlag[g_unk0370799c] = 0;
}

void AsteroidChaseA_Reset(WORLDINFO *world) {
    FUN_0046edc0(world);
}

void AsteroidChaseA_Update(WORLDINFO *world) {
    UpdateAsteroids();
}

void AsteroidChaseB_Init(WORLDINFO *world) {
    NUHSPECIAL specials[4];
    int count;
    int index;
    int blowup;
    BLOWNUP *blown_up;
    AsteroidChase_FindAsteroidShards(world);
    count = NuSpecialFindMulti(world->current_gscn, specials, "classic", 4, 0);
    for (index = 0; index < count; index++) {
        for (blowup = 0; blowup < WORLD->blownup_count; blowup++) {
            blown_up = world->blownups[blowup];
            if (NuSpecialCompare(&blown_up->blowup->special, &specials[index]) != 0) {
                LevBlowUp[index].blown_up = blown_up;
            }
        }
    }
    LevFlag[0] = 0;
    LevGizObst[0] = Obstacle_Find(world, "closing");
    LevGizObst[1] = Obstacle_Find(world, "abit1");
    LevGizObst[2] = Obstacle_Find(world, "abit2");
    LevGizObst[3] = Obstacle_Find(world, "abit3");
    LevGizObst[4] = Obstacle_Find(world, "abit4");
    LevGizObst[5] = Obstacle_Find(world, "abitmore1");
    LevGizObst[6] = Obstacle_Find(world, "abitmore2");
    LevGizObst[7] = Obstacle_Find(world, "abitmore3");
    LevGizObst[8] = Obstacle_Find(world, "abitmore4");
    LevGizObst[9] = Obstacle_Find(world, "abitmore5");
    LevGizObst[10] = Obstacle_Find(world, "abitmore6");
    LevGizObst[11] = Obstacle_Find(world, "nearly1");
    LevGizObst[12] = Obstacle_Find(world, "nearly2");
    LevGizObst[13] = Obstacle_Find(world, "nearly3");
    LevGizObst[14] = Obstacle_Find(world, "nearly4");
    LevGizObst[15] = Obstacle_Find(world, "opening");
    LevArea[0] = AISysFindArea(WORLD->ai_sys, "In_Cave");
    LevTime[0] = 0.0f;
    LevTime[1] = 0.0f;
    spotLightA_yrot[1] = 0.0f;
    spotLightA_yrot[0] = 0.0f;
    spotLightA_zrot[1] = 0.0f;
    spotLightA_zrot[0] = 0.0f;
    spotLightB_yrot[1] = 0.5f;
    spotLightB_yrot[0] = 0.5f;
    spotLightB_zrot[1] = 0.5f;
    spotLightB_zrot[0] = 0.5f;
    drawLights = 0;
}

void AsteroidChaseB_Update(WORLDINFO *world) {
    float position;
    int moving;
    int index;
    UpdateAsteroids();
    for (index = 0; index < 4; index++) {
        if (LevBlowUp[index].blown_up != NULL && (LevBlowUp[index].blown_up->blowup->flags & 0x100) != 0 &&
            (LevFlag[0] & (1 << index)) == 0) {
            LevFlag[0] |= 1 << index;
            AddMiscPickups(&LevBlowUp[index].blown_up->blowup->position, -1, -1, 1);
        } else if (LevBlowUp[index].blown_up != NULL && (LevBlowUp[index].blown_up->blowup->flags & 0x100) == 0 &&
                   (LevFlag[0] & (1 << index)) != 0) {
            LevFlag[0] &= ~(1 << index);
        }
    }
    moving = 0;
    for (index = 0; moving == 0 && index < 16; index++) {
        if (LevGizObst[index] != NULL) {
            position = GameAnimSet_GetAnimPos(LevGizObst[index]->anim_set, 0);
            if (position > 0.0f && position < 1.0f) {
                moving = 1;
            }
        }
    }
    if (moving != 0) {
        NewRumbleAllPlayers(0.7f * (qrand() * (1.0f / 65535.0f)), 0, 0);
    }
    for (index = 0; index < 2; index++) {
        if (Player[index] != NULL && Player[index]->id == 0x21 && LevArea[0] != NULL &&
            (((u64)1 << Player[index]->object_id) & LevArea[0]->checks) != 0) {
            if (LevTime[index] >= 2.0f) {
                LevTime[index] = 2.0f;
                Player[index]->layer_mask |= 8;
                drawLights = 1;
            } else {
                LevTime[index] += FRAMETIME;
            }
        } else if (Player[index] != NULL && Player[index]->id == 0x21) {
            if (LevTime[index] > 0.0f) {
                LevTime[index] -= FRAMETIME;
            } else {
                Player[index]->layer_mask &= ~8;
                drawLights = 0;
                LevTime[index] = 0.0f;
            }
        } else {
            LevTime[index] = 0.0f;
        }
    }
}

void AsteroidChaseB_Draw(WORLDINFO *world) {
    int index;
    for (index = 0; index < 2; index++) {
        if (drawLights != 0 && Player[index] != NULL) {
            DrawFalconSpotLights(Player[index]);
        }
    }
}

void AsteroidChaseC_Init(WORLDINFO *world) {
    NUHSPECIAL specials[7];
    int count;
    int index;
    int blowup;
    BLOWNUP *blown_up;
    AsteroidChase_FindAsteroidShards(world);
    NuSpecialFind(world->current_gscn, &finalAsteroids[0].special, "blockrock", 1);
    finalAsteroids[0].rotation_speed_x = 4551.0f - qrand() * (4551.0f * 2.0f / (65535.0f + 4551.0f * 2.0f));
    finalAsteroids[0].rotation_speed_y = 4551.0f - qrand() * (4551.0f * 2.0f / (65535.0f + 4551.0f * 2.0f));
    if (finalAsteroids[0].rotation_speed_x < 910 && finalAsteroids[0].rotation_speed_x > -910) {
        finalAsteroids[0].rotation_speed_x = 0x555;
    }
    if (finalAsteroids[0].rotation_speed_y < 910 && finalAsteroids[0].rotation_speed_y > -910) {
        finalAsteroids[0].rotation_speed_y = 0x555;
    }
    count = NuSpecialFindMulti(world->current_gscn, specials, "targ", 7, 0) + 1;
    for (index = 1; index < count; index++) {
        finalAsteroids[index].special = specials[index - 1];
        for (blowup = 0; blowup < WORLD->blownup_count; blowup++) {
            blown_up = world->blownups[blowup];
            if (NuSpecialCompare(&blown_up->blowup->special, &finalAsteroids[index].special) != 0) {
                finalAsteroids[index].blown_up = blown_up;
            }
            finalAsteroids[index].rotation_speed_x = finalAsteroids[0].rotation_speed_x;
            finalAsteroids[index].rotation_speed_y = finalAsteroids[0].rotation_speed_y;
        }
    }
}

void AsteroidChaseC_Update(WORLDINFO *world) {
    NUMTX *matrix;
    int index;
    UpdateAsteroids();
    for (index = 0; index < 8; index++) {
        if (NuSpecialGetVisibilityFn(&finalAsteroids[index].special) != 0) {
            matrix = NuSpecialGetDrawMtx(&finalAsteroids[index].special);
            if (matrix != NULL) {
                NuMtxPreRotateX(matrix, (int)(finalAsteroids[index].rotation_speed_x * FRAMETIME));
                NuMtxPreRotateY(matrix, (int)(finalAsteroids[index].rotation_speed_x * FRAMETIME));
                NuSpecialUpdate(&finalAsteroids[index].special);
                if (finalAsteroids[index].blown_up != NULL) {
                    finalAsteroids[index].blown_up->blowup->flags |= 2;
                }
            }
        }
    }
}

void DagobahA_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "lrg_box_3", 0);
}

void DagobahA_Reset(WORLDINFO *world) {
    LevPickup[0] = FUN_00469520(0, 1);
}

void DagobahA_Update(WORLDINFO *world) {
    if (LevPickup[0] == 0 && FUN_00469520(0, 1) != 0) {
        SetLevPickupFlag(0);
    }
    if (LevPickup[4] == 0 && world->chain_phase[0x2c] == world->chain_phase_count[0x2c] - 1) {
        LevTime[3] += FRAMETIME;
        if (LevTime[3] >= 1.5f) {
            SetLevPickupFlag(4);
        }
    }
}

void DagobahB_Init(WORLDINFO *world) {
    InitLevChainChar(0x24, "tractor_1");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "cut_barrier", 1);
    if (world->terrain != NULL) {
        if (NuSpecialFind(world->current_gscn, &LevHSpecial[10], "pad_2_base_2", 1) != 0) {
            LevSafePlatID[0] = FindPlatInst(NuSpecialGetInstanceix(&LevHSpecial[10]));
        }
        if (NuSpecialFind(world->current_gscn, &LevHSpecial[11], "pad_4_base_2", 1) != 0) {
            LevSafePlatID[1] = FindPlatInst(NuSpecialGetInstanceix(&LevHSpecial[11]));
        }
    }
}

void DagobahB_Update(WORLDINFO *world) {
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[0], FreePlay == 0);
    }
}

void DagobahC_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "xwing", 0);
    LevForceObj[1] = FindForceObject(world, "gate1", 0);
    LevForceObj[2] = FindForceObject(world, "green_plant_18", 0);
    LevForceObj[3] = FindForceObject(world, "vine_01", 0);
    LevForceObj[4] = FindForceObject(world, "vine_02", 0);
    LevForceObj[5] = FindForceObject(world, "vine_03", 0);
    LevForceObj[6] = FindForceObject(world, "vine_04", 0);
    LevForceObj[7] = FindForceObject(world, "vine_05", 0);
    LevForceObj[8] = FindForceObject(world, "vine_06", 0);
    LevForceObj[9] = FindForceObject(world, "vine_07", 0);
    LevForceObj[10] = FindForceObject(world, "vine_08", 0);
    LevForceObj[11] = FindForceObject(world, "vine_09", 0);
    LevForceObj[12] = FindForceObject(world, "vine_10", 0);
    LevForceObj[13] = FindForceObject(world, "vine_11", 0);
    LevBuildIt[0] = BuildIt_Find(world, "buildit3");
}

void DagobahC_Reset(WORLDINFO *world) {
    int index;
    if (LevBuildIt[0] != NULL && LevBuildIt[0]->complete == 2 && world->chain_phase[0x29] == 6 && world->chain_phase[0x2b] == 0) {
        BuildIt_SetToEnd(LevBuildIt[0]);
    }
    if (g_unk00669e3c != 0) {
        if (LevForceObj[0] != NULL) {
            NuSpecialSetVisibility(&LevForceObj[0]->special, 1);
        }
        if (LevForceObj[1] != NULL) {
            NuSpecialSetVisibility(&LevForceObj[1]->special, 0);
        }
    }
    if (CutScenePlayer != NULL) {
        for (index = 1; index <= 13; index++) {
            if (LevForceObj[index] != NULL) {
                NuSpecialSetVisibility(&LevForceObj[index]->special, 0);
            }
        }
    }
}

void DagobahC_Update(WORLDINFO *world) {
    if (FreePlay != 0) {
        if (FinishForce(0, 0, 1, 0.0f) != 0) {
            CompleteLevel(WORLD);
        }
    } else if (FinishForce(0, 0, 1, 0.0f) != 0) {
        NewCutScene(NULL, WORLD, "dagobah_outro");
    }
    if (g_unk00669e3c == 0 && LevForceObj[1] != NULL && (LevForceObj[1]->flags & 0x101) != 0) {
        g_unk00669e3c = 1;
    }
}

void DagobahD_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "cage2", 0);
    LevGizObst[0] = Obstacle_Find(world, "platform1down");
    LevGizObst[1] = Obstacle_Find(world, "platform2down");
    LevGizObst[2] = Obstacle_Find(world, "platform3down");
}

void DagobahD_Reset(WORLDINFO *world) {
    LevGameObject[0] = FindGameObject(0x23, 1, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
    if (LevGizObst[0] != NULL && WORLD->chain_phase[0] >= 1) {
        Obstacle_SetToEnd(LevGizObst[0]);
    }
    if (LevGizObst[1] != NULL && WORLD->chain_phase[1] >= 1) {
        Obstacle_SetToEnd(LevGizObst[1]);
    }
    if (LevGizObst[2] != NULL && WORLD->chain_phase[2] >= 1) {
        Obstacle_SetToEnd(LevGizObst[2]);
    }
}

void DagobahD_Update(WORLDINFO *world) {
    if (LevPickup[1] == 0 && FUN_00469520(0, 1) != 0) {
        SetLevPickupFlag(1);
    }
}

void DagobahE_Update(WORLDINFO *world) {
    LevUpdateChainCounter(0xbf, 0x8f, 0x1f, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    if (LevPickup[2] == 0 && FUN_00469520(0, 1) != 0) {
        SetLevPickupFlag(2);
    }
}

void CloudCityEscapeA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "conveyor_moving");
    LevBuildIt[0] = BuildIt_Find(world, "fixit_1");
    LevBuildIt[1] = BuildIt_Find(world, "fixit_2");
    LevBuildIt[2] = BuildIt_Find(world, "fixit_4");
    LevForceObj[0] = FindForceObject(world, "pot_open", 0);
    LevGizObst[2] = Obstacle_Find(world, "chairs");
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "BobaFightStarted", NULL);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "push_1_complete", 1);
    LevFlag[0] = 0;
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "gas_1_out", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "gas_2_out", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "gas_3_out", 1);
}

void CloudCityEscapeA_Reset(WORLDINFO *world) {
    LevPickup[0x64] = g_unk0370778c == 0;
    LevPickup[0x65] = g_unk0370778c == 1;
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "BobaFightStarted", NULL);
}

void CloudCityEscapeA_Update(WORLDINFO *world) {
    int index;
    if (g_unk00669dec < 3) {
        if (g_unk0370e4e0[0] == 0 && LevBuildIt[1] != NULL && LevBuildIt[1]->complete == 2) {
            g_unk0370e4e0[0] = 1;
            g_unk00669dec++;
            AddGameMsgCount(&LevBuildIt[1]->position, g_unk00669dec, 3, 0xff, 0xff, 0xff);
            if (g_unk00669dec == 3) {
                g_unk0370778c = 0;
                SetLevPickupFlag(0x64);
            }
        }
        if (g_unk0370e4e0[1] == 0 && LevBuildIt[2] != NULL && LevBuildIt[2]->complete == 2) {
            g_unk0370e4e0[1] = 1;
            g_unk00669dec++;
            AddGameMsgCount(&LevBuildIt[2]->position, g_unk00669dec, 3, 0xff, 0xff, 0xff);
            if (g_unk00669dec == 3) {
                g_unk0370778c = 1;
                SetLevPickupFlag(0x65);
            }
        }
    }
    if (LevPickup[2] == 0 && FUN_00469520(0, 1) != 0) {
        SetLevPickupFlag(2);
    }
    if (LevPickup[3] == 0 && LevObstFinished(2, 1, 0) != 0) {
        SetLevPickupFlag(3);
    }
    TerSurface[14].flags = 0x2002;
    if (world->chain_phase[0xd] == 1) {
        TerSurface[14].flags = 0x6042;
    }
    if (LevFlag[0] == 0 && NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
        PlaySfx("env_ctrl_desk_on", NuSpecialGetDrawPos(&LevHSpecial[0]));
        LevFlag[0] = 1;
    }
    for (index = 1; index <= 3; index++) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[index]) != 0) {
            PlaySfx("env_steam_lp", NuSpecialGetDrawPos(&LevHSpecial[index]));
        }
    }
}

void CloudCityEscapeB_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "slave1_level", 1);
}

void CloudCityEscapeB_Update(WORLDINFO *world) {
    int visible = FreePlay != 0;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[0], visible);
    }
    LevPickup[1] = visible;
}

void CloudCityEscapeC_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "conveyor_moving");
    LevGizObst[1] = Obstacle_Find(world, "conveyor_button");
    LevBuildIt[0] = BuildIt_Find(world, "fixit_2");
    LevGizObst[2] = Obstacle_Find(world, "chandelier");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "gas_1_out", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "gas_2_out", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "gas_3_out", 1);
}

void CloudCityEscapeC_Reset(WORLDINFO *world) {
    LevPickup[0x66] = g_unk0370778c == 2;
}

void CloudCityEscapeC_Update(WORLDINFO *world) {
    int index;
    if (g_unk00669dec < 3 && g_unk0370e4e0[2] == 0 && LevBuildIt[0] != NULL && LevBuildIt[0]->complete == 2) {
        g_unk0370e4e0[2] = 1;
        g_unk00669dec++;
        AddGameMsgCount(&LevBuildIt[0]->position, g_unk00669dec, 3, 0xff, 0xff, 0xff);
        if (g_unk00669dec == 3) {
            g_unk0370778c = 2;
            SetLevPickupFlag(0x66);
        }
    }
    TerSurface[14].flags = 0x2002;
    if (world->chain_phase[5] < 2) {
        TerSurface[14].flags = 0x6042;
    }
    if (LevPickup[7] == 0 && LevObstFinished(2, 1, 0) != 0) {
        SetLevPickupFlag(7);
    }
    for (index = 0; index < 3; index++) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[index]) != 0) {
            PlaySfx("env_steam_lp", NuSpecialGetDrawPos(&LevHSpecial[index]));
        }
    }
}

void CloudCityTrapA_Init(WORLDINFO *world) {
    InitLevChainChar(2, "troopercannon_1");
    LevBuildIt[0] = BuildIt_Find(world, "buildit2");
}

void CloudCityTrapA_Reset(WORLDINFO *world) {
    char name[20];
    int index;
    LevGameObject[0] = FindGameObject(0x23, 1, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
    LevGizObst[0] = Obstacle_Find(world, "chamber");
    LevGizObst[1] = Obstacle_Find(world, "carbon_minikit");
    for (index = 1; index < 9; index++) {
        sprintf(name, "dummy_steam_on_%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[0], name, 1);
    }
}

void CloudCityTrapA_Update(WORLDINFO *world) {
    NUVEC position = {33.0f, -0.75f, -3.0f};
    int index;
    if (LevGizObst[0] != NULL && ObstacleChain_GetPhase(WORLD, LevGizObst[0]->chain) == 1) {
        AIAntinodeCreateSingleFrame(&position, 0.5f);
    }
    for (index = 0; index < 8; index++) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[index]) != 0) {
            PlaySfx("env_steam_lp", NuSpecialGetDrawPos(&LevHSpecial[index]));
        }
    }
    if (LevPickup[1] == 0 && ObstacleChain_GetPhase(world, 5) == 5) {
        SetLevPickupFlag(1);
    }
}

void CloudCityTrapB_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "minikit");
}

void CloudCityTrapB_Reset(WORLDINFO *world) {
    LevGameObject[0] = FindGameObject(0x23, 1, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
    LevAIMessage[1] = CheckAIMessage(gizaimessagesys, "TrapBEndFight", NULL);
}

void CloudCityTrapB_Update(WORLDINFO *world) {
    if (LevAIMessage[1] != NULL && LevAIMessage[1]->val == 1.0f) {
        if (FreePlay != 0) {
            KillBossCompleteLevel(0x23, 0, 0.0f);
        } else {
            KillBossNewLevel(0x23, 0, 0.0f, 0x73);
        }
    }
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
}

void CloudCityTrapC_Reset(WORLDINFO *world) {
    LevGameObject[0] = FindGameObject(0x23, 1, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
    LevPathCnx[0] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "gap1_a", "gap1_b", &LevPathCnxDir);
    LevGizObst[0] = Obstacle_Find(world, "plat_1");
    LevGizObst[1] = Obstacle_Find(world, "lift_stop1");
}

void CloudCityTrapC_Update(WORLDINFO *world) {
    unsigned int flags = 0;
    if (LevPathCnx[0] != NULL) {
        LevPathCnx[0]->flags[LevPathCnxDir] &= 0x7fffeffb;
        if ((LevGizObst[1] != NULL && Obstacle_AtStart(LevGizObst[1]) == 0 && player->collision_position.z < -20.0f) ||
            player->collision_position.z < -21.0f) {
            flags = 0x1000;
        }
        if (LevGizObst[0] != NULL && Obstacle_AtStart(LevGizObst[0]) == 0) {
            flags |= 4;
        }
        if (flags == 0) {
            flags = 0x80000000;
        }
        LevPathCnx[0]->flags[LevPathCnxDir] |= flags;
    }
}

void DagobahD_Panel(WORLDINFO *world) {
    if (LevGameObject[0] != NULL && LevAIMessage[0] != NULL && LevAIMessage[0]->val == 1.0f) {
        DrawBossHitPoints(LevGameObject[0]);
    }
}

static RADIO g_unk00669df0[3];
static int g_unk0066a280;

static void InitRadio(WORLDINFO *world, char *obstacle, char *special) {
    if (g_unk0066a280 < 3 && obstacle != NULL && special != NULL) {
        g_unk00669df0[g_unk0066a280].obstacle = Obstacle_Find(world, obstacle);
        NuSpecialFind(world->current_gscn, &g_unk00669df0[g_unk0066a280].special, special, 1);
        if (g_unk00669df0[g_unk0066a280].obstacle != NULL && NuSpecialExistsFn(&g_unk00669df0[g_unk0066a280].special) != 0) {
            g_unk0066a280++;
        }
    }
}

static void ResetRadios(void) {
    int index;
    for (index = 0; index < g_unk0066a280; index++) {
        if (g_unk00669df0[index].obstacle != NULL) {
            g_unk00669df0[index].state = 0;
            g_unk00669df0[index].timer = 0.0f;
        }
    }
}

/* The radios of the palace: each plays for a while when its chain of obstacles is done, and beats with the music. */
void UpdateRadio(WORLDINFO *world) {
    NUMTX *matrix;
    NUMTX *draw_matrix;
    NUVEC scale;
    int angle = 0;
    int index;
    for (index = 0; index < g_unk0066a280; index++) {
        if (g_unk00669df0[index].obstacle != NULL && g_unk00669df0[index].obstacle->chain != -1) {
            switch (g_unk00669df0[index].state) {
                case 2:
                    if (ObstacleChain_GetPhase(world, g_unk00669df0[index].obstacle->chain) != g_unk00669df0[index].obstacle->chain_phase) {
                        g_unk00669df0[index].state = 0;
                        g_unk00669df0[index].timer = 0.0f;
                    }
                    break;
                case 1:
                    if (ObstacleChain_GetPhase(world, g_unk00669df0[index].obstacle->chain) != g_unk00669df0[index].obstacle->chain_phase) {
                        g_unk00669df0[index].state = 0;
                        g_unk00669df0[index].timer = 0.0f;
                    } else {
                        g_unk00669df0[index].timer -= FRAMETIME;
                        if (g_unk00669df0[index].timer <= 0.0f) {
                            g_unk00669df0[index].timer = 0.0f;
                            g_unk00669df0[index].state = 2;
                        }
                    }
                    break;
                case 0:
                    if (ObstacleChain_GetPhase(world, g_unk00669df0[index].obstacle->chain) == g_unk00669df0[index].obstacle->chain_phase) {
                        g_unk00669df0[index].state = 1;
                        g_unk00669df0[index].timer = g_unk00646644;
                    }
                    break;
            }
            if (g_unk00669df0[index].state == 1) {
                PlaySfx("swdisco", NuSpecialGetDrawPos(&g_unk00669df0[index].special));
                angle = (int)(NuFmod(g_unk00669df0[index].timer, g_unk00646648) * 65536.0f);
            }
            if (NuSpecialExistsFn(&g_unk00669df0[index].special) != 0) {
                matrix = NuSpecialGetMtx(&g_unk00669df0[index].special);
                draw_matrix = NuSpecialGetDrawMtx(&g_unk00669df0[index].special);
                *draw_matrix = *matrix;
                if (angle != 0) {
                    scale.y = scale.z = scale.x = g_unk0064664c * NU_SIN_LUT(angle) + 1.0f;
                    NuMtxPreScale(draw_matrix, &scale);
                    NuSpecialUpdate(&g_unk00669df0[index].special);
                }
            }
        }
    }
}

extern "C" float FUN_00470ab0(void) {
    int index;
    for (index = 0; index < g_unk0066a280; index++) {
        if (g_unk00669df0[index].state == 1) {
            return 1.0f;
        }
    }
    return 0.0f;
}

void JabbasPalaceA_Init(WORLDINFO *world) {
    InitRadio(world, "radio", "radio_01");
    LevForceObj[0] = FindForceObject(world, "push_box_ent", 0);
    LevForceObj[1] = FindForceObject(world, "torch7", 0);
    LevForceObj[2] = FindForceObject(world, "torch8", 0);
    LevForceObj[3] = FindForceObject(world, "push_box_ent1", 0);
    LevBlowUp[0].force = FindForceBlowUp(world, LevForceObj[3], NULL, NULL);
    LevGizObst[1] = Obstacle_Find(world, "bigdoor");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "grill_02", 1);
}

void JabbasPalaceA_Reset(WORLDINFO *world) {
    ResetRadios();
}

void JabbasPalaceA_Update(WORLDINFO *world) {
    NUVEC position = {-0.01503f, 0.7414f, 11.5824f};
    AIANTINODE *antinode;
    UpdateRadio(world);
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[0]) == 0) {
        antinode = AIAntinodeCreateSingleFrame(&position, 1.0f);
        if (antinode != NULL) {
            antinode->type = 2;
            antinode->rx = 0.82443f;
            antinode->rz = 1.0f;
        }
    }
    if (LevForceObj[0] != NULL && LevForceObj[0]->active) {
        AIAntinodeCreateSingleFrame(&LevForceObj[0]->position, 0.3f);
    }
    if (LevForceObj[3] != NULL && LevForceObj[3]->active && (LevForceObj[3]->flags & 1) == 0) {
        AIAntinodeCreateSingleFrame(&LevForceObj[3]->position, 0.3f);
    }
}

static GIZSPINNER *g_unk00669dc4;
static GIZSPINNER *g_unk00669dc8;

void JabbasPalaceB_Init(WORLDINFO *world) {
    g_unk00669dc4 = Spinner_FindBySpecialName(world, "spin_bridge1");
    g_unk00669dc8 = Spinner_FindBySpecialName(world, "spin_bridge3");
    LevGizObst[0] = ObstacleChains_FindPhase(world, 0x1d, 1, NULL);
    LevGizObst[1] = ObstacleChains_FindPhase(world, 0x1e, 2, NULL);
    LevGizObst[2] = ObstacleChains_FindPhase(world, 0x1f, 2, NULL);
    InitRadio(world, "radio", "radio_01");
    LevGizObst[5] = Obstacle_Find(world, "warden_door");
    LevForceObj[5] = FindForceObject(world, "prison_stone", 0);
}

void JabbasPalaceB_Update(WORLDINFO *world) {
    if (g_unk00669dc4 != NULL) {
        if (g_unk00669dc8 != NULL) {
            if (g_unk00669dc4->player != -1 && g_unk00669dc8->player != -1) {
                g_unk00669dc4->flags &= ~0x20;
                g_unk00669dc8->flags &= ~0x20;
            } else {
                g_unk00669dc4->flags |= 0x20;
                g_unk00669dc8->flags |= 0x20;
            }
        } else {
            g_unk00669dc4->flags |= 0x20;
        }
    } else if (g_unk00669dc8 != NULL) {
        g_unk00669dc8->flags |= 0x20;
    }
    UpdateRadio(world);
}

void JabbasPalaceD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "HanSolo_lever");
    InitRadio(world, "radio", "radio_01");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "curtain_a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "curtain_b", 1);
}

void JabbasPalaceD_Reset(WORLDINFO *world) {
    int visible = FreePlay == 0;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[0], visible);
    }
    if (NuSpecialExistsFn(&LevHSpecial[1]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[1], visible);
    }
    ResetRadios();
}

void JabbasPalaceD_Update(WORLDINFO *world) {
    FinishObstNewLevel(0, 0, 1, 2.0f, FreePlay != 0 ? 0x80 : 0x81);
    UpdateRadio(world);
}

void JabbasPalaceE_Init(WORLDINFO *world) {
    InitRadio(world, "radio", "radio_01");
    LevForceObj[0] = FindForceObject(world, "proximity_01", 0);
    LevForceObj[1] = FindForceObject(world, "proximity_02", 0);
    LevFlag[6] = 0;
    LevFlag[7] = 0;
}

void JabbasPalaceE_Reset(WORLDINFO *world) {
    LevGameObject[0] = GetNamedGameObject(world->ai_sys, "AI_rancor");
    LevArea[0] = AISysFindArea(world->ai_sys, "Alcove_1");
    LevArea[1] = AISysFindArea(world->ai_sys, "Alcove_2");
    LevArea[2] = AISysFindArea(world->ai_sys, "Back_Room");
    ResetRadios();
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
}

void JabbasPalaceE_Update(WORLDINFO *world) {
    GAMEOBJECT *object;
    int index;
    if (FreePlay != 0) {
        KillBossCompleteLevel(0x7a, 0, 0.0f);
    } else {
        KillBossNewLevel(0x7a, 0, 0.0f, 0x82);
    }
    if (LevGameObject[0] != NULL) {
        LevGameObject[0]->excluded_opponents = 0;
        if (aicreature_sets_alive[0] != 0) {
            for (index = 0; index < 8; index++) {
                if (Player[index] != NULL) {
                    LevGameObject[0]->excluded_opponents |= (u64)1 << Player[index]->object_id;
                }
            }
        } else {
            for (index = 0; index < 8; index++) {
                object = Player[index];
                if (object != NULL && ((LevArea[0] != NULL && (LevArea[0]->checks & ((u64)1 << object->object_id)) != 0) ||
                                       (LevArea[1] != NULL && (LevArea[1]->checks & ((u64)1 << object->object_id)) != 0) ||
                                       (LevArea[2] != NULL && (LevArea[2]->checks & ((u64)1 << object->object_id)) != 0))) {
                    LevGameObject[0]->excluded_opponents |= (u64)1 << object->object_id;
                }
            }
        }
    }
    UpdateRadio(world);
    if (world->chain_phase[1] == 2) {
        if (LevFlag[6] == 0) {
            PlaySfx("exp_minecart", &LevForceObj[0]->position);
            LevFlag[6] = 1;
        }
    } else {
        LevFlag[6] = 0;
    }
    if (world->chain_phase[2] == 2) {
        if (LevFlag[7] == 0) {
            PlaySfx("exp_minecart", &LevForceObj[1]->position);
            LevFlag[7] = 1;
        }
    } else {
        LevFlag[7] = 0;
    }
}

static SARLACC_DISCO sarlaccdisco;

int SarlaccPitDiscoActive(void) {
    if (WORLD->level_idx == 0x87 && sarlaccdisco.complete_message != NULL && sarlaccdisco.complete_message->val == 1.0f) {
        return 1;
    }
    return 0;
}

void SarlaccPitB_Init(WORLDINFO *world) {
    char name[32];
    NUVEC *position;
    memset(&sarlaccdisco, 0, sizeof(sarlaccdisco));
    sarlaccdisco.count = 0;
    do {
        if (sarlaccdisco.count < 9) {
            sprintf(name, "dot_off_0%d", sarlaccdisco.count + 1);
        } else {
            sprintf(name, "dot_off_%d", sarlaccdisco.count + 1);
        }
        NuSpecialFind(WORLD->current_gscn, &sarlaccdisco.off[sarlaccdisco.count], name, 1);
        if (sarlaccdisco.count < 9) {
            sprintf(name, "dot_flash_0%d", sarlaccdisco.count + 1);
        } else {
            sprintf(name, "dot_flash_%d", sarlaccdisco.count + 1);
        }
        NuSpecialFind(WORLD->current_gscn, &sarlaccdisco.flash[sarlaccdisco.count], name, 1);
        if (sarlaccdisco.count < 9) {
            sprintf(name, "dot_select_0%d", sarlaccdisco.count + 1);
        } else {
            sprintf(name, "dot_select_%d", sarlaccdisco.count + 1);
        }
        NuSpecialFind(WORLD->current_gscn, &sarlaccdisco.select[sarlaccdisco.count], name, 1);
        if (sarlaccdisco.count < 9) {
            sprintf(name, "dot_on_0%d", sarlaccdisco.count + 1);
        } else {
            sprintf(name, "dot_on_%d", sarlaccdisco.count + 1);
        }
        NuSpecialFind(WORLD->current_gscn, &sarlaccdisco.on[sarlaccdisco.count], name, 1);
        if (sarlaccdisco.count < 9) {
            sprintf(name, "dot_finish_0%d", sarlaccdisco.count + 1);
        } else {
            sprintf(name, "dot_finish_%d", sarlaccdisco.count + 1);
        }
        NuSpecialFind(WORLD->current_gscn, &sarlaccdisco.finish[sarlaccdisco.count], name, 1);
        if (NuSpecialExistsFn(&sarlaccdisco.off[sarlaccdisco.count]) == 0 ||
            NuSpecialExistsFn(&sarlaccdisco.flash[sarlaccdisco.count]) == 0 ||
            NuSpecialExistsFn(&sarlaccdisco.select[sarlaccdisco.count]) == 0 ||
            NuSpecialExistsFn(&sarlaccdisco.on[sarlaccdisco.count]) == 0 ||
            NuSpecialExistsFn(&sarlaccdisco.finish[sarlaccdisco.count]) == 0) {
            break;
        }
        if (sarlaccdisco.count == 0) {
            position = NuSpecialGetPos(&sarlaccdisco.off[0]);
            if (position != NULL) {
                sarlaccdisco.initial_height = position->y;
                sarlaccdisco.height = position->y;
            }
        }
        sarlaccdisco.count++;
    } while (sarlaccdisco.count < 16);
    sarlaccdisco.area = AISysFindArea(WORLD->ai_sys, "DISCO");
    InitRadio(world, "Speaker1", "Speaker1");
    InitRadio(world, "Speaker2", "Speaker2");
    InitRadio(world, "decks", "decks");
    NuSpecialFind(WORLD->current_gscn, &LevHSpecial[0], "force_engine_lump", 1);
    NuSpecialFind(WORLD->current_gscn, &LevHSpecial[1], "disco_base", 1);
}

void SarlaccPitB_Reset(WORLDINFO *world) {
    int index;
    memset(sarlaccdisco.panel_state, 0, sizeof(sarlaccdisco.panel_state));
    sarlaccdisco.phase = 0;
    sarlaccdisco.timer = 0.0f;
    sarlaccdisco.first_panel = -1;
    sarlaccdisco.second_panel = -1;
    for (index = 0; index < sarlaccdisco.count; index++) {
        NuSpecialSetVisibility(&sarlaccdisco.off[index], 1);
        NuSpecialSetVisibility(&sarlaccdisco.flash[index], 0);
        NuSpecialSetVisibility(&sarlaccdisco.on[index], 0);
        NuSpecialSetVisibility(&sarlaccdisco.finish[index], 0);
    }
    sarlaccdisco.help_message = SetAIMessage(gizaimessagesys, "HelpWithDisco", 0.0f, NULL);
    sarlaccdisco.complete_message = SetAIMessage(gizaimessagesys, "DiscoComplete", 0.0f, NULL);
    sarlaccdisco.state_message = SetAIMessage(gizaimessagesys, "DiscoState", 0.0f, NULL);
    sarlaccdisco.off_obstacle = Obstacle_Find(WORLD, "disco_off");
    sarlaccdisco.on_obstacle = Obstacle_Find(WORLD, "disco_on");
    if (sarlaccdisco.off_obstacle != NULL) {
        ObstacleChain_SetPhase(WORLD, sarlaccdisco.off_obstacle->chain, sarlaccdisco.off_obstacle->chain_phase, 0);
        Obstacle_PlayForwards(NULL, sarlaccdisco.off_obstacle, 0, 0);
    }
    LevGizObst[0] = Obstacle_Find(world, "disco_floor");
    LevGizObst[1] = Obstacle_Find(world, "exit");
    LevGizObst[2] = Obstacle_Find(world, "static_balls");
    LevGizObst[3] = Obstacle_Find(world, "spinning_balls");
    g_unk0370e06c[0] = AIPathFindLocator(world->ai_sys, "DiscoHelp");
    if (LevGizObst[2] != NULL && LevGizObst[3] != NULL) {
        if (ObstacleChain_GetPhase(WORLD, LevGizObst[2]->chain) == LevGizObst[2]->chain_phase) {
            Obstacle_Stop(NULL, LevGizObst[3]);
        } else {
            Obstacle_SetVisibility(LevGizObst[3], 0);
        }
    }
    ResetRadios();
}

/* A random panel of the floor in a state, but not the excluded one. */
static int PickNextDiscoTile(int state, int exclude) {
    int candidates[16];
    int count = 0;
    int index;
    int panel_count = sarlaccdisco.count;
    for (index = 0; index < panel_count; index++) {
        if (index != exclude && sarlaccdisco.panel_state[index] == state) {
            candidates[count++] = index;
        }
    }
    return count != 0 ? candidates[NuRand(NULL) % count] : -1;
}

static NUVEC sarlacc_lump_position;
static float sarlacc_engine_timer;

/* The dance floor: two players or one with help step on the panels that flash, until all of them are on. */
void SarlaccPitB_Update(WORLDINFO *world) {
    int index;
    int ready = 1;
    int controlled_panel;
    int occupied[2];
    int pass;
    int previous;
    int selected;
    int angle;
    float amount;
    float distance_x;
    float distance_z;
    NUVEC *position;
    NUVEC lump_position;
    NUVEC scale;
    NUMTX *matrix;
    NUMTX *draw_matrix;
    GAMEOBJECT *object;
    SetAIMessage(gizaimessagesys, "HelpWithDisco", 0.0f, sarlaccdisco.help_message);
    SetAIMessage(gizaimessagesys, "DiscoComplete", 0.0f, sarlaccdisco.complete_message);
    SetAIMessage(gizaimessagesys, "DiscoState", sarlaccdisco.phase, sarlaccdisco.state_message);
    for (index = 0; index < g_unk0066a280; index++) {
        if (g_unk00669df0[index].obstacle == NULL || g_unk00669df0[index].obstacle->chain == -1 ||
            ObstacleChain_GetPhase(world, g_unk00669df0[index].obstacle->chain) != g_unk00669df0[index].obstacle->chain_phase) {
            ready = 0;
        }
    }
    if (g_unk0066a284 != 0) {
        ready = 1;
    }
    switch (sarlaccdisco.phase) {
        case 2:
            SetAIMessage(gizaimessagesys, "DiscoComplete", 1.0f, sarlaccdisco.complete_message);
            if (LevGizObst[1] != NULL && Obstacle_AtStart(LevGizObst[1]) != 0) {
                Obstacle_PlayForwards(NULL, LevGizObst[1], 0, 0);
            }
            if (ready != 0 && ((player != NULL && (((u64)1 << player->object_id) & sarlaccdisco.area->checks) != 0) ||
                               (player2 != NULL && (((u64)1 << player2->object_id) & sarlaccdisco.area->checks) != 0))) {
                sarlaccdisco.timer = sarlaccdisco.timer + FRAMETIME;
                if (!(sarlaccdisco.timer > g_unk00646668)) {
                    break;
                }
            }
            SarlaccPitB_Reset(world);
            return;
        case 1:
            if (ready == 0) {
                SarlaccPitB_Reset(world);
                break;
            }
            controlled_panel = -1;
            for (pass = 0; pass < 2; pass++) {
                previous = sarlaccdisco.panel_state[sarlaccdisco.panels[pass]];
                sarlaccdisco.panel_state[sarlaccdisco.panels[pass]] = 1;
                occupied[pass] = 0;
                position = NuSpecialGetPos(&sarlaccdisco.flash[sarlaccdisco.panels[pass]]);
                for (index = 0; index < 8; index++) {
                    object = Player[index];
                    if (object != NULL && object->flags_1fc_bit_0 && object->character && object->ground_flags != 0) {
                        distance_x = position->x - object->position.x;
                        distance_z = position->z - object->position.z;
                        if (distance_x * distance_x + distance_z * distance_z < g_unk00646670 * g_unk00646670) {
                            occupied[pass] = 1;
                            sarlaccdisco.panel_state[sarlaccdisco.panels[pass]] = 2;
                            if (object == player) {
                                controlled_panel = sarlaccdisco.panels[pass];
                            }
                            break;
                        }
                    }
                }
                if (previous != sarlaccdisco.panel_state[sarlaccdisco.panels[pass]] &&
                    sarlaccdisco.panel_state[sarlaccdisco.panels[pass]] == 2) {
                    sarlaccdisco.last_selected_position = (NUVEC *)&NuSpecialGetDrawMtx(&sarlaccdisco.on[sarlaccdisco.panels[pass]])->_30;
                    PlaySfx("env_padlight_on", sarlaccdisco.last_selected_position);
                }
            }
            if (occupied[0] != 0 && occupied[1] != 0) {
                sarlaccdisco.timer = 0.0f;
                sarlaccdisco.panel_state[sarlaccdisco.first_panel] = 3;
                sarlaccdisco.panel_state[sarlaccdisco.second_panel] = 3;
                sarlaccdisco.first_panel = PickNextDiscoTile(0, -1);
                sarlaccdisco.second_panel = PickNextDiscoTile(0, sarlaccdisco.first_panel);
                if (sarlaccdisco.first_panel != -1 && sarlaccdisco.second_panel != -1) {
                    sarlaccdisco.panel_state[sarlaccdisco.first_panel] = 1;
                    sarlaccdisco.panel_state[sarlaccdisco.second_panel] = 1;
                } else {
                    sarlaccdisco.phase = 2;
                    for (index = 0; index < sarlaccdisco.count; index++) {
                        sarlaccdisco.panel_state[index] = 4;
                    }
                    if (sarlaccdisco.on_obstacle != NULL) {
                        ObstacleChain_SetPhase(WORLD, sarlaccdisco.on_obstacle->chain, sarlaccdisco.on_obstacle->chain_phase, 0);
                        Obstacle_PlayForwards(NULL, sarlaccdisco.on_obstacle, 0, 0);
                    }
                    if (LevGizObst[3] != NULL) {
                        Obstacle_PlayForwards(NULL, LevGizObst[3], 1, 0);
                    }
                }
            } else {
                sarlaccdisco.timer = sarlaccdisco.timer + FRAMETIME;
                if (sarlaccdisco.timer > g_unk00646674) {
                    sarlaccdisco.timer = 0.0f;
                    for (index = 0; index < 2; index++) {
                        selected = PickNextDiscoTile(3, -1);
                        if (selected != -1) {
                            sarlaccdisco.panel_state[selected] = 0;
                        }
                    }
                }
                if (player2 == NULL && g_unk0370e06c[0] != NULL) {
                    object = Player[0];
                    if (player == object) {
                        object = Player[1];
                    }
                    if (object != NULL) {
                        if (controlled_panel == sarlaccdisco.first_panel) {
                            position = NuSpecialGetPos(&sarlaccdisco.flash[sarlaccdisco.second_panel]);
                        } else if (controlled_panel == sarlaccdisco.second_panel) {
                            position = NuSpecialGetPos(&sarlaccdisco.flash[sarlaccdisco.first_panel]);
                        } else {
                            break;
                        }
                        if (position != NULL) {
                            SetAIMessage(gizaimessagesys, "HelpWithDisco", 1.0f, sarlaccdisco.help_message);
                            g_unk0370e06c[0]->pos.x = position->x;
                            g_unk0370e06c[0]->pos.z = position->z;
                        }
                    }
                }
            }
            break;
        case 0:
            if (LevGizObst[0] != NULL && Obstacle_Finished(LevGizObst[0]) != 0 && ready != 0 &&
                ((player != NULL && (((u64)1 << player->object_id) & sarlaccdisco.area->checks) != 0) ||
                 (player2 != NULL && (((u64)1 << player2->object_id) & sarlaccdisco.area->checks) != 0))) {
                sarlaccdisco.phase = 1;
                sarlaccdisco.timer = 0.0f;
                sarlaccdisco.first_panel = PickNextDiscoTile(0, -1);
                sarlaccdisco.second_panel = PickNextDiscoTile(0, sarlaccdisco.first_panel);
                if (sarlaccdisco.first_panel != -1 && sarlaccdisco.second_panel != -1) {
                    sarlaccdisco.panel_state[sarlaccdisco.first_panel] = 1;
                    sarlaccdisco.panel_state[sarlaccdisco.second_panel] = 1;
                }
                if (LevGizObst[2] != NULL) {
                    Obstacle_SetVisibility(LevGizObst[2], 0);
                }
                if (LevGizObst[3] != NULL) {
                    Obstacle_SetVisibility(LevGizObst[3], 1);
                }
            }
            break;
    }
    if (sarlaccdisco.phase != 0) {
        amount = (g_unk00646660 - sarlaccdisco.height) / (g_unk00646660 - sarlaccdisco.initial_height);
        amount = amount < 0.0f ? 0.0f : amount > 1.0f ? 1.0f : amount;
        amount = (1.0f - (NU_COS_LUT_F(amount * 32768.0f) + 1.0f) * 0.5f) * g_unk00646664;
        sarlaccdisco.height = SeekValF(sarlaccdisco.height, g_unk00646660, amount);
    }
    position = NuSpecialGetDrawPos(&LevHSpecial[1]);
    if (position != NULL) {
        position->y = g_unk0064666c + sarlaccdisco.height;
        NuSpecialSetDrawPos(&LevHSpecial[1], position);
    }
    for (index = 0; index < sarlaccdisco.count; index++) {
        NuSpecialSetVisibility(&sarlaccdisco.off[index], 0);
        NuSpecialSetVisibility(&sarlaccdisco.flash[index], 0);
        NuSpecialSetVisibility(&sarlaccdisco.select[index], 0);
        NuSpecialSetVisibility(&sarlaccdisco.on[index], 0);
        NuSpecialSetVisibility(&sarlaccdisco.finish[index], 0);
        switch (sarlaccdisco.panel_state[index]) {
            case 0:
                NuSpecialSetVisibility(&sarlaccdisco.off[index], 1);
                position = NuSpecialGetDrawPos(&sarlaccdisco.off[index]);
                if (position != NULL) {
                    position->y = sarlaccdisco.height;
                    NuSpecialSetDrawPos(&sarlaccdisco.off[index], position);
                }
                break;
            case 1:
                NuSpecialSetVisibility(&sarlaccdisco.flash[index], 1);
                position = NuSpecialGetDrawPos(&sarlaccdisco.flash[index]);
                if (position != NULL) {
                    position->y = sarlaccdisco.height;
                    NuSpecialSetDrawPos(&sarlaccdisco.flash[index], position);
                }
                break;
            case 2:
                NuSpecialSetVisibility(&sarlaccdisco.select[index], 1);
                position = NuSpecialGetDrawPos(&sarlaccdisco.select[index]);
                if (position != NULL) {
                    position->y = sarlaccdisco.height;
                    NuSpecialSetDrawPos(&sarlaccdisco.select[index], position);
                }
                break;
            case 3:
                NuSpecialSetVisibility(&sarlaccdisco.on[index], 1);
                position = NuSpecialGetDrawPos(&sarlaccdisco.on[index]);
                if (position != NULL) {
                    position->y = sarlaccdisco.height;
                    NuSpecialSetDrawPos(&sarlaccdisco.on[index], position);
                }
                break;
            case 4:
                NuSpecialSetVisibility(&sarlaccdisco.finish[index], 1);
                position = NuSpecialGetDrawPos(&sarlaccdisco.finish[index]);
                if (position != NULL) {
                    position->y = sarlaccdisco.height;
                    NuSpecialSetDrawPos(&sarlaccdisco.finish[index], position);
                }
                break;
        }
    }
    sarlaccdisco.radio_timer -= FRAMETIME;
    if (sarlaccdisco.radio_timer < 0.0f) {
        if (sarlaccdisco.phase == 2) {
            sarlaccdisco.radio_timer += g_unk00646648;
        } else {
            sarlaccdisco.radio_timer = 0.0f;
        }
    }
    angle = (int)(sarlaccdisco.radio_timer * 65536.0f);
    for (index = 0; index < g_unk0066a280; index++) {
        if (g_unk00669df0[index].obstacle != NULL && g_unk00669df0[index].obstacle->chain != -1 &&
            NuSpecialExistsFn(&g_unk00669df0[index].special) != 0) {
            matrix = NuSpecialGetMtx(&g_unk00669df0[index].special);
            draw_matrix = NuSpecialGetDrawMtx(&g_unk00669df0[index].special);
            *draw_matrix = *matrix;
            if (angle != 0) {
                scale.y = scale.z = scale.x = g_unk0064664c * NU_SIN_LUT(angle) + 1.0f;
                NuMtxPreScale(draw_matrix, &scale);
                NuSpecialUpdate(&g_unk00669df0[index].special);
            }
        }
    }
    if (LevPickup[5] == 0 && world->chain_phase[0x1d] == world->chain_phase_count[0x1d] - 1) {
        SetLevPickupFlag(5);
    }
    if (LevPickup[2] == 0 && world->chain_phase[2] == world->chain_phase_count[2] - 1) {
        SetLevPickupFlag(2);
    }
    if (LevFlag[0] == 0 && NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
        sarlacc_lump_position = *NuSpecialGetDrawPos(&LevHSpecial[0]);
        sarlacc_engine_timer = 0.05f;
        LevFlag[0] = 1;
    }
    if (LevFlag[0] != 0) {
        sarlacc_engine_timer -= FRAMETIME;
        lump_position = sarlacc_lump_position;
        if (sarlacc_engine_timer <= 0.0f) {
            sarlacc_engine_timer = 0.1f;
        }
        amount = sarlacc_engine_timer * 10.0f;
        lump_position.z += (1.0f - (NU_COS_LUT_F(amount * 32768.0f) + 1.0f) * 0.5f) * 0.01f - 0.005f;
        NuSpecialGetDrawPos(&LevHSpecial[0])->z = lump_position.z;
        PlaySfx("env_curtain_lp", NuSpecialGetDrawPos(&LevHSpecial[0]));
    }
}

void SarlaccPitA_Init(WORLDINFO *world) {
    InitLevChainChar(9, "cannon_1");
    InitLevChainChar(0xb, "cannon_3");
    InitLevChainChar(0x2b, "cannon_4");
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "BobaFightStarted", NULL);
    if (NuSpecialFind(world->current_gscn, &LevHSpecial[0], "float_skiff_2", 1) != 0 && world->terrain != NULL) {
        LevSafePlatID[0] = FindPlatInst(NuSpecialGetInstanceix(&LevHSpecial[0]));
    }
    LevGizObst[0] = Obstacle_Find(world, "lever_minikit");
    LevFlag[10] = 0;
    g_unk00669c7c = 0;
}

void SarlaccPitA_Reset(WORLDINFO *world) {
    LevGameObject[0] = GetNamedGameObject(WORLD->ai_sys, "cannon_1");
    LevGameObject[1] = GetNamedGameObject(WORLD->ai_sys, "cannon_2");
    LevGameObject[2] = GetNamedGameObject(WORLD->ai_sys, "cannon_3");
    LevGameObject[3] = GetNamedGameObject(WORLD->ai_sys, "cannon_4");
}

void SarlaccPitA_Update(WORLDINFO *world) {
    GAMEOBJECT *object;
    OBSTACLE *obstacle;
    NUVEC camera_position;
    NUVEC target;
    int index;
    object = FindNearestGameObject(&GameCam[0].position, NULL, 0, 10000.0f, 0.0f, -1, 0xe7, -1, NULL, 0, NULL);
    if (object != NULL) {
        ChatterSfx(object, "Sarlacc_Vox", 0.0f);
    }
    if (LevPickup[10] == 0 && world->chain_phase[3] == world->chain_phase_count[3] - 1) {
        SetLevPickupFlag(10);
    }
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    if ((world->level_progress->minikits_taken & 0x20) == 0) {
        for (index = 0; index < 4; index++) {
            if (LevGameObject[index] != NULL && LevGameObject[index]->character && (LevFlag[10] & (1 << index)) == 0) {
                g_unk00669c7c++;
                AddGameMsgCount(&LevGameObject[index]->position, g_unk00669c7c, 4, 0x32, 0x32, 0xc8);
                LevFlag[10] |= 1 << index;
            }
        }
        if (g_unk00669c7c == 4 && (LevFlag[10] & 0x20) == 0) {
            obstacle = Obstacle_Find(world, "minikit_cannons");
            LevPickup[5] = 1;
            target.x = 4.12f;
            target.y = 3.83f;
            target.z = 0.79f;
            camera_position.x = 0.0f;
            camera_position.y = 0.0f;
            camera_position.z = 2.0f;
            NuVecRotateX(&camera_position, &camera_position, -0xe38);
            NuVecRotateY(&camera_position, &camera_position, 0xc000);
            NuVecAdd(&camera_position, &camera_position, &target);
            GameCameraMakeMiniCut2(&camera_position, &target, 0.0f, 4.0f, 0.5f, 0.5f, 0, 0);
            Obstacle_PlayForwards(NULL, obstacle, 0, 0);
            LevFlag[10] |= 0x20;
        }
    }
}

void CloudCityEscapeA_Panel(WORLDINFO *world) {
    GAMEOBJECT *boba = FindGameObject(2, 1, 1, 1, 0);
    if (boba != NULL && LevAIMessage[0] != NULL && LevAIMessage[0]->val == 1.0f) {
        DrawBossHitPoints(boba);
    }
}

void SarlaccPitC_Init(WORLDINFO *world) {
    int index;
    LevForceObj[0] = FindForceObject(world, "final_blow_01", 0);
    LevForceObj[1] = FindForceObject(world, "final_blow_02", 0);
    LevForceObj[2] = FindForceObject(world, "final_blow_03", 0);
    LevForceObj[3] = FindForceObject(world, "final_blow_04", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "shot_01", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "shot_02", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "shot_03", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "shot_04", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "shot_05", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "shot_06", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "shot_07", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[7], "shot_08", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "shot_01a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[9], "shot_02a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "shot_03a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[11], "shot_04a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[12], "shot_05a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[13], "shot_06a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[14], "shot_07a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[15], "shot_08a", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[16], "r2d2_null", 1);
    LevGizObst[0] = Obstacle_Find(world, "gun");
    for (index = 0; index < 8; index++) {
        NuSpecialSetVisibility(&LevHSpecial[index], 1);
        NuSpecialSetVisibility(&LevHSpecial[8 + index], 0);
    }
    LevFlag[0] = 0;
    NuSpecialFind(world->current_gscn, &LevHSpecial[17], "laser", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[18], "laser2", 1);
    LevFlag[1] = 0;
    LevFlag[2] = 0;
    LevFlag[3] = 0;
    LevFlag[4] = 0;
}

void SarlaccPitC_Update(WORLDINFO *world) {
    NUINSTANIM *animation;
    int index;
    animation = NuSpecialGetInstAnim(&LevHSpecial[16]);
    if (animation != NULL) {
        if (LevFlag[1] == 0 && LevFlag[2] == 0) {
            if (animation->playing) {
                LevFlag[1] = 1;
            }
        } else if (!animation->playing && LevFlag[1] != 0) {
            LevFlag[1] = 0;
            LevFlag[2] = 1;
            g_unk0066a288 = 0.25f;
        }
    }
    if (LevFlag[2] != 0) {
        if (LevFlag[0] < 8 && g_unk0066a288 > 0.0f) {
            g_unk0066a288 -= FRAMETIME;
            if (g_unk0066a288 <= 0.0f) {
                PlaySfx("imp_c3po_magnet_drop", NuSpecialGetDrawPos(&LevHSpecial[8 + LevFlag[0]]));
                LevFlag[0]++;
                if (LevFlag[0] == 8) {
                    LevFlag[2] = 0;
                    PlaySfx("env_magnet_on", NuSpecialGetDrawPos(&LevHSpecial[16]));
                } else {
                    g_unk0066a288 = 0.25f;
                }
            }
        } else {
            LevFlag[2] = 0;
        }
    }
    for (index = 0; index < LevFlag[0]; index++) {
        NuSpecialSetVisibility(&LevHSpecial[index], 0);
        NuSpecialSetVisibility(&LevHSpecial[8 + index], 1);
    }
    for (index = LevFlag[0]; index < 8; index++) {
        NuSpecialSetVisibility(&LevHSpecial[index], 1);
        NuSpecialSetVisibility(&LevHSpecial[8 + index], 0);
    }
    if (LevFlag[3] == 0) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[17]) == 0) {
            PlaySfx("ffieldoff", NuSpecialGetDrawPos(&LevHSpecial[17]));
            LevFlag[3] = 1;
        } else {
            PlaySfx("ffield", NuSpecialGetDrawPos(&LevHSpecial[17]));
        }
    }
    if (LevFlag[4] == 0) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[18]) == 0) {
            PlaySfx("ffieldoff", NuSpecialGetDrawPos(&LevHSpecial[18]));
            LevFlag[4] = 1;
        } else {
            PlaySfx("ffield", NuSpecialGetDrawPos(&LevHSpecial[18]));
        }
    }
    if (FreePlay != 0) {
        if (FinishForce(10, 0, 4, 3.0f) != 0) {
            CompleteLevel(WORLD);
        }
    } else if (FinishForce(10, 0, 4, 3.0f) != 0) {
        GoToNewLevel(0x89);
    }
}

void EndorBattleA_Init(WORLDINFO *world) {
    char name[32];
    int index;
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "bbq_popnull", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "popcorn", 1);
    for (index = 1; index <= 9; index++) {
        sprintf(name, "torch_top_0%d", index);
        LevForceObj[index - 1] = FindForceObject(world, name, 0);
        LevFlag[index] = 0;
    }
    sprintf(name, "torch_top_10");
    LevForceObj[9] = FindForceObject(world, name, 0);
    LevFlag[9] = 0;
    LevFlag[10] = 0;
    LevSfxId[0] = GetSfxId("env_lantern_lp");
    LevForceObj[10] = FindForceObject(world, "bbq_01b1", 0);
}

void EndorBattleA_Update(WORLDINFO *world) {
    NUINSTANIM *animation;
    int count;
    int index;
    animation = NuSpecialGetInstAnim(&LevHSpecial[0]);
    if (animation != NULL && animation->playing && NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
        if (g_unk00646694 >= g_unk00646698) {
            AddPartDebris(WORLD->part_debris_sys, 7, NuSpecialGetDrawPos(&LevHSpecial[0]));
        }
        g_unk00646694 -= FRAMETIME;
        if (g_unk00646694 <= 0.0f) {
            g_unk00646694 = g_unk00646698;
        }
    }
    if (LevFlag[10] == 0) {
        count = 0;
        for (index = 0; index < 10; index++) {
            if (LevFlag[index] == 0) {
                if (LevForceObj[index] != NULL && (LevForceObj[index]->flags & 1) != 0) {
                    LevFlag[index] = 1;
                    count++;
                } else {
                    LevFlag[index] = 0;
                }
            }
        }
        LevFlag[10] = count == 10;
    }
    for (index = 0; index < 10; index++) {
        if (LevFlag[index] != 0) {
            PlaySfxByIdAndSetVolume(LevSfxId[0], NuSpecialGetDrawPos(&LevForceObj[index]->special), 0.25f);
        }
    }
    if (LevForceObj[10] != NULL && (LevForceObj[10]->flags & 1) != 0) {
        PlaySfxByIdAndSetVolume(LevSfxId[0], NuSpecialGetDrawPos(&LevHSpecial[10]), 0.5f);
    }
}

void EndorBattleB_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "gate1a_pad1");
    LevGizObst[1] = Obstacle_Find(world, "gate1a_pad2");
    LevGizObst[2] = Obstacle_Find(world, "gate1a_pad3");
    LevGizObst[3] = Obstacle_Find(world, "gate1b_pad1");
    LevGizObst[4] = Obstacle_Find(world, "gate1b_pad2");
    LevGizObst[5] = Obstacle_Find(world, "gate1b_pad3");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "gate1a_red", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "gate1a_green", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "gate1b_red", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "gate1b_green", 1);
    LevGizObst[6] = Obstacle_Find(world, "gate2a_pad1");
    LevGizObst[7] = Obstacle_Find(world, "gate2a_pad2");
    LevGizObst[8] = Obstacle_Find(world, "gate2b_pad1");
    LevGizObst[9] = Obstacle_Find(world, "gate2b_pad2");
    LevGizObst[10] = Obstacle_Find(world, "gate2b_pad3");
    LevGizObst[11] = Obstacle_Find(world, "gate2b_pad4");
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "gate2a_red", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "gate2a_green", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "gate2b_red", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[7], "gate2b_green", 1);
    LevFlag[0] = 0;
    LevFlag[1] = 0;
    LevFlag[2] = 0;
    LevFlag[3] = 0;
    LevFlag[4] = 0;
    LevFlag[5] = 0;
}

/* A gate with two halves: each has a red and a green light and opens with its pads; in free play one pad will do. */
void ProcessPadObst(unsigned char *state, int special, int first_count, int second_count, int first_pad, int second_pad, int first_start,
                    int first_end, int second_start, int second_end) {
    int visible;
    int first_done;
    int second_done;
    int index;
    if (state[0] == 0) {
        visible = 1;
        for (index = special; index < special + 4; index++, visible = !visible) {
            NuSpecialSetVisibility(&LevHSpecial[index], visible);
        }
        state[1] = 0;
        state[2] = 0;
        if (FreePlay != 0) {
            if (LevObstFinished(first_pad, 1, 0) != 0) {
                state[1] = 1;
            }
            if (LevObstFinished(second_pad, 1, 0) != 0) {
                state[2] = 1;
            }
        } else {
            for (index = first_start, first_done = 0; index <= first_end; index++) {
                first_done += LevObstFinished(index, 1, 0);
            }
            for (index = second_start, second_done = 0; index <= second_end; index++) {
                second_done += LevObstFinished(index, 1, 0);
            }
            if (first_done == first_count) {
                state[1] = 1;
            }
            if (second_done == second_count) {
                state[2] = 1;
            }
        }
        if (state[1] != 0 && state[2] != 0) {
            state[0] = 1;
        }
        if (state[1] != 0) {
            NuSpecialSetVisibility(&LevHSpecial[special], 0);
            NuSpecialSetVisibility(&LevHSpecial[special + 1], 1);
        }
        if (state[2] != 0) {
            NuSpecialSetVisibility(&LevHSpecial[special + 2], 0);
            NuSpecialSetVisibility(&LevHSpecial[special + 3], 1);
        }
    }
}

void EndorBattleB_Update(WORLDINFO *world) {
    NUVEC position = {0.54f, 2.82f, 13.83f};
    ProcessPadObst(&LevFlag[0], 0, 3, 3, 3, 4, 0, 2, 3, 5);
    ProcessPadObst(&LevFlag[3], 4, 2, 4, 10, 9, 6, 7, 8, 11);
    PlaySfx("waterfall", &position);
}

void EndorBattleC_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "zipbase_2", 1);
    LevForceObj[0] = FindForceObject(world, "flowerbush_02", 0);
}

/* All creatures but the ones of a kind. */
static u64 g_unk0066a290;

void EndorBattleC_Update(WORLDINFO *world) {
    AIANTINODE *antinode;
    int index;
    if (g_unk0066a290 == 0) {
        for (index = 0; index < HIGHGAMEOBJECT; index++) {
            if (Obj[index].id != 0xa0) {
                g_unk0066a290 |= (u64)1 << index;
            }
        }
    }
    if (NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
        antinode = AIAntinodeCreateSingleFrame(NuSpecialGetPos(&LevHSpecial[0]), 1.0f);
        antinode->ignore_mask = g_unk0066a290;
        antinode->maxy = 2.0f;
        antinode->miny = -2.0f;
    }
}

void EndorBattleD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "endlevel");
    LevGizObst[1] = Obstacle_Find(world, "c3po_door1");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "det1_1b", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "plevel_ffield_02", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "glevel_ffield_02", 1);
    LevFlag[1] = 0;
    LevFlag[2] = 0;
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "endffield_01a", 1);
    LevFlag[3] = 0;
}

void EndorBattleD_Reset(WORLDINFO *world) {
    LevPickup[10] = world->chain_phase[0x1a] == world->chain_phase_count[0x1a] - 1;
}

void EndorBattleD_Update(WORLDINFO *world) {
    NUINSTANIM *animation;
    int index;
    int off;
    if (LevPickup[10] == 0 && world->chain_phase[0x1a] == world->chain_phase_count[0x1a] - 1) {
        SetLevPickupFlag(10);
    }
    if (FreePlay != 0) {
        FinishObstCompleteLevel(0, 0, 1, 2.0f);
    } else {
        FinishObstNewLevel(0, 0, 1, 2.0f, 0x94);
    }
    for (index = 1; index <= 3; index++) {
        if (LevFlag[index] == 0) {
            animation = NuSpecialGetInstAnim(&LevHSpecial[index]);
            if (animation != NULL) {
                off = NuAnimEndFrameOld(world->current_gscn->instanimdata[animation->anim_ix]) <= animation->ltime;
                PlaySfx("ffield", NuSpecialGetDrawPos(&LevHSpecial[index]));
                if (off != 0) {
                    PlaySfx("FFieldOff", NuSpecialGetDrawPos(&LevHSpecial[index]));
                    LevFlag[index] = 1;
                }
            }
        }
    }
}

void DeathStar2BattleA_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "dome_1_a", 0);
    LevForceObj[1] = FindForceObject(world, "dome_1_b", 0);
    LevForceObj[2] = FindForceObject(world, "dome_2_a", 0);
    LevForceObj[3] = FindForceObject(world, "dome_2_b", 0);
    LevForceObj[4] = FindForceObject(world, "dome_3_a", 0);
    LevForceObj[5] = FindForceObject(world, "dome_3_b", 0);
    LevForceObj[6] = FindForceObject(world, "dome_4_a", 0);
    LevForceObj[7] = FindForceObject(world, "dome_4_b", 0);
    g_unk00669db0 = 0.0f;
}

static void FinishForceNewLevel(int lock, int first, int count, float time, int level) {
    if (FinishForce(lock, first, count, time) != 0) {
        GoToNewLevel(level);
    }
}

void DeathStar2BattleA_Update(WORLDINFO *world) {
    NUMTX matrix;
    NUVEC centre;
    NUVEC position;
    float choice;
    int type;
    int effect;
    int index;
    int turret;
    int saved;
    i16 yaw;
    i16 pitch;
    int angle;
    AveragePlayerPos(&centre, NULL);
    FinishForceNewLevel(0, 0, 7, 5.0f, FreePlay != 0 ? 0x99 : 0x9f);
    g_unk00669db0 += FRAMETIME;
    for (index = 0; index < 8; index += 2) {
        if (FUN_00469520(index, 2) != 0) {
            for (turret = 1; turret < 7; turret++) {
                char name[20];
                GIZFORCE *force;
                sprintf(name, "star%dturret%d", index / 2 + 1, turret);
                force = FindForceObject(world, name, 0);
                if (force != NULL && (force->flags & 0x103) == 0) {
                    BlowUpForceObject(force, 1, -1);
                }
            }
        }
    }
    if (NuFloatRand(&GAMERAND) < 0.6f) {
        NUVEC offset;
        if (NuFloatRand(&GAMERAND) < 0.5f) {
            type = GetBoltTypeIDByName("Scene_laser_g", world);
        } else {
            type = GetBoltTypeIDByName("Scene_laser_r", world);
        }
        NuMtxSetIdentity(&matrix);
        NuVecSub(&offset, (NUVEC *)&GameCam[0].mtx._30, &centre);
        angle = (int)(NuFloatRand(&GAMERAND) * 49152.0f - 24576.0f);
        NuVecRotateY(&position, &offset, (int)(NuFloatRand(&GAMERAND) * 49152.0f - 24576.0f));
        NuVecRotateZ(&position, &position, angle);
        NuVecAdd(&position, &position, &centre);
        NuMtxRotateY(&matrix, qrand());
        NuMtxRotateZ(&matrix, qrand());
        if (qrand() * (1.0f / 65535.0f) > 0.999f) {
            AddBolt(NULL, &position, &matrix, type, 0);
        } else {
            saved = g_unk00660c44;
            g_unk00660c44 = 1;
            AddBolt(NULL, &position, &matrix, type, 0);
            g_unk00660c44 = saved;
        }
    }
    if (NuFloatRand(&GAMERAND) > 0.8f && g_unk00669db0 > 0.2f) {
        choice = NuFloatRand(&GAMERAND) * 8.0f;
        if (choice < 1.0f) {
            effect = 0x1f;
        } else if (choice < 2.0f) {
            effect = 0x20;
        } else if (choice < 3.0f) {
            effect = 0x21;
        } else if (choice < 4.0f) {
            effect = 0x22;
        } else if (choice < 5.0f) {
            effect = 0x45;
        } else if (choice < 6.0f) {
            effect = 0x67;
        } else if (choice < 7.0f) {
            effect = 0x68;
        } else {
            effect = 0x58;
        }
        NuVecSub(&position, &centre, (NUVEC *)&GameCam[0].mtx._30);
        choice = qrand() * (1.0f / 65535.0f);
        choice *= 65536.0f;
        yaw = (int)(4096.0f - choice * 0.125f);
        choice = qrand() * (1.0f / 65535.0f);
        choice *= 65536.0f;
        pitch = (int)(4096.0f - choice * 0.125f);
        NuVecRotateY(&position, &position, yaw);
        NuVecRotateZ(&position, &position, pitch);
        NuVecScale(&position, &position, NuFloatRand(&GAMERAND) * 5.0f + 1.0f);
        NuVecAdd(&position, &centre, &position);
        AddVariableShotDebrisEffect(world->game_debris_sys->entries[effect].effect, &position, 0x3c, 0, 0);
        g_unk00669db0 = 0.0f;
    }
}

void DeathStar2BattleB_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "forcefield_a_1", 1);
    LevFlag[0] = 0;
}

void DeathStar2BattleB_Update(WORLDINFO *world) {
    GenericForceFieldSfxUpdate(&LevHSpecial[0], &LevFlag[0]);
}

void DeathStar2BattleC_Init(WORLDINFO *world) {
    GIZFORCE *force = FindForceObject(world, "cannon_dummy_1", 0);
    LevBlowUp[0].force = FindForceBlowUp(world, force, NULL, NULL);
    LevGizObst[0] = Obstacle_Find(world, "cannon_1");
    force = FindForceObject(world, "cannon_dummy_2", 0);
    LevBlowUp[1].force = FindForceBlowUp(world, force, NULL, NULL);
    LevGizObst[1] = Obstacle_Find(world, "cannon_2");
}

void DeathStar2BattleC_Update(WORLDINFO *world) {
    if (Obstacle_AtStart(LevGizObst[0]) == 0 && Obstacle_Finished(LevGizObst[0]) == 0) {
        NuSpecialSetVisibility(&LevBlowUp[0].force->force->special, 1);
    } else {
        NuSpecialSetVisibility(&LevBlowUp[0].force->force->special, 0);
    }
    if (Obstacle_AtStart(LevGizObst[1]) == 0 && Obstacle_Finished(LevGizObst[1]) == 0) {
        NuSpecialSetVisibility(&LevBlowUp[1].force->force->special, 1);
    } else {
        NuSpecialSetVisibility(&LevBlowUp[1].force->force->special, 0);
    }
}

void DeathStar2BattleD_Init(WORLDINFO *world) {
    char name[256];
    GIZFORCE *force;
    int index;
    LevForceObj[0] = FindForceObject(world, "reactor", 0);
    for (index = 0; index < 6; index++) {
        sprintf(name, "lec_%i", index + 1);
        LevGizObst[index] = Obstacle_Find(world, name);
        sprintf(name, "lec_dummy_%i", index + 1);
        force = FindForceObject(world, name, 0);
        if (force != NULL) {
            LevBlowUp[index].force = FindForceBlowUp(world, force, NULL, NULL);
        }
    }
    LevGizObst[6] = Obstacle_Find(world, "shield_reactor");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "shield_dummy", 1);
    LevFlag[5] = 0;
}

/* The nearest lightning conductor of the reactor that can hit an object. */
extern "C" GIZFORCEBLOWUP *FUN_004741d0(GAMEOBJECT *object) {
    GIZFORCEBLOWUP *nearest;
    float nearest_distance;
    float distance;
    int index;
    GenericForceFieldSfxUpdate(&LevHSpecial[0], &LevFlag[5]);
    if (object == NULL || !object->player_controlled || object->dead) {
        return NULL;
    }
    nearest = NULL;
    nearest_distance = 225.0f;
    for (index = 0; index < 6; index++) {
        if (LevGizObst[index] != NULL && !LevGizObst[index]->unknown_8b_4 && LevBlowUp[index].force != NULL &&
            LevBlowUp[index].force->unknown_54 > 0 && (LevBlowUp[index].force->force->flags & 0x101) == 0 &&
            NuSpecialGetVisibilityFn(&LevBlowUp[index].force->force->special) != 0 && LevGizObst[index]->anim_state != 0) {
            distance = NuVecDistSqr(&object->collision_position, &LevBlowUp[index].force->force->position, NULL);
            if (distance < nearest_distance) {
                nearest_distance = distance;
                nearest = LevBlowUp[index].force;
            }
        }
    }
    return nearest;
}

void DeathStar2BattleD_Update(WORLDINFO *world) {
    NUVEC position;
    NUVEC direction;
    int angle;
    if (FinishForce(0, 0, 1, 6.0f) != 0) {
        GoToNewLevel(0x9c);
    }
    if (LevFlag[0] > 0 && qrand() < 0x800) {
        NewRumbleAllPlayers(qrand() * (1.0f / 65535.0f), 0, 0);
    }
    if (LevGizObst[6] != NULL && world->chain_phase[LevGizObst[6]->chain] == 1 && (int)AreaTimer.time_elapsed % 3 == 0 &&
        (int)AreaTimer.last_time_elapsed % 3 != 0 && NuFloatRand(&GAMERAND) < 0.5f) {
        angle = (int)NuFloatRand(&GAMERAND) << 16;
        position = LevForceObj[0]->position;
        direction.x = NU_COS_LUT(angle);
        direction.y = 0.0f;
        direction.z = NU_SIN_LUT(angle);
        AddPickups(0, 0, 1, &position, &direction, 3.0f, -1, NuFloatRand(&GAMERAND) * 15.0f + 10.0f, 2000000.0f, NULL, 1, 0);
    }
}

void DeathStar2BattleD_AlwaysUpdate(WORLDINFO *world) {
    if (LevFlag[0] > 0) {
        g_unk0064bb68 = 0x9c;
    }
}

/* The floor that the Emperor electrifies: its parts, the routes on it, and if the routes are open. */
static NUHSPECIAL *hspecial_efloor;
static int EmperorFloorRouteOn;
static float EmperorFloorRadius = 0.35f;
static float EmperorFloorJitter = 0.2f;
static float EmperorFloorPush = 0.2f;
static float EmperorFloorSafeXMinimum = 1.5f;

void EmperorA_Init(WORLDINFO *world) {
    g_unk0066a2a0 = 1;
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "lift_rlight_bon1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "lift_rlight_bon2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "lift_rlight_bon3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "lift_rlight_bon4", 1);
    memset(&LevFlag[1], 0, 4);
    NuSpecialFind(world->current_gscn, &LevHSpecial[7], "lift_rarr_on1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "lift_rarr_on2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[9], "lift_rarr_on3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "lift_rarr_on4", 1);
    memset(&LevFlag[5], 0, 4);
    NuSpecialFind(world->current_gscn, &LevHSpecial[30], "dot_on_01", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[31], "dot_on_02", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[32], "dot_on_03", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[33], "dot_on_04", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[34], "dot_on_05", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[35], "dot_on_06", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[36], "dot_on_07", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[37], "dot_on_08", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[38], "dot_on_09", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[39], "dot_on_10", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[40], "dot_on_11", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[41], "dot_on_12", 1);
    memset(LevSfxFlag, 0, sizeof(LevSfxFlag));
}

void EmperorA_Reset(WORLDINFO *world) {
    char name[32];
    int index;
    LevGameObject[0] = FindGameObject(1, 1, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
    LevGizObst[0] = Obstacle_Find(world, "lift_move");
    LevForceObj[0] = FindForceObject(WORLD, "lift_force_lnull1", 0);
    LevForceObj[1] = FindForceObject(WORLD, "lift_force_rnull1", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "lift_force_lnull1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "lift_force_rnull1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "lift_main1", 1);
    LevArea[0] = AISysFindArea(world->ai_sys, "ElectricFloor");
    g_unk037078e8 = 0;
    g_unk03707758 = 0;
    for (index = 0; index < world->ai_sys->aipathsys->levelpath->nspecialroutes; index++) {
        if (NuStrICmp(world->ai_sys->aipathsys->levelpath->specialroutes[index].name, "electric_on") == 0) {
            g_unk037078e8 = (u64)1 << index;
        } else if (NuStrICmp(world->ai_sys->aipathsys->levelpath->specialroutes[index].name, "electric_off") == 0) {
            g_unk03707758 = (u64)1 << index;
        }
        if (g_unk037078e8 != 0 && g_unk03707758 != 0) {
            break;
        }
    }
    hspecial_efloor = &LevHSpecial[67];
    for (index = 0; index < 20; index++) {
        if (index < 9) {
            sprintf(name, "elecpad_0%d_on", index + 1);
        } else {
            sprintf(name, "elecpad_%d_on", index + 1);
        }
        NuSpecialFind(world->current_gscn, &hspecial_efloor[index], name, 1);
    }
}

void EmperorA_Update(WORLDINFO *world) {
    NUINSTANIM *animation;
    GAMEOBJECT *object;
    NUVEC *position;
    NUVEC floor_end;
    NUVEC player_end;
    NUVEC delta;
    float dx;
    float dz;
    float height;
    float random;
    float distance;
    int floor_active;
    int changed;
    int floor;
    int index;
    int player_index;
    if (FreePlay != 0) {
        KillBossCompleteLevel(1, 0, 0.0f);
    } else {
        KillBossPlayCutScene(1, 0, 0.0f, "emperorfight_outro");
    }
    if (LevGizObst[0] != NULL && LevForceObj[0] != NULL && LevForceObj[1] != NULL && NuSpecialExistsFn(&LevHSpecial[0]) != 0 &&
        NuSpecialExistsFn(&LevHSpecial[1]) != 0 && NuSpecialExistsFn(&LevHSpecial[2]) != 0) {
        if (ObstacleChain_GetPhase(world, LevGizObst[0]->chain) == LevGizObst[0]->chain_phase && (LevForceObj[0]->flags & 1) != 0 &&
            (LevForceObj[1]->flags & 1) != 0) {
            Obstacle_PlayForwards(NULL, LevGizObst[0], 0, 1);
        } else {
            Obstacle_PlayBackwards(NULL, LevGizObst[0]);
        }
        position = NuSpecialGetDrawPos(&LevHSpecial[2]);
        if (position != NULL) {
            NUVEC *button = NuSpecialGetPos(&LevHSpecial[0]);
            if (button != NULL) {
                button->y = position->y;
            }
            button = NuSpecialGetPos(&LevHSpecial[1]);
            if (button != NULL) {
                button->y = position->y;
            }
        }
    }
    if (Player[0]->player.character_context == 0x44) {
        Player[0]->player.character_context = -1;
    }
    if (Player[1]->player.character_context == 0x44) {
        Player[1]->player.character_context = -1;
    }
    if (Player[1]->player.character_context == 0x44) {
        Player[1]->player.character_context = -1;
    }
    floor_active = 0;
    if (hspecial_efloor != NULL && LevArea[0] != NULL) {
        for (player_index = 0; player_index < 2; player_index++) {
            if (Player[player_index]->dead || !(Player[player_index]->invulnerable_timer <= 0.0f) ||
                (((u64)1 << Player[player_index]->object_id) & LevArea[0]->checks) == 0) {
                continue;
            }
            for (floor = 0; floor < 20; floor++) {
                animation = NuSpecialGetInstAnim(&hspecial_efloor[floor]);
                if (animation != NULL && animation->ltime > 1.0f) {
                    floor_active = 1;
                    position = NuSpecialGetDrawPos(&hspecial_efloor[floor]);
                    for (index = 0; index < 2; index++) {
                        if (!Player[index]->dead && Player[index]->invulnerable_timer <= 0.0f &&
                            (((u64)1 << Player[index]->object_id) & LevArea[0]->checks) != 0 &&
                            (g_unk00643aae == 0 || !Player[index]->player_controlled) && Player[index]->position.y > position->y) {
                            dx = Player[index]->position.x - position->x;
                            if (dx < EmperorFloorRadius && dx > -EmperorFloorRadius) {
                                dz = Player[index]->position.z - position->z;
                                if (dz < EmperorFloorRadius && dz > -EmperorFloorRadius) {
                                    Player[index]->player.character_context = 0x44;
                                    ObjHitObj(NULL, Player[index], 1, 0);
                                    if (dx > 0.0f) {
                                        Player[index]->velocity.x += EmperorFloorPush;
                                    } else {
                                        Player[index]->velocity.x -= EmperorFloorPush;
                                    }
                                    if (dz > 0.0f) {
                                        Player[index]->velocity.z += EmperorFloorPush;
                                    } else {
                                        Player[index]->velocity.z -= EmperorFloorPush;
                                    }
                                    floor_end.x = Player[index]->collision_position.x;
                                    floor_end.x += EmperorFloorJitter - NuRandFloat() * EmperorFloorJitter * 2.0f;
                                    if (floor_end.x > position->x + EmperorFloorRadius) {
                                        floor_end.x = position->x + EmperorFloorRadius;
                                    } else if (floor_end.x < position->x - EmperorFloorRadius) {
                                        floor_end.x = position->x - EmperorFloorRadius;
                                    }
                                    floor_end.y = position->y;
                                    floor_end.z = Player[index]->collision_position.z;
                                    floor_end.z += EmperorFloorJitter - NuRandFloat() * EmperorFloorJitter * 2.0f;
                                    if (floor_end.z > position->z + EmperorFloorRadius) {
                                        floor_end.z = position->z + EmperorFloorRadius;
                                    } else if (floor_end.z < position->z - EmperorFloorRadius) {
                                        floor_end.z = position->z - EmperorFloorRadius;
                                    }
                                    player_end.x = Player[index]->collision_position.x;
                                    height = Player[index]->upper_position.y - Player[index]->lower_position.y;
                                    random = qrand() * (1.0f / 65535.0f);
                                    random *= height;
                                    object = Player[index];
                                    random = random * 0.5f + height * 0.25f;
                                    player_end.y = random + object->lower_position.y;
                                    player_end.z = object->collision_position.z;
                                    distance = NuVecDist(&player_end, &floor_end, &delta);
                                    NuLgtLaser(g_unk0066abd8, g_unk0064ceec, g_unk0064cef0, g_unk0064cef4, &floor_end, &delta, 0xff808040,
                                               g_unk0064cef8, distance);
                                    PlaySfx("ForceLightningLp", &Player[index]->collision_position);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (floor_active != 0) {
                if (!Player[0]->dead && Player[0]->invulnerable_timer <= 0.0f &&
                    (((u64)1 << Player[0]->object_id) & LevArea[0]->checks) != 0 &&
                    Player[0]->collision_position.x < EmperorFloorSafeXMinimum) {
                    Player[0]->flags_ef0 |= 0x80000000;
                    Player[0]->last_safe_position.x = EmperorFloorSafeXMinimum;
                    Player[0]->respawn_position.x = EmperorFloorSafeXMinimum;
                }
                if (!Player[1]->dead && Player[1]->invulnerable_timer <= 0.0f &&
                    (((u64)1 << Player[1]->object_id) & LevArea[0]->checks) != 0 &&
                    Player[1]->collision_position.x < EmperorFloorSafeXMinimum) {
                    Player[1]->flags_ef0 |= 0x80000000;
                    Player[1]->last_safe_position.x = EmperorFloorSafeXMinimum;
                    Player[1]->respawn_position.x = EmperorFloorSafeXMinimum;
                }
            }
            break;
        }
    }
    if (g_unk037078e8 != 0 && g_unk03707758 != 0) {
        changed = 0;
        if (g_unk0066a2a0 != 0 || (floor_active != 0 && EmperorFloorRouteOn == 0)) {
            g_unk0066a2a0 = 0;
            EmperorFloorRouteOn = 1;
            for (index = 0; index < world->ai_sys->aipathsys->levelpath->ncnxs; index++) {
                if ((world->ai_sys->aipathsys->levelpath->cnxs[index].routes & g_unk037078e8) != 0) {
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[0] &= 0x7fffffff;
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[1] &= 0x7fffffff;
                } else if ((world->ai_sys->aipathsys->levelpath->cnxs[index].routes & g_unk03707758) != 0) {
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[0] |= 0x80000000;
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[1] |= 0x80000000;
                }
            }
            changed = 1;
        } else if (floor_active == 0 && EmperorFloorRouteOn != 0) {
            EmperorFloorRouteOn = 0;
            for (index = 0; index < world->ai_sys->aipathsys->levelpath->ncnxs; index++) {
                if ((world->ai_sys->aipathsys->levelpath->cnxs[index].routes & g_unk037078e8) != 0) {
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[0] |= 0x80000000;
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[1] |= 0x80000000;
                } else if ((world->ai_sys->aipathsys->levelpath->cnxs[index].routes & g_unk03707758) != 0) {
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[0] &= 0x7fffffff;
                    world->ai_sys->aipathsys->levelpath->cnxs[index].flags[1] &= 0x7fffffff;
                }
            }
            changed = 1;
        }
        if (changed != 0) {
            for (index = 0; index < 2; index++) {
                if (Player[index] != NULL && Player[index]->flags_1fc_bit_0 && Player[index]->character) {
                    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)Player[index], &Player[index]->ai_packet, 0xff, 1);
                }
            }
            if (LevGameObject[0] != NULL) {
                AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)LevGameObject[0], &LevGameObject[0]->ai_packet, 0xff, 1);
            }
        }
    }
    if (LevPickup[5] == 0 && world->chain_phase[0x21] == world->chain_phase_count[0x21] - 1) {
        SetLevPickupFlag(5);
    }
    if (LevPickup[0x40] == 0 && world->chain_phase[0x15] == world->chain_phase_count[0x15] - 1) {
        SetLevPickupFlag(0x40);
    }
    if (LevFlag[4] == 0) {
        for (index = 1; index < 5; index++) {
            if (LevFlag[index] == 0 && NuSpecialGetVisibilityFn(&LevHSpecial[index + 2]) != 0) {
                PlaySfx("env_block_light_on", NuSpecialGetDrawPos(&LevHSpecial[index + 2]));
                LevFlag[index] = 1;
            }
        }
    }
    if (LevPickup[4] == 0 && world->chain_phase[0x20] == world->chain_phase_count[0x20] - 1) {
        LevTime[3] += FRAMETIME;
        if (LevTime[3] >= 1.5f) {
            SetLevPickupFlag(4);
        }
    }
    for (index = 5; index < 9; index++) {
        animation = NuSpecialGetInstAnim(&LevHSpecial[index + 2]);
        if (animation != NULL) {
            if (NuAnimEndFrameOld(world->current_gscn->instanimdata[animation->anim_ix]) <= animation->ltime && LevFlag[index] == 0) {
                PlaySfx("env_padlight_on", NuSpecialGetDrawPos(&LevHSpecial[index + 2]));
                LevFlag[index] = 1;
            } else if (animation->ltime == 1.0f) {
                LevFlag[index] = 0;
            }
        }
    }
    for (index = 0; index < 12; index++) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[index + 30]) != 0 && LevSfxFlag[index] == 0) {
            PlaySfx("env_block_light_on", NuSpecialGetDrawPos(&LevHSpecial[index]));
            LevSfxFlag[index] = 1;
        } else if (NuSpecialGetVisibilityFn(&LevHSpecial[index + 30]) == 0) {
            LevSfxFlag[index] = 0;
        }
    }
}

void EmperorA_Panel(WORLDINFO *world) {
    if (LevGameObject[0] != NULL && LevAIMessage[0] != NULL && LevAIMessage[0]->val == 1.0f) {
        g_unk0066ac84 = 1;
        DrawBossHitPoints(LevGameObject[0]);
    }
}

static signed char g_unk00669e38;
static unsigned char g_unk0066a2a8;

void BonusA_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(WORLD, "L_1", 0);
    LevForceObj[1] = FindForceObject(WORLD, "L_2", 0);
    LevForceObj[2] = FindForceObject(WORLD, "L_3", 0);
    LevForceObj[3] = FindForceObject(WORLD, "L_4", 0);
    LevForceObj[4] = FindForceObject(WORLD, "L_5", 0);
    LevForceObj[5] = FindForceObject(WORLD, "E_1", 0);
    LevForceObj[6] = FindForceObject(WORLD, "E_2", 0);
    LevForceObj[7] = FindForceObject(WORLD, "E_3", 0);
    LevForceObj[8] = FindForceObject(WORLD, "E_4", 0);
    LevForceObj[9] = FindForceObject(WORLD, "E_5", 0);
    LevForceObj[10] = FindForceObject(WORLD, "G_1", 0);
    LevForceObj[11] = FindForceObject(WORLD, "G_2", 0);
    LevForceObj[12] = FindForceObject(WORLD, "G_3", 0);
    LevForceObj[13] = FindForceObject(WORLD, "G_4", 0);
    LevForceObj[14] = FindForceObject(WORLD, "G_5", 0);
    LevForceObj[15] = FindForceObject(WORLD, "O_1", 0);
    LevForceObj[16] = FindForceObject(WORLD, "O_2", 0);
    LevForceObj[17] = FindForceObject(WORLD, "O_3", 0);
    LevForceObj[18] = FindForceObject(WORLD, "O_4", 0);
    LevForceObj[19] = FindForceObject(WORLD, "O_5", 0);
    g_unk00669e38 = 0;
    g_unk0066a2a8 = 0;
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "LEGO_pop", 1);
}

/* The four letters are towers of five blocks: each can be built from either end. */
void BonusA_Update(WORLDINFO *world) {
    GIZFORCESTACK *stacks = WORLD->force_stacks;
    GIZFORCE *first;
    GIZFORCE *middle;
    GIZFORCE *last;
    NUINSTANIM *animation;
    if ((Player[0] != NULL && Player[0]->id == 0xb8) || (Player[1] != NULL && Player[1]->id == 0xb8)) {
        LevPickup[1] = 1;
    } else {
        LevPickup[1] = 0;
    }
    if ((Player[0] != NULL && Player[0]->id == 0xb6) || (Player[1] != NULL && Player[1]->id == 0xb6)) {
        LevPickup[2] = 1;
    } else {
        LevPickup[2] = 0;
    }
    if ((Player[0] != NULL && Player[0]->id == 0xb7) || (Player[1] != NULL && Player[1]->id == 0xb7)) {
        LevPickup[3] = 1;
    } else {
        LevPickup[3] = 0;
    }
    if ((Player[0] != NULL && Player[0]->id == 0x67) || (Player[1] != NULL && Player[1]->id == 0x67)) {
        LevPickup[4] = 1;
    } else {
        LevPickup[4] = 0;
    }
    if (g_unk00669e38 < 15) {
        if (stacks[0].complete != 0 && stacks[1].complete != 0 && stacks[2].complete != 0 && stacks[3].complete != 0) {
            first = stacks[0].first;
            while (first->next_in_stack != NULL) {
                first = first->next_in_stack;
            }
            if (first == LevForceObj[0]) {
                g_unk00669e38 |= 8;
            }
            first = stacks[1].first;
            middle = first->next_in_stack;
            middle = middle->next_in_stack;
            last = middle->next_in_stack;
            last = last->next_in_stack;
            if (middle == LevForceObj[7] &&
                ((last == LevForceObj[5] && first == LevForceObj[9]) || (first == LevForceObj[5] && last == LevForceObj[9]))) {
                g_unk00669e38 |= 4;
            }
            first = stacks[2].first;
            middle = first->next_in_stack;
            last = middle->next_in_stack;
            last = last->next_in_stack;
            last = last->next_in_stack;
            if (middle == LevForceObj[12] &&
                ((last == LevForceObj[10] && first == LevForceObj[14]) || (first == LevForceObj[10] && last == LevForceObj[14]))) {
                g_unk00669e38 |= 2;
            }
            first = stacks[3].first;
            last = first->next_in_stack;
            last = last->next_in_stack;
            last = last->next_in_stack;
            last = last->next_in_stack;
            if ((last == LevForceObj[15] && first == LevForceObj[19]) || (first == LevForceObj[15] && last == LevForceObj[19])) {
                g_unk00669e38 |= 1;
            }
        }
    } else if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && g_unk0066a2a8 == 0) {
        animation = NuSpecialGetInstAnim(&LevHSpecial[0]);
        if (animation != NULL) {
            if (!animation->playing && animation->ltime > 1.0f) {
                g_unk0066a2a8 = 1;
            } else {
                animation->playing = 1;
                animation->tfactor = animation->fparam1;
            }
        }
    }
}

int StartDoorPositions(void) {
    DOOR *door;
    int index;
    int player;
    int point;
    Door_Start = 0;
    if (DoorExitName[0] != '\0') {
        door = WORLD->doors;
        if (door != NULL) {
            for (index = 0; index < WORLD->door_count; index++, door++) {
                if (door->spline != NULL && NuStrICmp(door->name, DoorExitName) == 0) {
                    for (player = 0; player < 8; player++) {
                        point = player * 2 + 4;
                        if (door->spline->len > point + 1) {
                            NUVEC direction;
                            g_unk037079a0[player] = (NUVEC *)door->spline->pts + point;
                            NuVecSub(&direction, (NUVEC *)door->spline->pts + (point + 1), g_unk037079a0[player]);
                            g_unk03707530[player] = NuAtan2D(direction.x, direction.z);
                        } else {
                            g_unk037079a0[player] = g_unk037079a0[player - 1];
                            g_unk03707530[player] = g_unk03707530[player - 1];
                        }
                    }
                    Door_Start = 1;
                    return 1;
                }
            }
        }
        DoorExitName[0] = '\0';
    }
    return 0;
}

void UpdateLevel(WORLDINFO *world) {
    int index;
    if (world->current_level->update != NULL) {
        world->current_level->update(world);
    }
    if (DoubleScoreTime > 0.0f && (int)(GameTimer.time_elapsed * 2.0f) != (int)(GameTimer.last_time_elapsed * 2.0f)) {
        PlaySfxAndSetVolume("ui_DoubleScoreText", NULL, DoubleScoreTime);
    }
    if (g_unk0066a2b8 == 0) {
        for (index = 7; index < 25; index++) {
            if (ExtrasCheats[index].on != 0) {
                g_unk0066a2b8 = 1;
                break;
            }
        }
    }
}

void DrawLevel(WORLDINFO *world) {
    if (world->current_level->draw != NULL) {
        world->current_level->draw(world);
    }
}

void FUN_00475b00(void) {
    int area = LDataList[new_level].area_index;
    g_unk0066a2b0 = 0;
    if ((LDataList[Level].flags & LEVEL_STATUS) && new_level != LEVEL_MAP && (area == -1 || !(AData[area].flags & 2))) {
        g_unk0066b3e4 = 1;
        g_unk0066b3c4 = 1;
    } else if (g_unk006439cc == -1 && new_level != -1) {
        if (LDataList[Level].flags & LEVEL_STATUS) {
            if (new_level != LEVEL_MAP) {
                g_unk0066a2b0 = 1;
            }
        } else if (area != -1 && area == Area) {
            g_unk0066a2b0 = 1;
        }
    }
}

void ClearLevelProgress(int area, int restore) {
    int index;
    int part;
    int level;
    memset(LevelProgressData, 0, sizeof(LevelProgressData));
    for (index = 0; index < 12; index++) {
        for (part = 0; part < 8; part++) {
            memset(LevelProgressData[index].unknown_138[part].unknown_00, -1, 0x10);
        }
        LevelProgressData[index].unknown_3d4 = 2000000.0f;
    }
    if (restore != 0 && area != -1) {
        Game.area_save[area] = g_unk03711140.area_save[area];
        drawn_minipieces = 0;
        for (index = 0; index < AData[area].level_count; index++) {
            level = AData[area].levels[index];
            Game.level_save[level] = g_unk03711140.level_save[level];
        }
    }
}

void StoreLevelProgress(WORLDINFO *world) {
    if ((world->area == NULL || !(world->area->flags & 4)) && (world->area == NULL || !(world->area->flags & 4))) {
        StoreProgressAICharacter();
        StoreProgressPickups(world);
        Obstacles_StoreProgress(world);
        FUN_0042f310(world);
        StoreProgressPushblocks(world);
        FUN_004dade0(world);
        BuildIts_StoreProgress(world);
        Spinners_StoreProgress(world);
        Grabber_StoreProgress(world);
    }
    if (world->level_progress != NULL) {
        world->level_progress->flags |= 2;
    }
}

void Door_Reset(void) {
    DoorExitName[0] = '\0';
    Door_Start = 0;
    Door_NextSock = -1;
}

void InitDoors(void) {
    DOOR *door;
    int index;
    float distance;
    door = WORLD->doors;
    if (door == NULL) {
        return;
    }
    for (index = 0; index < WORLD->door_count; index++, door++) {
        NuVecAdd(&door->center, &((NUVEC *)door->spline->pts)[0], &((NUVEC *)door->spline->pts)[1]);
        NuVecAdd(&door->center, &door->center, &((NUVEC *)door->spline->pts)[2]);
        NuVecAdd(&door->center, &door->center, &((NUVEC *)door->spline->pts)[3]);
        NuVecScale(&door->center, &door->center, 0.25f);
        door->radius = NuVecDist(&door->center, &((NUVEC *)door->spline->pts)[0], NULL);
        distance = NuVecDist(&door->center, &((NUVEC *)door->spline->pts)[1], NULL);
        if (distance > door->radius) {
            door->radius = distance;
        }
        distance = NuVecDist(&door->center, &((NUVEC *)door->spline->pts)[2], NULL);
        if (distance > door->radius) {
            door->radius = distance;
        }
        distance = NuVecDist(&door->center, &((NUVEC *)door->spline->pts)[3], NULL);
        if (distance > door->radius) {
            door->radius = distance;
        }
        door->radius *= 1.01f;
        NuVecSurfaceNormal(&door->normal, &((NUVEC *)door->spline->pts)[0], &((NUVEC *)door->spline->pts)[1],
                           &((NUVEC *)door->spline->pts)[3]);
    }
}

DOOR *FindDoor(WORLDINFO *world, char *name) {
    DOOR *door = world->doors;
    int index;
    if (door != NULL) {
        for (index = 0; index < world->door_count; index++, door++) {
            if (NuStrICmp(name, door->name) == 0) {
                return door;
            }
        }
    }
    return NULL;
}

/* The door that leads to the level or else to the area: the nearest one to the position, without it the first one. */
DOOR *FUN_004767a0(WORLDINFO *world, int area, int level, NUVEC *position) {
    DOOR *door = world->doors;
    DOOR *nearest;
    int index;
    float nearest_distance;
    float distance;
    if (door == NULL) {
        return NULL;
    }
    nearest_distance = 1000000.0f;
    nearest = NULL;
    for (index = 0; index < world->door_count; index++, door++) {
        if (!(door->flags & 4) && door->level_index != -1 &&
            ((level != -1 && door->level_index == level) || (area != -1 && LDataList[door->level_index].area_index == area))) {
            if (position == NULL) {
                return door;
            }
            distance = NuVecDistSqr(position, &door->center, NULL);
            if (distance < nearest_distance) {
                nearest_distance = distance;
                nearest = door;
            }
        }
    }
    return nearest;
}

int AreaFromMiniKitID(int id) {
    int index;
    for (index = 0; index < AREA_COUNT; index++) {
        if (AData[index].minikit_id == id) {
            return index;
        }
    }
    return -1;
}

int Old_AreaFromMiniKitID(int id) {
    int index;
    for (index = 0; index < 22; index++) {
        if (g_unk0064c830[index] == id) {
            return index;
        }
    }
    return -1;
}

void UpdateGameComplete(void) {
    int episode;
    int index;
    g_unk0066a32c = 1;
    for (episode = 0; episode < 3; episode++) {
        for (index = 0; index < EDataList[episode].area_count; index++) {
            if (!Game.area_save[EDataList[episode].areas[index]].complete) {
                g_unk0066a32c = 0;
                return;
            }
        }
    }
}

int EpisodeComplete(int episode, int *complete_count) {
    int complete = 0;
    int index;
    for (index = 0; index < EDataList[episode].area_count; index++) {
        if (Game.area_save[EDataList[episode].areas[index]].complete) {
            complete++;
        }
    }
    if (complete_count != NULL) {
        *complete_count = complete;
    }
    return complete == EDataList[episode].area_count;
}

/* The level of the area that is played from here: the next one with the flag, without one the level itself. */
int FUN_00476c00(int level) {
    int area = LDataList[level].area_index;
    int index = LDataList[level].unknown_031;
    int last;
    int next;
    if (area != -1) {
        last = AData[area].level_count - 1;
        for (; index < last; index++) {
            next = AData[area].levels[index];
            if (!(LDataList[next].flags & 0x20)) {
                return next;
            }
        }
    }
    return level;
}

void ClearUpAreaData(void) {
    int index;
    for (index = 0; index < HIGHGAMEOBJECT; index++) {
        if (Obj[index].flags_1fc & 1) {
            RemoveGameObject(&Obj[index]);
        }
    }
    if (Area == -1 || Area != g_unk03707784) {
        Customise_DumpAccessories();
        APIDumpCharacterModels(0);
        DumpIconScenes();
        DumpCharacterScenes_Area();
        if (g_unk0066a3d0 != NULL) {
            NuGScnRemove(g_unk0066a3d0);
        }
        g_unk0066a3d0 = NULL;
        if (vehicle_scene != NULL) {
            NuGScnRemove(vehicle_scene);
        }
        vehicle_scene = NULL;
    }
}

void DumpAreaData(int mode) {
    if (g_unk0066a3d0 != NULL) {
        NuGScnRemove(g_unk0066a3d0);
    }
    g_unk0066a3d0 = NULL;
    if (vehicle_scene != NULL) {
        NuGScnRemove(vehicle_scene);
    }
    vehicle_scene = NULL;
    Customise_DumpAccessories();
    DumpIconScenes();
    DumpCharacterScenes_Area();
    APIDumpCharacterModels(mode);
}

unsigned char LevelCharacterID(i16 id) {
    unsigned char index;
    if (g_unk0066a334 != NULL) {
        for (index = 0; CurrentStoryCList[index].model_id != -1 && index < 64; index++) {
            if (CurrentStoryCList[index].model_id == id) {
                return index;
            }
        }
    }
    return 0xff;
}

void MosEisleyD_AlwaysUpdate(WORLDINFO *world) {
    NUVEC position;
    DOOR *door;
    if (AveragePlayerPos(&position, NULL) != 0) {
        door = FUN_004767a0(WORLD, -1, 0x18, &position);
        if (door != NULL && NuVecDistSqr(&position, &door->center, NULL) < 56.25f) {
            g_unk0064bb68 = 0x18;
        }
    }
}

void DeathStarRescueB_AlwaysUpdate(WORLDINFO *world) {
    NUVEC position;
    DOOR *door;
    if (AveragePlayerPos(&position, NULL) != 0) {
        door = FUN_004767a0(WORLD, -1, 0x23, &position);
        if (door != NULL && NuVecDistSqr(&position, &door->center, NULL) < 100.0f) {
            g_unk0064bb68 = 0x23;
        }
    }
}

void DeathStarRescueC_AlwaysUpdate(WORLDINFO *world) {
    NUVEC position;
    DOOR *door;
    if (AveragePlayerPos(&position, NULL) != 0) {
        door = FUN_004767a0(WORLD, -1, 0x24, &position);
        if (door != NULL && NuVecDistSqr(&position, &door->center, NULL) < 100.0f) {
            g_unk0064bb68 = 0x24;
        }
    }
}

void HothEscapeC_AlwaysUpdate(WORLDINFO *world) {
    NUVEC position;
    DOOR *door;
    if (AveragePlayerPos(&position, NULL) != 0) {
        door = FUN_004767a0(WORLD, -1, 0x50, &position);
        if (door != NULL && NuVecDistSqr(&position, &door->center, NULL) < 56.25f) {
            g_unk0064bb68 = 0x50;
        }
    }
}
