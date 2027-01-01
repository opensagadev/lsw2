// from saga-pc src/legogame/levels.cpp
#include "legogame/levels.h"
#include "legoapi/spinners.h"
#include "legoapi/levels.h"
#include "legoapi/gizturret.h"
#include "gameapi/gamelib/apiobject.h"

#include "legoapi/bolts.h"
#include "legoapi/cheats.h"
#include "legoapi/cutscenes.h"
#include "legoapi/doors.h"
#include "legoapi/audio.h"
#include "legoapi/fx.h"
extern "C" {
#include "gameapi/gamelib/edbits.h"
}
#include "legoapi/gamepads.h"
#include "legoapi/gizmo.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/minikits.h"
#include "legoapi/ripples.h"
#include "legoapi/minitroopers.h"
#include "legoapi/screen.h"
#include "legoapi/surfaces.h"
#include "legoapi/pushblocks.h"
#include "legoapi/text.h"
#include "legogame/collection.h"
#include "legogame/game.h"
#include "legoapi/tubes.h"
#include "legogame/oldgame.h"
#include "legogame/speederchase.h"
#include "legogame/move.h"
#include "legogame/game_obj.h"
#include "legogame/grabber.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/creature.h"
#include "legogame/customise.h"
#include "legogame/game_deb.h"
#include "legogame/hint.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/pcstarwars.h"
#include "legogame/torpedo.h"

#include <stdio.h>
#include <string.h>

static int g_unk0066a264;
static float g_unk00646520 = 1.0f;
static float g_unk00646524 = 0.5f;
static float g_unk00646528 = 0.0075f;
static float g_unk0064652c = 1.0f;
static float TrenchLaneOffset = 10.0f;
static float TrenchBaseHeight = -10.5f;
static float TrenchVerticalOffset = 1.0f;
static float TrenchLateralOffset = 2.0f;
static float TrenchSeekX = 4.0f;
static float TrenchSeekY = 0.5f;
static float TrenchSeekZ = 0.5f;
static float TrenchRollScale = 5000.0f;
static float TrenchSpawnDistance = 20.0f;
static float TrenchSpawnHeight = 40.0f;
static float TrenchMaxHeightMove = 5.0f;
static i16 g_unk0064655c[2] = {59, -1};
static i16 g_unk00646560[3] = {60, 61, -1};
static i16 g_unk00646568[3] = {62, 63, -1};
static i16 g_unk00646570[13] = {64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, -1};
static i16 g_unk0064658c[10] = {76, 77, 78, 79, 80, 81, 82, 83, 84, -1};
static i16 g_unk006465a0[10] = {85, 86, 87, 88, 89, 90, 91, 92, 93, -1};
static int g_unk00669e3c;
static int g_unk00669dec;
static float g_unk00646644 = 20.0f;
static float g_unk00646648 = 0.5f;
static float g_unk0064664c = 0.1f;
static i16 g_unk00646650[8] = {133, 134, 135, 136, 137, 138, 139, -1};
static int g_unk0066a284;
static float g_unk00646660 = 1.27f;
static float g_unk00646664 = 2.0f;
static float g_unk00646668 = 60.0f;
static float g_unk0064666c = -0.12f;
static float g_unk00646670 = 0.2f;
static float g_unk00646674 = 2.5f;
static i16 g_unk00646678[4] = {140, 141, 142, -1};
static i16 g_unk00646680[9] = {143, 144, 145, 146, 147, 148, 149, 150, -1};
static unsigned char g_unk00669c7c;
static float g_unk0066a288;
static float g_unk00646694 = 0.75f;
static float g_unk00646698 = 0.75f;
static i16 g_unk0064669c[13] = {151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, -1};
static i16 g_unk006466b8[6] = {163, 164, 165, 166, 167, -1};
static float g_unk00669db0;
static int maxrotspd[3] = {5461, 910, 364};
static unsigned char drawLights;
static float spotLightA_yrot[2];
static float spotLightA_zrot[2];
static float spotLightB_yrot[2] = {0.5f, 0.5f};
static float spotLightB_zrot[2] = {0.5f, 0.5f};
static i16 g_unk006465d0[10] = {94, 95, 96, 97, 98, 99, 100, 101, 102, -1};
static i16 g_unk006465e4[9] = {103, 104, 105, 106, 107, 108, 109, 110, -1};
static unsigned char LevChainCounterDone;
static unsigned char LevChainCounterCount;
static LEVCHAINCOUNTER LevChainCounter[4];
static int LevChainCharCount;
static float g_unk006464c0 = 3.0f;
static i16 g_unk006464c4[12] = {19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, -1};
static i16 g_unk006464dc[10] = {30, 31, 32, 33, 34, 35, 36, 37, 38, -1};
static i16 g_unk006464f0[9] = {39, 40, 41, 42, 43, 44, 45, 46, -1};
static i16 g_unk00646504[13] = {47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, -1};
static float g_unk0066a25c;
static float g_unk0066a260; /* how long a cage has been above the conveyor */
static float g_unk00669dac;
static float g_unk00669c78;
static int g_unk00669da4[2];
static NUVEC TitlesStartPosition;
extern "C" {
    int hub_startoutsidebonusdoor_area = -1;
    CHARCATEGORY CharCategory[CHARCATEGORYCOUNT] = {
        {"Jedi", 8},       {"JediBaddie", 12}, {"BountyHunter", 17825920}, {"Teleport", 262144},
        {"Astromech", 64}, {"Protocol", 32},   {"ZipUp", 1048704},         {"Blaster", 128},
    };
    int SuperStoryEpisode = -1;
}
static i16 g_unk0064640c[11] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1};
static NUVEC g_unk00646424[2] = {{13.0f, 1.6f, 7.93f}, {13.0f, 1.6f, 6.55f}};
static NUVEC g_unk0064643c = {-0.5f, 0.0f, 0.0f};
static float g_unk00646448 = 20.0f;
static i16 g_unk0064644c[10] = {10, 11, 12, 13, 14, 15, 16, 17, 18, -1};
static NUINSTANIM *g_unk00669d84[12];
static int g_unk00669de4;
static unsigned char RoomVisibility[257]; /* the first one is for what is in no room */

/* Coins that fall out of an object at a frame of its animation. */
typedef struct COINDROP {
    float frame;
    int coins;
} COINDROP;

static float g_unk00646460[2] = {0.0f, -0.17f};
COINDROP g_unk00646468[11] = {
    {12.0f, 10}, {24.0f, 10}, {36.0f, 10},  {48.0f, 10},  {60.0f, 10},   {72.0f, 10},
    {84.0f, 10}, {96.0f, 10}, {108.0f, 10}, {120.0f, 10}, {127.0f, 100},
};
static float g_unk006465f8[2] = {0.0f, 0.3f};
static float g_unk00646600[2] = {0.0f, -0.9f};
static i16 g_unk00646608[8] = {111, 112, 113, 114, 115, 116, 117, -1};
static i16 g_unk00646618[2] = {118, -1};
static i16 g_unk0064661c[3] = {119, 120, -1};
static i16 g_unk00646624[3] = {121, 122, -1};
static i16 g_unk0064662c[11] = {123, 124, 125, 126, 127, 128, 129, 130, 131, 132, -1};

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/edptl.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/nucore/bgproc.h"
#include "nu2api/nucore/nuapi.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/gamelib/saveload.h"
#include "nu2api/nusound3/nusound.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nurndr.h"
#include "legoapi/snake.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/vumtx.h"
#include "nu2api/numath/nutrig.h"

    extern float FRAMETIME;
    extern int HIGHGAMEOBJECT;
    extern int grab_screen_image;
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern int waiting_for_new_level;
    extern CHARACTERDATA CDataList[];

    void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char red, unsigned char green, unsigned char blue);
    GAMEOBJECT *GetNamedGameObject(AISYS *system, char *name);
    GAMEOBJECT *ActivateCharacter(char *name, int unknown_1, int unknown_2);
    void DeactivateCharacter(char *name);
    int CanPullLevers(int character);
    void NewPickupDebris(int pickup);
    void CompleteLevel(WORLDINFO *world);

    extern u16 g_unk03707530[8];    /* the angle of each player at the start */
    extern NUVEC *g_unk037079a0[8]; /* the position of each player at the start */
    extern float DoubleScoreTime;
    extern int g_unk0066a2b0;
    extern int g_unk0066b3c4;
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
    void FUN_004dade0(WORLDINFO *world);
    void BuildIts_StoreProgress(WORLDINFO *world);
}

extern int g_unk0066b3e4;

extern PLAYERCHARACTERCONFIG g_unk037135c0[];
extern i16 g_unk00641c78[];
int GetMenuID(void);
extern i16 FreePlayPlayers[];

/* The devices of the area that the players have used, four at most. */
typedef union AREAHACK {
    unsigned char used[4];
    unsigned int all;
} AREAHACK;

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
    extern OLDGAMESAVE Old_Game;

    int Collected(int character);
    void CollectDemoCharacters(void);
    void Move_DEFAULT(GAMEOBJECT *object);
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    int InsideLineXZ(float x, float z, float x0, float z0, float x1, float z1);
    int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock);
    void NuLgtLaser(int texture, float width, float unknown_1, float unknown_2, NUVEC *position, NUVEC *direction, unsigned int colour,
                    float unknown_3, float length);
    float VehicleTurnOrLoopOffset(GAMEOBJECT *object);
    void APIObjectVelocities(GAMEOBJECT *object);

    extern int g_unk0064bb68;
    extern float TURNTIME;
    extern float VehicleLoopTime;
    extern NARROWSOCK g_unk0063c138;
    void BuildIt_Finish(GIZBUILDIT *buildit);
    void AddMiscPickups(NUVEC *position, int unknown_1, int unknown_2, int unknown_3);
    int FindPlatInst(int instance);
    void KillBossCompleteLevel(int character, int lock, float time);
    void KillBossNewLevel(int character, int lock, float time, int level);
    extern int g_unk0370778c;
    extern AREAHACK g_unk0370e4e0;
    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);
    void KillBossPlayCutScene(int character, int lock, float time, char *cutscene);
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
    extern LEVBLOWUP LevBlowUp[8];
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
    void SetObjToAnimEnd(NUHSPECIAL *special, int to_end);
    extern unsigned char g_unk037072e0[4];
    extern NUGSPLINE *g_unk03707ac0;
    extern float LevAlpha;
    extern float TitlesAlpha;
    extern float newgamealpha;
    extern NUMTX LevMtx;
    extern int PlayerID[2];
    extern int g_unk03707768;
    extern ADDPART Default_ADDPART;
    extern GIZBUILDIT *LevBuildIt[8];
    extern AILOCATOR *g_unk0370e06c[2];
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
    extern NUVEC v000;
    extern int new_level;
    extern int GameMenuLevel;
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
    int index;
    LevChainCounterDone = 0;
    for (index = 0; index < LevChainCounterCount; index++) {
        if (WORLD->chain_phase[LevChainCounter[index].chain] >= LevChainCounter[index].phase) {
            LevChainCounter[index].done = 1;
            LevChainCounterDone++;
        } else {
            LevChainCounter[index].done = 0;
        }
    }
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
    GAMEOBJECT *object;
    NUMTX *matrix;
    float bounce;
    int visible;
    int index;
    int other;
    for (index = 0; index < LevVehicleCount; index++) {
        if (LevVehicle[index].character != -1) {
            object = Obj;
            visible = 0;
            for (other = 0; other < HIGHGAMEOBJECT; other++, object++) {
                if (object->flags_1fc_bit_0 && object->character && object->dead == 0 &&
                    object->level_object_index == LevVehicle[index].platform) {
                    matrix = NuSpecialGetDrawMtx(&LevVehicle[index].special);
                    if (matrix != NULL) {
                        *matrix = object->transform;
                        bounce = GameTimer.time_elapsed * 2.0f;
                        if (bounce < 1.0f) {
                            matrix->_31 -= 1.0f - bounce;
                        }
                        NuSpecialUpdate(&LevVehicle[index].special);
                    }
                    visible = 1;
                    break;
                }
            }
            NuSpecialSetVisibility(&LevVehicle[index].special, visible);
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
        int chain = LevChainChar[index].chain;
        if (ObstacleChain_GetPhase(WORLD, chain) != -1) {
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
    int id;
    if ((object->character_data->model_flags & CharCategory[category].model_flags) == CharCategory[category].model_flags) {
        id = object->id;
        if (id != 0xa2 && id != 0xa3 &&
            ((CharCategory[category].model_flags & CHARACTER_MODEL_JEDI) == 0 || (id != 0x37 && id != 0x3b && id != 0xbd))) {
            return 1;
        }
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
                        (levers == 0 || (id != 0x7c && (g_unk037135c0[list->model_id].flags & CHARACTER_GAME_ALREADY_GOT_HAT) == 0 &&
                                         CanPullLevers(id) != 0))) {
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
    CHARACTERDATA *data;
    for (id = 0, data = CDataList; id < CHARCOUNT; id++, data++) {
        if (list != NULL && InModelList(list, id, NULL) != 0) {
            continue;
        }
        if (data->game_character == &g_unk0063c9d0 || data->move_fn == Move_DEFAULT) {
            continue;
        }
        if ((data->model_flags & flags) != flags && ((flags & CHARACTER_MODEL_BOUNTY_HUNTER) == 0 || id != 0x7c)) {
            continue;
        }
        collected = Collected(id);
        if (collected == 0) {
            continue;
        }
        if (collected == 4 && (Old_Game.missing != 0 || g_unk006439d2 == 0)) {
            continue;
        }
        if (id == 0xa2 || id == 0xa3) {
            continue;
        }
        collection = g_unk037135c0[id].collect_index;
        if (collection != -1 && MasterCollection.items[collection].kind == 4) {
            continue;
        }
        // Exact, but this spelling is a guess: the levers are checked in both branches
        if ((flags & CHARACTER_MODEL_JEDI) != 0) {
            if (id == 0x37 || id == 0x3b || id == 0xbd) {
                continue;
            }
            if (levers == 0 || FUN_00468b30(id) != 0) {
                ids[count++] = id;
            }
        } else {
            if (levers == 0 || FUN_00468b30(id) != 0) {
                ids[count++] = id;
            }
        }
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
extern "C" void MakeFreePlayModelList(int character_1, int character_2, int area, int level, int unknown) {
    int characters[2];
    i16 minikits[CHARCOUNT + 1];

    i16 *extra;
    int index;
    int id;
    int found;
    FreePlayCharacterCount = 0;
    g_unk03707524 = 0;
    g_unk03707760 = 0;
    if (character_1 == -1) {
        character_2 = -1;
        character_1 = -1;
    }
    characters[0] = character_1;
    characters[1] = character_2;
    if (GAMEDEMO != 0) {
        CollectDemoCharacters();
    }
    if ((AData[area].flags & 5) == 5) {
        for (index = 0; index < 2; index++) {
            if (characters[index] != -1) {
                FUN_00468f90(characters[index]);
            }
        }
        if (makefreeplaymodellist != 0) {
            GetMiniKitIDs(1, minikits, NULL, NULL, NULL);
        } else {
            GetMiniKitIDs(0, minikits, NULL, NULL, NULL);
        }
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
        FreePlayPlayers[1] = 0xa3;
        FreePlayCharacterCount = 2;
        FreePlayPlayers[2] = -1;
    } else {
        for (index = 0; index < 2; index++) {
            if (characters[index] != -1) {
                FUN_00468f90(characters[index]);
            } else if (Player[index] != NULL) {
                FUN_00468f90(Player[index]->id);
            }
        }
        if (g_unk0066a258 != 0 || FreePlayCharacterCount == 1) {
            FreePlayPlayers[1] = FreePlayPlayers[0];
            FreePlayPlayers[2] = -1;
        } else {
            FreePlayPlayers[FreePlayCharacterCount] = -1;
        }
    }
    if (area != -1 && AData[area].free_play_characters != NULL) {
        for (extra = AData[area].free_play_characters; *extra != -1; extra++, g_unk03707524++) {
            FUN_00468f90(*extra);
        }
    }
    if ((AData[area].flags & 1) != 0) {
        if ((AData[area].flags & 4) != 0) {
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
                CompleteForceObjects(LevForceObj[first + index]);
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
    int first;
    int index;
    int part;
    int number;
    FUN_00468420();
    for (arm = 0; arm < 2; arm++) {
        first = 10 + arm * 5;
        if (FUN_00469520(first, 5) != 0) {
            for (index = 0; index < 5; index++) {
                if (LevForceObj[first + index] != NULL) {
                    blowup = FindForceBlowUp(world, LevForceObj[first + index], NULL, NULL);
                    if (blowup != NULL) {
                        blowup->force->flags |= 0x101;
                        BlowUpForceObject(blowup->force, 0, -1);
                        NuSpecialSetVisibility(&LevForceObj[first + index]->special, 0);
                    }
                }
            }
        } else if (world->chain_phase[4 + arm] == 1) {
            for (index = 0; index < 5; index++) {
                number = first + index;
                if (LevForceObj[number] != NULL) {
                    blowup = FindForceBlowUp(world, LevForceObj[number], NULL, NULL);
                    if (blowup != NULL) {
                        ResetForceObjectSingle(LevForceObj[number], 1);
                        for (part = 0; part < blowup->part_count; part++) {
                            if ((blowup->parts[part].flags & 2) != 0) {
                                NuSpecialSetVisibility(&blowup->parts[part].special, 0);
                            }
                        }
                        NuSpecialSetVisibility(&LevForceObj[number]->special, index == 0);
                    }
                }
            }
        }
    }
}

void BlockadeRunnerB_Update(void) {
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
    int character;
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGamePart[index] == NULL) {
            NuMtxSetTranslation(&matrix, &g_unk00646424[door]);
            character = characters[qrand() / 0x4000];
            LevGameObject[index] = AddDynamicCreature(character, &g_unk00646424[door], 0, "default", NULL, NULL, 0, NULL, NULL, 0, 0);
            if (LevGameObject[index] != NULL) {
                LevGameObject[index]->dont_move = 1;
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
                LevGamePart[index]->lifeleft = 30.0f;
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
        g_unk00669d84[0] = NuSpecialGetInstAnim(&LevForceObj[0]->special);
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
    int found;
    int obstacle;
    int special = 0;
    GIZFORCE **force;
    LevSfxId[0] = GetSfxId("conveyorlp");
    found = 0;
    for (int i = 0; i < world->tube_count; i++) {
        if (NuStrCmp(world->tubes[i].name, "tube1") == 0) {
            g_unk03706590[0] = &world->tubes[i];
            found++;
        } else if (NuStrCmp(world->tubes[i].name, "tube2") == 0) {
            g_unk03706590[1] = &world->tubes[i];
            found++;
        } else if (NuStrCmp(world->tubes[i].name, "tube3") == 0) {
            g_unk03706590[2] = &world->tubes[i];
            found++;
        }
        if (found == 3) {
            break;
        }
    }
    LevGizObst[0] = Obstacle_Find(world, "R2_opendoor2");
    obstacle = 1;
    for (int i = 1; i <= 8; i++) {
        sprintf(name, "gateopen_t%d", i);
        LevGizObst[obstacle] = Obstacle_Find(world, name);
        obstacle++;
    }
    memset(name, 0, sizeof(name));
    for (int i = 0; i < 5; i++) {
        sprintf(name, "corrlight_0%d", i + 1);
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
    NuSpecialFind(world->current_gscn, &LevHSpecial[special++], "repulsor1", 1);
    g_unk0066a25c = NuSpecialGetDrawMtx(&LevHSpecial[0])->_31;

    for (int i = 1; i <= 3; i++) {
        sprintf(name, "cage%d_greenlight", i);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    for (int i = 1; i <= 3; i++) {
        sprintf(name, "cage%d_redlight", i);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    NuSpecialSetVisibility(&LevHSpecial[1], 0);
    NuSpecialSetVisibility(&LevHSpecial[2], 0);
    NuSpecialSetVisibility(&LevHSpecial[3], 0);
    NuSpecialSetVisibility(&LevHSpecial[4], 1);
    NuSpecialSetVisibility(&LevHSpecial[5], 1);
    NuSpecialSetVisibility(&LevHSpecial[6], 1);
    for (int i = 1; i <= 8; i++) {
        sprintf(name, "gateopen_so%d", i);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    for (int i = 1; i <= 8; i++) {
        sprintf(name, "gateopen_sp%d", i);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    sprintf(name, "repulsorlights");
    NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    sprintf(name, "repulsor_particle");
    NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    for (int i = 1; i <= 8; i++) {
        sprintf(name, "gateopen_t%d", i);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    force = LevForceObj;
    g_unk037072e0[0] = 0;
    g_unk037072e0[1] = 0;
    g_unk037072e0[2] = 0;
    g_unk037072e0[3] = 0;
    for (int i = 1; i < 6; i++, force++) {
        sprintf(name, "wallmachine%d_handle", i);
        *force = FindForceObject(world, name, 0);
        g_unk037072e0[0]++;
    }
    for (int i = 7; i < 12; i++, force++) {
        sprintf(name, "wallmachine%d_handle", i);
        *force = FindForceObject(world, name, 0);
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

void TatooineBUpdate(WORLDINFO *world) {
    NUVEC grates[2] = {{-2.24789f, 0.01664f, -4.94323f}, {21.6768f, 0.01664f, -14.6808f}};
    NUVEC conveyor = {-0.76f, 0.18f, 4.99f};
    OBSTACLE *door = LevGizObst[0];
    OBSTACLE *cover = LevGizObst[14];
    OBSTACLE *pan = LevGizObst[15];
    OBSTACLE *gate;
    OBSTACLE *handle_1;
    OBSTACLE *handle_2;
    NUINSTANIM *instance;
    AIANTINODE *node;
    nuanimdata_s *anim;
    float time;
    int cage;
    int count;
    int special;
    int flag;
    int index;

    if (cover != NULL && door != NULL) {
        if (world->push_block_count > 0 && (WORLD->push_blocks->state_flags & 0x800000) != 0) {
            AIAntinodeCreateSingleFrame(&WORLD->push_blocks->snap_origin, NuFsqrt(WORLD->push_blocks->force->use_range_squared));
        }
        cage = -1;
        instance = NuSpecialGetInstAnim(&LevHSpecial[0]);
        if (instance != NULL) {
            time = instance->ltime;
            if (time >= 4.0f && time <= 8.0f) {
                cage = 0;
            } else if (time >= 31.0f && time <= 35.0f) {
                cage = 1;
            } else if (time >= 54.0f && time <= 58.0f) {
                cage = 2;
            }
            if (cage != -1) {
                g_unk0066a260 += FRAMETIME;
            } else {
                g_unk0066a260 = 0.0f;
            }
        }
        if (LevTime[0] > 0.0f) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[109].effect,
                                              (NUVEC *)&NuSpecialGetDrawMtx(&LevHSpecial[24])->_30, 60, FRAMETIME, 0, 0, 0);
            LevTime[0] -= FRAMETIME;
        }
        if (g_unk0066a260 >= 1.0f) {
            Obstacle_Unlock(NULL, cover);
            Obstacle_PlayForwards(NULL, cover, 0, 0);
            door->disabled = 0;
            Obstacle_Unlock(NULL, pan);
            if (g_unk0066a260 > 0.0f) {
                time = (1.0f - NuFabs(NU_SIN_LUT((int)(g_unk00669dac * 32768.0f + 16384.0f)))) * 0.025f + g_unk0066a25c;
                NuSpecialGetDrawMtx(&LevHSpecial[0])->_31 = time;
                g_unk00669c78 = time;
                *(NUVEC *)&NuSpecialGetDrawMtx(&LevHSpecial[23])->_30 = *(NUVEC *)&NuSpecialGetDrawMtx(&LevHSpecial[0])->_30;
                g_unk00669dac += FRAMETIME;
                if (g_unk00669dac >= 1.0f) {
                    g_unk00669dac -= 1.0f;
                }
                NuSpecialSetVisibility(&LevHSpecial[23], 1);
                PlaySfx("NegX_PlasmaLp", (NUVEC *)&NuSpecialGetDrawMtx(&LevHSpecial[0])->_30);
            }
        } else {
            g_unk00669dac = 0.0f;
            g_unk00669c78 = SeekValF(g_unk00669c78, g_unk0066a25c, 5.0f);
            NuSpecialGetDrawMtx(&LevHSpecial[0])->_31 = g_unk00669c78;
            NuSpecialGetDrawMtx(&LevHSpecial[23])->_31 = g_unk00669c78;
            Obstacle_Lock(NULL, cover);
            Obstacle_PlayBackwards(NULL, cover);
            door->disabled = 1;
            Obstacle_Lock(NULL, pan);
            Obstacle_PlayBackwards(NULL, pan);
            NuSpecialSetVisibility(&LevHSpecial[23], 0);
        }
        NuSpecialUpdate(&LevHSpecial[0]);
        NuSpecialUpdate(&LevHSpecial[23]);
        for (index = 1; index <= 3; index++) {
            if (NuSpecialGetVisibilityFn(&LevHSpecial[index])) {
                if (LevFlag[10 + index] == 0) {
                    PlaySfx("greenlighton", NuSpecialGetDrawPos(&LevHSpecial[index]));
                    LevFlag[10 + index] = 1;
                }
            } else {
                LevFlag[10 + index] = 0;
            }
        }
        for (index = 0; index < 3; index++) {
            g_unk03706590[index]->active = 0;
            NuSpecialSetVisibility(&LevHSpecial[4 + index], 1);
            NuSpecialSetVisibility(&LevHSpecial[1 + index], 0);
        }
        if (cage != -1) {
            NuSpecialSetVisibility(&LevHSpecial[4 + cage], 0);
            NuSpecialSetVisibility(&LevHSpecial[1 + cage], 1);
        }
        if (!door->locked && cage != -1 && Obstacle_Finished(cover)) {
            g_unk03706590[cage]->active = 1;
            LevTime[0] = g_unk006464c0;
        }
        if (LevFlag[0] == 0) {
            count = 0;
            for (index = 0; index < g_unk037072e0[0]; index++) {
                if (LevForceObj[index] != NULL && LevForceObj[index]->finished) {
                    count++;
                }
            }
            for (index = 0; index < count; index++) {
                OBSTACLE *light = LevGizObst[9 + index];

                if (light != NULL && Obstacle_LockState(NULL, light) == 1) {
                    Obstacle_Unlock(NULL, light);
                    Obstacle_PlayForwards(NULL, light, 0, 1);
                }
            }
            if (count == 5) {
                LevFlag[0] = 1;
            }
        }
        gate = LevGizObst[16];
        handle_1 = LevGizObst[17];
        handle_2 = LevGizObst[18];
        if (gate != NULL && handle_1 != NULL && handle_2 != NULL && Obstacle_Finished(gate)) {
            Obstacle_SetToEnd(handle_1);
            Obstacle_Lock(NULL, handle_1);
            handle_1->disabled = 1;
            Obstacle_SetToEnd(handle_2);
            Obstacle_Lock(NULL, handle_2);
            handle_2->disabled = 1;
        }
        for (index = 0; index < 2; index++) {
            if (g_unk00669da4[index] >= 0 && !NuSpecialGetVisibilityFn(&LevHSpecial[g_unk00669da4[index]])) {
                node = AIAntinodeCreateSingleFrame(&grates[index], 1.0f);
                if (node != NULL) {
                    node->type = 2;
                    node->rx = 0.25f;
                    node->rz = 0.25f;
                }
            }
        }
        if (LevFlag[1] == 0) {
            if (g_unk037072e0[1] < 4) {
                g_unk037072e0[1] = 0;
                for (index = 1; index <= 4; index++) {
                    if (Obstacle_Finished(LevGizObst[index])) {
                        NuSpecialSetVisibility(&LevHSpecial[6 + index], 1);
                        NuSpecialSetVisibility(&LevHSpecial[14 + index], 0);
                        g_unk037072e0[1]++;
                    } else {
                        NuSpecialSetVisibility(&LevHSpecial[6 + index], 0);
                        NuSpecialSetVisibility(&LevHSpecial[14 + index], 1);
                    }
                }
            } else {
                LevFlag[1] = 1;
            }
        }
        if (LevFlag[1] != 0) {
            for (index = 25; index < 29; index++) {
                SetObjToAnimEnd(&LevHSpecial[index], 1);
            }
            if (LevFlag[10] == 0 && Obstacle_AtStart(LevGizObst[19])) {
                ObstacleChain_SetPhase(world, 25, 1, 0);
                LevFlag[10] = 1;
            }
        }
        if (LevFlag[2] == 0) {
            if (g_unk037072e0[2] < 4) {
                g_unk037072e0[2] = 0;
                for (index = 5; index <= 8; index++) {
                    if (Obstacle_Finished(LevGizObst[index])) {
                        NuSpecialSetVisibility(&LevHSpecial[6 + index], 1);
                        NuSpecialSetVisibility(&LevHSpecial[14 + index], 0);
                        g_unk037072e0[2]++;
                    } else {
                        NuSpecialSetVisibility(&LevHSpecial[6 + index], 0);
                        NuSpecialSetVisibility(&LevHSpecial[14 + index], 1);
                    }
                }
            } else {
                LevFlag[2] = 1;
            }
        }
        if (LevFlag[2] != 0) {
            for (index = 29; index < 33; index++) {
                SetObjToAnimEnd(&LevHSpecial[index], 1);
            }
            if (LevFlag[11] == 0 && Obstacle_AtStart(LevGizObst[20])) {
                ObstacleChain_SetPhase(world, 26, 1, 0);
                LevFlag[11] = 1;
            }
        }
        if (LevFlag[1] == 0) {
            special = 25;
            flag = 3;
            for (index = 0; index < 4; index++) {
                instance = NuSpecialGetInstAnim(&LevHSpecial[special]);
                anim = world->current_gscn->instanimdata[instance->anim_ix];
                time = instance->ltime;
                if (NuAnimEndFrameOld(anim) <= time) {
                    if (LevFlag[flag] == 0) {
                        LevFlag[flag] = 1;
                        PlaySfx("env_padlight_on", NuSpecialGetDrawPos(&LevHSpecial[special]));
                    }
                } else {
                    LevFlag[flag] = 0;
                }
                special++;
                flag++;
            }
        }
        if (LevFlag[2] == 0) {
            special = 29;
            flag = 7;
            for (index = 0; index < 4; index++) {
                instance = NuSpecialGetInstAnim(&LevHSpecial[special]);
                anim = world->current_gscn->instanimdata[instance->anim_ix];
                time = instance->ltime;
                if (NuAnimEndFrameOld(anim) <= time) {
                    if (LevFlag[flag] == 0) {
                        LevFlag[flag] = 1;
                        PlaySfx("env_padlight_on", NuSpecialGetDrawPos(&LevHSpecial[special]));
                    }
                } else {
                    LevFlag[flag] = 0;
                }
                special++;
                flag++;
            }
        }
        PlaySfxByIdAndSetVolume(LevSfxId[0], &conveyor, 0.5f);
    }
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
    int found = 0;
    int count = 0;
    NUVEC position = v000;
    NUVEC size;
    NUINSTANIM *instance;
    NUMTX *matrix;
    int index;
    for (index = 0; index < 4; index++) {
        if (LevForceObj[index] != NULL && (LevForceObj[index]->flags & 0x100) == 0) {
            position.x += LevForceObj[index]->position.x;
            position.y += LevForceObj[index]->position.y;
            position.z += LevForceObj[index]->position.z;
            found = 1;
            count++;
        }
    }
    if (found != 0) {
        position.x /= count;
        position.y /= count;
        position.z /= count;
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
                if (size.x <= 0.00001f && size.y <= 0.00001f && size.z <= 0.00001f) {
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
        angle = (int)(NuAtan2(direction.x, direction.z) * 10430.378f);
        angle = NuAngAdd(angle, -0x16a8);
        old = LevPathNode[0]->p;
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 0.8f;
        NuVecRotateY(&offset, &offset, angle);
        NuVecAdd(&LevPathNode[0]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        moved = LevPathNode[0]->p.x != old.x || LevPathNode[0]->p.y != old.y || LevPathNode[0]->p.z != old.z;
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
            state = 0;
            limited = angle;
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
    u64 *mask = &creatures;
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
            *mask |= 1 << index;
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
        if (name != NULL) {
            if (NuStrIStr(name, "asteroid_a") != NULL) {
                type = 0;
            } else if (NuStrIStr(name, "asteroid_pop") != NULL) {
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
        asteroid->rotation_speed_x = speed - qrand() / (0xffff / (speed * 2) + 1);
        asteroid->rotation_speed_y = speed - qrand() / (0xffff / (speed * 2) + 1);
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
        if (g_unk0370e4e0.used[0] == 0 && LevBuildIt[1] != NULL && LevBuildIt[1]->complete == 2) {
            g_unk0370e4e0.used[0] = 1;
            g_unk00669dec++;
            AddGameMsgCount(&LevBuildIt[1]->position, g_unk00669dec, 3, 0xff, 0xff, 0xff);
            if (g_unk00669dec == 3) {
                g_unk0370778c = 0;
                SetLevPickupFlag(0x64);
            }
        }
        if (g_unk0370e4e0.used[1] == 0 && LevBuildIt[2] != NULL && LevBuildIt[2]->complete == 2) {
            g_unk0370e4e0.used[1] = 1;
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
    if (g_unk00669dec < 3 && g_unk0370e4e0.used[2] == 0 && LevBuildIt[0] != NULL && LevBuildIt[0]->complete == 2) {
        g_unk0370e4e0.used[2] = 1;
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

float Condition_CanHearRadio(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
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

static GIZSPINNER *g_unk00669dc4[2];

void JabbasPalaceB_Init(WORLDINFO *world) {
    g_unk00669dc4[0] = Spinner_FindBySpecialName(world, "spin_bridge1");
    g_unk00669dc4[1] = Spinner_FindBySpecialName(world, "spin_bridge3");
    LevGizObst[0] = ObstacleChains_FindPhase(world, 0x1d, 1, NULL);
    LevGizObst[1] = ObstacleChains_FindPhase(world, 0x1e, 2, NULL);
    LevGizObst[2] = ObstacleChains_FindPhase(world, 0x1f, 2, NULL);
    InitRadio(world, "radio", "radio_01");
    LevGizObst[5] = Obstacle_Find(world, "warden_door");
    LevForceObj[5] = FindForceObject(world, "prison_stone", 0);
}

void JabbasPalaceB_Update(WORLDINFO *world) {
    GIZSPINNER *first = g_unk00669dc4[0];
    GIZSPINNER *second = g_unk00669dc4[1];
    if (first != NULL) {
        if (second != NULL) {
            if (first->player != -1 && second->player != -1) {
                first->flags &= ~0x20;
                second->flags &= ~0x20;
            } else {
                first->flags |= 0x20;
                second->flags |= 0x20;
            }
        } else {
            first->flags |= 0x20;
        }
    } else if (second != NULL) {
        second->flags |= 0x20;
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
                if (object != NULL) {
                    if ((LevArea[0] != NULL && (LevArea[0]->checks & ((u64)1 << object->object_id)) != 0)) {
                        LevGameObject[0]->excluded_opponents |= (u64)1 << object->object_id;
                    } else if ((LevArea[1] != NULL && (LevArea[1]->checks & ((u64)1 << object->object_id)) != 0)) {
                        LevGameObject[0]->excluded_opponents |= (u64)1 << object->object_id;
                    } else if ((LevArea[2] != NULL && (LevArea[2]->checks & ((u64)1 << object->object_id)) != 0)) {
                        LevGameObject[0]->excluded_opponents |= (u64)1 << object->object_id;
                    }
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
    for (sarlaccdisco.count = 0; sarlaccdisco.count < 16; sarlaccdisco.count++) {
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
    }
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
    float amount;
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
                char name[16];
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
        int around = (int)(NuFloatRand(&GAMERAND) * 49152.0f - 24576.0f);
        NuVecRotateY(&position, &offset, around);
        NuVecRotateZ(&position, &position, angle);
        NuVecAdd(&position, &position, &centre);
        NuMtxRotateY(&matrix, qrand());
        NuMtxRotateZ(&matrix, qrand());
        if (qrand() * (1.0f / 65535.0f) > 0.999f) {
            AddBolt(NULL, &position, &matrix, type, 0);
        } else {
            saved = BoltNoSfx;
            BoltNoSfx = 1;
            AddBolt(NULL, &position, &matrix, type, 0);
            BoltNoSfx = saved;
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
        amount = NuFloatRand(&GAMERAND);
        amount *= 5.0f;
        NuVecScale(&position, &position, amount + 1.0f);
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
int EmperorFloorRouteOn;
static float EmperorFloorRadius = 0.35f;
static float EmperorFloorJitter = 0.2f;
static float EmperorFloorPush = 0.2f;
float EmperorFloorSafeXMinimum = 1.5f;
static i16 g_unk006466d4[3] = {168, 169, -1};
static i16 g_unk006466dc[3] = {170, 171, -1};
static i16 g_unk006466e4[3] = {172, 173, -1};
static i16 g_unk006466ec[3] = {174, 175, -1};
static i16 g_unk006466f4[2] = {176, -1};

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
    NUVEC *position;
    NUVEC floor_end;
    NUVEC player_end;
    NUVEC delta;
    float dx;
    float dz;
    float height;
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
    for (index = 0; index < 2; index++) {
        if (Player[index]->player.character_context == 0x44) {
            Player[index]->player.character_context = -1;
        }
    }
    {
        // Filler: the volatile read makes the function exact; nothing shows what the original had here
        GAMEOBJECT *object = *(GAMEOBJECT *volatile *)&Player[1]; // volatile: filler, see above
        if (object->player.character_context == 0x44) {
            object->player.character_context = -1;
        }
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
                                    player_end.y = Player[index]->lower_position.y +
                                                   (((qrand() * (1.0f / 65535.0f)) * height) * 0.5f + height * 0.25f);
                                    player_end.z = Player[index]->collision_position.z;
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
                for (index = 0; index < 2; index++) {
                    if (!Player[index]->dead && Player[index]->invulnerable_timer <= 0.0f &&
                        (((u64)1 << Player[index]->object_id) & LevArea[0]->checks) != 0 &&
                        Player[index]->collision_position.x < EmperorFloorSafeXMinimum) {
                        Player[index]->flags_ef0 |= 0x80000000;
                        Player[index]->last_safe_position.x = EmperorFloorSafeXMinimum;
                        Player[index]->respawn_position.x = EmperorFloorSafeXMinimum;
                    }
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
            NUANIMDATA *data = world->current_gscn->instanimdata[animation->anim_ix];
            float time = animation->ltime;
            if (NuAnimEndFrameOld(data) <= time && LevFlag[index] == 0) {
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
    int i;
    GIZFORCE *force[5];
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
            force[0] = first;
            for (i = 1; i < 5; i++) {
                force[i] = force[i - 1]->next_in_stack;
            }
            middle = force[2];
            last = force[4];
            if (middle == LevForceObj[7] &&
                ((last == LevForceObj[5] && first == LevForceObj[9]) || (first == LevForceObj[5] && last == LevForceObj[9]))) {
                g_unk00669e38 |= 4;
            }
            first = stacks[2].first;
            force[0] = first;
            for (i = 1; i < 5; i++) {
                force[i] = force[i - 1]->next_in_stack;
            }
            middle = force[1];
            last = force[4];
            if (middle == LevForceObj[12] &&
                ((last == LevForceObj[10] && first == LevForceObj[14]) || (first == LevForceObj[10] && last == LevForceObj[14]))) {
                g_unk00669e38 |= 2;
            }
            first = stacks[3].first;
            force[0] = first;
            for (i = 1; i < 5; i++) {
                force[i] = force[i - 1]->next_in_stack;
            }
            last = force[4];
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

extern unsigned char g_unk037134e8[8];
extern unsigned char g_unk03713540[8];

extern "C" {
    extern unsigned char g_unk03707458[4]; /* a cut scene or camera of a door that is seen once */
    extern NUVEC g_unk03735f90;            /* the camera of the door: where it is */
    extern NUVEC g_unk03735c30;            /* and what it looks at */
    extern int g_unk00660c5c;
    extern int g_unk00660c60;
    extern float g_unk03735f10;
    extern float g_unk03735f20;
    extern float g_unk03735f9c;
    extern char g_unk0066a308[0x20]; /* the spline of the camera in the next level */
    extern CUTINFO *newmode_cutinfo;
    extern int GameMode;
    extern int g_unk0066a2ac;
    extern int g_unk037063d0;
    extern int g_unk03706404;
    extern float g_unk03706418;
    extern float g_unk03706430;
    extern float g_unk03706510;
    extern float g_unk03706228;
    extern float g_unk0064c7bc;
    /* What CountOpenEpisodeAreas finds: how many there are and how many of them the player has. */
    extern int g_unk03706694;
    extern int g_unk037075c4;
    extern int g_unk03707780;
    extern int g_unk037079c0;
    extern int g_unk03707440;
    extern int g_unk0370df80;
    extern int g_unk03707790;
    extern int g_unk037076a4;
    extern int g_unk03707454;
    extern int g_unk03707984;
    extern int g_unk03707a5c;
    extern int g_unk0370744c;
    extern int g_unk03707444;
    extern int EpRedBrickCount;
    void MakeMapPacket(void);
    float GetVehicleAreaRememberSpeed(void);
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

/* Every animation of the scene starts again at its own speed. */
static void FUN_00475a10(NUGSCN *scene) {
    NUINSTANCE *instance;
    int count;
    if (scene != NULL && scene->display_list == NULL) {
        instance = &scene->instances[scene->numinstance];
        for (count = scene->numinstance; count != 0; count--) {
            NUINSTANIM *anim = (--instance)->anim;
            if (anim != NULL) {
                anim->fparam1 = anim->tfactor;
            }
        }
    }
}

void UpdateLevel(WORLDINFO *world) {
    int index;
    if (world->current_level->update != NULL) {
        world->current_level->update(world);
    }
    if (DoubleScoreTime > 0.0f && (int)(GameTimer.time_elapsed * 2.0f) != (int)(GameTimer.last_time_elapsed * 2.0f)) {
        PlaySfxAndSetVolume("ui_DoubleScoreText", NULL, DoubleScoreTime);
    }
    for (index = 7; g_unk0066a2b8 == 0 && index < 25; index++) {
        if (ExtrasCheats[index].on != 0) {
            g_unk0066a2b8 = 1;
            break;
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
    } else if (new_mode == -1 && new_level != -1) {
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
            memset(LevelProgressData[index].force_stacks[part].forces, -1, 0x10);
        }
        LevelProgressData[index].grabber_position.y = 2000000.0f;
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
        StoreProgressForce(world);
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

void SetDoorCutCam(DOOR *door) {
    int once = -1;
    g_unk00660c5c = 0;
    if (door->flags & 8) {
        if (WORLD->level_idx == 0x17) {
            once = 1;
        }
        if (g_unk03707458[once] != 0) {
            return;
        }
    }
    if (door->camera_spline != NULL) {
        g_unk00660c5c = 1;
        g_unk03735f90 = ((NUVEC *)door->camera_spline->pts)[0];
        g_unk03735c30 = ((NUVEC *)door->camera_spline->pts)[1];
        g_unk03735f20 = g_unk03735f10 = door->camera_wait;
        g_unk03735f9c = door->camera_blend_time;
        g_unk00660c60 = door->flags & 2;
    } else if (door->camera_spline_name[0] != '\0' && door->level_index != WORLD->level_idx) {
        g_unk00660c5c = 1;
        NuStrCpy(g_unk0066a308, door->camera_spline_name);
        g_unk03735f20 = g_unk03735f10 = door->camera_wait;
        g_unk03735f9c = door->camera_blend_time;
        g_unk00660c60 = door->flags & 2;
    }
    if (g_unk00660c5c != 0 && once != -1) {
        g_unk03707458[once] = 1;
    }
}

/* The cut scene that plays, once, when the door is gone through in the story. */
static CUTINFO *FUN_00475fe0(DOOR *door) {
    int level = WORLD->level_idx;
    CUTINFO *cut;
    g_unk00669de4 = 0;
    switch (level) {
        case 0x16:
            if (FreePlay == 0 && g_unk03707458[0] == 0 && NuStrICmp(door->name, "door_1b") == 0) {
                cut = FindCutScene(WORLD, "moseisley_midtro");
                if (cut != NULL) {
                    g_unk03707458[0] = 1;
                    return cut;
                }
            }
            break;
        case 0x87:
            if (FreePlay == 0 && g_unk03707458[0] == 0 && door->level_index == 0x88) {
                cut = FindCutScene(WORLD, "sarlaccpit_midtro");
                if (cut != NULL) {
                    g_unk03707458[0] = 1;
                    return cut;
                }
            }
            break;
    }
    return NULL;
}

void GoThroughDoor(DOOR *door, int grab_screen) {
    CUTINFO *cut;
    DOOR *other;
    int index;
    int area;
    if (new_level != -1) {
        return;
    }
    if (grab_screen != 0) {
        grab_screen_image = 1;
    }
    if (door->level_index != -1) {
        NuStrCpy(DoorExitName, door->name);
        cut = FUN_00475fe0(door);
        if (cut != NULL) {
            if (g_unk00669de4 != 0) {
                NewCutScene(cut, NULL, NULL);
            } else {
                newmode_cutinfo = cut;
                StartDoorPositions();
                NewGameMode(GameMode);
            }
        } else if (door->level_index != WORLD->level_idx) {
            if (door->level_index == LEVEL_MAP || (FreePlay != 0 && (LDataList[door->level_index].flags & 0x20))) {
                CompleteLevel(WORLD);
            } else {
                new_level = door->level_index;
                if (WORLD->area_index == 0x1c) {
                    area = LDataList[new_level].area_index;
                    if (area != 0x1c) {
                        new_level = AData[area].levels[0];
                    }
                } else if (WORLD->level_idx == 0x35) {
                    if (FreePlay == 0 && new_level == 0x36) {
                        new_level = 0x37;
                    }
                } else if (WORLD->level_idx == 0x24 && grab_screen != 0 && new_level == 0x22 && last_door != NULL) {
                    other = FindDoor(WORLD, last_door->name);
                    if (other != NULL) {
                        door = other;
                        NuStrCpy(DoorExitName, door->name);
                        new_level = door->level_index;
                    }
                }
            }
        } else {
            StartDoorPositions();
            NewGameMode(GameMode);
            for (index = 0; index < 8; index++) {
                if (Player[index] != NULL) {
                    g_unk037134e8[index] = Player[index]->player.jump_variant_state == 1 ? 1 : 0;
                    g_unk03713540[index] = Player[index]->dead != 0 ? 4 : Player[index]->player.saved_hitpoints;
                }
            }
            g_unk0066a2ac = 1;
        }
        Door_NextSock = door->next_sock;
        SetDoorCutCam(door);
    }
    ResetBits |= 8;
    if (new_level != -1 && new_level != WORLD->level_idx) {
        if (WORLD->area_index == 0x1c) {
            area = LDataList[new_level].area_index;
            if (area != -1) {
                if (g_unk037063d0 != area) {
                    new_level = -1;
                } else {
                    MakeMapPacket();
                    g_unk03706404 = new_level;
                    new_level = -1;
                    g_unk03706418 = 0.0f;
                    g_unk03706430 = 0.0f;
                    g_unk03706510 = 0.0f;
                    ResetStarFieldColours();
                    grab_screen_image = 1;
                    if (AData[area].flags & 4) {
                        NewMenu(14, -1, -1);
                        CancelHint();
                    } else {
                        NewMenu(13, -1, -1);
                        CancelHint();
                    }
                }
            }
        } else if (LDataList[new_level].area_index == WORLD->area_index) {
            gone_through_door_to_new_level = 1;
        }
    }
    last_door = door;
    g_unk03706228 = GetVehicleAreaRememberSpeed();
}

void CheckDoors(GAMEOBJECT *object) {
    DOOR *door;
    NUVEC previous;
    NUVEC current;
    NUVEC previous_offset;
    NUVEC current_offset;
    NUVEC intersection;
    float centre_height;
    float previous_distance;
    float current_distance;
    float ratio;
    int index;
    if (object->dead != 0 || object->player.character_context == 0x2c || new_level != -1) {
        return;
    }
    door = WORLD->doors;
    if (door == NULL || (WORLD->level_idx == 0x9b && LevFlag[0] > 0)) {
        return;
    }
    centre_height = (object->character_top + object->character_bottom) * object->origin_scale * 0.5f;
    previous.x = object->start_position.x;
    previous.y = object->start_position.y + centre_height;
    previous.z = object->start_position.z;
    current.x = object->position.x;
    current.y = object->position.y + centre_height;
    current.z = object->position.z;
    for (index = 0; index < WORLD->door_count; index++, door++) {
        if (door->flags & 4) {
            continue;
        }
        if (WORLD->area_index == 0x1c) {
            if (door->episode_index == -1 && door->area_index != 0x1b) {
                if (door->area_index != 0x1c) {
                    continue;
                }
            } else if (!Game.area_save[door->area_index].unlocked) {
                continue;
            }
        }
        if (door->chain != -1 && ObstacleChain_GetPhase(WORLD, door->chain) != door->chain_phase) {
            continue;
        }
        if (WORLD->level_idx == 0x80 && door->level_index == 0x7f) {
            continue;
        }
        if (MissionMode != 0 && door->level_index != WORLD->level_idx) {
            continue;
        }
        NuVecSub(&previous_offset, &previous, &door->center);
        NuVecSub(&current_offset, &current, &door->center);
        previous_distance = NuVecDot(&door->normal, &previous_offset);
        current_distance = NuVecDot(&door->normal, &current_offset);
        if ((previous_distance < 0.0f && current_distance >= 0.0f) ||
            (!(door->flags & 1) && previous_distance >= 0.0f && current_distance < 0.0f)) {
            previous_distance = NuFabs(previous_distance);
            current_distance = NuFabs(current_distance);
            ratio = previous_distance / (current_distance + previous_distance);
            intersection.x = previous.x + (current.x - previous.x) * ratio;
            intersection.y = previous.y + (current.y - previous.y) * ratio;
            intersection.z = previous.z + (current.z - previous.z) * ratio;
            float radius = door->radius;
            float distance = NuVecDistSqr(&intersection, &door->center, NULL);
            if (distance < radius * radius) {
                if (object->player_controlled) {
                    GoThroughDoor(door, 1);
                    return;
                }
                ratio = NuFabs(door->normal.y);
                if (ratio < NuTrigTable[0xaaa]) {
                    object->position = object->start_position;
                    object->movement_direction_x -= door->normal.x * g_unk0064c7bc;
                    object->movement_direction_z -= door->normal.z * g_unk0064c7bc;
                }
                return;
            }
        }
    }
}

/* The door that leads to the level or else to the area: the nearest one to the position, without it the first one. */
DOOR *FUN_004767a0(WORLDINFO *world, int area, int level, NUVEC *position) {
    DOOR *door = world->doors;
    DOOR *nearest;
    float nearest_distance;
    float distance;
    int index;
    if (door == NULL) {
        return NULL;
    }
    nearest_distance = 1000000.0f;
    nearest = NULL;
    for (index = 0; index < world->door_count; ++index, ++door) {
        if ((door->flags & 4) == 0 && door->level_index != -1) {
            if (level != -1 && door->level_index == level) {
                if (position == NULL) {
                    return door;
                }
            } else if (area != -1 && LDataList[door->level_index].area_index == area) {
                if (position == NULL) {
                    return door;
                }
            } else {
                continue;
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
    for (episode = 0; g_unk0066a32c != 0 && episode < 3; episode++) {
        for (index = 0; g_unk0066a32c != 0 && index < EDataList[episode].area_count; index++) {
            if (!Game.area_save[EDataList[episode].areas[index]].complete) {
                g_unk0066a32c = 0;
                return;
            }
        }
    }
}

int CountOpenEpisodeAreas(int episode, int area) {
    int open = 0;
    int index;
    int id;
    g_unk03707440 = 0;
    g_unk0370df80 = 0;
    g_unk03706694 = 0;
    g_unk037075c4 = 0;
    g_unk03707790 = 0;
    g_unk037076a4 = 0;
    g_unk03707780 = 0;
    g_unk03707984 = 0;
    g_unk03707454 = 0;
    g_unk03707a5c = 0;
    g_unk037079c0 = 0;
    EpRedBrickCount = 0;
    g_unk0370744c = 0;
    g_unk03707444 = 0;
    if (episode == -1) {
        return 0;
    }
    for (index = 0; index < EDataList[episode].area_count; index++) {
        id = EDataList[episode].areas[index];
        if (area == -1 || id == area) {
            g_unk03707440++;
            g_unk03706694 += 10;
            g_unk03707790 += 2;
            g_unk03707780++;
            g_unk03707454++;
            g_unk037079c0++;
            g_unk0370744c += 4;
            if (Game.area_save[id].unlocked) {
                open++;
            }
            if (Game.area_save[id].complete) {
                g_unk0370df80++;
                g_unk03707444++;
            }
            g_unk037075c4 += Game.area_save[id].minikit_count;
            if (Game.area_save[id].minikit_complete) {
                g_unk03707444++;
            }
            if (Game.area_save[id].buildup_done[0]) {
                g_unk037076a4++;
                g_unk03707444++;
                g_unk03707984++;
            }
            if (Game.area_save[id].buildup_done[1]) {
                g_unk037076a4++;
                g_unk03707444++;
                g_unk03707a5c++;
            }
            if (Game.area_save[id].red_brick_collected) {
                EpRedBrickCount++;
            }
        }
    }
    id = EDataList[episode].unknown_13;
    if (id != -1 && (area == -1 || id == area)) {
        g_unk0370744c++;
        if (Game.area_save[id].challenge_time < AData[id].challenge_trial_time) {
            g_unk03707444++;
        }
    }
    id = EDataList[episode].unknown_14;
    if (id != -1 && (area == -1 || id == area)) {
        g_unk0370744c++;
        if (Game.area_save[id].challenge_time < AData[id].challenge_trial_time) {
            g_unk03707444++;
        }
    }
    return open;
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

extern "C" {
    extern VARIPTR g_unk0066a3dc; /* the buffer of what stays loaded */
    extern VARIPTR g_unk0066a3e0; /* and its end */
    extern VARIPTR characterbuffer_ptr;
    extern VARIPTR characterbuffer_end;
    extern VARIPTR g_unk0066a3fc;
    extern NUGSCN *g_unk0066a3c0;
    extern NUGSCN *g_unk0066a3c4;
    extern char *g_unk0064e2e4;
    extern NUVEC g_unk038985b0;
    extern struct numtl_s *g_unk03710f14;
    void InitRopeMtl(char *name, VARIPTR *buffer, VARIPTR *buffer_end);
    void NuLgtSetArcMat(NUMTL *material, float u0, float v0, float u1, float v1);
    void NuWaterInit(void);
    void NuRndrShadowInit(char *noise);
    int MtlReadEventHandler(NUMTL *mtl);
    void *NuMtlReadEventSetHandler(int (*handler)(NUMTL *mtl));
    int GetMusicIndex(char *name, struct nusound_filename_info_s *music, int count);
    void CreateUsefulMaterials(void);
    void InitTexAnimScripts(void);
    void edanimParamReset(void);

    extern COLLECT g_unk00641b98; /* the characters without the vehicles */
    extern COLLECT g_unk00641ba4; /* and the vehicles */
    void ConfigureAllCharacters(int unknown);
    void ConfigureAreaResidents(VARIPTR *buffer, VARIPTR *buffer_end);
    void ConfigureArea(int area, int level);

    extern WORLDINFO *LWORLD;
    extern APICHARACTERMODELLIST g_unk037065a0[]; /* the area's characters in the story */
    extern APICHARACTERMODELLIST g_unk0370dfa0[]; /* and in a mission */
    extern int g_unk03706580;                     /* how many of them the players start with */
    extern i16 g_unk03707960[4];                  /* who they are */
    extern CHARSCENE g_unk00661ba8[3];
    extern int next_level;
    extern int g_unk03707748;              /* set to stop a level that loads */
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern int AreaDataLoaded;
    extern int loadareadata_loadlevel;
    extern int g_unk0066a340;
    void GameLoadCharacterModels(APICHARACTERMODELLIST *list, int area, int unknown);
    void LoadCharacterScene_Area(int id, CHARSCENE *scene);

    extern int BlowUpMiniKitArea;
    extern int g_unk0066b3e8;
    extern int g_unk0066b3ec;
    extern int g_unk0066a394;
    extern int g_unk0064c8e0; /* levels load in the background */
    extern int new_level_from_menu;
    extern float LoadTime;
    extern float LoadWait;
    extern float g_unk036f60b4;
    extern int g_unk0066a33c;
    extern float AreaCrawlSoundWaitTime;
    extern float AreaCrawlMaximumTime;
    extern int AreaCrawlMusicEnabled;
    extern float g_unk0064c818;
    extern float g_unk0064c81c;
    extern int pc_app_active;
    extern int g_unk00669c6c;
    extern float g_unk03710eac;
    extern float RenderBackdropTopR;
    extern float RenderBackdropTopG;
    extern float RenderBackdropTopB;
    extern float RenderBackdropBottomR;
    extern float RenderBackdropBottomG;
    extern float RenderBackdropBottomB;
    extern int g_unk0370640c;
    extern int g_unk0066b3c0;
    int PCProcessMessages(void);
    void PCCheckDevice(void);
    void ReadPads(void);
    int NuSoundLoadingSfx(void);
    void UpdateStarField(float elapsed);
    __declspec(dllimport) void __stdcall Sleep(u32 milliseconds);
}

extern char *debris_name[];
extern "C" int g_unk0066b3e0;
extern struct nusound_filename_info_s *g_unk03700444;
extern ICONLIST g_unk03713550[3];

#define BACKDROP_RGBA(r, g, b) ((((0xffff8000 | ((b) & 0xff)) << 8 | ((g) & 0xff)) << 8) | ((r) & 0xff))

void LoadPerm1(void) {
    char path[0x100];
    char noise[0x800];
    int index;
    rtlInitDynamic(&g_unk0066a3dc, g_unk0066a3fc, 0x40);
    if (g_unk0066a3c0 == NULL) {
        g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
        g_unk0066a3c0 = NuGScnRead(&g_unk0066a3dc, g_unk0066a3e0, g_unk0064e2e4);
    }
    g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
    DebrisSetup(&g_unk0066a3dc, g_unk0066a3e0, "stuff\\particle", 0x100, 0x200, 0x100);
    DebrisRegisterCutoffCameraVec(&g_unk038985b0);
    NuLgtSetArcMat(DebMat[5], 0.0f, 0.50390625f, 0.25f, 0.5625f);
    NuWaterInit();
    InitParts(0x40, &g_unk0066a3dc, &g_unk0066a3e0);
    edppDestroyAllPages();
    NuStrCpy(path, "stuff\\general.ptl");
    if (NuFileExists(path)) {
        g_unk00644eb0 = edppLoadPage(path, 0, NULL);
    }
    NuStrCpy(path, "stuff\\char.ptl");
    if (NuFileExists(path)) {
        g_unk00644eb4 = edppLoadPage(path, 5, NULL);
    }
    perm_debrissys = InitGameDebris(&g_unk0066a3dc, &g_unk0066a3e0, 400, 0x87, debris_name, 0);
    g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
    InitStreaks(&g_unk0066a3dc, g_unk0066a3e0, "stuff\\streak.pnt");
    g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
    InitRopeMtl("rope", &g_unk0066a3dc, &g_unk0066a3e0);
    InitRipples(&RippleSet, &g_unk0066a3dc, &g_unk0066a3e0, 0x40);
    g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 0xff) & ~0xff;
    g_unk03710f14 = NuMtlCreate(1);
    g_unk03710f14->diffuse.r = 1.0f;
    g_unk03710f14->diffuse.g = 1.0f;
    g_unk03710f14->diffuse.b = 1.0f;
    g_unk03710f14->attrib.cull = 2;
    g_unk03710f14->attrib.zmode = 1;
    g_unk03710f14->alpha = 0.999f;
    g_unk03710f14->attrib.alpha = 1;
    g_unk03710f14->attrib.atst = 1;
    g_unk03710f14->sort_pri = 0xff;
    g_unk03710f14->attrib.lighting = 2;
    g_unk03710f14->tid = NuTexRead("stuff\\gradient", &g_unk0066a3dc, g_unk0066a3e0);
    NuMtlUpdate(g_unk03710f14);
    for (index = 0; index < 0x800; index++) {
        noise[index] = qrand() >> 8;
    }
    NuRndrShadowInit(noise);
    CreateUsefulMaterials();
    edanimParamReset();
    NuTexAnimProgSysInit();
    NuMtlReadEventSetHandler(MtlReadEventHandler);
    InitTexAnimScripts();
    g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
    g_unk0066a3c4 = NuGScnRead(&g_unk0066a3dc, g_unk0066a3e0, "stuff\\things.gsc");
    if (g_unk0066a3c4 != NULL) {
        edbitsRegisterThingsScene(g_unk0066a3c4);
        if (g_unk0066a3c4->display_list != NULL) {
            g_unk0066a3c4->display_list->scene_supports_instancing = 1;
        }
    }
    InitStarField();
    NuMtlSetCurrentRenderPlane(0xf);
    NuStrCpy(path, "stuff\\general.par");
    if (NuFileExists(path)) {
        g_unk00644eb8 = edpartLoadPage(path, 0, g_unk0066a3c4);
    }
    NuMtlSetCurrentRenderPlane(0);
    AIScriptLoadAll("scripts", &g_unk0066a3dc, &g_unk0066a3e0, NULL);
}

void LoadPerm2(void) {
    int index;
    ConfigureAllCharacters(1);
    g_unk00641b98.items = (COLLECT_ITEM *)((g_unk0066a3dc.intaddr + 3) & ~3);
    g_unk00641b98.extra_count = 0;
    g_unk00641b98.grid_count = 0;
    for (index = 0; index < MasterCollection.extra_count; index++) {
        if (MasterCollection.items[index].price > 0 && g_unk037135c0[MasterCollection.items[index].id].shop_cost != 0) {
            MasterCollection.items[index].price = g_unk037135c0[MasterCollection.items[index].id].shop_cost;
        }
        if (!(CDataList[MasterCollection.items[index].id].model_flags & CHARACTER_MODEL_VEHICLE)) {
            g_unk00641b98.items[g_unk00641b98.extra_count] = MasterCollection.items[index];
            if (g_unk00641b98.items[g_unk00641b98.extra_count].kind != 4) {
                g_unk00641b98.grid_count++;
            }
            g_unk00641b98.extra_count++;
        }
    }
    g_unk00641b98.items[g_unk00641b98.extra_count].id = -1;
    g_unk0066a3dc.voidptr = &g_unk00641b98.items[g_unk00641b98.extra_count + 1];
    g_unk00641ba4.items = (COLLECT_ITEM *)((g_unk0066a3dc.intaddr + 3) & ~3);
    g_unk00641ba4.extra_count = 0;
    for (index = 0; index < MasterCollection.extra_count; index++) {
        if (CDataList[MasterCollection.items[index].id].model_flags & CHARACTER_MODEL_VEHICLE) {
            g_unk00641ba4.items[g_unk00641ba4.extra_count] = MasterCollection.items[index];
            g_unk00641ba4.extra_count++;
        }
    }
    g_unk00641ba4.items[g_unk00641ba4.extra_count].id = -1;
    g_unk0066a3dc.voidptr = &g_unk00641ba4.items[g_unk00641ba4.extra_count + 1];
    g_unk00641ba4.grid_count = g_unk00641ba4.extra_count;
    ConfigureAreaResidents(&g_unk0066a3dc, &g_unk0066a3e0);
    for (index = 0; index < AREA_COUNT; index++) {
        if (index != 0x1b && (AData[index].flags & 4)) {
            if (AData[index].flags & 1) {
                if (Game.area_save[index].challenge_time == 300.0f) {
                    Game.area_save[index].challenge_time = AData[index].challenge_trial_time;
                }
            } else if (Game.area_save[index].challenge_time == 300.0f) {
                Game.area_save[index].challenge_time = AData[index].challenge_trial_time;
            }
        }
    }
    BOUNTYHUNTERIDCOUNT = 0;
    for (index = 0; index < CHARCOUNT; index++) {
        if (CDataList[index].model_flags & CHARACTER_MODEL_BOUNTY_HUNTER) {
            int item = g_unk037135c0[index].collect_index;
            if (item != -1 && MasterCollection.items[item].kind != 4) {
                BountyHunterIDList[BOUNTYHUNTERIDCOUNT] = index;
                BOUNTYHUNTERIDCOUNT++;
            }
        }
    }
    for (index = 0; index < LEVELCOUNT; index++) {
        if (index == 0xb3 || (LDataList[index].flags & LEVEL_STATUS)) {
            LDataList[index].music_index = GetMusicIndex("statusscreen", g_unk03700444, -1);
        }
    }
}

/* An area whose levels all fit in one buffer gets the bigger one of the two. */
void ReArrangeLevelBuffers(void) {
    VARIPTR end;
    if (Area != -1 && Area != g_unk03707784 && (AData[Area].flags & 8)) {
        WORLD = LWORLD = &WorldInfo[0];
        if (WorldInfo[0].buffer_end.intaddr < WorldInfo[1].buffer_end.intaddr) {
            end = WorldInfo[1].buffer_end;
            WorldInfo[1].buffer_end = WorldInfo[0].buffer_end;
            WorldInfo[0].buffer_end = end;
        }
    } else if (Area == -1 || !(AData[Area].flags & 8)) {
        if (WorldInfo[0].buffer_end.intaddr > WorldInfo[1].buffer_end.intaddr) {
            end = WorldInfo[1].buffer_end;
            WorldInfo[1].buffer_end = WorldInfo[0].buffer_end;
            WorldInfo[0].buffer_end = end;
        }
    }
}

/* The characters to load for an area, and those that the story has there. */
static void FUN_004776e0(int area, APICHARACTERMODELLIST **list, APICHARACTERMODELLIST **story) {
    if (area == 0x1c) {
        *list = (APICHARACTERMODELLIST *)g_unk03713550;
        *story = (APICHARACTERMODELLIST *)g_unk03713550;
        return;
    }
    // Filler: the test of story, the two equal branches and the tests of FreePlay in them have no effect and make the
    // function exact; nothing shows what the original had here
    if ((story != NULL || FreePlay != 0) && FreePlay != 0) {
        if (list == story) {
            if (FreePlay == 0) {
                list = NULL;
                story = NULL;
            }
            *list = FreePlayCharacters;
            if (MissionMode == 0) {
                *story = g_unk037065a0;
            } else {
                *list = g_unk0370dfa0;
            }
        } else {
            if (FreePlay == 0) {
                list = NULL;
                story = NULL;
            }
            *list = FreePlayCharacters;
            if (MissionMode == 0) {
                *story = g_unk037065a0;
            } else {
                *list = g_unk0370dfa0;
            }
        }
    } else {
        if (MissionMode != 0) {
            *list = g_unk0370dfa0;
        } else {
            *list = g_unk037065a0;
        }
        if (MissionMode != 0) {
            *list = g_unk0370dfa0;
        } else {
            *story = g_unk037065a0;
        }
    }
}

void LoadAreaData(BGPROCINFO *info) {
    int area = Area;
    int level = Level;
    APICHARACTERMODELLIST *list;
    APICHARACTERMODELLIST *story;
    if (area != -1 && (AData[area].flags & 5) && area != g_unk03707784) {
        characterbuffer_ptr.intaddr = (characterbuffer_ptr.intaddr + 3) & ~3;
        vehicle_scene = NuGScnRead(&characterbuffer_ptr, characterbuffer_end, "stuff\\vehicle_things.gsc");
        if (vehicle_scene->display_list != NULL) {
            vehicle_scene->display_list->scene_supports_instancing = 1;
        }
    }
    if (area == 0x1c && g_unk03707784 != area) {
        characterbuffer_ptr.intaddr = (characterbuffer_ptr.intaddr + 0x3f) & ~0x3f;
        g_unk0066a3d0 = NuGScnRead(&characterbuffer_ptr, characterbuffer_end, "stuff\\icons\\starwars_icons_all.gsc");
    }
    if (makefreeplaymodellist != 0) {
        if (AData[area].flags & 1) {
            MakeFreePlayModelList(g_unk03707960[0], g_unk03707960[2], area, level, 0);
        } else if (g_unk03706580 >= 2 && BonusArea == 0) {
            MakeFreePlayModelList(g_unk03707960[0], g_unk03707960[2], area, level, 0);
        } else {
            MakeFreePlayModelList(0x12, 0xca, area, level, 0);
        }
        list = FreePlayCharacters;
        story = g_unk037065a0;
        makefreeplaymodellist = 0;
    } else if (area != -1) {
        if (area != g_unk03707784) {
            FUN_004776e0(area, &list, &story);
        } else {
            list = NULL;
            story = NULL;
        }
    } else {
        FUN_004776e0(area, &list, &story);
    }
    if (list != NULL) {
        g_unk0066a334 = list;
        if (area != 0x1c) {
            LoadIconScenes((ICONLIST *)list, 1);
        }
        GameLoadCharacterModels(list, 0, area);
        LoadCharacterScene_Area(0x21, &g_unk00661ba8[0]);
        LoadCharacterScene_Area(6, &g_unk00661ba8[1]);
        LoadCharacterScene_Area(0xc1, &g_unk00661ba8[2]);
        Customise_LoadAccessories(list);
    }
    if (MissionMode != 0 && CurrentMission != NULL) {
        if (list != NULL) {
            CurrentStoryCList = list;
        }
    } else if (story != NULL) {
        CurrentStoryCList = story;
    }
    if (loadareadata_loadlevel != 0) {
        next_level = Level;
        g_unk03707748 = 0;
        WorldInfo_StreamLevel(NULL);
    }
    AreaDataLoaded = 1;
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

/* Which level comes after a level, on the two sides of its line. */
typedef struct LEVELSTREAMING {
    i16 level; /* -1 at the end */
    i16 next;
    i16 next_other;
    i16 unknown_06;
} LEVELSTREAMING;

extern "C" {
    extern LEVELSTREAMING g_unk03706520[];
    extern int g_unk03707990; /* how many of them there are */
    extern int g_unk0370e068;
    extern float g_unk037078e0; /* how long the level loads already */
    extern float g_unk03707994;
    extern unsigned char *RoomVisible;
    extern int edpp_page_on[8];
    void *GameBufferAlloc(VARIPTR *buffer, VARIPTR *end, int size);
    void DumpCharacterScenes_Level(WORLDINFO *world);
    void edanimStopPage(int page);
    void edanimClearPage(int page);
    int edanimLoadPage(char *path, NUGSCN *scene);
    void *TerrainInitEx(int level_num, void *buf, void *buf_end, int options, char *path, void *gscn, int scene_id, int max_group_indices,
                        int max_groups, int max_platforms);
    int bgGetProcActive(void);
}

void LoadAreaCharacters(void) {
    int skip;
    int prompt;
    float prompt_time;
    float music_volume;
    float alpha;
    ICONLIST list[3];
    if (Area == -1 || Area != g_unk03707784) {
        ConfigureArea(Area, Level);
    }
    VehicleArea = Area != -1 && (AData[Area].flags & 1);
    BonusArea = Area != -1 && (AData[Area].flags & 4);
    BlowUpMiniKitArea = (VehicleArea != 0 && BonusArea == 0) || Area == 0x14;
    SetAreaPickupInfo(Area);
    AreaDataLoaded = 0;
    g_unk0066b3e8 = 0;
    g_unk0066b3ec = 0;
    loadareadata_loadlevel = 0;
    g_unk0066a340 = 0;
    if ((g_unk0066a394 == 0 && g_unk0064c8e0 != 0 && Area != -1 && Area != g_unk03707784 && !(AData[Area].flags & 2) &&
         new_level_from_menu == 0 && (g_unk03707784 == 0x1c || (GAMEDEMO != 0 && (LastLData == 0xb1 || LastLData == 0xb3)))) ||
        (!(AData[Area].flags & 2) && !(BonusArea != 0 && (LDataList[LastLData].flags & LEVEL_STATUS) && Area == g_unk03707784) &&
         !(MissionMode != 0 && (LDataList[LastLData].flags & LEVEL_STATUS) && Area == g_unk03707784) && LastLData != -1 &&
         (LDataList[LastLData].flags & LEVEL_STATUS) && Area != -1 && Area != 0x1c)) {
        pNuCam->mtx = numtx_identity;
        NuCameraSet(pNuCam);
        LoadTime = 0.0f;
        LoadWait = 1.0f;
        FRAMETIME = g_unk036f60b4;
        InitLoadText(1);
        CutBorderScale = 1.0f;
        prompt_time = 0.0f;
        skip = 0;
        music_volume = GameSetMusicVolume(&Game.options_save);
        if (g_unk0066a33c == 0) {
            ResetStarFieldColours();
        }
        loadareadata_loadlevel = 1;
        ReArrangeLevelBuffers();
        if (AreaCrawlMusicEnabled != 0 && Game.options_save.music_enabled != 0 && NOSOUND == 0 && NOMUSIC == 0) {
            PlayMusic(LDataList[0xb1].music_index, 1);
            NuSoundUpdate();
        }
        bgPostRequest(LoadAreaData, NULL, NULL, 0);
        while (AreaDataLoaded == 0 || LoadWait > 0.0f) {
            while (pc_app_active == 0) {
                Sleep(1);
                if (PCProcessMessages() == 0) {
                    break;
                }
            }
            PCProcessMessages();
            PCCheckDevice();
            NuFrameBegin();
            NuCameraSet(&global_camera);
            g_unk00669c6c = 1;
            ReadPads();
            prompt = 0;
            if (AreaDataLoaded != 0 && LoadWait == 1.0f && LoadTime < AreaCrawlMaximumTime && skip == 0 &&
                (NuSoundLoadingSfx() == 0 || !(LoadTime < AreaCrawlSoundWaitTime))) {
                if ((GamePad[0].buttons_pressed & PADBIT_START) || (GamePad[1].buttons_pressed & PADBIT_START)) {
                    skip = 1;
                    prompt_time += FRAMETIME;
                } else {
                    prompt = 1;
                    prompt_time += FRAMETIME;
                }
            }
            g_unk03710eac += FRAMETIME;
            LoadTime += FRAMETIME;
            if (AreaDataLoaded != 0 && LoadWait > 0.0f && (LoadTime >= AreaCrawlMaximumTime || skip != 0)) {
                LoadWait -= FRAMETIME;
                if (LoadWait < 0.0f) {
                    LoadWait = 0.0f;
                }
            }
            SetMusicVolume(LoadWait * music_volume);
            UpdateStarField((AreaDataLoaded != 0 ? LoadWait : 1.0f) * FRAMETIME);
            UpdateStarFieldColours(1);
            if (NOSOUND == 0) {
                NuSoundUpdate();
            }
            if (NuRndrBeginScene(1)) {
                int red[2];
                int green[2];
                int blue[2];
                red[0] = (int)RenderBackdropTopR;
                green[0] = (int)RenderBackdropTopG;
                blue[0] = (int)RenderBackdropTopB;
                red[1] = (int)RenderBackdropBottomR;
                green[1] = (int)RenderBackdropBottomG;
                blue[1] = (int)RenderBackdropBottomB;
                NuRndrGradClear(0xf00, BACKDROP_RGBA(red[0], green[0], blue[0]), BACKDROP_RGBA(red[1], green[1], blue[1]), 1.0f);
                DrawStarField(g_unk0066a33c != 0 || LoadTime >= 0.5f ? 1.0f : LoadTime * 2.0f);
                if (AreaDataLoaded != 0) {
                    alpha = LoadWait < 0.1f ? 0.0f : (LoadWait - 0.1f) * (1.0f / 0.9f);
                } else {
                    alpha = 1.0f;
                }
                if (alpha > 0.0f) {
                    DrawLoadText(Area, FRAMETIME, 0, alpha);
                }
                if (prompt != 0) {
                    int text_alpha = (int)(32.0f - NU_COS_LUT_F(NuFmod(prompt_time, 1.0f) * 65536.0f) * 32.0f);
                    SetQFont2D();
                    Text3DEx((unsigned char *)TTab[0x4b9], 0.0f, g_unk0064c818, 1.0f, g_unk0064c81c, g_unk0064c81c, g_unk0064c81c, 0, 0xff,
                             0xff, 0xff, text_alpha);
                }
                NuRndrEndScene();
            }
            if (AreaDataLoaded != 0 && LoadWait < 0.1f) {
                GrabPauseScreen();
            }
            FRAMETIME = NuFrameEnd();
        }
        SetQFont2D();
        MainRenderTime = 1.0f;
        g_unk0066b3e0 = 1;
        FinishLoop(2);
        g_unk0066b3c0 = 1;
        CutBorderScale = 0.0f;
        g_unk0066a33c = 0;
        g_unk0370640c = 1;
        MusicClearAll();
        SoundKillAll();
        SetMusicVolume(music_volume);
        if (loadareadata_loadlevel != 0) {
            g_unk0066a340 = 1;
            loadareadata_loadlevel = 0;
        }
    } else {
        if (CutScenePlayer != NULL && LastLData == LEVEL_MAP) {
            pNuCam->mtx = numtx_identity;
            NuCameraSet(pNuCam);
            FadeLoop("vader", 0, 0.3f);
            g_unk0066b3ec = 1;
        }
        LoadAreaData(NULL);
        MainRenderTime = 1.0f;
        if (Level == LEVEL_MAP) {
            list[0].character = PlayerID[0];
            list[0].load = 1;
            list[1].character = PlayerID[1];
            list[1].load = 1;
            list[2].character = -1;
            LoadIconScenes(list, 0);
            if ((LDataList[LastLData].flags & LEVEL_STATUS) || LastLData == 0xb2 || LastLData == 0xb1 || new_level_from_menu != 0) {
                pNuCam->mtx = numtx_identity;
                NuCameraSet(pNuCam);
                FadeLoop("icons", 0, 0.3f);
                g_unk0066b3e8 = 1;
            }
        }
    }
}

static void LoadTerrainFile(WORLDINFO *world) {
    LEVELDATA *level = world->current_level;
    world->terrain = NULL;
    if (level->flags & LEVEL_TERRAIN) {
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        world->terrain =
            TerrainInitEx(world->level_idx, &world->giz_buffer, world->buffer_end.voidptr, 0, world->config_file, world->current_gscn, 0,
                          (u16)level->max_ter_groups, (u16)level->max_ter_groups, (u16)level->max_ter_platforms);
    }
}

static void LoadObjectAnimFile(WORLDINFO *world) {
    char path[0x100];
    if (world->page_anim == -1) {
        sprintf(path, "%s.anm", world->config_file);
        if (NuFileExists(path)) {
            world->page_anim = edanimLoadPage(path, world->current_gscn);
        }
    }
}

SCENESTATE *StoreSceneState(NUGSCN *scene, VARIPTR *buffer, VARIPTR *buffer_end) {
    SCENESTATE *state = NULL;
    NUHSPECIAL special;
    NUINSTANIM *animation;
    int count;
    int index;
    if (scene != NULL) {
        count = NuSpecialGetNumSpecials(scene);
        if (count != 0) {
            state = (SCENESTATE *)GameBufferAlloc(buffer, buffer_end, sizeof(SCENESTATE));
            if (state != NULL) {
                state->objects = (SCENESTATEOBJ *)GameBufferAlloc(buffer, buffer_end, count * sizeof(SCENESTATEOBJ));
                if (state->objects != NULL) {
                    memset(state->objects, 0, count * sizeof(SCENESTATEOBJ));
                    for (index = 0; index < count; index++) {
                        if (index != 0) {
                            NuSpecialGetNext(&special);
                        } else {
                            NuSpecialGetFirst(scene, &special, 1);
                        }
                        state->objects[index].visible = NuSpecialGetVisibilityFn(&special);
                        if (scene->instanimdata != NULL) {
                            animation = NuSpecialGetInstAnim(&special);
                            if (animation != NULL && scene->instanimdata[animation->anim_ix] != NULL) {
                                state->objects[index].playing = animation->playing;
                                state->objects[index].backwards = animation->backwards;
                                state->objects[index].waiting = animation->waiting;
                                state->objects[index].repeating = animation->repeating;
                                state->objects[index].oscillate = animation->oscillate;
                                animation->fparam1 = animation->tfactor;
                            }
                        }
                    }
                }
            }
        }
    }
    return state;
}

void RestoreSceneState(NUGSCN *scene, SCENESTATE *state) {
    NUHSPECIAL special;
    NUINSTANIM *animation;
    NUANIMDATA *data;
    NUMTX *matrix;
    int count;
    int index;
    if (scene == NULL || state == NULL || state->objects == NULL) {
        return;
    }
    count = NuSpecialGetNumSpecials(scene);
    if (count == 0) {
        return;
    }
    for (index = 0; index < count; index++) {
        if (index != 0) {
            NuSpecialGetNext(&special);
        } else {
            NuSpecialGetFirst(scene, &special, 1);
        }
        NuSpecialSetVisibility(&special, state->objects[index].visible);
        matrix = NuSpecialGetMtx(&special);
        NuSpecialSetDrawMtx(&special, matrix);
        if (scene->instanimdata != NULL) {
            animation = NuSpecialGetInstAnim(&special);
            if (animation != NULL) {
                data = scene->instanimdata[animation->anim_ix];
                if (data != NULL) {
                    animation->playing = state->objects[index].playing;
                    animation->backwards = state->objects[index].backwards;
                    animation->waiting = state->objects[index].waiting;
                    animation->repeating = state->objects[index].repeating;
                    animation->oscillate = state->objects[index].oscillate;
                    animation->tfactor = animation->fparam1;
                    animation->ltime = 1.0f;
                    animation->prev_eval_time = 1.0f;
                    NuAnimData2CalcMatrix(data, 0, 1.0f, &animation->mtx);
                    scene->prev_eval_mtx[animation - scene->instanimblock] = animation->mtx;
                    animation->mtx._30 += matrix->_30;
                    animation->mtx._31 += matrix->_31;
                    animation->mtx._32 += matrix->_32;
                }
            }
        }
    }
}

SCENESTATEOBJ *FindSceneStateObj(NUGSCN *scene, SCENESTATE *state, NUHSPECIAL *target) {
    int count;
    int index;
    NUHSPECIAL special;
    if (scene != NULL && state != NULL && state->objects != NULL) {
        count = NuSpecialGetNumSpecials(scene);
        if (count != 0) {
            for (index = 0; index < count; index++) {
                if (index != 0) {
                    NuSpecialGetNext(&special);
                } else {
                    NuSpecialGetFirst(scene, &special, 1);
                }
                if (NuSpecialCompare(&special, target)) {
                    return &state->objects[index];
                }
            }
        }
    }
    return NULL;
}

void DestroyRippleMtls(WORLDINFO *world) {
    int index;
    for (index = 0; index < world->ripple_effect_count; index++) {
        if (world->ripple_effects[index].material != NULL) {
            NuMtlDestroy(world->ripple_effects[index].material);
        }
    }
}

static void StoreRoomVisibility(NUGSCN *scene) {
    unsigned char *visible;
    NUROOM *room;
    int count;
    RoomVisibility[0] = 1;
    memset(RoomVisible, 0, 0x100);
    if (scene != NULL && scene->portalinfo.nrooms > 0) {
        room = scene->portalinfo.rooms;
        visible = RoomVisible;
        for (count = scene->portalinfo.nrooms; count != 0; count--) {
            // Exact, but this spelling is a guess: the original reads is_visible from the byte at 0x10, the bit field
            // loads the whole word.
            *visible = (*((unsigned char *)(room++) + 0x10) >> 2) & 1;
            visible++;
        }
    }
}

void DrawWorldScenes(void) {
    if (WORLD->current_gscn != NULL) {
        if (g_unk03713078 == 0 && WORLD->current_gscn->display_list == NULL) {
            NuPortalInit();
            NuPortalVisibility(WORLD->current_gscn);
            StoreRoomVisibility(WORLD->current_gscn);
        }
        NuGScnRndr3(WORLD->current_gscn);
        if (WORLD->current_gscn->display_list != NULL) {
            StoreRoomVisibility(WORLD->current_gscn);
        }
    }
}

void DumpWorldInfo(WORLDINFO *world) {
    int index;
    for (index = 0; index < world->cutscene_count; index++) {
        ClearLinkedCutSceneMusic(world->cutscenes[index].instance);
    }
    DumpMiniKits(world);
    DumpCharacterScenes_Level(world);
    DestroyCutScenes(world);
    if (world->icons_scene != NULL) {
        NuGScnRemove(world->icons_scene);
    }
    world->icons_scene = NULL;
    if (world->current_gscn != NULL) {
        NuGScnRemove(world->current_gscn);
    }
    world->current_gscn = NULL;
    if (world->page_pp != -1) {
        edppStopPage(world->page_pp);
        edppClearPage(world->page_pp);
    }
    if (world->page_part != -1) {
        edpartStopPage(world->page_part);
        edpartClearPage(world->page_part);
    }
    if (world->page_anim != -1) {
        edanimStopPage(world->page_anim);
        edanimClearPage(world->page_anim);
    }
    if (g_unk0064c8e0 == 0) {
        for (index = 2; index < 8; index++) {
            if (edpp_page_on[index] != 0) {
                edppStopPage(index);
                edppClearPage(index);
            }
        }
        for (index = 1; index < 8; index++) {
            if (part_page_on[index] != 0) {
                edpartStopPage(index);
                edpartClearPage(index);
            }
        }
    }
    DestroyRippleMtls(world);
}

/* The level that the other buffer has. */
int OtherWorldInfoLevel(WORLDINFO *world) {
    WORLDINFO *other = world == &WorldInfo[0] ? &WorldInfo[1] : &WorldInfo[0];
    if (other->loaded != 0) {
        return other->level_idx;
    }
    return -1;
}

/* Starts to load the level that the players will need next. */
void UpdateLevelLoad(void) {
    int index;
    int next;
    int next_other;
    if (WORLD->level_idx == LEVEL_MAP || g_unk0066a394 != 0 || g_unk0064c8e0 == 0 || WORLD->area == NULL || (WORLD->area->flags & 8) ||
        new_level != -1 || MissionMode != 0) {
        return;
    }
    if (g_unk0370e068 == 0) {
        if (g_unk0064bb68 != -1) {
            g_unk0064bb64 = g_unk0064bb68;
        } else {
            LEVELSTREAMING *door = g_unk03706520;
            index = 0;
            g_unk0064bb64 = -1;
            while (g_unk0064bb64 == -1) {
                if (door->level != -1 && index < g_unk03707990) {
                    if (door->level != WORLD->level_idx) {
                        door++;
                        index++;
                    } else if (door->next == door->next_other) {
                        g_unk0064bb64 = door->next;
                    } else {
                        next = door->next;
                        next_other = door->next_other;
                        if (FreePlay != 0) {
                            if (LDataList[next].flags & 0x20) {
                                next = WORLD->area->unknown_3a;
                            }
                            if (LDataList[next_other].flags & 0x20) {
                                next_other = WORLD->area->unknown_3a;
                            }
                        }
                        if (FindDoorTo(NULL, next, next_other) == 0) {
                            door++;
                            index++;
                        }
                    }
                } else {
                    break;
                }
            }
        }
    } else {
        g_unk0064bb64 = -1;
    }
    switch (WORLD->level_idx) {
        case 0xf:
            if (LevGizObst[0] != NULL && LevGizObst[0]->anim_set != NULL && LevGizObst[0]->anim_state != 0) {
                g_unk0064bb64 = FreePlay != 0 ? 0x11 : 0x10;
            }
            break;
        case 0x35:
            if (FreePlay == 0 && g_unk0064bb64 == 0x36) {
                g_unk0064bb64 = 0x37;
            }
            break;
        case 0x56:
            if (FreePlay == 0 && g_unk0064bb64 == 0x57) {
                g_unk0064bb64 = 0x5a;
            }
            break;
        case 0x7f:
            if (FreePlay == 0 && g_unk0064bb64 == 0x80) {
                g_unk0064bb64 = 0x81;
            }
            break;
        case 0x98:
            if (FreePlay == 0 && g_unk0064bb64 == 0x99) {
                g_unk0064bb64 = 0x9f;
            }
            break;
    }
    if (CutScenePlayer != NULL && g_unk0064bb64 != -1 && (LDataList[g_unk0064bb64].flags & LEVEL_STATUS)) {
        return;
    }
    if (waiting_for_level == -1 && bgGetProcActive() == 0 && g_unk0064bb64 != -1 && g_unk0064bb64 != OtherWorldInfoLevel(WORLD) &&
        LDataList[g_unk0064bb64].area_index == WORLD->area_index) {
        waiting_for_level = g_unk0064bb64;
        next_level = g_unk0064bb64;
        g_unk03707748 = 0;
        g_unk037078e0 = 0.0f;
        bgPostRequest(WorldInfo_StreamLevel, NULL, NULL, 0);
    } else if (waiting_for_level != -1 && bgGetProcActive() != 0 && g_unk0064bb64 != -1 && g_unk0064bb64 != waiting_for_level &&
               LDataList[g_unk0064bb64].area_index == WORLD->area_index) {
        g_unk03707748 = 1;
    }
}

/* The rooms where a conveyor belt moves what stands on it. */

void ConveyorCode(struct GameObject_s *object, NUVEC *velocity) {
    float *speed = NULL;
    switch (WORLD->level_idx) {
        case 0xc:
            speed = g_unk00646460;
            break;
        case 0x69:
            if (LevGizObst[0] != NULL && LevGizObst[0]->anim_state == 1) {
                speed = g_unk006465f8;
            }
            break;
        case 0x6b:
            if (LevGizObst[0] != NULL && LevGizObst[0]->anim_state == 1) {
                speed = g_unk00646600;
            }
            break;
    }
    if (speed != NULL) {
        velocity->x += speed[0];
        velocity->z += speed[1];
    }
}

/* Loads the level behind a door when the players are nearer to it than the distance. */
extern "C" void StreamingDoorOverride(int level, float distance, float *result) {
    NUVEC position;
    DOOR *door;
    float distance_sqr;
    if (AveragePlayerPos(&position, NULL) != 0) {
        door = FUN_004767a0(WORLD, -1, level, &position);
        if (door != NULL) {
            distance_sqr = NuVecDistSqr(&position, &door->center, NULL);
            if (distance_sqr < distance * distance) {
                g_unk0064bb68 = level;
                if (result != NULL) {
                    *result = NuFsqrt(distance_sqr);
                }
            }
        }
    }
}

/* A random number from 0 to max. */
#define QRAND_FLOAT(max) ((((float)qrand()) * (1.0f / 65535.0f)) * (max))

void TatooineE_Update(WORLDINFO *world) {
    NUVEC position;
    NUVEC velocity;
    int index;
    int count;
    for (index = 0; index < 11; index++) {
        if (g_unk03707994 < g_unk00646468[index].frame && g_unk00669d84[0]->ltime >= g_unk00646468[index].frame) {
            g_unk03707994 = g_unk00646468[index].frame;
            position = *NuSpecialGetDrawPos(&LevForceObj[0]->special);
            position.y += 0.25f;
            count = index == 10 ? 10 : 1;
            do {
                velocity.x = QRAND_FLOAT(2.0f) - 1.0f;
                velocity.y = QRAND_FLOAT(2.0f) + 3.0f;
                velocity.z = QRAND_FLOAT(2.0f) - 1.0f;
                AddPickups(g_unk00646468[index].coins, 0, 0, &position, &velocity, 10.0f, -1, 0.5f, 2000000.0f, 0, 0, 1);
            } while (--count != 0);
        }
    }
    switch (LevFlag[0]) {
        case 0:
            if (LevGizObst[0] != NULL && LevGizObst[0]->anim_set != NULL && LevGizObst[0]->anim_state != 0) {
                LevFlag[0] = 1;
                LevTime[0] = 0.0f;
            }
            break;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= 3.0f) {
                // Filler: the unused read makes the function exact; nothing shows what the original had here
                if (!(LevTime[0] >= 10.0f) && waiting_for_level == -1) {
                    volatile int loaded = (world == &WorldInfo[0] ? &WorldInfo[1] : &WorldInfo[0])->loaded; // volatile: filler, see above
                }
                LevFlag[0] = 2;
                if (FreePlay != 0) {
                    CompleteLevel(world);
                } else {
                    GoToNewLevel(0x10);
                }
            }
            break;
    }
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

#include "legogame/aitrigger.h"
#include "legogame/gizbombgen.h"
#include "legoapi/faders.h"
#include "legoapi/lighting.h"
#include "legoapi/specialsfx.h"
#include "legogame/cable.h"

void GameAIScriptAddLevelSfx(WORLDINFO *world, NULISTHDR *scripts);
extern int shop_from_cutsceneplayer;

/* The first eight bytes of a SOCKPOSITION: the sock and how far along it. */
typedef struct SOCKSTART {
    int sock;
    float ratio;
} SOCKSTART;

extern "C" {
    extern NUVEC v000;
    extern int hub_from_superstory;
    extern int hub_from_mission;
    extern NUGSPLINE *DoorCutSpline;
    extern SOCKSTART g_unk03707700[8]; /* where in the socks each player starts */
    extern AREA_SAVE g_unk03710c9c[];
    extern int g_unk0066a27c;
    extern int LastLData;
    extern int AreaRedBrick;
    extern GAMEOBJECT *g_unk03737328[2];
    extern TIMER LevelTimer;
    extern float g_unk03707448;
    extern int g_unk037076c0[12];
    extern int BonusScore[2];
    extern NUGSPLINE *g_unk00669b00;
    extern unsigned int BonusCoinTotal;
    void NuGScnUpdate(NUGSCN *scene, float elapsed);
    int InitPushBlocks(WORLDINFO *world);
    void TerrainSetCur(void *terrain);
    extern int dynamic_antinodes[352];
    extern int g_unk0370046c;
    extern int g_unk03700454;
    extern int g_unk0370045c;
    extern int g_unk0370044c;
    extern unsigned char PlayerActive[2];
    extern int newgamefade;
    extern int newgame_menudrawoff;
    extern int g_unk0064f714;
    extern int g_unk037d13e8;
    extern int g_unk0064c828;
    void FUN_004653c0(void);
    void FUN_004928e0(void);
    void InitPlayers(void);
    void ResetZipUps(WORLDINFO *world);
    void InitCredits(void);
    void InitPickups(WORLDINFO *world);
    void SetLevelSfxBits(WORLDINFO *world);
    void NuRndrInitWorld(void);
    void FindLevObjPlatIDs(WORLDINFO *world);
    void TerrainPlatformOldUpdate(void);
    void TerrainPlatformNewUpdate(void);
    void TerrainSetWallDeflectYScale(float scale);
    void TerrSetPlatScanDist(float distance);
    void noterraininit(void);
    void edanimRegisterBaseScene(NUGSCN *scene);
    void LoadLevelConfigFile(WORLDINFO *world);
    void ConfigureLevelBeforeLoad(WORLDINFO *world);
    void ConfigureLevelAfterLoad(WORLDINFO *world);
    void *Grapples_AllocateProgressData(VARIPTR *buffer, VARIPTR *end);
    void Map_FixUpMiniKits(WORLDINFO *world, VARIPTR *buffer, VARIPTR *buffer_end);
    void LoadCharacterScene_Level(int id, CHARSCENE *scene, WORLDINFO *world);
    SOCKSYS *SockSysInit(VARIPTR *buf, VARIPTR buf_end, NUGSCN *gscn);
    int SockSysConfigure(SOCKSYS *sock_sys, char *config, SOCKTYPENAME *types, VARIPTR *buf, VARIPTR *buf_end, NUGSCN *gscn);
    void SockSysGenerateData(SOCKSYS *sock_sys, VARIPTR *buf, VARIPTR buf_end);
    void InitSplineTable(WORLDINFO *world);
    void InitObjectTable(WORLDINFO *world);
    void InitForceBuffers(WORLDINFO *world);
    void LoadForceFile(WORLDINFO *world);
    void InitForce(WORLDINFO *world);
    int BuildIts_Configure(WORLDINFO *world, char *text);
    void Bonus_LoadMiniKits(WORLDINFO *world, VARIPTR *buffer, VARIPTR *buffer_end);
    struct APIOBJECTSYS *APIObjectSysInit(int object_size, VARIPTR *buffer, VARIPTR *end);
    void Grabber_Init(WORLDINFO *world);
    void ConfigureBlowUps(WORLDINFO *world, char *text);
    void ConfigureTubes(WORLDINFO *world, char *text);
    void ConfigureZipUps(WORLDINFO *world, char *text);
    void ConfigureTurrets(WORLDINFO *world, char *text);
    void ConfigureRippleEffects(WORLDINFO *world, char *text);
    void ConfigureForceSfx(WORLDINFO *world, char *text);
    void ConfigureSfxRemove(WORLDINFO *world, char *text);
    void ConfigurePickupIDs(WORLDINFO *world, char *text);
    void ConfigureBombGenerators(WORLDINFO *world, char *text);
    void ConfigurePortalDoors(WORLDINFO *world, char *text);
}

extern char g_unk03724420[];
extern int g_unk00641bec;

/* How many of the four devices of the area the players have used. */
static void CountAreaHacks(AREAHACK hack) {
    g_unk00669dec = 0;
    if (hack.used[0] != 0) {
        g_unk00669dec++;
    }
    if (hack.used[1] != 0) {
        g_unk00669dec++;
    }
    if ((unsigned char)(hack.all >> 16) != 0) {
        g_unk00669dec++;
    }
    if (hack.used[3] != 0) {
        g_unk00669dec++;
    }
}

void DagobahB_AlwaysUpdate(WORLDINFO *world) {
    float distance;
    if (CutStopInfo != NULL && NuStrICmp(CutStopInfo->name, "dagobah_midtro1") == 0) {
        g_unk0064bb68 = 0x63;
        return;
    }
    if (CutStopInfo != NULL && NuStrICmp(CutStopInfo->name, "dagobah_midtro2") == 0) {
        g_unk0064bb68 = 0x62;
        return;
    }
    distance = 100000.0f;
    StreamingDoorOverride(0x5f, 100000.0f, &distance);
    StreamingDoorOverride(0x62, distance, &distance);
    StreamingDoorOverride(0x63, distance, &distance);
}

void DagobahE_Init(WORLDINFO *world) {
    DOOR *door;
    LevGizObst[0] = Obstacle_Find(world, "snake_reward");
    LevGizObst[1] = Obstacle_Find(world, "snake_catch1");
    LevGizObst[2] = Obstacle_Find(world, "snake_catch2");
    LevGizObst[3] = Obstacle_Find(world, "snake_catch3");
    AddLevChainCounter(0xb, 1, 1);
    AddLevChainCounter(0xc, 1, 2);
    AddLevChainCounter(0xd, 1, 3);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "CompletedTraining", NULL);
    if (LevAIMessage[0] != NULL && LevAIMessage[0]->val == 0.0f) {
        g_unk0066a27c = 1;
        door = FindDoor(world, "door_e_to_b");
        if (door != NULL) {
            door->flags |= 4;
        }
        door = FindDoor(world, "door_b_to_e");
        if (door != NULL) {
            door->flags |= 4;
        }
    } else {
        g_unk0066a27c = 0;
        door = FindDoor(world, "door_e_to_b");
        if (door != NULL) {
            door->flags &= ~4;
        }
        door = FindDoor(world, "door_b_to_e");
        if (door != NULL) {
            door->flags &= ~4;
        }
    }
    LevAIMessage[1] = SetAIMessage(gizaimessagesys, "DagobahTraining", (float)g_unk0066a27c, NULL);
    SetAIMessage(gizaimessagesys, NULL, 1.0f, LevAIMessage[0]);
    LevForceObj[0] = FindForceObject(world, "plasma_tv", NULL);
}

/* Where the players start: at the spline of the level, or at the door they come through. */
void InitPositions(WORLDINFO *world) {
    NUGSPLINE *spline;
    int index;
    int pair;
    int start;
    DOOR *door;
    for (index = 0; index < 8; index++) {
        g_unk037079a0[index] = &v000;
        g_unk03707530[index] = 0;
    }
    spline = (NUGSPLINE *)world->player_starts;
    if (spline != NULL) {
        pair = 0;
        for (index = 0; index < 8; index++) {
            NUVEC direction;
            g_unk037079a0[index] = (NUVEC *)spline->pts + pair * 2;
            NuVecSub(&direction, (NUVEC *)spline->pts + (pair * 2 + 1), g_unk037079a0[index]);
            g_unk03707530[index] = NuAtan2D(direction.x, direction.z);
            pair++;
            if (pair * 2 + 2 > spline->len) {
                pair = 0;
            }
        }
        if (world->area != NULL && (world->area->flags & 4) && spline->len >= 4) {
            pair = spline->len / 4;
            start = qrand() / (0xffff / pair + 1) * 4;
            g_unk037079a0[0] = (NUVEC *)spline->pts + start;
            g_unk03707530[0] = NuAtan2D(((NUVEC *)spline->pts)[start + 1].x - g_unk037079a0[0]->x,
                                        ((NUVEC *)spline->pts)[start + 1].z - g_unk037079a0[0]->z);
            g_unk037079a0[1] = (NUVEC *)spline->pts + (start + 2);
            g_unk03707530[1] = NuAtan2D(((NUVEC *)spline->pts)[start + 3].x - g_unk037079a0[0]->x,
                                        ((NUVEC *)spline->pts)[start + 3].z - g_unk037079a0[1]->z);
        }
    }
    if (world->area_index == 0x1c && g_unk03707784 != 0x1c && RenderHubFromCutscenePlayer == 0) {
        door = NULL;
        if (GAMEDEMO != 0) {
            door = FindDoor(world, "door_custard");
        } else if (Game.areas_opened == 0 && g_unk03710c9c[0].complete != 0) {
            door = FindDoor(world, "door_open_e2_e3");
            if (door != NULL) {
                NuStrCpy(DoorExitName, door->name);
                SetDoorCutCam(door);
                if (g_unk00660c5c != 0) {
                    g_unk00660c5c = 2;
                }
            }
            Game.areas_opened = 1;
            door = NULL;
        } else if (hub_from_superstory != -1) {
            door = FUN_004767a0(world, hub_from_superstory == 0 ? 8 : hub_from_superstory == 1 ? 0x11 : 0x1a, -1, NULL);
        } else if (hub_from_mission != -1) {
            door = FindDoor(world, "mission_door");
        } else if (hub_startoutsidebonusdoor_area != -1) {
            door = FUN_004767a0(world, hub_startoutsidebonusdoor_area, -1, NULL);
        } else if (g_unk03707784 != -1) {
            door = FUN_004767a0(world,
                                g_unk03707784 == 7      ? 8
                                : g_unk03707784 == 0x10 ? 0x11
                                : g_unk03707784 == 0x19 ? 0x1a
                                                        : g_unk03707784,
                                -1, NULL);
        }
        if (door != NULL) {
            NuStrCpy(DoorExitName, door->name);
        }
    }
    StartDoorPositions();
    DoorCutSpline = NULL;
    if (g_unk0066a308[0] != '\0') {
        DoorCutSpline = NuSplineFind(world->current_gscn, g_unk0066a308);
        if (DoorCutSpline != NULL) {
            g_unk03735f90 = ((NUVEC *)DoorCutSpline->pts)[0];
            g_unk03735c30 = ((NUVEC *)DoorCutSpline->pts)[1];
        } else {
            g_unk00660c5c = 0;
        }
    }
    g_unk0066a308[0] = '\0';
    for (index = 0; index < 8; index++) {
        SOCKPOSITION position;
        ComplexSockPosition(world->sock_sys, g_unk037079a0[index], -1, -1, &position);
        g_unk03707700[index] = *(SOCKSTART *)&position;
    }
    if (world->area_index == 0x1c) {
        hub_from_superstory = -1;
        hub_from_mission = -1;
        shop_from_cutsceneplayer = RenderHubFromCutscenePlayer;
        RenderHubFromCutscenePlayer = 0;
    }
}

void NewArea(void) {
    int index;
    int level;
    ClearLevelProgress(Area, 0);
    if (WORLD->level_progress != NULL) {
        WORLD->level_progress->flags |= 1;
    }
    if (Area != -1) {
        for (index = 0; index < 12; index++) {
            level = AData[Area].levels[index];
            if (level != -1) {
                LevelProgressData[index].minikits_taken = Game.level_save[level];
            }
        }
        new_minipieces = 0;
    }
    if (Area == 9) {
        FUN_004653c0();
    }
    if (Level != 0xb2 || LastLData != 0xb3) {
        g_unk0066b3c4 = 0;
    }
    if (Area != 0x1c || g_unk00660c5c != 2) {
        g_unk00660c5c = 0;
    }
    memset(g_unk03707458, 0, sizeof(g_unk03707458));
    memset(&g_unk0370e4e0, 0, sizeof(g_unk0370e4e0));
    g_unk0370778c = -1;
    CountAreaHacks(g_unk0370e4e0);
    BuildUpTotal = 0;
    BuildUpDone = 0;
    g_unk0066a2b8 = 0;
    AreaRedBrick = 0;
    for (index = 0; index < 8; index++) {
        g_unk03713108[index] = 4;
        if (Player[index] != NULL) {
            Player[index]->current_hp = Player[index]->max_hitpoints;
        }
    }
    ResetTimer(&AreaTimer, 0.0f);
    if (VehicleArea != 0) {
        ResetBits |= 0x40;
    }
    g_unk03711140 = Game;
    NewAreaMusicChanges();
    g_unk03706228 = 0.0f;
    if (Area != -1 && AData[Area].new_area != NULL) {
        AData[Area].new_area();
    }
    g_unk03737328[0] = NULL;
    g_unk03737328[1] = NULL;
    FUN_004928e0();
    last_door = NULL;
    BonusScore[1] = 0;
    BonusScore[0] = 0;
    BonusCoinTotal = 0;
    g_unk03707768 = 0;
    DoorExitName[0] = '\0';
    Door_Start = 0;
    g_unk00669e3c = 0;
    g_unk03707994 = 0.0f;
    Door_NextSock = -1;
}

/* Gives the level a clean world. Returns 0 if the world has the level already. */
int ResetWorldInfo(WORLDINFO *world, int level) {
    void *start;
    VARIPTR end;
    int size;
    int progress;
    WORLDINFO *other;
    int loaded = world->loaded != 0;
    if (loaded != 0 && world->level_idx == level && LDataList[level].area_index != -1 && new_level_from_menu == 0) {
        return 0;
    }
    if (loaded != 0) {
        DumpWorldInfo(world);
    }
    if (new_level_from_menu != 0) {
        other = world == &WorldInfo[0] ? &WorldInfo[1] : &WorldInfo[0];
        if (other->loaded != 0 && other->level_idx == level) {
            DumpWorldInfo(other);
        }
    }
    start = world->buffer_start;
    end = world->buffer_end;
    memset(world, 0, sizeof(*world));
    world->buffer_start = start;
    world->buffer_end = end;
    world->giz_buffer.voidptr = start;
    size = (int)(end.intaddr - (unsigned int)start);
    if (size > 0) {
        memset(start, 0, size);
    }
    world->level_idx = level;
    if (level != -1) {
        world->current_level = &LDataList[level];
        world->area_index = world->current_level->area_index;
        if (world->area_index != -1) {
            world->area = &AData[world->area_index];
            world->episode_index = world->area->episode_index;
            world->unknown_128 = world->area->area_index;
        } else {
            world->episode_index = world->unknown_128 = -1;
        }
        if (world->episode_index != -1) {
            world->episode = &EDataList[world->episode_index];
        }
        world->page_pp = -1;
        world->page_anim = -1;
        progress = LDataList[level].unknown_031;
        if (progress != -1 && progress < 12) {
            world->level_progress = &LevelProgressData[progress];
        } else {
            world->level_progress = NULL;
        }
        NuStrCpy(world->name, "levels\\");
        NuStrCat(world->name, world->current_level->dir);
        NuStrCpy(world->config_file, world->name);
        NuStrCat(world->config_file, "\\");
        NuStrCat(world->config_file, world->current_level->name);
        ResetLevelSfx(world);
    }
    return 1;
}

/* A level that has a game, not a film or the page after an area. */
#define LEVEL_HAS_GAME(level) (((level)->flags & 2) && !((level)->flags & 0x60))

void LoadWorldInfo(WORLDINFO *world) {
    char path[0x100];
    char locators[0x20];
    LoadLevelConfigFile(world);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    ConfigureLevelBeforeLoad(world);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (world->current_level->flags & 4) {
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        if (world->level_idx == 0xb1) {
            NuStrCpy(path, "levels\\titles\\");
            if (GAMEDEMO != 0) {
                switch (g_unk0064f714) {
                    case 3:
                        NuStrCat(path, "titles_spanish");
                        break;
                    case 5:
                        NuStrCat(path, "titles_italian");
                        break;
                    default:
                        NuStrCat(path, "titles");
                        break;
                }
            } else {
                switch (g_unk0064f714) {
                    case 2:
                        NuStrCat(path, "titles_french");
                        break;
                    case 4:
                        NuStrCat(path, "titles_german");
                        break;
                    case 5:
                        NuStrCat(path, "titles_italian");
                        break;
                    case 3:
                        NuStrCat(path, "titles_spanish");
                        break;
                    default:
                        NuStrCat(path, "titles");
                        break;
                }
            }
        } else if (world->level_idx == 0xb3) {
            NuStrCpy(path, "levels\\status\\");
            switch (g_unk0064f714) {
                case 8:
                    NuStrCat(path, "status_danish");
                    break;
                case 2:
                    NuStrCat(path, "status_french");
                    break;
                case 4:
                    NuStrCat(path, "status_german");
                    break;
                case 5:
                    NuStrCat(path, "status_italian");
                    break;
                case 3:
                    NuStrCat(path, "status_spanish");
                    break;
                default:
                    NuStrCat(path, "status");
                    break;
            }
        } else {
            NuStrCpy(path, world->config_file);
        }
        NuStrCat(path, ".gsc");
        g_unk037d13e8 = world->current_level->mipmap_mode + 1;
        if (world->level_idx == 0xb3 && GAMEDEMO == 0) {
            world->current_gscn = NULL;
        } else {
            world->current_gscn = NuGScnRead(&world->giz_buffer, world->buffer_end, path);
        }
        g_unk037d13e8 = 0;
        world->scene_state = StoreSceneState(world->current_gscn, &world->giz_buffer, &world->buffer_end);
        FUN_00475a10(world->current_gscn);
        world->game_anim_sys = (struct GAMEANIMSYS_s *)Grapples_AllocateProgressData(&world->giz_buffer, &world->buffer_end);
        if (g_unk03707748 != 0) {
            goto stopped;
        }
    }
    if (world->area_index == 0x1c && GAMEDEMO == 0) {
        Map_FixUpMiniKits(world, &world->giz_buffer, &world->buffer_end);
        if (g_unk03707748 != 0) {
            goto stopped;
        }
    }
    if (g_unk0066b3e8 != 0) {
        FadeLoop("icons", 1, 0.3f);
        g_unk0066b3e0 = 0;
        FinishLoop(2);
        g_unk0066b3e8 = 0;
    } else if (g_unk0066b3ec != 0) {
        pNuCam->mtx = numtx_identity;
        NuCameraSet(pNuCam);
        FadeLoop("vader", 1, 0.3f);
        g_unk0066b3e0 = 0;
        FinishLoop(2);
        g_unk0066b3ec = 0;
    }
    if ((world->current_level->flags & 0x40) && world->area_index != -1) {
        LoadMiniKit(&world->minikit, world->area_index, &world->giz_buffer, &world->buffer_end);
        InitMiniKit(&world->minikit, &world->giz_buffer, &world->buffer_end);
        if (g_unk03707748 != 0) {
            goto stopped;
        }
    }
    if ((world->level_idx == LEVEL_MAP || (world->current_level->flags & 0x40)) && g_unk0066a3d0 == NULL) {
        world->icons_scene = NuGScnRead(&world->giz_buffer, world->buffer_end, "stuff\\icons\\starwars_icons_all.gsc");
    }
    LoadParticleFile(world);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    ConfigureCutScenes(world, g_unk03724420);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (g_unk00661ba8[0].scene == NULL) {
        LoadCharacterScene_Level(0x21, &world->character_scenes[0], world);
    }
    if (g_unk00661ba8[1].scene == NULL) {
        LoadCharacterScene_Level(6, &world->character_scenes[1], world);
    }
    if (g_unk00661ba8[2].scene == NULL) {
        LoadCharacterScene_Level(0xc1, &world->character_scenes[2], world);
    }
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (LEVEL_HAS_GAME(world->current_level)) {
        world->no_socks = 0;
    } else {
        world->no_socks = 1;
    }
    if (world->no_socks == 0) {
        world->sock_sys = SockSysInit(&world->giz_buffer, world->buffer_end, world->current_gscn);
    }
    InitSplineTable(world);
    InitObjectTable(world);
    InitBoltTypes(world);
    if (LEVEL_HAS_GAME(world->current_level)) {
        world->unknown_7e8 = 0;
    } else {
        world->unknown_7e8 = 1;
    }
    if (world->unknown_7e8 == 0) {
        InitForceBuffers(world);
        LoadForceFile(world);
        if (g_unk03707748 != 0) {
            goto stopped;
        }
    }
    if (world->unknown_7e8 == 0) {
        InitForce(world);
        InitPushBlocks(world);
        if (g_unk03707748 != 0) {
            goto stopped;
        }
    }
    if (world->config_count > 0) {
        ConfigureLevelAfterLoad(world);
        BuildIts_Configure(world, g_unk03724420);
        Obstacles_Configure(world, g_unk03724420);
        Faders_Configure(world, g_unk03724420);
    }
    if (world->sock_sys != NULL) {
        if (world->config_count > 0) {
            SockSysConfigure(world->sock_sys, g_unk03724420, NULL, &world->giz_buffer, &world->buffer_end, world->current_gscn);
        }
        SockSysGenerateData(world->sock_sys, &world->giz_buffer, world->buffer_end);
    }
    Obstacles_Init(world);
    if (world->area_index != 0x1c && world->area != NULL && (world->area->flags & 5) == 5 && !(world->current_level->flags & 0x60)) {
        Bonus_LoadMiniKits(world, &world->giz_buffer, &world->buffer_end);
    }
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    LoadTerrainFile(world);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    LoadPARTFile(world);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (LEVEL_HAS_GAME(world->current_level)) {
        world->ai_loaded = 0;
    } else {
        world->ai_loaded = 1;
    }
    if (world->ai_loaded == 0) {
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        sprintf(locators, "ai");
        world->ai_sys = AISysLoad(&world->giz_buffer, &world->buffer_end, 0x19000, world->current_gscn, world->current_level->dir,
                                  world->current_level->name, locators);
        world->ai_path_cnx_control_sys = AIPathCnxControlSysCreate(&world->giz_buffer, &world->buffer_end, 0x20);
        world->ai_trigger_set = AITriggerSetSysCreate(&world->giz_buffer, &world->buffer_end);
        world->locator_groups = AILocatorGroupSysCreate(&world->giz_buffer, &world->buffer_end);
        GameAIScriptAddLevelSfx(world, &global_aiscripts);
        GameAIScriptAddLevelSfx(world, &world->ai_sys->aiscripts);
    }
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    world->object_sys = APIObjectSysInit(sizeof(GAMEOBJECT), &world->giz_buffer, &world->buffer_end);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (world->turret_sys == NULL && world->area_index != 0x1c && !(world->current_level->flags & 0x60)) {
        world->turret_sys = CreateTurretSys(&world->giz_buffer, &world->buffer_end, world->current_gscn);
    }
    if (world->bomb_generators == NULL && world->area_index != 0x1c && !(world->current_level->flags & 0x60) && world->area != NULL &&
        (world->area->flags & 1)) {
        world->bomb_generators = CreateBombGeneratorSys(&world->giz_buffer, &world->buffer_end, world->current_gscn);
    }
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    Grabber_Init(world);
    if (world->current_level->flags & 4) {
        LoadLights(world);
        world->rtl_index = rtlFindByUserId(world->rtl_set, g_unk0064c828);
        if (world->rtl_index != -1) {
            rtlGetDirection(world->rtl_set, world->rtl_index, &world->rtl_direction);
        } else {
            world->rtl_direction = NULL;
        }
    } else {
        world->rtl_index = -1;
        world->rtl_direction = NULL;
    }
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (world->config_count > 0) {
        ConfigureBlowUps(world, g_unk03724420);
        ConfigureTubes(world, g_unk03724420);
        ConfigureZipUps(world, g_unk03724420);
        ConfigureTurrets(world, g_unk03724420);
        Spinners_Configure(world, g_unk03724420);
        ConfigureRippleEffects(world, g_unk03724420);
        ConfigureForceSfx(world, g_unk03724420);
        ConfigureSfxRemove(world, g_unk03724420);
        ConfigurePickupIDs(world, g_unk03724420);
        ConfigureBombGenerators(world, g_unk03724420);
        ConfigurePortalDoors(world, g_unk03724420);
    }
    InitSpecialSfx(world);
    LoadSpecialSfxFile(world);
    if (g_unk03707748 != 0) {
        goto stopped;
    }
    if (LEVEL_HAS_GAME(world->current_level)) {
        world->unknown_10cc = 0;
    } else {
        world->unknown_10cc = 1;
    }
    if (world->unknown_10cc == 0) {
        LoadPickupFile(world);
        if (g_unk03707748 != 0) {
            goto stopped;
        }
    }
    if (world->current_level->load != NULL) {
        world->current_level->load(world, &world->giz_buffer, &world->buffer_end);
    }
    world->loaded = 1;
    return;
stopped:
    DumpWorldInfo(world);
    ResetWorldInfo(world, -1);
}

#define UPDATE_SOUND()                                                                                                                     \
    if (NOSOUND == 0) {                                                                                                                    \
        NuSoundUpdate();                                                                                                                   \
    }

void InitWorldInfo(WORLDINFO *world) {
    int menu = -1;
    int menu_y = -1;
    int index;
    world->reset_flags = 0;
    g_unk0066a27c = 0;
    disable_narrow_socks = 0;
    players_cannot_exit_speeder = 0;
    g_unk00669b00 = NULL;
    g_unk0066a280 = 0;
    memset(g_unk00669df0, 0, sizeof(g_unk00669df0));
    ResetSounds();
    SetLevelSfxBits(world);
    g_unk0370046c = ActionFromQuiet(world->current_level->music_index);
    g_unk03700454 = AmbientFromQuiet(world->current_level->music_index);
    g_unk0370045c = ActionFromQuiet(world->current_level->music_other_index);
    g_unk0370044c = AmbientFromQuiet(world->current_level->music_other_index);
    ResetBits |= 1;
    UPDATE_SOUND();
    if (world->page_pp != -1) {
        edppStartPage((unsigned char)world->page_pp);
    }
    if (world->page_part != -1) {
        edpartStartPage((unsigned char)world->page_part);
    }
    noterraininit();
    TerrainSetCur(world->terrain);
    TerrSetPlatScanDist((float)world->current_level->platform_scan_distance);
    TerrainPlatformOldUpdate();
    TerrainPlatformNewUpdate();
    TerrainSetWallDeflectYScale(1.0f);
    AITriggerSysAutoSetUp(WORLD, world->ai_trigger_set);
    FindLevObjPlatIDs(world);
    FindTurretPlatIDs(world->turret_sys);
    UPDATE_SOUND();
    edbitsRegisterBaseScene(world->current_gscn);
    edanimRegisterBaseScene(world->current_gscn);
    edbitsRegisterBaseTerrain(world->terrain);
    NuRndrInitWorld();
    TerrainPlatformOldUpdate();
    if (world->current_gscn != NULL) {
        NuGScnUpdate(world->current_gscn, 0.0f);
    }
    TerrainPlatformNewUpdate();
    UPDATE_SOUND();
    InitPositions(world);
    if (world->level_progress != NULL) {
        world->level_progress->flags |= 1;
    }
    Obj = (GAMEOBJECT *)world->object_sys->objects;
    ClearGameObjects();
    InitTorpedoPackets();
    InitPlayers();
    UPDATE_SOUND();
    InitPickups(world);
    InitDoors();
    InitCables();
    InitSnakes(world);
    ResetZipUps(world);
    rtlResetDynamic();
    SetPartRTLSet(world->rtl_set);
    UPDATE_SOUND();
    memset(LevFlag, 0, sizeof(LevFlag));
    memset(LevGizObst, 0, sizeof(LevGizObst));
    memset(LevForceObj, 0, sizeof(LevForceObj));
    memset(LevHSpecial, 0, sizeof(LevHSpecial));
    memset(LevPickup, 0, sizeof(LevPickup));
    memset(dynamic_antinodes, 0, sizeof(dynamic_antinodes));
    memset(g_unk037076c0, 0, sizeof(g_unk037076c0));
    memset(LevBlowUp, 0, sizeof(LevBlowUp));
    memset(g_unk00669d84, 0, sizeof(g_unk00669d84));
    memset(LevArea, 0, sizeof(LevArea));
    memset(LevPathNode, 0, sizeof(LevPathNode));
    memset(LevPathCnx, 0, sizeof(LevPathCnx));
    memset(LevGameObject, 0, sizeof(LevGameObject));
    memset(LevGamePart, 0, sizeof(LevGamePart));
    memset(LevAIMessage, 0, sizeof(LevAIMessage));
    g_unk0370e06c[0] = NULL;
    LevPathCnxDir = 0;
    LevVehicleCount = 0;
    memset(LevChainChar, 0, sizeof(LevChainChar));
    LevChainCharCount = 0;
    LevChainCounterDone = 0;
    LevChainCounterCount = 0;
    g_unk0066a2c0 = 0;
    LevLock[3] = 0;
    LevLock[2] = 0;
    LevLock[1] = 0;
    LevLock[0] = 0;
    LevSafePlatID[1] = -1;
    LevSafePlatID[0] = -1;
    CountAreaHacks(g_unk0370e4e0);
    Grabber_Init(world);
    if (world->current_level->init != NULL) {
        world->current_level->init(world);
    }
    UPDATE_SOUND();
    if (world->current_level->flags & 0x40) {
        menu = 0x11;
    } else {
        switch (world->level_idx) {
            case 0xb3:
                menu = 0x11;
                break;
            case 0xb2:
                InitCredits();
                menu = 0x10;
                break;
            case 0xb1:
                DoorExitName[0] = '\0';
                Door_Start = 0;
                Door_NextSock = -1;
                if (GAMEDEMO != 0) {
                    menu = 0;
                } else {
                    menu = 2;
                    PlayerActive[1] = 0;
                    PlayerActive[0] = 0;
                    newgamefade = 0;
                    newgame_menudrawoff = 0;
                    if (saveload_savepresent != 0) {
                        menu_y = 1;
                    }
                }
                newgamealpha = 1.0f;
                ResetStarFieldColours();
                break;
        }
    }
    if (world->area != NULL && (world->area->flags & 4)) {
        FreePlay = NextArea_FreePlay = 1;
        g_unk0370640c = 0;
    } else if (world->area_index == 0x1c) {
        NextArea_FreePlay = 0;
        FreePlay = 0;
        g_unk0370640c = 0;
    }
    GameMenu[GameMenuLevel].menu = -1;
    NewMenu(menu, menu_y, -1);
    UPDATE_SOUND();
    ResetTimer(&LevelTimer, 0.0f);
    g_unk00641bec = -1;
    g_unk03707448 = 0.0f;
    if (!(world->current_level->flags & 0x20)) {
        LoadObjectAnimFile(world);
    }
    world->initialized = 1;
    reset_restart = 1;
    InitGameObjSabreLights();
    TerSurface[14].flags = 0x2000;
    TerSurface[15].flags = 0x2000;
    TerSurface[24].flags = 0x2000;
    TerSurface[20].flags = 0x2000;
    TerSurface[9].flags = 0x2000;
    if (world->level_idx >= 0x7d && world->level_idx <= 0x7f) {
        TerSurface[14].flags = 0xa040;
    }
    for (index = 0; index < 10; index++) {
        SetPickupInfo(world, index);
    }
    ResetAllPickupShadows(world, 1);
    UPDATE_SOUND();
}

void TatooineDReset(WORLDINFO *world);
void DeathStarBattleDDraw(WORLDINFO *world);
void HothBattleA_Init(WORLDINFO *world);
void HothBattleA_Reset(WORLDINFO *world);
void HothBattleA_Update(WORLDINFO *world);
void HothBattleA_Draw(WORLDINFO *world);
void HothBattleB_Init(WORLDINFO *world);
void HothBattleB_Reset(WORLDINFO *world);
void HothBattleB_Update(WORLDINFO *world);
void HothBattleC_Init(WORLDINFO *world);
void HothBattleC_Reset(WORLDINFO *world);
void HothBattleC_Update(WORLDINFO *world);
void HothBattleC_AlwaysUpdate(WORLDINFO *world);
void HothBattleE_Init(WORLDINFO *world);
void HothBattleE_Update(WORLDINFO *world);
void HothBattleE_Panel(WORLDINFO *world);
void AsteroidChase_D_Init(WORLDINFO *world);
void AsteroidChase_D_Update(WORLDINFO *world);
void AsteroidChase_D_Panel(WORLDINFO *world);
void DeathStar2BattleFire_Init(WORLDINFO *world);
void DeathStar2BattleFire_Update(WORLDINFO *world);
void DeathStar2BattleFire_Draw(WORLDINFO *world);
void DeathStar2BattleFire_Panel(WORLDINFO *world);
void Map_Init(WORLDINFO *world);
void Map_Reset(WORLDINFO *world);
void Map_Update(WORLDINFO *world);
void Map_Draw(WORLDINFO *world);
void Map_Panel(WORLDINFO *world);

/* What a level starts with before its config file is read. */
#define LEVEL_DEFAULTS                                                                                                                     \
    -1, 3, 127, -1, -1, 5, 10, 0.15f, 20000, 0, 0, 0, 0, 0, 0, 0.1f, 5, 5, 10, 5, 5, {0}, 128, 256, -1, 0.0f, 0.0f, {5, 5, 5, 240},        \
        {5, 5, 5}, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 2000000.0f

extern "C" {
    LEVELDATA LDataList[LEVELCOUNT] = {
        {-1,
         {0x2e},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_Intro",
         "BlockadeRunner_Intro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_Intro",
         "BlockadeRunner_Intro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_A",
         "BlockadeRunner_A",
         NULL,
         BlockadeRunnerA_Init,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_B",
         "BlockadeRunner_B",
         NULL,
         BlockadeRunnerB_Init,
         BlockadeRunnerB_Reset,
         (void (*)(WORLDINFO *))BlockadeRunnerB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_C",
         "BlockadeRunner_C",
         NULL,
         BlockadeRunnerC_Init,
         NULL,
         BlockadeRunnerC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_D",
         "BlockadeRunner_D",
         NULL,
         BlockadeRunnerD_Init,
         BlockadeRunnerD_Reset,
         BlockadeRunnerD_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_Outro",
         "BlockadeRunner_Outro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_Outro",
         "BlockadeRunner_Outro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_Status",
         "BlockadeRunner_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_iv\\BlockadeRunner\\BlockadeRunner_Art",
         "BlockadeRunner_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_iv\\Tatooine\\Tatooine_Intro", "Tatooine_Intro", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\Tatooine\\Tatooine_A",
         "Tatooine_A",
         NULL,
         TatooineA_Init,
         NULL,
         TatooineA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\Tatooine\\Tatooine_B",
         "Tatooine_B",
         NULL,
         TatooineBInit,
         NULL,
         TatooineBUpdate,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0xe}, "episode_iv\\Tatooine\\Tatooine_C", "Tatooine_C", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\Tatooine\\Tatooine_D",
         "Tatooine_D",
         NULL,
         TatooineDInit,
         TatooineDReset,
         TatooineDUpdate,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\Tatooine\\Tatooine_E",
         "Tatooine_E",
         NULL,
         TatooineE_Init,
         TatooineE_Reset,
         TatooineE_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_iv\\Tatooine\\Tatooine_Outro", "Tatooine_Outro", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x40}, "episode_iv\\Tatooine\\Tatooine_Status", "Tatooine_Status", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x40e}, "episode_iv\\Tatooine\\Tatooine_Art", "Tatooine_Art", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_iv\\MosEisley\\MosEisley_Intro", "MosEisley_Intro", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\MosEisley\\MosEisley_A",
         "MosEisley_A",
         NULL,
         MosEisleyA_Init,
         BlockadeRunnerD_Reset,
         MosEisleyA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\MosEisley\\MosEisley_B",
         "MosEisley_B",
         NULL,
         MosEisleyB_Init,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\MosEisley\\MosEisley_C",
         "MosEisley_C",
         NULL,
         MosEisleyC_Init,
         NULL,
         MosEisleyC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\MosEisley\\MosEisley_D",
         "MosEisley_D",
         NULL,
         MosEisleyD_Init,
         MosEisleyD_Reset,
         MosEisleyD_Update,
         MosEisleyD_AlwaysUpdate,
         NULL,
         MosEisleyD_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\MosEisley\\MosEisley_E",
         "MosEisley_E",
         NULL,
         MosEisleyE_Init,
         MosEisleyE_Reset,
         MosEisleyE_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\MosEisley\\MosEisley_Outro",
         "MosEisley_Outro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\MosEisley\\MosEisley_Outro",
         "MosEisley_Outro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\MosEisley\\MosEisley_Outro",
         "MosEisley_Outro3",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\MosEisley\\MosEisley_Status",
         "MosEisley_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x40e}, "episode_iv\\MosEisley\\MosEisley_Art", "MosEisley_Art", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_Intro",
         "DeathStarRescue_Intro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_Intro",
         "DeathStarRescue_Intro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_A",
         "DeathStarRescue_A",
         NULL,
         DeathStarRescueA_Init,
         NULL,
         DeathStarRescueA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_B",
         "DeathStarRescue_B",
         NULL,
         DeathStarRescueB_Init,
         NULL,
         DeathStarRescueB_Update,
         DeathStarRescueB_AlwaysUpdate,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_C",
         "DeathStarRescue_C",
         NULL,
         DeathStarRescueC_Init,
         DeathStarRescueC_Reset,
         DeathStarRescueC_Update,
         DeathStarRescueC_AlwaysUpdate,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_D",
         "DeathStarRescue_D",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_E",
         "DeathStarRescue_E",
         NULL,
         NULL,
         DeathStarRescueE_Reset,
         DeathStarRescueE_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_Status",
         "DeathStarRescue_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_iv\\DeathStarRescue\\DeathStarRescue_Art",
         "DeathStarRescue_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_Intro",
         "DeathStarEscape_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_A",
         "DeathStarEscape_A",
         NULL,
         DeathStarEscapeA_Init,
         DeathStarEscapeA_Reset,
         DeathStarEscapeA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_B",
         "DeathStarEscape_B",
         NULL,
         DeathStarEscapeB_Init,
         NULL,
         DeathStarEscapeB_Update,
         DeathStarEscapeB_AlwaysUpdate,
         DeathStarEscapeB_Draw,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_C",
         "DeathStarEscape_C",
         NULL,
         DeathStarEscapeC_Init,
         DeathStarEscapeC_Reset,
         DeathStarEscapeC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_D",
         "DeathStarEscape_D",
         NULL,
         DeathStarEscapeD_Init,
         NULL,
         DeathStarEscapeD_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_Outro",
         "DeathStarEscape_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_Status",
         "DeathStarEscape_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_iv\\DeathStarEscape\\DeathStarEscape_Art",
         "DeathStarEscape_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Intro",
         "DeathStarBattle_Intro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Intro",
         "DeathStarBattle_Intro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Intro",
         "DeathStarBattle_Intro3",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Intro",
         "DeathStarBattle_Intro4",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_A",
         "DeathStarBattle_A",
         NULL,
         DeathStarBattleAInit,
         NULL,
         DeathStarBattleAUpdate,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_B",
         "DeathStarBattle_B",
         NULL,
         DeathStarBattleBInit,
         NULL,
         DeathStarBattleBUpdate,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_C",
         "DeathStarBattle_C",
         NULL,
         DeathStarBattleCInit,
         NULL,
         DeathStarBattleCUpdate,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_D",
         "DeathStarBattle_D",
         NULL,
         DeathStarBattleDInit,
         DeathStarBattleDReset,
         DeathStarBattleDUpdate,
         NULL,
         DeathStarBattleDDraw,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Midtro",
         "DeathStarBattle_Midtro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Outro",
         "DeathStarBattle_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Status",
         "DeathStarBattle_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_iv\\DeathStarBattle\\DeathStarBattle_Art",
         "DeathStarBattle_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_iv\\Ending\\Episode4Ending_A", "Episode4Ending_A", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\E4CharacterBonus\\E4CharacterBonus_A",
         "E4CharacterBonus_A",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\E4CharacterBonus\\E4CharacterBonus_Status",
         "E4CharacterBonus_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_iv\\E4VehicleBonus\\E4VehicleBonus_A",
         "E4VehicleBonus_A",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_iv\\E4VehicleBonus\\E4VehicleBonus_Status",
         "E4VehicleBonus_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothBattle\\HothBattle_Intro",
         "HothBattle_Intro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothBattle\\HothBattle_Intro",
         "HothBattle_Intro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothBattle\\HothBattle_Intro",
         "HothBattle_Intro3",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothBattle\\HothBattle_Intro",
         "HothBattle_Intro4",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothBattle\\HothBattle_A",
         "HothBattle_A",
         NULL,
         HothBattleA_Init,
         HothBattleA_Reset,
         HothBattleA_Update,
         NULL,
         HothBattleA_Draw,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothBattle\\HothBattle_B",
         "HothBattle_B",
         NULL,
         HothBattleB_Init,
         HothBattleB_Reset,
         HothBattleB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothBattle\\HothBattle_C",
         "HothBattle_C",
         NULL,
         HothBattleC_Init,
         HothBattleC_Reset,
         HothBattleC_Update,
         HothBattleC_AlwaysUpdate,
         HothBattleA_Draw,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0xe}, "episode_v\\HothBattle\\HothBattle_D", "HothBattle_D", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothBattle\\HothBattle_E",
         "HothBattle_E",
         NULL,
         HothBattleE_Init,
         NULL,
         HothBattleE_Update,
         NULL,
         HothBattleA_Draw,
         HothBattleE_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothBattle\\HothBattle_Outro",
         "HothBattle_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\HothBattle\\HothBattle_Status",
         "HothBattle_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x40e}, "episode_v\\HothBattle\\HothBattle_Art", "HothBattle_Art", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothEscape\\HothEscape_Intro",
         "HothEscape_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothEscape\\HothEscape_A",
         "HothEscape_A",
         NULL,
         HothEscapeA_Init,
         HothEscapeA_Reset,
         HothEscapeA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothEscape\\HothEscape_B",
         "HothEscape_B",
         NULL,
         HothEscapeB_Init,
         HothEscapeB_Reset,
         HothEscapeB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothEscape\\HothEscape_C",
         "HothEscape_C",
         NULL,
         HothEscapeC_Init,
         HothEscapeC_Reset,
         HothEscapeC_Update,
         HothEscapeC_AlwaysUpdate,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\HothEscape\\HothEscape_D",
         "HothEscape_D",
         NULL,
         InitTrooperCannons,
         HothEscapeC_Reset,
         HothEscapeD_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothEscape\\HothEscape_Outro",
         "HothEscape_Outro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\HothEscape\\HothEscape_Outro",
         "HothEscape_Outro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\HothEscape\\HothEscape_Status",
         "HothEscape_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x40e}, "episode_v\\HothEscape\\HothEscape_Art", "HothEscape_Art", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\AsteroidChase\\AsteroidChase_Intro",
         "AsteroidChase_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\AsteroidChase\\AsteroidChase_D",
         "AsteroidChase_D",
         NULL,
         AsteroidChase_D_Init,
         NULL,
         AsteroidChase_D_Update,
         NULL,
         NULL,
         AsteroidChase_D_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\AsteroidChase\\AsteroidChase_A",
         "AsteroidChase_A",
         NULL,
         AsteroidChaseA_Init,
         AsteroidChaseA_Reset,
         AsteroidChaseA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\AsteroidChase\\AsteroidChase_B",
         "AsteroidChase_B",
         NULL,
         AsteroidChaseB_Init,
         AsteroidChaseA_Reset,
         AsteroidChaseB_Update,
         NULL,
         AsteroidChaseB_Draw,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\AsteroidChase\\AsteroidChase_C",
         "AsteroidChase_C",
         NULL,
         AsteroidChaseC_Init,
         AsteroidChaseA_Reset,
         AsteroidChaseC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\AsteroidChase\\AsteroidChase_Midtro",
         "AsteroidChase_Midtro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\AsteroidChase\\AsteroidChase_Outro",
         "AsteroidChase_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\AsteroidChase\\AsteroidChase_Status",
         "AsteroidChase_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_v\\AsteroidChase\\AsteroidChase_Art",
         "AsteroidChase_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_v\\Dagobah\\Dagobah_Intro", "Dagobah_Intro", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\Dagobah\\Dagobah_A",
         "Dagobah_A",
         NULL,
         DagobahA_Init,
         DagobahA_Reset,
         DagobahA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\Dagobah\\Dagobah_B",
         "Dagobah_B",
         NULL,
         DagobahB_Init,
         NULL,
         DagobahB_Update,
         DagobahB_AlwaysUpdate,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\Dagobah\\Dagobah_C",
         "Dagobah_C",
         NULL,
         DagobahC_Init,
         DagobahC_Reset,
         DagobahC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\Dagobah\\Dagobah_D",
         "Dagobah_D",
         NULL,
         DagobahD_Init,
         DagobahD_Reset,
         DagobahD_Update,
         NULL,
         NULL,
         DagobahD_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\Dagobah\\Dagobah_E",
         "Dagobah_E",
         NULL,
         DagobahE_Init,
         NULL,
         DagobahE_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_v\\Dagobah\\Dagobah_Outro", "Dagobah_Outro2", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x40}, "episode_v\\Dagobah\\Dagobah_Status", "Dagobah_Status", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x40e}, "episode_v\\Dagobah\\Dagobah_Art", "Dagobah_Art", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\CloudCityEscape\\CloudCityEscape_Intro",
         "CloudCityEscape_Intro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\CloudCityEscape\\CloudCityEscape_Intro",
         "CloudCityEscape_Intro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\CloudCityEscape\\CloudCityEscape_A",
         "CloudCityEscape_A",
         NULL,
         CloudCityEscapeA_Init,
         CloudCityEscapeA_Reset,
         CloudCityEscapeA_Update,
         NULL,
         NULL,
         CloudCityEscapeA_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\CloudCityEscape\\CloudCityEscape_B",
         "CloudCityEscape_B",
         NULL,
         CloudCityEscapeB_Init,
         NULL,
         CloudCityEscapeB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\CloudCityEscape\\CloudCityEscape_C",
         "CloudCityEscape_C",
         NULL,
         CloudCityEscapeC_Init,
         CloudCityEscapeC_Reset,
         CloudCityEscapeC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\CloudCityEscape\\CloudCityEscape_Outro",
         "CloudCityEscape_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\CloudCityEscape\\CloudCityEscape_Status",
         "CloudCityEscape_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_v\\CloudCityEscape\\CloudCityEscape_Art",
         "CloudCityEscape_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\CloudCityTrap\\CloudCityTrap_Intro",
         "CloudCityTrap_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\CloudCityTrap\\CloudCityTrap_A",
         "CloudCityTrap_A",
         NULL,
         CloudCityTrapA_Init,
         CloudCityTrapA_Reset,
         CloudCityTrapA_Update,
         NULL,
         NULL,
         DagobahD_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\CloudCityTrap\\CloudCityTrap_B",
         "CloudCityTrap_B",
         NULL,
         CloudCityTrapB_Init,
         CloudCityTrapB_Reset,
         CloudCityTrapB_Update,
         NULL,
         NULL,
         DagobahD_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\CloudCityTrap\\CloudCityTrap_C",
         "CloudCityTrap_C",
         NULL,
         NULL,
         CloudCityTrapC_Reset,
         CloudCityTrapC_Update,
         NULL,
         NULL,
         DagobahD_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_v\\CloudCityTrap\\CloudCityTrap_Outro",
         "CloudCityTrap_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\CloudCityTrap\\CloudCityTrap_Status",
         "CloudCityTrap_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_v\\CloudCityTrap\\CloudCityTrap_Art",
         "CloudCityTrap_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_v\\Ending\\Episode5Ending_A", "Episode5Ending_A", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\E5CharacterBonus\\E5CharacterBonus_A",
         "E5CharacterBonus_A",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\E5CharacterBonus\\E5CharacterBonus_Status",
         "E5CharacterBonus_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_v\\E5VehicleBonus\\E5VehicleBonus_A",
         "E5VehicleBonus_A",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_v\\E5VehicleBonus\\E5VehicleBonus_Status",
         "E5VehicleBonus_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\JabbasPalace\\JabbasPalace_Intro",
         "JabbasPalace_Intro1",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\JabbasPalace\\JabbasPalace_Intro",
         "JabbasPalace_Intro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\JabbasPalace\\JabbasPalace_A",
         "JabbasPalace_A",
         NULL,
         JabbasPalaceA_Init,
         JabbasPalaceA_Reset,
         JabbasPalaceA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\JabbasPalace\\JabbasPalace_B",
         "JabbasPalace_B",
         NULL,
         JabbasPalaceB_Init,
         JabbasPalaceA_Reset,
         JabbasPalaceB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\JabbasPalace\\JabbasPalace_D",
         "JabbasPalace_D",
         NULL,
         JabbasPalaceD_Init,
         JabbasPalaceD_Reset,
         JabbasPalaceD_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\JabbasPalace\\JabbasPalace_E",
         "JabbasPalace_E",
         NULL,
         JabbasPalaceE_Init,
         JabbasPalaceE_Reset,
         JabbasPalaceE_Update,
         NULL,
         NULL,
         DagobahD_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\JabbasPalace\\JabbasPalace_Midtro2",
         "JabbasPalace_Midtro2",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\JabbasPalace\\JabbasPalace_Outro",
         "JabbasPalace_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\JabbasPalace\\JabbasPalace_Status",
         "JabbasPalace_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_vi\\JabbasPalace\\JabbasPalace_Art",
         "JabbasPalace_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\SarlaccPit\\SarlaccPit_Intro",
         "SarlaccPit_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\SarlaccPit\\SarlaccPit_A",
         "SarlaccPit_A",
         NULL,
         SarlaccPitA_Init,
         SarlaccPitA_Reset,
         SarlaccPitA_Update,
         NULL,
         NULL,
         CloudCityEscapeA_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\SarlaccPit\\SarlaccPit_B",
         "SarlaccPit_B",
         NULL,
         SarlaccPitB_Init,
         SarlaccPitB_Reset,
         SarlaccPitB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\SarlaccPit\\SarlaccPit_C",
         "SarlaccPit_C",
         NULL,
         SarlaccPitC_Init,
         NULL,
         SarlaccPitC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\SarlaccPit\\SarlaccPit_Outro",
         "SarlaccPit_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\SarlaccPit\\SarlaccPit_Status",
         "SarlaccPit_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x40e}, "episode_vi\\SarlaccPit\\SarlaccPit_Art", "SarlaccPit_Art", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\SpeederChase\\SpeederChase_A",
         "SpeederChase_A",
         NULL,
         SpeederChaseA_Init,
         SpeederChaseA_Reset,
         SpeederChaseA_Update,
         NULL,
         NULL,
         SpeederChaseA_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\SpeederChase\\SpeederChase_Status",
         "SpeederChase_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_vi\\SpeederChase\\SpeederChase_Art",
         "SpeederChase_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\EndorBattle\\EndorBattle_Intro",
         "EndorBattle_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\EndorBattle\\EndorBattle_A",
         "EndorBattle_A",
         NULL,
         EndorBattleA_Init,
         NULL,
         EndorBattleA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\EndorBattle\\EndorBattle_B",
         "EndorBattle_B",
         NULL,
         EndorBattleB_Init,
         NULL,
         EndorBattleB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\EndorBattle\\EndorBattle_C",
         "EndorBattle_C",
         NULL,
         EndorBattleC_Init,
         NULL,
         EndorBattleC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\EndorBattle\\EndorBattle_D",
         "EndorBattle_D",
         NULL,
         EndorBattleD_Init,
         EndorBattleD_Reset,
         EndorBattleD_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\EndorBattle\\EndorBattle_Outro",
         "EndorBattle_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\EndorBattle\\EndorBattle_Status",
         "EndorBattle_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_vi\\EndorBattle\\EndorBattle_Art",
         "EndorBattle_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_Intro",
         "DeathStar2Battle_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_A",
         "DeathStar2Battle_A",
         NULL,
         DeathStar2BattleA_Init,
         NULL,
         DeathStar2BattleA_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_B",
         "DeathStar2Battle_B",
         NULL,
         DeathStar2BattleB_Init,
         NULL,
         DeathStar2BattleB_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_C",
         "DeathStar2Battle_C",
         NULL,
         DeathStar2BattleC_Init,
         NULL,
         DeathStar2BattleC_Update,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_D",
         "DeathStar2Battle_D",
         NULL,
         DeathStar2BattleD_Init,
         NULL,
         DeathStar2BattleD_Update,
         DeathStar2BattleD_AlwaysUpdate,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_E",
         "DeathStar2Battle_E",
         NULL,
         DeathStar2BattleFire_Init,
         NULL,
         DeathStar2BattleFire_Update,
         NULL,
         DeathStar2BattleFire_Draw,
         DeathStar2BattleFire_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_F",
         "DeathStar2Battle_F",
         NULL,
         DeathStar2BattleFire_Init,
         NULL,
         DeathStar2BattleFire_Update,
         NULL,
         DeathStar2BattleFire_Draw,
         DeathStar2BattleFire_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_G",
         "DeathStar2Battle_G",
         NULL,
         DeathStar2BattleFire_Init,
         NULL,
         DeathStar2BattleFire_Update,
         NULL,
         DeathStar2BattleFire_Draw,
         DeathStar2BattleFire_Panel,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_Midtro",
         "DeathStar2Battle_Midtro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_Outro",
         "DeathStar2Battle_Outro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_Status",
         "DeathStar2Battle_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_vi\\DeathStar2Battle\\DeathStar2Battle_Art",
         "DeathStar2Battle_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x2e},
         "episode_vi\\EmperorFight\\EmperorFight_Intro",
         "EmperorFight_Intro",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\EmperorFight\\EmperorFight_A",
         "EmperorFight_A",
         NULL,
         EmperorA_Init,
         EmperorA_Reset,
         EmperorA_Update,
         NULL,
         NULL,
         EmperorA_Panel,
         LEVEL_DEFAULTS},
        {-1, {0xe}, "episode_vi\\EmperorFight\\EmperorFight_B", "EmperorFight_B", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\EmperorFight\\EmperorFight_Status",
         "EmperorFight_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40e},
         "episode_vi\\EmperorFight\\EmperorFight_Art",
         "EmperorFight_Art",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_vi\\Ending\\Episode6Ending_A", "Episode6Ending_A", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x2e}, "episode_vi\\Ending\\Episode6Ending_A", "Episode6Ending_B", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\E6CharacterBonus\\E6CharacterBonus_A",
         "E6CharacterBonus_A",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\E6CharacterBonus\\E6CharacterBonus_Status",
         "E6CharacterBonus_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0xe},
         "episode_vi\\E6VehicleBonus\\E6VehicleBonus_A",
         "E6VehicleBonus_A",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1,
         {0x40},
         "episode_vi\\E6VehicleBonus\\E6VehicleBonus_Status",
         "E6VehicleBonus_Status",
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         NULL,
         LEVEL_DEFAULTS},
        {-1, {0xe}, "Bonus\\Bonus_A", "Bonus_A", NULL, BonusA_Init, NULL, BonusA_Update, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x40}, "Bonus\\Bonus_Status", "Bonus_Status", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0xe}, "Map\\Map", "Map", NULL, Map_Init, Map_Reset, Map_Update, NULL, Map_Draw, Map_Panel, LEVEL_DEFAULTS},
        {-1, {0x4}, "titles", "titles", NULL, Titles_Init, NULL, Titles_Update, NULL, Titles_Draw, NULL, LEVEL_DEFAULTS},
        {-1, {0}, "credits", "credits", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
        {-1, {0x4}, "status", "status", NULL, NULL, NULL, NULL, NULL, NULL, NULL, LEVEL_DEFAULTS},
    };
}

extern "C" {
    int Level = 177;
}

extern "C" {
    int new_level = -1;
}

extern "C" {
    int LastLData = -1;
}

extern "C" {
    int g_unk0064bb64 = -1;
}

extern "C" {
    int g_unk0064bb68 = -1;
}

extern "C" {
    volatile int level_already_loaded = -1; // shared with the thread that loads levels; saga-pc declares it so
}

extern "C" {
    int g_unk0064bb70 = 1;
}

extern "C" {
    AREA_DATA AData[AREA_COUNT] = {
        {g_unk0064640c, "episode_iv\\blockaderunner", "blockaderunner", "e4_01", "control_e4_1", "mini_cam_e4_1", 502, 400, "lock_4_1",
         0.16f, NULL, 144, 16},
        {g_unk0064644c, "episode_iv\\Tatooine", "Tatooine", "e4_02", "control_e4_2", "mini_cam_e4_2", 503, 405, "lock_4_2", 0.0f, NULL, 141,
         16},
        {g_unk006464c4, "episode_iv\\MosEisley", "MosEisley", "e4_03", "control_e4_3", "mini_cam_e4_3", 504, 410, "lock_4_3", -0.02f, NULL,
         147, 16},
        {g_unk006464dc, "episode_iv\\DeathStarRescue", "DeathStarRescue", "e4_04", "control_e4_4", "mini_cam_e4_4", 505, 415, "lock_4_4",
         0.16f, NULL, 36, 16},
        {g_unk006464f0, "episode_iv\\DeathStarEscape", "DeathStarEscape", "e4_05", "control_e4_5", "mini_cam_e4_5", 506, 420, "lock_4_5",
         0.025f, NULL, 145, 16},
        {g_unk00646504, "episode_iv\\DeathStarBattle", "DeathStarBattle", "e4_06", "control_e4_6", "mini_cam_e4_6", 507, 425, "lock_4_6",
         0.165f, NULL, 139, 49},
        {g_unk0064655c, "episode_iv\\ending", "ending", NULL, NULL, NULL, -1, -1, NULL, 0.0f, NULL, -1, 2},
        {g_unk00646560, "episode_iv\\e4characterbonus", "e4characterbonus", NULL, NULL, NULL, 508, 512, "lock_4_7", 0.0f, NULL, -1, 4},
        {g_unk00646568, "episode_iv\\e4vehiclebonus", "e4vehiclebonus", "e4_07", NULL, NULL, 509, 515, "lock_4_7", 0.0f, NULL, -1, 13},
        {g_unk00646570, "episode_v\\HothBattle", "HothBattle", "e5_01", "control_e5_1", "mini_cam_e5_1", 522, 430, "lock_5_1", 0.0f, NULL,
         143, 17},
        {g_unk0064658c, "episode_v\\HothEscape", "HothEscape", "e5_02", "control_e5_2", "mini_cam_e5_2", 523, 435, "lock_5_2", 0.01f, NULL,
         146, 16},
        {g_unk006465a0, "episode_v\\AsteroidChase", "AsteroidChase", "e5_03", "control_e5_3", "mini_cam_e5_3", 524, 440, "lock_5_3",
         0.1825f, NULL, 140, 49},
        {g_unk006465d0, "episode_v\\Dagobah", "Dagobah", "e5_04", "control_e5_4", "mini_cam_e5_4", 525, 445, "lock_5_4", 0.165f, NULL, 37,
         16},
        {g_unk00646608, "episode_v\\CloudCityTrap", "CloudCityTrap", "e5_05", "control_e5_5", "mini_cam_e5_5", 527, 455, "lock_5_5", 0.1f,
         NULL, 150, 16},
        {g_unk006465e4, "episode_v\\CloudCityEscape", "CloudCityEscape", "e5_06", "control_e5_6", "mini_cam_e5_6", 526, 450, "lock_5_6",
         0.0125f, NULL, 135, 16},
        {g_unk00646618, "episode_v\\ending", "ending", NULL, NULL, NULL, -1, -1, NULL, 0.0f, NULL, -1, 2},
        {g_unk0064661c, "episode_v\\e5characterbonus", "e5characterbonus", NULL, NULL, NULL, 528, 532, "lock_5_7", 0.0f, NULL, -1, 4},
        {g_unk00646624, "episode_v\\e5vehiclebonus", "e5vehiclebonus", "e5_07", NULL, NULL, 529, 535, "lock_5_7", 0.0f, NULL, -1, 13},
        {g_unk0064662c, "episode_vi\\JabbasPalace", "JabbasPalace", "e6_01", "control_e6_1", "mini_cam_e6_1", 542, 460, "lock_6_1", 0.01f,
         NULL, 149, 16},
        {g_unk00646650, "episode_vi\\SarlaccPit", "SarlaccPit", "e6_02", "control_e6_2", "mini_cam_e6_2", 543, 465, "lock_6_2", 0.01f, NULL,
         148, 16},
        {g_unk00646678, "episode_vi\\SpeederChase", "SpeederChase", "e6_03", "control_e6_3", "mini_cam_e6_3", 544, 470, "lock_6_3", 0.165f,
         NULL, 151, 24},
        {g_unk00646680, "episode_vi\\EndorBattle", "EndorBattle", "e6_04", "control_e6_4", "mini_cam_e6_4", 545, 475, "lock_6_4", 0.01f,
         NULL, 142, 16},
        {g_unk006466b8, "episode_vi\\EmperorFight", "EmperorFight", "e6_05", "control_e6_5", "mini_cam_e6_5", 547, 485, "lock_6_5", 0.245f,
         NULL, 134, 16},
        {g_unk0064669c, "episode_vi\\DeathStar2Battle", "DeathStar2Battle", "e6_06", "control_e6_6", "mini_cam_e6_6", 546, 480, "lock_6_6",
         0.1825f, NULL, 38, 49},
        {g_unk006466d4, "episode_vi\\ending", "ending", NULL, NULL, NULL, -1, -1, NULL, 0.0f, NULL, -1, 2},
        {g_unk006466dc, "episode_vi\\e6characterbonus", "e6characterbonus", NULL, NULL, NULL, 548, 552, "lock_6_7", 0.0f, NULL, -1, 4},
        {g_unk006466e4, "episode_vi\\e6vehiclebonus", "e6vehiclebonus", "e6_07", NULL, NULL, 549, 555, "lock_6_7", 0.0f, NULL, -1, 13},
        {g_unk006466ec, "bonus", "bonus", "e7_01", NULL, NULL, 575, 490, NULL, 0.0f, NULL, -1, 12},
        {g_unk006466f4, "map", NULL, NULL, NULL, NULL, -1, -1, NULL, 0.0f, NULL, -1, 8},
    };
}

extern "C" {
    int Area = -1;
}

extern "C" {
    int Door_NextSock = -1;
}

extern "C" {
    float g_unk0064c7bc = 10.0f;
}

extern "C" {
    EPISODE_DATA EDataList[3] = {
        {500, 501, {0, 1, 2, 3, 4, 5, 6, 7, 8, -1, 0, 0, 8}},
        {520, 521, {9, 10, 11, 12, 13, 14, 15, 16, 17, -1, 0, 0, 9}},
        {540, 541, {18, 19, 20, 21, 22, 23, 24, 25, 26, -1, 0, 0, 10}},
    };
}

extern "C" {
    int AreaDataLoaded = 1;
}

extern "C" {
    float AreaCrawlSoundWaitTime = 20.0f;
}

extern "C" {
    float AreaCrawlMaximumTime = 45.0f;
}

extern "C" {
    int AreaCrawlMusicEnabled = 1;
}

extern "C" {
    float g_unk0064c818 = 0.745f;
}

extern "C" {
    float g_unk0064c81c = 0.4f;
}

extern "C" {
    WORLDINFO *WORLD = WorldInfo;
}

extern "C" {
    WORLDINFO *LWORLD = WorldInfo;
}

extern "C" {
    int g_unk0064c828 = 1;
}

extern "C" {
    unsigned char *RoomVisible = &RoomVisibility[1];
}

extern "C" {
    i16 g_unk0064c830[22] = {105, 106, 107, 108, 109, 110, -1, 111, 112, 113, 114, 115, -1, 116, 117, 118, 119, 120, 121, -1, -1, -1};
}
