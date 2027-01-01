// from saga-pc src/legogame/episodeV.cpp
#include "legogame/levels.h"

#include "legoapi/gamepads.h"
#include "legoapi/gizturret.h"
#include "legoapi/minitroopers.h"
#include "legogame/game.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/gizbombgen.h"
#include "legogame/creature.h"
#include "legogame/missions.h"
#include "legogame/panel.h"

#include <stdio.h>
#include <string.h>

extern "C" {
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/numath/nurand.h"

    extern float FRAMETIME;
    extern int HIGHGAMEOBJECT;

    void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char red, unsigned char green, unsigned char blue);
    GAMEOBJECT *GetNamedGameObject(AISYS *system, char *name);
    void CompleteLevel(WORLDINFO *world);
}

extern "C" {
    extern GAMEOBJECT *player;
    int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock);

    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);

    extern NUGSPLINE *g_unk03707ac0;
    extern NUVEC v000;
    extern int objhitobj_noimpactsfx;
    extern int objhitobj_nohurtsfx;
    extern int g_unk0066a380; /* no creatures are made */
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
NUHSPECIAL g_unk0370fd60[8] = {0};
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
    unsigned int turrets = 4;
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
        sprintf(name, "star%dturret%d", i / turrets + 1, i % turrets + 1);
        force = FindForceObject(world, name, NULL);
        if (force != NULL) {
            blowup = FindForceBlowUp(WORLD, force, NULL, NULL);
            if (blowup != NULL) {
                g_unk00669b10[melee.waves[0].remaining_count] = blowup;
                melee.waves[0].remaining_count++;
                turret = FindTurretByHSpecial(WORLD->turret_sys, &force->special, NULL);
                if (turret != NULL) {
                    turret->fire_interval = 0.5f;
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
    int group;
    int gone = 0;
    int i;
    if (g_unk006463b9 == 0 && MiniCutCam != 0) {
        g_unk006463b9 = 1;
    }
    if (g_unk006463b9 == 1 && MiniCutCam == 0) {
        for (i = 0; i < 16; i++) {
            turret = FindTurretByHSpecial(WORLD->turret_sys, &g_unk00669b10[i]->force->special, NULL);
            if (turret != NULL) {
                turret->fire_interval = 2.0f;
            }
        }
        g_unk006463b9 = 2;
    }
    for (i = 0, group = -1; i < 16; i++) {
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

/* A random number from 0 to max. */
#define RANDOM_FLOAT(max) ((NuFloatRand(&GAMERAND)) * (max))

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
    choice = RANDOM_FLOAT(4.0f);
    if (choice < 1.0f) {
        effect = 31;
    } else if (choice < 2.0f) {
        effect = 46;
    } else if (choice < 3.0f) {
        effect = 33;
    } else {
        effect = 34;
    }
    PointAlongSpline(g_unk03707ac0, fireSplinePos.along + RANDOM_FLOAT(0.1f), &point, &yaw, &pitch, 0);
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
                no_hurt = objhitobj_nohurtsfx;
                if (Player[i]->dead) {
                    fireSpeedScale = 0.2f;
                }
                AddVariableShotDebrisEffectTimed3(world->game_debris_sys->entries[112].effect, &nearest->position, &nearest->velocity, 40,
                                                  FRAMETIME, NULL, 0);
                objhitobj_nohurtsfx = 1;
                objhitobj_noimpactsfx = 1;
                ObjHitObj(NULL, Player[i], 1, 0);
                objhitobj_nohurtsfx = no_hurt;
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
        switch ((int)RANDOM_FLOAT(3.0f)) {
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
    u16 yaw = 0;
    u16 pitch = 0;
    NUVEC point = v000;
    NUVEC average;
    NUVEC delta;
    SPLINEPOS position;
    float distance;
    position = fireSplinePos;
    while (position.along > 0.0f) {
        NuMtxSetIdentity(&matrix);
        PointAlongSpline(g_unk03707ac0, position.along, &point, &yaw, &pitch, 0);
        AveragePlayerPos(&average, NULL);
        delta.x = average.x - position.position.x;
        delta.y = average.y - position.position.y;
        delta.z = average.z - position.position.z;
        distance = NuVecMagSqr(&delta);
        if (distance < g_unk006463bc) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[118].effect, &position.position, 33, FRAMETIME, pitch, yaw,
                                              0);
        }
        MoveSplinePosition(&position, -40.0f);
    }
    position = fireBackPos;
    while (position.along < fireSplinePos.along) {
        NuMtxSetIdentity(&matrix);
        PointAlongSpline(g_unk03707ac0, position.along, &point, &yaw, &pitch, 0);
        AveragePlayerPos(&average, NULL);
        delta.x = average.x - position.position.x;
        delta.y = average.y - position.position.y;
        delta.z = average.z - position.position.z;
        distance = NuVecMagSqr(&delta);
        if (distance < g_unk006463bc) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[118].effect, &position.position, 67, FRAMETIME, pitch, yaw,
                                              0);
        }
        MoveSplinePosition(&position, 40.0f);
    }
    position = fireBackPos;
    while (position.along > 0.0f) {
        NuMtxSetIdentity(&matrix);
        PointAlongSpline(g_unk03707ac0, position.along, &point, &yaw, &pitch, 0);
        AveragePlayerPos(&average, NULL);
        delta.x = average.x - position.position.x;
        delta.y = average.y - position.position.y;
        delta.z = average.z - position.position.z;
        distance = NuVecMagSqr(&delta);
        if (distance < g_unk006463bc) {
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[118].effect, &position.position, 33, FRAMETIME, pitch, yaw,
                                              0);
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
            nearest = NULL;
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
