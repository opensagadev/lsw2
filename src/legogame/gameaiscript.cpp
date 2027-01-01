// from saga-pc src/legogame/gameaiscript.cpp
#include "legoapi/gameobject.h"
#include "gameapi/gamelib/apiobject.h"
#include "legogame/game_obj.h"
#include "legoapi/world.h"
#include "legoapi/fx.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizmo.h"
#include "legoapi/gizturret.h"
#include "legoapi/areas.h"
#include "legoapi/cutscenes.h"
#include "legoapi/edsplines.h"
#include "legoapi/gameanim.h"
#include "legoapi/levels.h"
#include "legoapi/obstacles.h"
#include "legoapi/parts.h"
#include "legoapi/surfaces.h"
#include "legoapi/utilities.h"
#include "legoapi/zipups.h"
#include "legogame/creature.h"
#include "legogame/aitrigger.h"
#include "legogame/cable.h"
#include "legogame/game.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/hint.h"
#include "legogame/missions.h"
#include "legogame/motion.h"
#include "legogame/move.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"

#include <stdio.h>
#include <string.h>

extern "C" {
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nurand.h"

    extern LEVELCHARACTERTYPEID *LevelCharacterTypeIDFn;
    extern LEVELCHARACTERGLOBALID *LevelCharacterGlobalIDFn;
    void SetAnimTimeRandom(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet);
    void ClearPlayerContext(GAMEOBJECT *object, int unknown);
    void ResetPlayerContexts(PLAYERPACKET *player);
    int TagCharacter(GAMEOBJECT *object, GAMEOBJECT *target);
    void SetPlayer(void);
    int IsSRHacked3(void);
    int PlayRepeatSfx(char *name, int unknown, float start_delay, char count, float repeat_delay, NUVEC *position);
    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);
    void SetForceBack(GAMEOBJECT *object, NUVEC *position, float radius, int type);
    void ResetForceBack(void);
    extern float ObstacleCamTime;
    extern float ObstacleCamEnd;
    extern float ObstacleCamBlendOutTime;
    void RegisterTakeOverObject(GAMEOBJECT *object);
    void SetLevPickupFlag(int pickup);
    void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char red, unsigned char green, unsigned char blue);
    void AddMiscPickups(NUVEC *position, int unknown, int value, int torpedoes);
    void NuLgtLaser(int type, float sizew, float sizel, float sizewab, NUVEC *origin, NUVEC *direction, unsigned int colour, float endw,
                    float distance);
    void AddLevelSfx(WORLDINFO *world, NUVEC *position, char *name, int unknown);
    extern int lightning_type;
    extern float lightning_sizew[2];
    extern float lightning_sizel[2];
    extern float lightning_sizewab[2];
    extern unsigned int lightning_col[2];
    extern float lightning_endw[2];
    extern unsigned char LevPickup[128];
    extern float Fade;
    int isHothBattleWaveCreature(GAMEOBJECT *object);
    unsigned char GetRandomMapType(void);
    void PlayJumpSfx(GAMEOBJECT *object, int type);
    void SetWeaponOut(GAMEOBJECT *object);
}

int Action_EngageOpponent(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed);
unsigned int ParseAIPathCnxFlag(char *name);
void FindForcePushTarget(GAMEOBJECT *object, int unknown_1, int unknown_2);

void ForceLightning_Origin(GAMEOBJECT *object, NUVEC *left, NUVEC *right);

extern "C" GAMEOBJECT *GetNamedGameObject(AISYS *system, char *name) {
    APIOBJECT *found;

    if (GetNamedAPIObjectFn != NULL) {
        found = GetNamedAPIObjectFn(system, name);
        if (found != NULL) {
            return (GAMEOBJECT *)found->objptr;
        }
    }
    return NULL;
}

extern "C" {
    float debug_condition = 2.0f;
}
float g_unk006457ec = 1.5f;
float g_unk006457f0 = 1.5f;
float g_unk006457f4 = 0.5f;
float g_unk006457f8 = 100.0f;
float guided_speed = 30.0f;
float guided_life = 8.0f;
float guided_start_time = 0.5f;
int guided_rotate_speed = 240000;
float test_missile_scale = 8.0f;
NUVEC g_unk00645810 = {0.0f, 0.0f, 1.0f};
static int g_unk00669afc;
extern "C" {
    NUGSPLINE *g_unk00669b00;
}

static int PartyMemberInWay(GAMEOBJECT *object, GAMEOBJECT *opponent) {
    NUVEC difference;
    NUVEC direction;
    float target_distance;
    float radius;
    int index;

    if ((object->flags_1f8 & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL)) != 0) {
        return 0;
    }
    target_distance = NuVecDistSqr(&opponent->collision_position, &object->collision_position, &difference);
    NuVecScale(&direction, &difference, NuFdiv(1.0f, NuFsqrt(target_distance)));
    for (index = 0; index < 8; index++) {
        if (Player[index] != NULL && (Player[index]->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
            (Player[index]->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && Player[index] != object && Player[index] != opponent) {
            if (NuVecDistSqr(&object->collision_position, &Player[index]->collision_position, &difference) < target_distance) {
                radius = Player[index]->bounds_radius + 0.125f;
                if (LineIntersectSphere(&object->collision_position, &direction, &Player[index]->collision_position, radius * radius,
                                        NULL) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Takes one of the locators that is seen (or is not) and near enough out of the list. */
AILOCATOR *LocalGetRandomLocator(AILOCATOR **locators, int count, float clip_radius, NUVEC *position, float max_distance,
                                 int outside_camera) {
    int candidate_count = 0;
    AILOCATOR *result = NULL;
    int candidates[32];
    NUVEC delta;
    int selected;
    int i;

    if (count > 32) {
        count = 32;
    }
    for (i = 0; i < count; i++) {
        if (locators[i] != NULL) {
            if (outside_camera != 0) {
                if (NuCameraClipTestSphere(&locators[i]->pos, 0.0f, &numtx_identity) != 0) {
                    continue;
                }
            } else if (clip_radius > 0.0f && NuCameraClipTestSphere(&locators[i]->pos, clip_radius, &numtx_identity) == 0) {
                continue;
            }
            if (max_distance == 1000000000.0f || NuVecDistSqr(position, &locators[i]->pos, &delta) < max_distance * max_distance) {
                candidates[candidate_count++] = i;
            }
        }
    }
    if (candidate_count != 0) {
        selected = candidates[NuRandInt() % candidate_count];
        result = locators[selected];
        locators[selected] = NULL;
    }
    return result;
}

/* Takes the locator nearest to a position that is seen (or is not) out of the list. */
static AILOCATOR *LocalGetNearestLocator(AILOCATOR **locators, int count, float clip_radius, NUVEC *position, float max_distance,
                                         int outside_camera) {
    float nearest_distance;
    float distance;
    int candidates[32];
    int candidate_count = 0;
    int nearest = -1;
    int i;
    NUVEC delta;
    AILOCATOR *result = NULL;

    if (max_distance == 1000000000.0f) {
        nearest_distance = 1000000000.0f;
    } else {
        nearest_distance = max_distance * max_distance;
    }
    if (count > 32) {
        count = 32;
    }
    for (i = 0; i < count; i++) {
        if (locators[i] != NULL) {
            if (outside_camera != 0) {
                if (NuCameraClipTestSphere(&locators[i]->pos, 0.0f, &numtx_identity) == 0) {
                    candidates[candidate_count++] = i;
                }
            } else if (clip_radius > 0.0f) {
                if (NuCameraClipTestSphere(&locators[i]->pos, clip_radius, &numtx_identity) != 0) {
                    candidates[candidate_count++] = i;
                }
            } else {
                candidates[candidate_count++] = i;
            }
        }
    }
    if (candidate_count != 0) {
        for (i = 0; i < candidate_count; i++) {
            distance = NuVecDistSqr(position, &locators[candidates[i]]->pos, &delta);
            if (distance < nearest_distance) {
                nearest_distance = distance;
                nearest = i;
            }
        }
        if (nearest != -1) {
            result = locators[candidates[nearest]];
            locators[candidates[nearest]] = NULL;
        }
    }
    return result;
}

/* Gives back the locators of characters that are gone or have another one now. */
void AILocatorGroup_CheckLocatorsStillAssigned(AILOCATORGROUP *group) {
    GAMEOBJECT *object;
    int i;

    if (group != NULL) {
        for (i = 0; i < group->count; i++) {
            if (group->owners[i] != 0xff) {
                if (group->owners[i] < HIGHGAMEOBJECT) {
                    object = &Obj[group->owners[i]];
                    if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) == 0 || (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) == 0 ||
                        (object->dead != 0 && !(object->invulnerable_timer > 0.0f)) || object->ai_packet.locator != group->locators[i]) {
                        group->owners[i] = 0xff;
                    }
                } else {
                    group->owners[i] = 0xff;
                }
            }
        }
    }
}

/* Gives the object the free locator nearest to the position. */
static void FUN_0044e600(AILOCATORGROUP *group, GAMEOBJECT *object, float max_range, NUVEC *position, float clip_radius) {
    float best_distance = 1000000000.0f;
    int best = -1;
    NUVEC delta;
    float distance;
    int i;

    if (group != NULL && object != NULL) {
        if (max_range > 0.0f) {
            best_distance = max_range * max_range;
        }
        AILocatorGroup_CheckLocatorsStillAssigned(group);
        for (i = 0; i < group->count; i++) {
            if (group->owners[i] == 0xff &&
                (clip_radius == 0.0f || NuCameraClipTestSphere(&group->locators[i]->pos, clip_radius, &numtx_identity) != 0)) {
                distance = NuVecDistSqr(position, &group->locators[i]->pos, &delta);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = i;
                }
            }
        }
        if (best != -1) {
            object->ai_packet.locator = group->locators[best];
            group->owners[best] = object->object_id;
        }
    }
}

/* Gives the object the free locator furthest from the position, or from both. */
static void FUN_0044e700(AILOCATORGROUP *group, GAMEOBJECT *object, float max_range, NUVEC *position, NUVEC *other_position,
                         float clip_radius) {
    float best_distance = 0.0f;
    int best = -1;
    NUVEC delta;
    float distance;
    float other_distance;
    int i;

    if (group != NULL && object != NULL) {
        AILocatorGroup_CheckLocatorsStillAssigned(group);
        for (i = 0; i < group->count; i++) {
            if (group->owners[i] == 0xff &&
                (clip_radius == 0.0f || NuCameraClipTestSphere(&group->locators[i]->pos, clip_radius, &numtx_identity) != 0)) {
                distance = NuVecDistSqr(position, &group->locators[i]->pos, &delta);
                if (distance > best_distance) {
                    if (other_position != NULL) {
                        other_distance = NuVecDistSqr(other_position, &group->locators[i]->pos, &delta);
                        if (other_distance > best_distance) {
                            if (other_distance < distance) {
                                distance = other_distance;
                            }
                            if (max_range == 0.0f || max_range * max_range > distance) {
                                best_distance = distance;
                                best = i;
                            }
                        }
                    } else if (max_range == 0.0f || max_range * max_range > distance) {
                        best_distance = distance;
                        best = i;
                    }
                }
            }
        }
        if (best != -1) {
            object->ai_packet.locator = group->locators[best];
            group->owners[best] = object->object_id;
        }
    }
}

/* Gives the object the locator after the one it has. */
static void FUN_0044e8a0(AILOCATORGROUP *group, GAMEOBJECT *object, int only_free) {
    int index = -1;
    int found;
    int start;
    int i;
    int next;

    if (group != NULL && object != NULL) {
        if (object->ai_packet.locator != NULL) {
            for (i = 0; i < group->count && index == -1; i++) {
                if (NuStrICmp(object->ai_packet.locator->name, group->locators[i]->name) == 0) {
                    index = i + 1;
                }
            }
        }
        if (index == -1) {
            index = (int)(qrand() * (1.0f / 65535.0f)) * group->count;
        }
        if (only_free == 1) {
            start = index;
            found = -1;
            next = index;
            AILocatorGroup_CheckLocatorsStillAssigned(group);
            while (found == -1) {
                if (group->owners[next] == 0xff) {
                    found = next;
                    index = next;
                } else {
                    next++;
                    if (next >= group->count) {
                        next = 0;
                    }
                    if (start == next) {
                        return;
                    }
                }
            }
        }
        object->ai_packet.locator = group->locators[index];
        group->owners[index] = object->object_id;
    }
}

/* Gives the object any free locator near the position. */
static void FUN_0044e990(AILOCATORGROUP *group, GAMEOBJECT *object, float max_range, NUVEC *position, float clip_radius) {
    float range_squared = 1000000000.0f;
    int candidate_count;
    int selected;
    NUVEC delta;
    int i;

    if (group != NULL && object != NULL) {
        if (max_range > 0.0f) {
            range_squared = max_range * max_range;
        }
        AILocatorGroup_CheckLocatorsStillAssigned(group);
        candidate_count = 0;
        for (i = 0; i < group->count; i++) {
            if (group->owners[i] == 0xff &&
                (clip_radius == 0.0f || NuCameraClipTestSphere(&group->locators[i]->pos, clip_radius, &numtx_identity) != 0) &&
                NuVecDistSqr(position, &group->locators[i]->pos, &delta) <= range_squared) {
                candidate_count++;
            }
        }
        if (candidate_count != 0) {
            selected = qrand() / (0xffff / candidate_count + 1);
            candidate_count = 0;
            for (i = 0; i < group->count; i++) {
                if (group->owners[i] == 0xff && NuVecDistSqr(&object->position, &group->locators[i]->pos, &delta) <= range_squared) {
                    if (selected == candidate_count) {
                        object->ai_packet.locator = group->locators[i];
                        group->owners[i] = object->object_id;
                        return;
                    }
                    candidate_count++;
                }
            }
        }
    }
}

float Condition_GlynTest(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return 1.0f;
}

float Condition_Debug(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return debug_condition;
}

float Condition_Active(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->state == AIPACKET_RESET_ACTIVE) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_GotBlaster(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->character_data != NULL &&
        (((CHARACTERDATA *)packet->apiobj->character_data)->model_flags & CHARACTER_MODEL_BLASTER) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_DoorLocked(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((OBSTACLE *)argument)->locked) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_DoorOpened(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((OBSTACLE *)argument)->anim_state == 2) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_DoorClosed(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && GameAnimSet_GetState(((OBSTACLE *)argument)->anim_set) == 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_DoorOpenedByPlayer(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((OBSTACLE *)argument)->anim_state == 2 && ((OBSTACLE *)argument)->opened_by == player) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_ObstacleAtStart(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && Obstacle_AtStart((OBSTACLE *)argument) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_ObstacleFinishedInit(AISYS *system, char *name) {
    return Obstacle_Find(WORLD, name);
}

float Condition_ObstacleFinished(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && Obstacle_Finished((OBSTACLE *)argument) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_ObstacleChainPhase(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((OBSTACLE *)argument)->chain != -1) {
        return (float)ObstacleChain_GetPhase(WORLD, ((OBSTACLE *)argument)->chain) + 1.0f;
    }
    return -1.0f;
}

float Condition_ObstacleVisible(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((OBSTACLE *)argument)->invisible) {
        return 0.0f;
    }
    return 1.0f;
}

void *Condition_IsVisibleInit(AISYS *system, char *name) {
    return name;
}

float Condition_IsVisible(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    NUHSPECIAL special;
    memset(&special, 0, sizeof(special));
    NuSpecialFind(WORLD->current_gscn, &special, (char *)argument, 1);
    if (NuSpecialExistsFn(&special) != 0) {
        return (float)NuSpecialGetVisibilityFn(&special);
    }
    return 0.0f;
}

static int GameObjUsingForce(GAMEOBJECT *object, GIZFORCE *force) {
    if (object != NULL && object->player.gizforce_target != NULL && object->player.gizforce_target->being_used) {
        if (force == NULL) {
            return 1;
        }
        if (force->group != NULL) {
            int index;
            for (index = 0; index < force->group->count; ++index) {
                if (object->player.gizforce_target == force->group->forces[index]) {
                    return 1;
                }
            }
        } else if (object->player.gizforce_target == force) {
            return 1;
        }
    }
    return 0;
}

float Condition_ObstaclePlaying(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && GameAnimSet_Playing(((OBSTACLE *)argument)->anim_set) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_MySet(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        return ((GAMEOBJECT *)packet->apiobj->objptr)->creature_set;
    }
    return 0.0f;
}

void *Condition_UsingForceInit(AISYS *system, char *name) {
    return FindForceObject(WORLD, name, 0);
}

float Condition_UsingForce(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && GameObjUsingForce((GAMEOBJECT *)packet->apiobj->objptr, (GIZFORCE *)argument)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_ForcePushing(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL) {
        if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
            return 0.0f;
        }
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }
    if (object != NULL && object->player.character_context == CHARACTER_CONTEXT_FORCE_PUSH) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_TurretAliveInit(AISYS *system, char *name) {
    return FindTurret(WORLD->turret_sys, name);
}

float Condition_TurretAlive(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && !((GIZTURRET *)argument)->destroyed) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_CategoryIsInit(AISYS *system, char *name) {
    int index;
    if (name != NULL && system != NULL) {
        for (index = 0; index < CHARCATEGORYCOUNT; ++index) {
            if (NuStrICmp(CharCategory[index].name, name) == 0) {
                return (void *)index;
            }
        }
    }
    return (void *)-1;
}

float Condition_CategoryIs(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if ((int)argument != -1 && packet != NULL && packet->apiobj != NULL && IsCategory((GAMEOBJECT *)packet->apiobj, (int)argument) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_PlayerCategoryIs(AISYS *unused0, AISCRIPTPROCESS *unused1, AIPACKET *unused2, char *unused3, void *argument) {
    const int category = (int)argument;
    if (category != -1 && player != NULL && IsCategory(player, category) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmAPartyCharacter(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->player_id != -1) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmA(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL &&
        ((GAMEOBJECT *)packet->apiobj->objptr)->id == (int)argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OpponentIsA(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->opponent != NULL && ((GAMEOBJECT *)packet->opponent->objptr) != NULL &&
        ((GAMEOBJECT *)packet->opponent->objptr)->id == (int)argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OpponentIsAThreat(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL) {
        return (float)packet->opponent_is_threat;
    }
    return 0.0f;
}

float Condition_CanFightLikeAJedi(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL &&
        CanFightLikeAJedi((GAMEOBJECT *)packet->apiobj) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmAGoody(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && (packet->apiobj->flags & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL)) == 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmABaddy(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && (packet->apiobj->flags & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_GOODIE_BADDIE)) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmANeutral(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && (packet->apiobj->flags & APIOBJECT_SIDE_NEUTRAL) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmAGoodieBaddie(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && (packet->apiobj->flags & APIOBJECT_SIDE_GOODIE_BADDIE) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_EitherPlayerIs(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (system != NULL && argument != NULL && (system->player == argument || system->player2 == argument)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_Player1Is(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (system != NULL && argument != NULL && system->player == argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_Player2Is(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (system != NULL && argument != NULL && system->player2 == argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IAmPlayer2(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        GAMEOBJECT *current = player;
        GAMEOBJECT *first = Player[0];
        if (current == first) {
            if (((GAMEOBJECT *)packet->apiobj->objptr) == Player[1]) {
                return 1.0f;
            }
        } else if (current == Player[1] && ((GAMEOBJECT *)packet->apiobj->objptr) == first) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_PlayerUsingForce(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (GameObjUsingForce(player, (GIZFORCE *)argument)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_PlayerDeflectingPart(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (player != NULL && player->player.force_part != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

static int GameObjPullingLever(GAMEOBJECT *object, char *name) {
    if (object != NULL && object->player.character_context == CHARACTER_CONTEXT_INTERFACE && object->player.obstacle != NULL &&
        (object->player.obstacle->flags & OBSTACLE_LEVER) != 0 && (name == NULL || NuStrICmp(object->player.obstacle->name, name) == 0)) {
        return 1;
    }
    return 0;
}

float Condition_EitherPlayerPullingLever(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (GameObjPullingLever(player, name)) {
        return 1.0f;
    }
    if (GameObjPullingLever(player2, name)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_EitherPlayerUsingLock(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    OBSTACLE *obstacle = (OBSTACLE *)argument;
    if ((player->player.character_context == CHARACTER_CONTEXT_INTERFACE && player->player.obstacle == obstacle) ||
        (player2 != NULL && player2->player.character_context == CHARACTER_CONTEXT_INTERFACE && player2->player.obstacle == obstacle) ||
        (obstacle != NULL && obstacle->being_used)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_EitherPlayerWearingHelmet(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if ((player != NULL &&
         (player->helmet == HELMET_STORMTROOPER ||
          (player->player.character_context == CHARACTER_CONTEXT_INTERFACE && (player->player.obstacle->flags & OBSTACLE_LEVER) != 0 &&
           player->player.obstacle != NULL && (player->player.obstacle->flags & OBSTACLE_HELMET) != 0 &&
           player->player.obstacle->helmet == HELMET_STORMTROOPER))) ||
        (player2 != NULL &&
         (player2->helmet == HELMET_STORMTROOPER ||
          (player2->player.character_context == CHARACTER_CONTEXT_INTERFACE && (player2->player.obstacle->flags & OBSTACLE_LEVER) != 0 &&
           player2->player.obstacle != NULL && (player2->player.obstacle->flags & OBSTACLE_HELMET) != 0 &&
           player2->player.obstacle->helmet == HELMET_STORMTROOPER)))) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_EitherPlayerUsingForce(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (GameObjUsingForce(player, (GIZFORCE *)argument) != 0) {
        return 1.0f;
    }
    if (GameObjUsingForce(player2, (GIZFORCE *)argument) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_ForceBeingUsed(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((GIZFORCE *)argument)->being_used) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_ForceComplete(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((GIZFORCE *)argument)->complete) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_ForceFinished(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((GIZFORCE *)argument)->finished) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_BuildItCompleteInit(AISYS *system, char *name) {
    return BuildIt_Find(WORLD, name);
}

float Condition_BuildItComplete(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && ((GIZBUILDIT *)argument)->complete) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_IsAlive(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    APIOBJECT *object = (APIOBJECT *)argument;
    GAMEOBJECT *member;
    int index;
    int count;
    if (object != NULL) {
        if (object->ai->group != NULL) {
            count = object->ai->group->nmembers;
            for (index = 0; index < count; ++index) {
                if (object->ai->group->members[index] != NULL &&
                    (((GAMEOBJECT *)object->ai->group->members[index])->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                    (((GAMEOBJECT *)object->ai->group->members[index])->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 &&
                    ((GAMEOBJECT *)object->ai->group->members[index])->dead == 0) {
                    return 1.0f;
                }
            }
        } else {
            member = (GAMEOBJECT *)object;
            if ((member->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && member->dead == 0) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

float Condition_AIOverrideControl(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    APIOBJECT *object = (APIOBJECT *)argument;
    if (object == NULL && packet != NULL) {
        object = packet->apiobj;
    }
    if (object != NULL && object->ai_override_control) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_IsOnScreenInit(AISYS *system, char *name) {
    if (name != NULL && GetNamedAPIObjectFn != NULL) {
        return GetNamedAPIObjectFn(system, name);
    }
    return NULL;
}

float Condition_IsOnScreen(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    APIOBJECT *object = (APIOBJECT *)argument;
    if (object == NULL && packet != NULL) {
        object = packet->apiobj;
    }
    if (object != NULL && object->drawn) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OffScreenTimer(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL) {
        object = packet != NULL && packet->apiobj != NULL ? ((GAMEOBJECT *)packet->apiobj->objptr) : NULL;
    }
    if (object != NULL) {
        return object->offscreen_time;
    }
    return 0.0f;
}

float Condition_PlayerOnGround(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (player != NULL && (player->ground_flags != 0 || player->previous_ground_flags != 0)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OnGround(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object;
    if (packet != NULL && packet->apiobj != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
        if (object != NULL && (object->ground_flags != 0 || object->previous_ground_flags != 0)) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_BeenAlerted(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        if (((GAMEOBJECT *)packet->apiobj->objptr)->alert_target != NULL) {
            return 1.0f;
        }
        return 0.0f;
    }
    return 0.0f;
}

float Condition_PlayerOnObject(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int platform = (int)argument;
    if (player != NULL && platform != -1 && (player->ground_flags != 0 || player->previous_ground_flags != 0) &&
        player->supporting_platform_id == platform &&
        player->position.y >= CurrentTerrain->platforms[player->supporting_platform_id].scene_object->_31) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_OnObjectInit(AISYS *system, char *name) {
    NUHSPECIAL special;
    if (CurrentTerrain != NULL) {
        if (NuSpecialFind(WORLD->current_gscn, &special, name, 1) != 0) {
            return (void *)FindPlatInst(NuSpecialGetInstanceix(&special));
        }
    }
    return (void *)-1;
}

float Condition_EitherPlayerOnObject(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int platform = (int)argument;
    if (player != NULL && platform != -1 && (player->ground_flags != 0 || player->previous_ground_flags != 0) &&
        player->supporting_platform_id == platform &&
        player->position.y >= CurrentTerrain->platforms[player->supporting_platform_id].scene_object->_31) {
        return 1.0f;
    }
    if (player2 != NULL && platform != -1 && (player2->ground_flags != 0 || player2->previous_ground_flags != 0) &&
        player2->supporting_platform_id == platform &&
        player2->position.y >= CurrentTerrain->platforms[player2->supporting_platform_id].scene_object->_31) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OnObject(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
        int platform = (int)argument;
        if (object != NULL && platform != -1 && (object->ground_flags != 0 || object->previous_ground_flags != 0) &&
            object->supporting_platform_id == platform &&
            object->position.y >= CurrentTerrain->platforms[object->supporting_platform_id].scene_object->_31) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_OnSameObjectAsPlayer(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && player != NULL) {
        GAMEOBJECT *object = ((GAMEOBJECT *)packet->apiobj->objptr);
        if ((object->ground_flags != 0 || object->previous_ground_flags != 0) &&
            (player->ground_flags != 0 || player->previous_ground_flags != 0) && object->supporting_platform_id != -1 &&
            object->supporting_platform_id == player->supporting_platform_id) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_SpawnCount(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL) {
        return (float)packet->n_times_spawned;
    }
    return 0.0f;
}

float Condition_BehindCamera(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        GAMEOBJECT *object = ((GAMEOBJECT *)packet->apiobj->objptr);
        if (object != NULL) {
            NUVEC difference;
            NuVecSub(&difference, &object->collision_position, &GameCam->position);
            if (GameCam->dir.x * difference.x + GameCam->dir.y * difference.y + GameCam->dir.z * difference.z < 0.0f) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

void *Condition_LocatorOnScreenInit(AISYS *system, char *name) {
    return AIPathFindLocator(system, name);
}

float Condition_LocatorOnScreen(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    AILOCATOR *locator = (AILOCATOR *)argument;
    if (locator == NULL && packet != NULL) {
        locator = packet->locator;
    }
    if (locator != NULL && NuCameraClipTestSphere(&locator->pos, 0.0f, &numtx_identity) == 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_Blocking(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (object != NULL && (object->player.character_context == 12 || object->player.character_context == 25)) {
            return 1.0f;
        }
    }
    return 0.0f;
}

void *Condition_OffScreenTimerInit(AISYS *system, char *name) {
    if (name != NULL) {
        return GetNamedGameObject(system, name);
    }
    return NULL;
}

float Condition_BeenHit(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL && packet != NULL && packet->apiobj != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }
    if (object != NULL) {
        if (object->vehicle_hit_timer > 0.0f || (object->portal_flags & APIOBJECT_BEEN_HIT) != 0) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_HoverPhase(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        return (float)((GAMEOBJECT *)packet->apiobj->objptr)->player.jump_variant_state;
    }
    return 0.0f;
}

float Condition_HitPoints(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
    }
    if (object != NULL) {
        return (float)(int)object->current_hp;
    }
    return 0.0f;
}

float Condition_CollidingWithOpponent(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->opponent != NULL && packet->apiobj != NULL &&
        (packet->opponent->collision_identity_mask & packet->apiobj->collision_contact_mask) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_YPos(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL && packet != NULL && packet->apiobj != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }
    if (object != NULL) {
        return object->collision_position.y;
    }
    return 0.0f;
}

void *Condition_IsSetAliveInit(AISYS *system, char *name) {
    if (name != NULL) {
        int set = NuAToI(name);
        if (set > 0 && set <= 16) {
            return (void *)set;
        }
    }
    return NULL;
}

float Condition_IsSetAlive(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && aicreature_sets_alive[(int)argument - 1] != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_NumInSetAlive(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL) {
        return aicreature_sets_alive[(int)argument - 1];
    }
    return 0.0f;
}

float Condition_Context(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        return (float)(int)((GAMEOBJECT *)packet->apiobj->objptr)->player.character_context;
    }
    return -1.0f;
}

void *Condition_InContextInit(AISYS *system, char *name) {
    if (NuStrICmp(name, "DEACTIVATED") == 0) {
        return (void *)CHARACTER_CONTEXT_DEACTIVATED;
    }
    if (NuStrICmp(name, "FORCEDBACK") == 0) {
        return (void *)CHARACTER_CONTEXT_FORCED_BACK;
    }
    if (NuStrICmp(name, "GRAB") == 0) {
        return (void *)CHARACTER_CONTEXT_GRAB;
    }
    if (NuStrICmp(name, "EAT") == 0) {
        return (void *)CHARACTER_CONTEXT_EAT;
    }
    if (NuStrICmp(name, "FORCEPUSH") == 0) {
        return (void *)CHARACTER_CONTEXT_FORCE_PUSH;
    }
    if (NuStrICmp(name, "GETIN") == 0) {
        return (void *)CHARACTER_CONTEXT_GET_IN;
    }
    return (void *)CHARACTER_CONTEXT_COUNT;
}

float Condition_InContext(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL &&
        ((GAMEOBJECT *)packet->apiobj->objptr)->player.character_context == (int)argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OpponentContext(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->opponent != NULL && ((GAMEOBJECT *)packet->opponent)->player.character_context == (int)argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_Player2Active(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (player2 != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_NumBaddiesInit(AISYS *system, char *name) {
    return NULL;
}

float Condition_NumBaddies(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int count = 0;
    int index;
    GAMEOBJECT *object = Obj;
    for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
        if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
            (object->flags_1f8 & APIOBJECT_SIDE_BADDIE)) {
            count++;
        }
    }
    return (float)count;
}

void *Condition_NumForceObjectsInit(AISYS *system, char *name) {
    int flags = 0;
    if (name != NULL && system != NULL) {
        if (NuStrIStr(name, "throwable") != NULL) {
            flags = 1;
        }
        if (NuStrIStr(name, "inrange") != NULL) {
            flags |= 2;
        }
    }
    return (void *)flags;
}

float Condition_NumForceObjects(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int unused_only = (int)argument & 1;
    if (packet != NULL && packet->apiobj != NULL && ((int)argument & 2) != 0) {
        return (float)NumberForceObjects(WORLD, (GAMEOBJECT *)packet->apiobj, unused_only, 0);
    }
    return (float)NumberForceObjects(WORLD, (GAMEOBJECT *)packet->apiobj, unused_only, 1);
}

void *Condition_BeenToLevelInit(AISYS *system, char *name) {
    int index;
    if (name != NULL && system != NULL && WORLD->area != NULL) {
        for (index = 0; index < WORLD->area->level_count; ++index) {
            if (NuStrICmp(name, LDataList[WORLD->area->levels[index]].name) == 0) {
                return (void *)index;
            }
        }
    }
    return (void *)-1;
}

float Condition_BeenToLevel(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if ((int)argument != -1) {
        return (float)(LevelProgressData[(int)argument].flags & 1);
    }
    return 0.0f;
}

void *Condition_LastLevelInit(AISYS *system, char *name) {
    int index;
    if (name != NULL && system != NULL && WORLD->area != NULL) {
        for (index = 0; index < LEVELCOUNT; ++index) {
            if (NuStrICmp(name, LDataList[index].name) == 0) {
                return (void *)index;
            }
        }
    }
    return (void *)-1;
}

float Condition_LastLevel(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (LastLData == (int)argument) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_MessageInit(AISYS *system, char *name) {
    AIMESSAGE *message = NULL;
    if (name != NULL && system != NULL && gizaimessagesys != NULL) {
        message = CheckAIMessage(gizaimessagesys, name, NULL);
    }
    return message;
}

float Condition_Message(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    AIMESSAGE *message = (AIMESSAGE *)argument;
    if (message != NULL) {
        return message->val;
    }
    return 0.0f;
}

void *Condition_AnimationFinishedInit(AISYS *system, char *name) {
    NUHSPECIAL special;
    NuSpecialFind(WORLD->current_gscn, &special, name, 1);
    if (NuSpecialExistsFn(&special) != 0) {
        return NuSpecialGetInstAnim(&special);
    }
    return NULL;
}

float Condition_AnimationFinished(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    NUINSTANIM *instance = (NUINSTANIM *)argument;
    if (instance != NULL && !instance->playing) {
        NUANIMDATA *animation = WORLD->current_gscn->instanimdata[instance->anim_ix];
        if (animation != NULL && NuAnimEndFrameOld(animation) <= instance->ltime) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_RigidAnimFrame(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL) {
        return ((NUINSTANIM *)argument)->ltime;
    }
    return 1.0f;
}

void *Condition_CutSceneStartedInit(AISYS *system, char *name) {
    return FindCutScene(WORLD, name);
}

float Condition_CutSceneStarted(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    CUTINFO *cut = (CUTINFO *)argument;
    if (cut != NULL && cut->instance != NULL && cut->instance->is_playing) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_CutSceneFinished(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    CUTINFO *cutscene = (CUTINFO *)argument;
    if (cutscene != NULL && cutscene->instance != NULL && instNuGCutSceneIsFinished(cutscene->instance) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_PlayerInSockInit(AISYS *system, char *name) {
    return FindSock(WORLD->sock_sys, name);
}

float Condition_PlayerInSock(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && WORLD->sock_sys != NULL && &WORLD->sock_sys->socks[player->sock_index] == argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_SockDistanceToPlayer(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && player != NULL) {
        GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (player->sock_index != -1 && player->sock_index == object->sock_index) {
            float distance = MidDistanceFromSockStart(WORLD->sock_sys, &player->sock_position);
            return distance - MidDistanceFromSockStart(WORLD->sock_sys, &object->sock_position);
        }
    }
    return 0.0f;
}

float Condition_SockDistanceToOpponent(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->opponent != NULL) {
        GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
        GAMEOBJECT *opponent = (GAMEOBJECT *)packet->opponent->objptr;
        if (opponent->sock_index != -1 && opponent->sock_index == object->sock_index) {
            float distance = MidDistanceFromSockStart(WORLD->sock_sys, &opponent->sock_position);
            return distance - MidDistanceFromSockStart(WORLD->sock_sys, &object->sock_position);
        }
    }
    return 0.0f;
}

float Condition_SockXDistanceToPlayer(AISYS *unused0, AISCRIPTPROCESS *unused1, AIPACKET *packet, char *unused3, void *unused4) {
    NUVEC player_offset;
    NUVEC object_offset;
    if (packet != NULL && packet->apiobj != NULL && player != NULL) {
        GAMEOBJECT *object = ((GAMEOBJECT *)packet->apiobj->objptr);
        if (player->sock_position.sock_index != -1 && player->sock_position.sock_index == object->sock_position.sock_index) {
            NuVecSub(&player_offset, &player->position, &player->sock_position.midpoint);
            NuVecRotateY(&player_offset, &player_offset, -player->sock_position.heading);
            NuVecSub(&object_offset, &object->position, &object->sock_position.midpoint);
            NuVecRotateY(&object_offset, &object_offset, -object->sock_position.heading);
            return player_offset.x - object_offset.x;
        }
    }
    return 0.0f;
}

float Condition_PlayerDistanceAlongSock(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (player != NULL) {
        return player->sock_position.distance;
    }
    return 0.0f;
}

float Condition_FurthestPlayerDistanceAlongSock(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (player != NULL) {
        if (player2 != NULL && player2->sock_position.distance > player->sock_position.distance) {
            return player2->sock_position.distance;
        }
        return player->sock_position.distance;
    }
    return 0.0f;
}

float Condition_FinishedSpline(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object;
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
        if (object->movement_spline_position.spline != NULL) {
            if (object->movement_spline_position.finished != 0) {
                return 1.0f;
            }
            return 0.0f;
        }
        return 1.0f;
    }
    return -1.0f;
}

float Condition_CurrentHintId(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return (float)CurrentHintId();
}

void *Condition_HintAvailableInit(AISYS *system, char *name) {
    if (name != NULL) {
        return (void *)NuAToI(name);
    }
    return NULL;
}

float Condition_HintAvailable(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && HintAvailable((int)argument) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_HintComplete(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && HintComplete((int)argument) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_Freeplay(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return (float)FreePlay;
}

float Condition_MissionMode(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (MissionMode != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_MissionWon(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (MissionMode == MISSION_STATE_COMPLETE) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_PSP(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return 0.0f;
}

float Condition_BoltsDontGetDeflectedBack(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL &&
        (((GAMEOBJECT *)packet->apiobj->objptr)->bolt_flags & APIOBJECT_BOLTS_DONT_GET_DEFLECTED_BACK) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_BigJumpComplete(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL &&
        ((GAMEOBJECT *)packet->apiobj->objptr)->player.character_context == CHARACTER_CONTEXT_BIG_JUMP) {
        return 0.0f;
    }
    return 1.0f;
}

void *Condition_RespawnLocatorIsInit(AISYS *system, char *name) {
    if (name != NULL) {
        return AIPathFindLocator(system, name);
    }
    return NULL;
}

float Condition_RespawnLocatorIs(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && packet != NULL && packet->respawn_locator == argument) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_InMiniCut(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (MiniCutCam != 0 || (name != NULL && ObstacleCamSpl != NULL)) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_MaulShouldRunAway(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    NUVEC delta;
    NUANG owner_angle;
    NUANG angle;
    int i;
    if (packet->apiobj != NULL) {
        delta.x = ((GAMEOBJECT *)packet->apiobj)->collision_position.x - 5.5f;
        delta.z = ((GAMEOBJECT *)packet->apiobj)->collision_position.z - 3.65f;
        owner_angle = NuAtan2D(delta.x, delta.z);
        for (i = 0; i < 2; i++) {
            if (Player[i] != NULL && (Player[i]->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                (Player[i]->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
                delta.x = Player[i]->collision_position.x - 5.5f;
                delta.z = Player[i]->collision_position.z - 3.65f;
                if (delta.x * delta.x + delta.z * delta.z < 25.0f) {
                    angle = NuAtan2D(delta.x, delta.z);
                    if (NuAngSub(angle, owner_angle) < 0xe38) {
                        return 1.0f;
                    }
                }
            }
        }
    }
    return 0.0f;
}

float Condition_DropBackInTimer(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return drop_back_in_timer;
}

float Condition_PartyUnderCover(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (party_under_cover != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_NumBaddiesThatCanSeePlayers(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return (float)nbaddies_can_see_players;
}

float Condition_HelpWithTriggers(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (WORLD->ai_trigger_set != NULL && packet != NULL && packet->apiobj != NULL && packet->apiobj->player_id != -1 &&
        WORLD->ai_trigger_set->assigned_trigger[packet->apiobj->player_id] != -1) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_PartyContainsDroids(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int index;
    for (index = 0; index < 8; ++index) {
        GAMEOBJECT *object = Player[index];
        if (object != NULL && (object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
            (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && !object->not_with_party &&
            (object->character_data->model_flags & CHARACTER_MODEL_DROID) != 0) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_CannotReachDestination(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->stuck_path_cnx_blocked) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_EitherPlayerPushingSpinnerInit(AISYS *system, char *name) {
    return Spinner_FindBySpecialName(WORLD, name);
}

float Condition_EitherPlayerPushingSpinner(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL) {
        if (player != NULL && player->player.character_context == CHARACTER_CONTEXT_PUSH_SPINNER && player->player.grapple == argument) {
            return 1.0f;
        }
        if (player2 != NULL && player2->player.character_context == CHARACTER_CONTEXT_PUSH_SPINNER && player2->player.grapple == argument) {
            return 1.0f;
        }
    }
    return 0.0f;
}

float Condition_CharacterRange(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (packet != NULL && packet->apiobj != NULL && object != NULL) {
        NUVEC difference;
        return NuVecDist(&object->position, &packet->apiobj->pos, &difference);
    }
    return 1000000000.0f;
}

float Condition_BeenSpawned(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->player_id == -1 && packet->creatdataix == AIPACKET_NO_CREATURE) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_TakeOverTargetInTriggerArea(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        GAMEOBJECT *target = NULL;
        AIAREA *area = argument != NULL ? (AIAREA *)argument : packet->area;
        GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (object != NULL) {
            target = object->takeover_target;
        }
        if (system->player != NULL && target != NULL && (area->checks & ((u64)1 << target->object_id)) != 0) {
            return 1.0f;
        }
    }
    return 0.0f;
}

void *Condition_HitPointsInit(AISYS *system, char *name) {
    GAMEOBJECT *object = NULL;
    if (name != NULL && system != NULL) {
        object = GetNamedGameObject(system, name);
    }
    return object;
}

float Condition_TakenOver(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL) {
        if (name != NULL) {
            if (NuStrICmp(name, "Opponent") == 0) {
                object = (GAMEOBJECT *)packet->apiobj->objptr;
                if (object->ai_packet.opponent != NULL) {
                    object = (GAMEOBJECT *)object->ai_packet.opponent->objptr;
                } else {
                    object = NULL;
                }
            } else if (NuStrICmp(name, "TakeoverTarget") == 0) {
                object = (GAMEOBJECT *)packet->apiobj->objptr;
                if (object != NULL && object->takeover_target != NULL) {
                    object = object->takeover_target;
                } else {
                    object = NULL;
                }
            }
        } else if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
    }
    if (object != NULL && object->player.rider != NULL && object->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_PlayerTakenOver(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (player != NULL && player->player.takeover_source != NULL && player->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_BeenTakenOver(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL && packet->apiobj != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    if (object != NULL && object->player.rider != NULL && object->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_OnSpeederBike(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object == NULL && packet->apiobj != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }
    if (object != NULL && object->player.rider != NULL && object->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER &&
        object->player.rider->id == ID_SPEEDERBIKE) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_UnderPlayerControl(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)argument;
    if (object != NULL && (object->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_CharacterExists(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_CharacterTypeExistsInit(AISYS *system, char *name) {
    int index;
    if (name != NULL && system != NULL) {
        for (index = 0; index < CHARCOUNT; ++index) {
            if (NuStrICmp(CDataList[index].name, name) == 0) {
                return (void *)index;
            }
        }
    }
    return (void *)-1;
}

float Condition_CharacterTypeExists(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int index;
    if (argument != NULL) {
        for (index = 0; index < HIGHGAMEOBJECT; ++index) {
            if (Obj[index].id == (int)argument) {
                return 1.0f;
            }
        }
        return 0.0f;
    }
    return 0.0f;
}

float Condition_LastAttackerRange(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object;
    NUVEC difference;
    if (packet == NULL || packet->apiobj == NULL) {
        return 1000000000.0f;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (object->last_attacker == NULL) {
        return 1000000000.0f;
    }
    return NuVecDist(&object->position, &object->last_attacker->position, &difference);
}

float Condition_LastAttackerIsActivePlayer(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object;
    GAMEOBJECT *attacker;
    if (packet == NULL || packet->apiobj == NULL) {
        return 0.0f;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    attacker = object->last_attacker;
    if (attacker != NULL && (attacker->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_GotLocatorInGroup(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (name != NULL && packet->locator != NULL && NuStrIStr(packet->locator->name, name) != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_GotOpponentLOS(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (object != NULL) {
            if (object->player.character_context == CHARACTER_CONTEXT_FORCE_PUSH) {
                if (object->player.force_target != NULL &&
                    (WORLD->object_sys->line_of_sight[packet->apiobj->objid] & ((u64)1 << object->player.force_target->object_id)) != 0) {
                    return 1.0f;
                }
            } else if (packet->opponent != NULL &&
                       (WORLD->object_sys->line_of_sight[packet->apiobj->objid] & ((u64)1 << packet->opponent->objid)) != 0) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

void *Condition_PickUpEnabledInit(AISYS *system, char *name) {
    if (name != NULL) {
        int index = NuAToI(name);
        if (index >= 0 && index < 128) {
            return (void *)index;
        }
    }
    return NULL;
}

float Condition_PickUpEnabled(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (argument != NULL && LevPickup[(int)argument] != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_EmptyTakeOver(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    int character = -1;
    int index;
    GAMEOBJECT *object;
    if (name != NULL && system != NULL) {
        for (index = 0; index < CHARCOUNT && character == -1; ++index) {
            if (NuStrICmp(CDataList[index].name, name) == 0) {
                character = index;
            }
        }
        for (index = 0; index < HIGHGAMEOBJECT; ++index) {
            object = &Obj[index];
            if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 &&
                object->creature && object->id == character) {
                if (object->takeover_target == NULL || object->player.takeover_source == NULL ||
                    object->player.takeover_source->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
                    return 1.0f;
                }
            }
        }
    }
    return 0.0f;
}

extern "C" float Condition_HasTakeOver(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL &&
        ((GAMEOBJECT *)packet->apiobj->objptr)->takeover_target != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_TakeOverRange(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        GAMEOBJECT *target = ((GAMEOBJECT *)packet->apiobj->objptr)->takeover_target;
        if (target != NULL) {
            return NuVecDist(&target->position, &packet->apiobj->pos, NULL);
        }
    }
    return 1000000000.0f;
}

float Condition_GotVictim(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && (((GAMEOBJECT *)packet->apiobj)->player.flags_e24 & 0x200) != 0) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_HothBattleWaveCreature(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    GAMEOBJECT *object = (GAMEOBJECT *)packet->apiobj->objptr;
    return (float)isHothBattleWaveCreature(object);
}

float Condition_ScreenWipe(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (Fade > -0.1f) {
        return 1.0f;
    }
    return 0.0f;
}

float Condition_HeadTurnRestricted(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        return (float)((GAMEOBJECT *)packet->apiobj->objptr)->head_turn_restricted;
    }
    return 0.0f;
}

float Condition_ShopActive(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    return (float)SHOPACTIVE;
}

void *Condition_SideInit(AISYS *system, char *name) {
    if (name != NULL) {
        if (NuStrICmp(name, "baddy") == 0 || NuStrICmp(name, "baddie") == 0) {
            return (void *)-1;
        }
        if (NuStrICmp(name, "goody") == 0 || NuStrICmp(name, "goodie") == 0) {
            return (void *)1;
        }
        if (NuStrICmp(name, "goodybaddy") == 0 || NuStrICmp(name, "goodiebaddie") == 0) {
            return (void *)2;
        }
    }
    return NULL;
}

float Condition_Side(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL && packet->apiobj != NULL) {
        int side = (int)argument;
        if (side == 2) {
            if ((packet->apiobj->flags & APIOBJECT_SIDE_GOODIE_BADDIE) != 0) {
                return 1.0f;
            }
        } else if (side == 1) {
            if ((packet->apiobj->flags & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL)) == 0) {
                return 1.0f;
            }
        } else if (side == -1) {
            if ((packet->apiobj->flags & APIOBJECT_SIDE_BADDIE) != 0) {
                return 1.0f;
            }
        } else if (side == 0) {
            if ((packet->apiobj->flags & APIOBJECT_SIDE_NEUTRAL) != 0) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

float Condition_NearestPartyRange(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    float nearest = 1000000000.0f;
    if (packet != NULL && packet->apiobj != NULL && system != NULL) {
        NUVEC difference;
        int index;
        for (index = 0; index < 8; ++index) {
            GAMEOBJECT *member = Player[index];
            if (member != NULL && (member->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                (member->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
                float distance = NuVecDistSqr(&member->position, &packet->apiobj->pos, &difference);
                if (distance < nearest) {
                    nearest = distance;
                }
            }
        }
        if (nearest != 1000000000.0f) {
            nearest = NuFsqrt(nearest);
        }
    }
    return nearest;
}

float Condition_NearestPartyXZRange(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    float nearest = 1000000000.0f;
    if (packet != NULL && packet->apiobj != NULL && system != NULL) {
        NUVEC difference;
        int index;
        for (index = 0; index < 8; ++index) {
            GAMEOBJECT *member = Player[index];
            if (member != NULL && (member->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                (member->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
                float distance = NuVecXZDistSqr(&member->position, &packet->apiobj->pos, &difference);
                if (distance < nearest) {
                    nearest = distance;
                }
            }
        }
        if (nearest != 1000000000.0f) {
            nearest = NuFsqrt(nearest);
        }
    }
    return nearest;
}

float Condition_BeingTowed(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument) {
    if (packet != NULL) {
        return (float)((GAMEOBJECT *)packet->apiobj->objptr)->being_towed;
    }
    return 0.0f;
}

int Action_SetTakeOverTarget(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                             float elapsed) {
    int index;
    GAMEOBJECT *object;
    char *type_name;
    GAMEOBJECT *target;
    float nearest;
    int check_takeover;
    char *value;
    int type;
    GAMEOBJECT *candidate;
    NUVEC difference;
    float distance;
    float range;
    GAMEOBJECT *previous;

    target = NULL;
    object = NULL;
    type = -1;
    check_takeover = 0;
    type_name = NULL;
    nearest = 1000000000.0f;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "type=");
            if (value != NULL) {
                type_name = value + 5;
            } else if ((value = NuStrIStr(params[index], "opponent=")) != NULL) {
                target = GetNamedGameObject(system, value + 9);
            } else if ((value = NuStrIStr(params[index], "maxrange=")) != NULL) {
                range = AIParamToFloat(&packet->processor, value + 9);
                nearest = range * range;
            } else if (NuStrICmp(params[index], "ifCanTakeover") != 0) {
                check_takeover = 1;
            }
        }
        if (type_name == NULL && target == NULL) {
            return 1;
        }
        for (index = 0; index < CHARCOUNT && type == -1; ++index) {
            if (NuStrICmp(CDataList[index].name, type_name) == 0) {
                type = index;
            }
        }
        for (index = 0; index < HIGHGAMEOBJECT; ++index) {
            candidate = &Obj[index];
            if (!(candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) ||
                candidate->id != type) {
                continue;
            }
            if (candidate->takeover_target != NULL && candidate->takeover_target != object) {
                continue;
            }
            if (candidate->player.takeover_source != NULL &&
                (candidate->player.takeover_source->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER ||
                 candidate->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER)) {
                continue;
            }

            NuVecSub(&difference, &candidate->collision_position, &((GAMEOBJECT *)packet->apiobj)->collision_position);
            distance = NuVecMagSqr(&difference);
            if (!(distance < nearest)) {
                continue;
            }
            nearest = distance;
            target = candidate;
        }
        if (target == NULL) {
            object->takeover_target = NULL;
            return 1;
        }
        if (check_takeover &&
            (target->player.takeover_source != NULL || !(target->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER) ||
             (object->character_data->model_flags & CHARACTER_MODEL_DROID))) {
            return 1;
        }
        previous = object->takeover_target;
        if (previous != NULL && previous->takeover_target != NULL && previous->takeover_target == object) {
            previous->takeover_target = NULL;
        }
        object->takeover_target = target;
        target->takeover_target = object;
    }
    return 1;
}

int Action_ClearTakeOverTarget(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *target;
    if (first_time) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
        if (object != NULL) {
            target = object->takeover_target;
            if (target != NULL) {
                object->takeover_target = NULL;
                target->takeover_target = NULL;
            }
        }
    }
    return 1;
}

int Action_Activate(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *candidate;

    int index;
    int creature_set;
    char *value;
    object = NULL;
    creature_set = 0;
    if (!first_time) {
        return 1;
    }
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "character=");
        if (value != NULL) {
            object = GetNamedGameObject(system, value + 10);
        } else if ((value = NuStrIStr(params[index], "set=")) != NULL) {
            creature_set = (int)AIParamToFloat(&packet->processor, value + 4);
            if (creature_set < 0 || creature_set > 16) {
                creature_set = 0;
            }
        }
    }
    if (creature_set != 0) {
        candidate = Obj;
        for (index = 0; index < HIGHGAMEOBJECT; ++index, ++candidate) {
            if ((candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && candidate->creature_set == creature_set) {
                if (candidate->ai_packet.creatdataix == AIPACKET_NO_CREATURE) {
                    candidate->flags_1fc_word |= APIOBJECT_FLAG_CHARACTER;
                    AIScriptSetBaseScriptStateByName(&candidate->ai_packet.processor, "Base");
                } else {
                    ResetAICreature(candidate, system);
                }
                ++aicreature_sets_alive[creature_set - 1];
            }
        }
    } else if (object != NULL) {
        if (object->ai_packet.creatdataix == AIPACKET_NO_CREATURE) {
            object->flags_1fc_word |= APIOBJECT_FLAG_CHARACTER;
            AIScriptSetBaseScriptStateByName(&object->ai_packet.processor, "Base");
        } else {
            ResetAICreature(object, system);
        }
        if (object->creature_set != 0 && object->creature_set <= 16) {
            ++aicreature_sets_alive[object->creature_set - 1];
        }
    }
    return 1;
}

int Action_DeActivate(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *candidate;

    int index;
    int creature_set;
    char *value;
    object = NULL;
    creature_set = 0;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[index], "set=")) != NULL) {
                creature_set = (int)AIParamToFloat(&packet->processor, value + 4);
                if (creature_set < 0 || creature_set > 16) {
                    creature_set = 0;
                }
            }
        }

        if (creature_set != 0) {
            candidate = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; ++index, ++candidate) {
                if ((candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                    (candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && candidate->creature_set == creature_set) {
                    DeactivateGameObject(candidate);
                }
            }
        } else if (object != NULL) {
            DeactivateGameObject(object);
        }
    }
    return 1;
}

int Action_CanDefend(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags |= APIOBJECT_CAN_DEFEND;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                object->portal_flags &= ~APIOBJECT_CAN_DEFEND;
            }
        }
    }
    return 1;
}

int Action_DontAimAt(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->flags_ef0 |= APIOBJECT_DONT_AIM_AT;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                object->flags_ef0 &= ~APIOBJECT_DONT_AIM_AT;
            }
        }
    }
    return 1;
}

int Action_ImmuneToKillTerrain(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time) {
        object->portal_flags |= APIOBJECT_IMMUNE_TO_KILL_TERRAIN;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                object->portal_flags &= ~APIOBJECT_IMMUNE_TO_KILL_TERRAIN;
            }
        }
    }
    return 1;
}

int Action_Respawnable(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags = (object->portal_flags & ~APIOBJECT_RESPAWN_AT_ORIGIN) | APIOBJECT_RESPAWNABLE;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "origin") == 0) {
                object->portal_flags |= APIOBJECT_RESPAWN_AT_ORIGIN;
            } else if (NuStrICmp(params[index], "false") == 0) {
                object->portal_flags &= ~APIOBJECT_RESPAWNABLE;
            }
        }
    }
    return 1;
}

int Action_SetShootOpponents(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                             float elapsed) {
    GAMEOBJECT *object;
    int index;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags |= APIOBJECT_SHOOT_OPPONENTS;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                object->portal_flags &= ~APIOBJECT_SHOOT_OPPONENTS;
            }
        }
    }
    return 1;
}

int Action_SetBoss(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags |= APIOBJECT_BOSS;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                object->portal_flags &= ~APIOBJECT_BOSS;
            }
        }
    }
    return 1;
}

int Action_SetSide(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    char *value;
    GAMEOBJECT *object;
    int side;
    float range_squared;
    int type_ids[10];
    int type_count;
    int local_type;
    int global_type;
    unsigned int old_side;
    AICREATURE *creature;
    float distance_squared;
    GAMEOBJECT *candidate;
    int type_matches;
    NUVEC offset;
    int index;
    int type_index;

    side = AISIDE_NEUTRAL;
    type_count = 0;
    range_squared = 0.0f;
    distance_squared = 0.0f;
    object = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }

        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "neutral") == 0) {
                side = AISIDE_NEUTRAL;
            } else if (NuStrICmp(params[index], "goodie") == 0 || NuStrICmp(params[index], "goody") == 0) {
                side = AISIDE_GOODIE;
            } else if (NuStrICmp(params[index], "baddie") == 0 || NuStrICmp(params[index], "baddy") == 0) {
                side = AISIDE_BADDIE;
            } else if (NuStrICmp(params[index], "goodiebaddie") == 0 || NuStrICmp(params[index], "goodybaddy") == 0) {
                side = AISIDE_GOODIE_BADDIE;
            } else if (NuStrICmp(params[index], "default") == 0) {
                side = AISIDE_DEFAULT;
            } else if ((value = NuStrIStr(params[index], "type")) != NULL) {
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    local_type = LevelCharacterTypeIDFn(value + 5);
                    if (local_type != 0xff) {
                        global_type = LevelCharacterGlobalIDFn(local_type);
                        if (global_type != 0xff && type_count < 10) {
                            type_ids[type_count++] = global_type;
                        }
                    }
                }
            } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[index], "range=")) != NULL) {
                range_squared = AIParamToFloat(&packet->processor, value + 6);
                range_squared *= range_squared;
            }
        }

        if (type_count <= 0 && !(range_squared > 0.0f)) {
            if (object != NULL) {
                old_side = object->flags_1f8 & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL | APIOBJECT_SIDE_GOODIE_BADDIE);
                object->flags_1f8 &= 0xfffefffau;
                switch (side) {
                    case AISIDE_NEUTRAL:
                        object->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
                        break;
                    case AISIDE_BADDIE:
                        object->flags_1f8 |= APIOBJECT_SIDE_BADDIE;
                        break;
                    case AISIDE_GOODIE_BADDIE:
                        object->flags_1f8 |= APIOBJECT_SIDE_GOODIE_BADDIE;
                        break;
                    case AISIDE_DEFAULT:
                        if (object->creature && object->ai_packet.creatdataix != AIPACKET_NO_CREATURE) {
                            creature = system->creatures + object->ai_packet.creatdataix;
                            if ((apicharsys->char_data[creature->aitype].model_flags & 0x200) != 0) {
                                object->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
                            } else if ((apicharsys->char_data[creature->aitype].model_flags & 4) != 0) {
                                object->flags_1f8 |= APIOBJECT_SIDE_BADDIE;
                            }
                        }
                        break;
                }

                object->ai_packet.capabilities &= ~(LEGO_AIPATHCNX_FORBADDIES | LEGO_AIPATHCNX_FORGOODIES);
                if ((object->flags_1f8 & APIOBJECT_SIDE_BADDIE) != 0) {
                    object->ai_packet.capabilities |= LEGO_AIPATHCNX_FORBADDIES;
                } else if ((object->flags_1f8 & APIOBJECT_SIDE_NEUTRAL) == 0) {
                    object->ai_packet.capabilities |= LEGO_AIPATHCNX_FORGOODIES;
                }

                if ((old_side & object->flags_1f8) == 0) {
                    object->ai_packet.opponent = NULL;
                    object->ai_packet.flags &= ~AIPACKET_OPPONENT_IS_A_THREAT;
                    object->alert_target = NULL;
                    object->alert_timer = 0.0f;
                }
            }
        } else {
            for (index = 0; index < HIGHGAMEOBJECT; ++index) {
                candidate = &Obj[index];
                type_matches = 0;
                if ((candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) == 0 ||
                    (candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) == 0 || !candidate->creature) {
                    continue;
                }

                for (type_index = 0; type_index < type_count; ++type_index) {
                    if (candidate->id == type_ids[type_index]) {
                        type_matches = 1;
                    }
                }
                if (range_squared > 0.0f && object != NULL) {
                    NuVecSub(&offset, &object->position, &candidate->position);
                    distance_squared = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
                }
                if ((type_matches == 1 && (range_squared > distance_squared || range_squared == 0.0f)) ||
                    (type_count == 0 && range_squared > distance_squared)) {
                    old_side = candidate->flags_1f8 & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL | APIOBJECT_SIDE_GOODIE_BADDIE);
                    candidate->flags_1f8 &= 0xfffefffau;
                    switch (side) {
                        case AISIDE_NEUTRAL:
                            candidate->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
                            break;
                        case AISIDE_BADDIE:
                            candidate->flags_1f8 |= APIOBJECT_SIDE_BADDIE;
                            break;
                        case AISIDE_GOODIE_BADDIE:
                            candidate->flags_1f8 |= APIOBJECT_SIDE_GOODIE_BADDIE;
                            break;
                        case AISIDE_DEFAULT:
                            if (candidate->creature && candidate->ai_packet.creatdataix != AIPACKET_NO_CREATURE) {
                                creature = system->creatures + candidate->ai_packet.creatdataix;
                                if ((apicharsys->char_data[creature->aitype].model_flags & 0x200) != 0) {
                                    candidate->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
                                } else if ((apicharsys->char_data[creature->aitype].model_flags & 4) != 0) {
                                    candidate->flags_1f8 |= APIOBJECT_SIDE_BADDIE;
                                }
                            }
                            break;
                    }

                    candidate->ai_packet.capabilities &= ~(LEGO_AIPATHCNX_FORBADDIES | LEGO_AIPATHCNX_FORGOODIES);
                    if ((candidate->flags_1f8 & APIOBJECT_SIDE_BADDIE) != 0) {
                        candidate->ai_packet.capabilities |= LEGO_AIPATHCNX_FORBADDIES;
                    } else if ((candidate->flags_1f8 & APIOBJECT_SIDE_NEUTRAL) == 0) {
                        candidate->ai_packet.capabilities |= LEGO_AIPATHCNX_FORGOODIES;
                    }

                    if ((old_side & candidate->flags_1f8) == 0) {
                        candidate->ai_packet.opponent = NULL;
                        candidate->ai_packet.flags &= ~AIPACKET_OPPONENT_IS_A_THREAT;
                        candidate->alert_target = NULL;
                        candidate->alert_timer = 0.0f;
                    }
                }
            }
        }
    }
    return 1;
}

int Action_SetStateArea(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    char *state_name;
    int types[10];
    int type_count;
    float range_squared;
    char *value;
    int local_type;
    int global_type;
    NUVEC origin;
    GAMEOBJECT *object;
    NUVEC difference;
    float distance_squared;
    int matching_type;
    int index;
    int object_index;
    int type_index;
    type_count = 0;
    matching_type = 0;
    range_squared = 0.0f;
    state_name = NULL;
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "range=");
            if (value != NULL) {
                range_squared = AIParamToFloat(&packet->processor, value + 6);
                range_squared *= range_squared;
            } else if ((value = NuStrIStr(params[index], "type")) != NULL) {
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    local_type = LevelCharacterTypeIDFn(value + 5);
                    if (local_type != 0xff) {
                        global_type = LevelCharacterGlobalIDFn(local_type);
                        if (global_type != 0xff && type_count < 10) {
                            types[type_count++] = global_type;
                        }
                    }
                }
            } else if ((value = NuStrIStr(params[index], "State=")) != NULL) {
                state_name = value + 6;
            }
        }

        if (state_name == NULL || (type_count <= 0 && !(range_squared > 0.0f))) {
            processor->new_aistate = AIStateFind(state_name, processor->aiscript);
        } else {
            if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
                object = ((GAMEOBJECT *)packet->apiobj->objptr);
                origin = object->collision_position;
            }

            for (object_index = 0; object_index < HIGHGAMEOBJECT; ++object_index) {
                object = &Obj[object_index];
                if (!(object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) ||
                    !object->creature) {
                    continue;
                }

                NuVecSub(&difference, &origin, &object->position);
                distance_squared = difference.x * difference.x + difference.y * difference.y + difference.z * difference.z;

                if (type_count != 0) {
                    for (type_index = 0; type_index < type_count; ++type_index) {
                        if (object->id == types[type_index]) {
                            matching_type = 1;
                        }
                    }
                    if (matching_type != 0 && range_squared > distance_squared) {
                        ((APIOBJECT *)object)->ai->processor.new_aistate =
                            AIStateFind(state_name, ((APIOBJECT *)object)->ai->processor.aiscript);
                    }
                } else if (range_squared > distance_squared) {
                    ((APIOBJECT *)object)->ai->processor.new_aistate =
                        AIStateFind(state_name, ((APIOBJECT *)object)->ai->processor.aiscript);
                }
            }
        }
    }
    return 1;
}

int Action_UpdateSockPos(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags |= APIOBJECT_UPDATE_SOCK_POS;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                object->portal_flags &= ~APIOBJECT_UPDATE_SOCK_POS;
            }
        }
    }
    return 1;
}

int Action_Kill(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    GAMEOBJECT *object = NULL;
    GAMEOBJECT *candidate;
    char *value;
    int index;
    int respawn = 0;
    int origin = 0;
    int all_ai = 0;
    int debris = 0;
    int parts = 0;
    int creature_set = 0;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if (NuStrIStr(params[index], "opponent") != NULL) {
                if (packet->opponent != NULL) {
                    object = ((GAMEOBJECT *)packet->opponent->objptr);
                }
            } else if (NuStrICmp(params[index], "respawn") == 0) {
                respawn = 1;
            } else if (NuStrICmp(params[index], "respawn_at_origin") == 0) {
                respawn = 1;
                origin = 1;
            } else if ((value = NuStrIStr(params[index], "all_ai_except")) != NULL) {
                object = GetNamedGameObject(system, value + 14);
                all_ai = 1;
            } else if (NuStrICmp(params[index], "all_ai") == 0) {
                all_ai = 1;
            } else if (NuStrICmp(params[index], "debris") == 0) {
                debris = 1;
            } else if (NuStrICmp(params[index], "parts_on") == 0) {
                parts = 1;
            } else if ((value = NuStrIStr(params[index], "set=")) != NULL) {
                creature_set = (int)AIParamToFloat(&packet->processor, value + 4);
                if (creature_set < 0 || creature_set > 16) {
                    creature_set = 0;
                }
            }
        }
        if (all_ai) {
            candidate = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; ++index, ++candidate) {
                if ((candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
                    candidate->creature && candidate != object) {
                    if (parts) {
                        KillParts(candidate, -1, -1, 1, 0);
                    }
                    if (debris) {
                        KillGameObject(candidate, KILL_REASON_KILLED);
                    } else {
                        KillGameObject(candidate, KILL_REASON_REMOVED);
                    }
                }
            }
        } else if (creature_set != 0) {
            candidate = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; ++index, ++candidate) {
                if ((candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
                    candidate->creature_set == creature_set) {
                    if (parts) {
                        KillParts(candidate, -1, -1, 1, 0);
                    }
                    if (debris) {
                        KillGameObject(candidate, KILL_REASON_KILLED);
                    } else {
                        KillGameObject(candidate, KILL_REASON_REMOVED);
                    }
                }
            }
        } else if (object != NULL) {
            object->respawnable = respawn;
            object->respawn_at_origin = origin;
            if (parts) {
                KillParts(object, -1, -1, 1, 0);
            }
            if (!debris) {
                KillGameObject(object, KILL_REASON_REMOVED);
            } else {
                KillGameObject(object, KILL_REASON_KILLED);
            }
        }
    }
    return 1;
}

int Action_SetScriptState(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    APIOBJECT *target;
    char *state_name;
    char *value;
    int creature_set;
    int index;
    AISTATE *state;
    GAMEOBJECT *object;
    target = NULL;
    creature_set = 0;
    state_name = NULL;
    if (first_time == 0) {
        return 1;
    }
    if (packet != NULL && packet->apiobj != NULL) {
        target = (APIOBJECT *)packet->apiobj;
    }
    for (index = 0; index < count; index++) {
        if ((value = NuStrIStr(params[index], "character=")) != NULL) {
            if (GetNamedAPIObjectFn != NULL) {
                target = GetNamedAPIObjectFn(system, value + 10);
            }
        } else if ((value = NuStrIStr(params[index], "set=")) != NULL) {
            creature_set = (int)AIParamToFloat(&packet->processor, value + 4);
            if (creature_set < 0 || creature_set > 16) {
                creature_set = 0;
            }
        } else if ((value = NuStrIStr(params[index], "state=")) != NULL) {
            state_name = value + 6;
        }
    }
    if (state_name != NULL) {
        if (creature_set != 0) {
            object = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
                if ((object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0 && object->creature_set == creature_set) {
                    state = AIStateFind(state_name, ((APIOBJECT *)object)->ai->processor.base_aiscript);
                    if (state != NULL) {
                        ((APIOBJECT *)object)->ai->processor.nactive_refscripts = 0;
                        AIScriptProcessorInit(system, ((APIOBJECT *)object)->ai, &((APIOBJECT *)object)->ai->processor, NULL, NULL, NULL, 0,
                                              ((APIOBJECT *)object)->ai->processor.base_aiscript, state);
                    }
                }
            }
        } else if (target != NULL && target->ai != NULL) {
            state = AIStateFind(state_name, target->ai->processor.base_aiscript);
            if (state != NULL) {
                target->ai->processor.nactive_refscripts = 0;
                AIScriptProcessorInit(system, target->ai, &target->ai->processor, NULL, NULL, NULL, 0, target->ai->processor.base_aiscript,
                                      state);
            }
        }
    }
    return 1;
}

int Action_SetAIOverrideControl(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                float elapsed) {
    APIOBJECT *object = NULL;
    int enabled = 1;
    int index;
    char *value;
    GAMEOBJECT *character;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = packet->apiobj;
        }
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "character");
            if (value != NULL) {
                if (GetNamedAPIObjectFn != NULL) {
                    object = GetNamedAPIObjectFn(system, value + 10);
                }
            } else if (NuStrICmp("FALSE", params[index]) == 0) {
                enabled = 0;
            }
        }
        if (object != NULL) {
            if (enabled != 0) {
                character = (GAMEOBJECT *)object->objptr;
                if (character != NULL) {
                    character->invulnerable_timer = 0.0f;
                    character->death_timer = 0.0f;
                    character->dead = 0;
                    if (character->player.takeover_source != NULL) {
                        character->player.takeover_source->invulnerable_timer = 0.0f;
                        character->player.takeover_source->death_timer = 0.0f;
                        character->player.takeover_source->dead = 0;
                    }
                }
            }
            object->ai_override_control = enabled;
        }
    }
    return 1;
}

int Action_SetLastSafePathPos(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    int index;
    APIOBJECT *object;
    char *value;
    object = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = packet->apiobj;
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character");
            if (value != NULL) {
                if (GetNamedAPIObjectFn != NULL) {
                    object = GetNamedAPIObjectFn(system, value + 10);
                }
            } else {
                NuStrICmp("FALSE", params[index]);
            }
        }
        if (object != NULL) {
            object->respawn_pos = object->pos;
            object->last_safe_pos = object->pos;
        }
    }
    return 1;
}

int Action_SetDontMove(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    int index;
    char *name;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            name = NuStrIStr(params[index], "character");
            if (name != NULL) {
                object = GetNamedGameObject(system, name + 10);
            } else if (NuStrICmp("FALSE", params[0]) == 0) {
                // This action's FALSE toggle uses the first parameter, not the current one.
                enabled = 0;
            }
        }
        if (object != NULL) {
            object->dont_move = enabled;
        }
    }
    return 1;
}

int Action_DontSetStoppedFlag(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    int index;
    char *value;

    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if (NuStrICmp("FALSE", params[0]) == 0) {
                enabled = 0;
            }
        }
        if (object != NULL) {
            object->dont_set_stopped_flag = enabled;
        }
    }
    return 1;
}

int Action_SetLocator(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    char *name = NULL;
    int personal = 0;
    int indexed = 0;
    int nearest = 0;
    int random_count = 0;
    APIOBJECT *object = NULL;
    AILOCATOR *locator = NULL;
    AILOCATOR *best = NULL;
    float best_distance = 1000000000.0f;
    float distance;
    int index;
    char *value;
    char buffer[64];
    NUVEC delta;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = packet->apiobj;
        }
        if (count != 0) {
            for (index = 0; index < count; index++) {
                value = NuStrIStr(params[index], "name=");
                if (value != NULL) {
                    name = value + 5;
                } else if (NuStrICmp(params[index], "personal") == 0) {
                    personal = 1;
                } else if (NuStrICmp(params[index], "indexed") == 0) {
                    indexed = 1;
                } else if (NuStrICmp(params[index], "nearest") == 0) {
                    nearest = 1;
                } else if ((value = NuStrIStr(params[index], "random=")) != NULL) {
                    random_count = (int)AIParamToFloat(&packet->processor, value + 7);
                } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                    if (GetNamedAPIObjectFn != NULL) {
                        object = GetNamedAPIObjectFn(system, value + 10);
                    }
                }
            }
            if (name != NULL) {
                if (nearest != 0) {
                    index = 0;
                    do {
                        sprintf(buffer, "%s_%d", name, index);
                        index++;
                        locator = AIPathFindLocator(system, buffer);
                        if (locator != NULL) {
                            distance = NuVecDistSqr(&packet->aipos, &locator->pos, &delta);
                            if (distance < best_distance) {
                                best_distance = distance;
                                best = locator;
                            }
                        }
                    } while (locator != NULL);
                    locator = best;
                } else {
                    if (indexed != 0 && packet->apiobj->player_id != -1) {
                        sprintf(buffer, "%s_%d", name, packet->apiobj->player_id);
                    } else if (personal != 0 && packet->apiobj->character_data != NULL) {
                        sprintf(buffer, "%s_%s", name, packet->apiobj->character_data->name);
                    } else if (random_count != 0) {
                        sprintf(buffer, "%s_%d", name, NuRand(NULL) % random_count);
                    } else {
                        sprintf(buffer, name);
                    }
                    locator = AIPathFindLocator(system, buffer);
                }
            }
            if (object != NULL && object->ai != NULL) {
                object->ai->locator = locator;
            }
        }
    }
    return 1;
}

int Action_SnapToLocator(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int i;
    GAMEOBJECT *object;
    char *name;
    int personal;
    int indexed;
    int random_count;
    int check_terrain;
    char *value;
    int player;
    AILOCATOR *locator;
    char locator_name[64];

    object = NULL;
    personal = 0;
    indexed = 0;
    random_count = 0;
    check_terrain = 1;
    name = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (i = 0; i < count; ++i) {
            if ((value = NuStrIStr(params[i], "name")) != NULL) {
                name = value + 5;
            } else if (NuStrIStr(params[i], "personal") != NULL) {
                personal = 1;
            } else if (NuStrIStr(params[i], "indexed") != NULL) {
                indexed = 1;
            } else if ((value = NuStrIStr(params[i], "random")) != NULL) {
                random_count = (int)AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[i], "character")) != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[i], "player=")) != NULL) {
                player = (int)AIParamToFloat(&packet->processor, value + 7) - 1;
                if (player >= 0 && player < 2) {
                    object = Player[player];
                }
            } else if (NuStrIStr(params[i], "dont_check_terrain") != NULL) {
                check_terrain = 0;
            }
        }
        if (object == NULL && packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        if (object == NULL) {
            return 1;
        }
        locator = object->ai_packet.locator;
        if (name != NULL) {
            if (indexed && object->player_index != -1) {
                sprintf(locator_name, "%s_%d", name, object->player_index);
            } else if (personal && object->character_data != NULL) {
                sprintf(locator_name, "%s_%s", name, object->character_data->name);
            } else if (random_count != 0) {
                sprintf(locator_name, "%s_%d", name, NuRand(NULL) % random_count);
            } else {
                sprintf(locator_name, name);
            }
            locator = AIPathFindLocator(system, locator_name);
        }
        if (locator != NULL) {
            object->position = locator->pos;
            object->movement_angle = locator->roty;
            object->facing_angle = locator->roty;
            object->movement_facing_angle = locator->roty;
            object->ai_packet.pathinfo = locator->pathinfo;
            object->initial_position = object->position;
            object->collision_position = object->position;
            plr_lastpos = object->collision_position;
            object->start_position = object->collision_position;
            object->respawn_position = object->position;
            object->last_safe_position = object->position;
            object->ai_update_position = object->position;
            object->velocity = v000;
            InitPlayerShadow(object);
            if (check_terrain != 0) {
                SetPlayerOnSurface(object, 0);
            }
        }
    }
    return 1;
}

int Action_BigJumpToLocator(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    int index;
    GAMEOBJECT *object;
    int personal;
    int indexed;
    int random_count;
    char *name;
    float jump_factor;
    char *value;
    char locator_name[64];
    AILOCATOR *locator;

    personal = 0;
    indexed = 0;
    random_count = 0;
    name = NULL;
    jump_factor = 1.0f;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        processor->action_data3 = packet->locator;

        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "name");
            if (value != NULL) {
                name = value + 5;
            } else if (NuStrIStr(params[index], "personal") != NULL) {
                personal = 1;
            } else if (NuStrIStr(params[index], "indexed") != NULL) {
                indexed = 1;
            } else if ((value = NuStrIStr(params[index], "random")) != NULL) {
                random_count = (int)(AIParamToFloat(&packet->processor, value + 9));
            } else if ((value = NuStrIStr(params[index], "jump_factor=")) != NULL) {
                jump_factor = AIParamToFloat(&packet->processor, value + 12);
                if (jump_factor < 0.0f) {
                    jump_factor = 0.0f;
                }
            }
        }

        if (name != NULL) {
            if (indexed != 0 && object != NULL && object->player_index != -1) {
                sprintf(locator_name, "%s_%d", name, object->player_index);
            } else if (personal != 0 && object != NULL && object->character_data != NULL) {
                sprintf(locator_name, "%s_%s", name, object->character_data->name);
            } else if (random_count != 0) {
                sprintf(locator_name, "%s_%d", name, NuRand(NULL) % random_count);
            } else {
                sprintf(locator_name, name);
            }
            processor->action_data3 = AIPathFindLocator(system, locator_name);
        }

        locator = (AILOCATOR *)processor->action_data3;
        if (locator != NULL) {
            StartBigJump(object, &locator->pos, 0, jump_factor, 1.0f, 0);
            object->ai_packet.pathinfo = locator->pathinfo;
            object->ai_packet.pathpos = locator->pos;
        }
    }
    return object->player.character_context != CHARACTER_CONTEXT_BIG_JUMP;
}

int Action_BigJump(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    NUVEC destination;
    GAMEOBJECT *object;
    GAMEOBJECT *target;
    int check_terrain;
    float jump_factor;
    int slam;
    char *value;
    APIOBJECT *lookup;

    target = NULL;
    slam = 0;
    check_terrain = 0;
    jump_factor = 1.0f;
    destination.x = 1.0e9f;
    destination.y = 1.0e9f;
    destination.z = 1.0e9f;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }

    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "tgt_character=");
            if (value != NULL) {
                if (GetNamedAPIObjectFn != NULL && (lookup = GetNamedAPIObjectFn(system, value + 14)) != NULL) {
                    target = (GAMEOBJECT *)lookup->objptr;
                } else {
                    target = NULL;
                }
            } else if (NuStrICmp(params[index], "slam") == 0) {
                slam = 1;
            } else if ((value = NuStrIStr(params[index], "jump_factor=")) != NULL) {
                jump_factor = AIParamToFloat(&packet->processor, value + 12);
                if (jump_factor < 0.0f) {
                    jump_factor = 0.0f;
                }
            } else if ((value = NuStrIStr(params[index], "x=")) != NULL) {
                destination.x = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "y=")) != NULL) {
                destination.y = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "z=")) != NULL) {
                destination.z = AIParamToFloat(&packet->processor, value + 2);
            } else if (NuStrICmp(params[index], "check_terrain") == 0) {
                check_terrain = 1;
            }
        }

        if (target != NULL) {
            StartBigJump(object, &target->last_safe_position, slam, jump_factor, 1.0f, 0);
            object->ai_packet.pathinfo = target->ai_packet.pathinfo;
            object->ai_packet.pathpos = target->ai_packet.pathpos;
        } else {
            if (destination.x != 1.0e9f && destination.y != 1.0e9f && destination.z != 1.0e9f) {
                StartBigJump(object, &destination, slam, jump_factor, 1.0f, check_terrain);
            } else {
                StartBigJump(object, &object->collision_position, slam, jump_factor, 1.0f, check_terrain);
            }
        }
    }
    return object->player.character_context != CHARACTER_CONTEXT_BIG_JUMP;
}

int Action_SetDoomedEscapeLocator(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                  float elapsed) {
    int index;

    GAMEOBJECT *object;
    char *name;
    int personal;
    int indexed;
    int random_count;
    int take_damage;
    char *value;
    char locator_name[64];

    personal = 0;
    indexed = 0;
    random_count = 0;
    take_damage = 0;
    name = NULL;
    object = NULL;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        if (count != 0) {
            for (index = 0; index < count; ++index) {
                value = NuStrIStr(params[index], "character=");
                if (value != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                } else if ((value = NuStrIStr(params[index], "name")) != NULL) {
                    name = value + 5;
                } else if (NuStrIStr(params[index], "personal") != NULL) {
                    personal = 1;
                } else if (NuStrIStr(params[index], "indexed") != NULL) {
                    indexed = 1;
                } else if (NuStrIStr(params[index], "take_damage") != NULL) {
                    take_damage = 1;
                } else if ((value = NuStrIStr(params[index], "random")) != NULL) {
                    random_count = (int)(AIParamToFloat(&packet->processor, value + 9));
                }
            }
            if (object != NULL) {
                object->doomed_escape_locator = NULL;
                object->doomed_escape_take_damage = 0;
                if (name != NULL) {
                    if (indexed && object->player_index != -1) {
                        sprintf(locator_name, "%s_%d", name, object->player_index);
                    } else if (personal && object->character_data != NULL) {
                        sprintf(locator_name, "%s_%s", name, object->character_data->name);
                    } else if (random_count != 0) {
                        sprintf(locator_name, "%s_%d", name, NuRand(NULL) % random_count);
                    } else {
                        sprintf(locator_name, name);
                    }
                    object->doomed_escape_locator = AIPathFindLocator(system, locator_name);
                    if (object->doomed_escape_locator != NULL) {
                        object->doomed_escape_take_damage = take_damage;
                    }
                }
            }
        }
    }
    return 1;
}

int Action_SnapToPosition(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object = NULL;
    int check_terrain = 1;
    NUVEC position = {0.0f, 0.0f, 0.0f};
    int facing = 0;
    int index;
    char *value;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            if (NuStrIStr(params[index], "player1") != NULL || NuStrIStr(params[index], "player") != NULL) {
                object = player;
            } else if (NuStrIStr(params[index], "player2") != NULL) {
                object = player2;
            } else if ((value = NuStrIStr(params[index], "roty")) != NULL) {
                facing = (int)((int)AIParamToFloat(&packet->processor, value + 5) * 182.04445f);
            } else if ((value = NuStrIStr(params[index], "x")) != NULL) {
                position.x = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "y")) != NULL) {
                position.y = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "z")) != NULL) {
                position.z = AIParamToFloat(&packet->processor, value + 2);
            } else if (NuStrIStr(params[index], "dont_check_terrain") != NULL) {
                check_terrain = 0;
            }
        }
        if (object != NULL) {
            object->position = position;
            object->initial_position = position;
            object->collision_position = position;
            object->movement_angle = (u16)facing;
            object->facing_angle = (u16)facing;
            object->movement_facing_angle = (u16)facing;
            plr_lastpos = position;
            object->start_position = position;
            object->respawn_position = object->position;
            object->last_safe_position = object->position;
            object->ai_update_position = object->position;
            object->velocity = v000;
            InitPlayerShadow(object);
            if (check_terrain != 0) {
                SetPlayerOnSurface(object, 0);
            }
        }
    }
    return 1;
}

int Action_SnapToOrigin(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object;
    int check_terrain;
    char *value;
    AICREATURE *creature;

    check_terrain = 1;
    object = NULL;
    if (first_time == 0) {
        return 1;
    }

    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "character");
        if (value != NULL) {
            object = GetNamedGameObject(system, value + 10);
        } else if (NuStrIStr(params[index], "dont_check_terrain") != NULL) {
            check_terrain = 0;
        }
    }

    if (object == NULL || !object->creature || object->ai_packet.creatdataix == AIPACKET_NO_CREATURE) {
        return 1;
    }

    creature = &system->creatures[object->ai_packet.creatdataix];
    object->position = creature->pos;
    object->movement_angle = (u16)creature->roty;
    object->facing_angle = (u16)creature->roty;
    object->movement_facing_angle = (u16)creature->roty;
    object->ai_packet.pathinfo.onpath = 0;
    object->initial_position = object->position;
    object->collision_position = object->position;
    plr_lastpos = object->collision_position;
    object->start_position = object->collision_position;
    object->respawn_position = object->position;
    object->last_safe_position = object->position;
    object->ai_update_position = object->position;
    object->velocity = v000;
    InitPlayerShadow(object);
    if (check_terrain != 0) {
        SetPlayerOnSurface(object, 0);
    }
    return 1;
}

int Action_SnapToSockPosition(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    GAMEOBJECT *object = NULL;
    SOCKPOSITION sock_position;
    NUVEC offset = {0.0f, 0.0f, 0.0f};
    NUVEC ring_offset;
    int party = 0;
    int from_end = 0;
    float distance = 0.0f;
    int sock_index = 0;
    int index;
    int spread;
    int random_angle;
    int heading;
    float weighted_term;
    float base_dx;
    float base_dy;
    float dx;
    float dy;
    char *value;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            if (NuStrIStr(params[index], "player1") != NULL || NuStrIStr(params[index], "player") != NULL) {
                object = player;
            } else if (NuStrIStr(params[index], "player2") != NULL) {
                object = player2;
            } else if (NuStrIStr(params[index], "party") != NULL) {
                party = 1;
            } else if ((value = NuStrIStr(params[index], "roty")) != NULL) {
                AIParamToFloat(&packet->processor, value + 5);
            } else if ((value = NuStrIStr(params[index], "distance_from_end")) != NULL) {
                distance = AIParamToFloat(&packet->processor, value + 18);
                from_end = 1;
            } else if ((value = NuStrIStr(params[index], "distance")) != NULL) {
                distance = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "sock")) != NULL) {
                sock_index = (int)AIParamToFloat(&packet->processor, value + 5);
            } else if ((value = NuStrIStr(params[index], "dx")) != NULL) {
                AIParamToFloat(&packet->processor, value + 3);
            } else if ((value = NuStrIStr(params[index], "dy")) != NULL) {
                AIParamToFloat(&packet->processor, value + 3);
            }
        }
        if (from_end != 0) {
            sock_position.sock_index = -1;
            if (WORLD->sock_sys == NULL || sock_index < 0 || sock_index >= 32) {
                return 1;
            }
            SetSockPostion(WORLD->sock_sys, &sock_position, sock_index, WORLD->sock_sys->socks[sock_index].length - 1, 1.0f);
            if (sock_position.sock_index == -1) {
                return 1;
            }
        } else {
            SetSockPostion(WORLD->sock_sys, &sock_position, sock_index, 0, 0.0f);
            if (sock_position.sock_index == -1) {
                return 1;
            }
        }
        MoveSockPosition(WORLD->sock_sys, &sock_position, distance, &sock_position);
        weighted_term = (1.0f - NuRandFloat()) * 0.0f;
        base_dx = NuRandFloat() * 0.0f + weighted_term;
        weighted_term = (1.0f - NuRandFloat()) * 0.0f;
        dx = NuRandFloat();
        base_dy = dx * 0.0f + weighted_term;
        heading = sock_position.heading;
        random_angle = NuRand(NULL) % 65536;
        for (index = 0, spread = 0; index < 8; ++index, spread += 65536) {
            if (party != 0) {
                object = Player[index];
            }
            if (object != NULL && (object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
                dx = base_dx;
                dy = base_dy;
                if (index > 1) {
                    ring_offset.x = 1.0f;
                    ring_offset.y = 0.0f;
                    ring_offset.z = 0.0f;
                    NuVecRotateZ(&ring_offset, &ring_offset, NuAngAdd(random_angle, spread / 3));
                    dx = ring_offset.x + base_dx;
                    dy = ring_offset.y + base_dy;
                }
                if (dx != 0.0f || dy != 0.0f) {
                    offset.x = dx;
                    offset.y = dy;
                    offset.z = 0.0f;
                    NuVecRotateX(&offset, &offset, sock_position.midpoint_pitch);
                    NuVecRotateY(&offset, &offset, NuAngAdd(heading, 0x8000));
                } else {
                    offset.x = offset.y = offset.z = 0.0f;
                }
                NuVecAdd(&offset, &offset, &sock_position.midpoint);
                object->position = offset;
                object->movement_angle = heading;
                object->facing_angle = heading;
                object->movement_facing_angle = heading;
                object->initial_position = object->position;
                object->collision_position = object->position;
                plr_lastpos = object->collision_position;
                object->start_position = object->collision_position;
                object->respawn_position = object->position;
                object->last_safe_position = object->position;
                object->ai_update_position = object->position;
                object->velocity = v000;
                InitPlayerShadow(object);
                SetPlayerOnSurface(object, 0);
            }
            if (party == 0) {
                break;
            }
        }
    }
    return 1;
}

int Action_SetOpponent(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *opponent;
    GAMEOBJECT *candidate;
    GAMEOBJECT *droids[8];
    int droid_count;
    int index;
    int player_index;
    int object_index;
    int type;
    char *value;
    opponent = NULL;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        droid_count = 0;
        for (index = 0; index < count; index++) {
            if (NuStrIStr(params[index], "opponent=droid") != NULL) {
                for (player_index = 0; player_index < 8; player_index++) {
                    candidate = Player[player_index];
                    if (candidate != NULL && (candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
                        (candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 &&
                        (candidate->dead == 0 || candidate->invulnerable_timer > 0.0f) && !candidate->not_with_party &&
                        (candidate->character_data->model_flags & CHARACTER_MODEL_DROID) != 0) {
                        droids[droid_count++] = candidate;
                    }
                }
                if (droid_count != 0) {
                    g_unk00669afc = (g_unk00669afc + 1) % droid_count;
                    opponent = droids[g_unk00669afc];
                }
            } else if (NuStrIStr(params[index], "opponent=nearest_enemy") != NULL) {
                object->opponent = NULL;
            } else if ((value = NuStrIStr(params[index], "opponent=")) != NULL) {
                opponent = GetNamedGameObject(system, value + 9);
            } else if (NuStrICmp(params[index], "last_attacker") == 0) {
                opponent = object->last_attacker;
            } else if ((value = NuStrIStr(params[index], "opponentType")) != NULL) {
                type = 255;
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    type = LevelCharacterTypeIDFn(value + 13);
                    if (type != 255) {
                        type = LevelCharacterGlobalIDFn(type);
                    }
                }
                for (object_index = 0; object_index < HIGHGAMEOBJECT; object_index++) {
                    candidate = &Obj[object_index];
                    if (candidate->id == type) {
                        opponent = candidate;
                        break;
                    }
                }
            }
        }
        object->opponent = opponent;
    }
    return 1;
}

int Action_AttackOpponent(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object;
    int index;
    char *value;
    float range;
    float distance;
    NUVEC delta;

    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "goalrange");
            if (value != NULL) {
                packet->goalrange = AIParamToFloat(&packet->processor, value + 10);
            } else if (NuStrICmp(params[index], "jediGoodie_attack") == 0) {
                processor->action_data2 = 1;
            }
        }
        processor->action_data4 = 0.2f;
    }
    if (packet->opponent != NULL && packet->opponent->ai != NULL) {
        AIMoveInstruction(packet, &packet->opponent->ai->pathpos, NULL, &packet->opponent->ai->pathinfo, 1,
                          packet->opponent->ai->mover + packet->goalrange + packet->mover);
        object->portal_flags |= 8;
        if (FreePlay != 0 && IsCategory(object, 0) == 0 && IsCategory(object, 1) == 0 && object->player_index != -1) {
            processor->action_timer -= elapsed;
            if (processor->action_timer < 0.0f) {
                processor->action_timer = 0.5f;
                object->player.pad->buttons_pressed |= 5;
            }
        } else {
            if (processor->action_data4 > 0.0f) {
                distance = NuVecDistSqr(&packet->opponent->pos, &packet->apiobj->pos, &delta);
                range = packet->opponent->ai->mover + object->ai_packet.mover + processor->action_data4;
                if (distance < range * range) {
                    object->player.pad->buttons_pressed |= 0x80;
                    if (processor->action_data2 != 0) {
                        object->portal_flags |= 0x80;
                    }
                }
            } else {
                object->player.pad->runtime_flags |= 2;
                object->player.pad->buttons_pressed |= 0x80;
                if (processor->action_data2 != 0) {
                    object->portal_flags |= 0x80;
                }
            }
        }
    }
    return 0;
}

int Action_EngageOpponent(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object;
    float initial_fire_fraction;
    int explicit_fire_range = 0;
    int index;
    char *value;
    GAMEOBJECT *opponent = NULL;
    NUVEC difference;
    float distance_squared;
    float goal_range;
    float stopping_distance;

    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }

    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    index = 0;
    if (first_time != 0) {
        processor->action_data5 = g_unk006457f0;
        packet->goalrange = g_unk006457ec;
        initial_fire_fraction = NuRandFloat();

        for (; index < count; ++index) {
            value = NuStrIStr(params[index], "firerange");
            if (value != NULL) {
                processor->action_data4 = AIParamToFloat(&packet->processor, value + 10);
                explicit_fire_range = 1;
            } else if ((value = NuStrIStr(params[index], "goalrange")) != NULL) {
                packet->goalrange = AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[index], "minrange=")) != NULL) {
                packet->goalrange = AIParamToFloat(&packet->processor, value + 9);
                processor->action_data1 |= AIENGAGE_KEEP_RANGE;
            } else if (NuStrIStr(params[index], "static") != NULL) {
                packet->goalrange = 0.0f;
            } else if (NuStrIStr(params[index], "offscreen") != NULL) {
                processor->action_data1 |= AIENGAGE_OFFSCREEN;
            } else if (NuStrIStr(params[index], "no_fire_in_minicut") != NULL) {
                processor->action_data1 |= AIENGAGE_NO_FIRE_IN_MINICUT;
            } else if (NuStrIStr(params[index], "circle") != NULL) {
                packet->clockwise = !packet->clockwise;
                processor->action_data1 |= AIENGAGE_CIRCLE;
            } else if ((value = NuStrIStr(params[index], "fireinterval")) != NULL) {
                processor->action_data5 = AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[index], "opponent=")) != NULL) {
                processor->action_data3 = GetNamedGameObject(system, value + 9);
            } else if (NuStrIStr(params[index], "instant") != NULL) {
                initial_fire_fraction = 0.0f;
            }
        }
        processor->action_timer = initial_fire_fraction * processor->action_data5;
        if (!explicit_fire_range) {
            if (packet->goalrange == 0.0f) {
                processor->action_data4 = 9999.9f;
            } else {
                processor->action_data4 = packet->goalrange + g_unk006457f4;
            }
        }
    }

    if (processor->action_data3 != NULL) {
        opponent = (GAMEOBJECT *)processor->action_data3;
        if ((opponent->flags_1fc_word & APIOBJECT_FLAG_IN_USE) == 0 || (opponent->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) == 0 ||
            (opponent->dead != 0 && !(opponent->invulnerable_timer > 0.0f))) {
            opponent = NULL;
        }
    }
    if (opponent == NULL) {
        if (packet->opponent == NULL || packet->opponent->ai == NULL || (opponent = (GAMEOBJECT *)packet->opponent->objptr) == NULL) {
            return 0;
        }
    }

    distance_squared = NuVecDistSqr(&opponent->position, &packet->apiobj->pos, &difference);
    if (packet->goalrange != 0.0f) {
        if ((opponent->flags_1fc_word & 0x80) != 0 && object->model_draw_result == 0) {
            goal_range = 0.1f;
        } else if ((((u64)1 << opponent->object_id) & WORLD->object_sys->line_of_sight[packet->apiobj->objid]) != 0) {
            goal_range = packet->goalrange;
        } else {
            goal_range = 0.1f;
        }
    } else {
        goal_range = packet->goalrange;
    }
    if (goal_range == 0.0f) {
        if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) == 0) {
            packet->facepos = &opponent->position;
        }
    } else {
        stopping_distance = goal_range < opponent->ai_packet.mover ? goal_range : opponent->ai_packet.mover;
        if (!object->head_turn_restricted) {
            processor->action_data1 &= ~AIENGAGE_BACKING_OFF;
        }
        if (object->head_turn_restricted && (object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) != 0) {
            if ((processor->action_data1 & AIENGAGE_BACKING_OFF) != 0) {
                if (distance_squared > (goal_range + g_unk006457f4) * (goal_range + g_unk006457f4)) {
                    processor->action_data1 &= ~AIENGAGE_BACKING_OFF;
                }
            } else if (distance_squared < (goal_range - g_unk006457f4) * (goal_range - g_unk006457f4)) {
                processor->action_data1 |= AIENGAGE_BACKING_OFF;
            }
            if ((processor->action_data1 & AIENGAGE_BACKING_OFF) != 0) {
                AIMoveInstruction(packet, &opponent->ai_packet.pathpos, stopping_distance, &opponent->ai_packet.pathinfo, 2, goal_range);
                packet->speed = 1;
                object->walk_backwards = 1;
            } else {
                AIMoveInstruction(packet, &opponent->ai_packet.pathpos, 0.0f, &opponent->ai_packet.pathinfo, 1, 0.01f);
                packet->speed = 0;
            }
        } else if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) != 0 &&
                   distance_squared < (goal_range - g_unk006457f4) * (goal_range - g_unk006457f4)) {
            AIMoveInstruction(packet, &opponent->ai_packet.pathpos, stopping_distance, &opponent->ai_packet.pathinfo, 2, goal_range);
            packet->speed = 1;
            if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) != 0) {
                object->walk_backwards = 1;
            }
        } else if (distance_squared > (goal_range + g_unk006457f4) * (goal_range + g_unk006457f4) &&
                   (processor->action_data1 & AIENGAGE_KEEP_RANGE) == 0) {
            AIMoveInstruction(packet, &opponent->ai_packet.pathpos, stopping_distance, &opponent->ai_packet.pathinfo, 1, goal_range);
            packet->speed = 0;
        } else if ((processor->action_data1 & AIENGAGE_CIRCLE) != 0) {
            AIMoveInstruction(packet, &opponent->ai_packet.pathpos, stopping_distance, &opponent->ai_packet.pathinfo, 3, goal_range);
            packet->speed = 0;
        } else if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) == 0) {
            packet->facepos = &opponent->position;
        }
    }
    object->portal_flags |= 8;
    if ((((u64)1 << opponent->object_id) & WORLD->object_sys->line_of_sight[object->object_id]) == 0) {
        return 0;
    }
    if (object->head_turn_restricted) {
        return 0;
    }
    if (object->model_draw_result == 0 && (processor->action_data1 & AIENGAGE_OFFSCREEN) == 0) {
        return 0;
    }
    if (!(distance_squared < processor->action_data4 * processor->action_data4)) {
        return 0;
    }
    if (opponent->dead != 0 && !(opponent->invulnerable_timer > 0.0f)) {
        return 0;
    }
    if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) == 0) {
        packet->facepos = &opponent->position;
    }
    if (MiniCutCam != 0 && (processor->action_data1 & AIENGAGE_NO_FIRE_IN_MINICUT) != 0) {
        processor->action_timer = NuRandFloat() * processor->action_data5 + 2.0f;
    } else {
        processor->action_timer -= elapsed;
    }
    if (opponent->dead == 0 && processor->action_timer <= 0.0f) {
        processor->action_timer = (float)((double)(NuRandFloat() * processor->action_data5) + processor->action_data5 * 0.5f);
        if (PartyMemberInWay(object, opponent) == 0) {
            object->player.pad->buttons_pressed |= 0x80;
            object->script_fire_target = opponent;
        }
    }
    return 0;
}

int Action_ShootAtOpponent(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    GAMEOBJECT *object;
    float fraction;
    int explicit_range;
    int index;
    char *value;
    GAMEOBJECT *opponent;
    NUVEC difference;
    float distance;
    int outside_arc;
    NUVEC relative;

    explicit_range = 0;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        processor->action_data5 = g_unk006457f0;
        fraction = NuRandFloat();
        for (index = 0; index < count; ++index) {
            if ((value = NuStrIStr(params[index], "firerange")) != NULL) {
                processor->action_data4 = AIParamToFloat(&packet->processor, value + 10);
                explicit_range = 1;
            } else if (NuStrIStr(params[index], "offscreen") != NULL) {
                processor->action_data1 |= AIENGAGE_OFFSCREEN;
            } else if (NuStrIStr(params[index], "no_fire_in_minicut") != NULL) {
                processor->action_data1 |= AIENGAGE_NO_FIRE_IN_MINICUT;
            } else if ((value = NuStrIStr(params[index], "fireinterval")) != NULL) {
                processor->action_data5 = AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[index], "opponent=")) != NULL) {
                processor->action_data3 = GetNamedGameObject(system, value + 9);
            } else if (NuStrIStr(params[index], "instant") != NULL) {
                fraction = 0.0f;
            } else if (NuStrICmp(params[index], "frontArcOnly") == 0) {
                processor->action_data2 = 1;
            }
        }
        processor->action_timer = fraction * processor->action_data5;
        if (!explicit_range) {
            if (packet->goalrange == 0.0f) {
                processor->action_data4 = 9999.9f;
            } else {
                processor->action_data4 = packet->goalrange + g_unk006457f4;
            }
        }
    }
    opponent = (GAMEOBJECT *)processor->action_data3;
    if (opponent == NULL || (opponent->flags_1fc_word & APIOBJECT_FLAG_IN_USE) == 0 ||
        (opponent->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) == 0 || (opponent->dead != 0 && !(opponent->invulnerable_timer > 0.0f))) {
        if (packet->opponent == NULL || packet->opponent->ai == NULL || (opponent = (GAMEOBJECT *)packet->opponent->objptr) == NULL) {
            return 0;
        }
    }

    distance = NuVecDistSqr(&packet->apiobj->pos, &opponent->position, &difference);
    object->portal_flags |= 8;
    outside_arc = processor->action_data2;
    if (outside_arc != 0) {
        NuVecSub(&relative, &opponent->position, &packet->apiobj->pos);
        NuVecRotateY(&relative, &relative, -packet->apiobj->unk_28a);
        if (relative.z > 0.0f) {
            outside_arc = 0;
        }
    }
    if ((((u64)1 << opponent->object_id) & WORLD->object_sys->line_of_sight[object->object_id]) == 0) {
        return 0;
    }
    if (object->model_draw_result == 0 && (processor->action_data1 & AIENGAGE_OFFSCREEN) == 0) {
        return 0;
    }
    if (!(distance < processor->action_data4 * processor->action_data4)) {
        return 0;
    }
    if (opponent->dead != 0 && !(opponent->invulnerable_timer > 0.0f)) {
        return 0;
    }
    if (outside_arc != 0) {
        return 0;
    }
    packet->facepos = &opponent->position;
    if (MiniCutCam != 0 && (processor->action_data1 & AIENGAGE_NO_FIRE_IN_MINICUT) != 0) {
        processor->action_timer = NuRandFloat() * processor->action_data5 + 2.0f;
    } else {
        processor->action_timer -= elapsed;
    }
    if (opponent->dead == 0 && processor->action_timer <= 0.0f) {
        processor->action_timer = (float)((double)(NuRandFloat() * processor->action_data5) + processor->action_data5 * 0.5f);
        if (PartyMemberInWay(object, opponent) == 0) {
            object->player.pad->buttons_pressed |= 0x80;
            object->script_fire_target = opponent;
        }
    }
    return 0;
}

int Action_EngageObject(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object;
    int nearest = 0;
    char *name = NULL;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }

    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        int index;
        NUHSPECIAL special;
        packet->goalrange = g_unk006457ec;
        processor->action_data5 = g_unk006457f0;

        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], "name");
            if (value != NULL) {
                name = value + 5;
            } else if ((value = NuStrIStr(params[index], "fireinterval")) != NULL) {
                processor->action_data5 = AIParamToFloat(&packet->processor, value + 13);
            } else if (NuStrIStr(params[index], "nearest") != NULL) {
                nearest = 1;
            } else if (NuStrIStr(params[index], "predictive") != NULL) {
                processor->action_data1 = 1;
            }
        }

        processor->action_timer = NuRandFloat() * processor->action_data5;
        if (name != NULL) {
            if (nearest != 0) {
                NUHSPECIAL specials[50];
                int special_count = NuSpecialFindMulti(WORLD->current_gscn, specials, name, 50, 0);
                if (special_count != 0) {
                    float nearest_distance = 1.0e9f;
                    NUVEC difference;
                    for (index = 0; index < special_count; ++index) {
                        NUVEC *position = NuSpecialGetDrawPos(&specials[index]);
                        float distance = NuVecDistSqr(&packet->apiobj->pos, position, &difference);
                        if (distance < nearest_distance) {
                            nearest_distance = distance;
                            processor->action_data3 = position;
                        }
                    }
                }
            } else {
                if (NuSpecialFind(WORLD->current_gscn, &special, name, 1) != 0) {
                    processor->action_data3 = NuSpecialGetDrawPos(&special);
                }
            }
        }

        if (processor->action_data3 != NULL) {
            object->portal_flags |= 0x2000;
            object->player.quick_shoot_timer = NuRandFloat() * processor->action_data5;
        }
    }

    if (processor->action_data3 != NULL) {
        packet->facepos = (NUVEC *)processor->action_data3;
        processor->action_timer -= elapsed;
        object->script_target_position = *(NUVEC *)processor->action_data3;
        object->portal_flags |= 0x1008;
        if (processor->action_timer <= 0.0f) {
            object->engage_predictive = processor->action_data1;
            processor->action_timer = (NuRandFloat() * processor->action_data5) + (processor->action_data5 * 0.5f);
            object->player.pad->buttons_pressed |= 0x80;
        }
    }
    return 0;
}

int Action_GrabVictim(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *victim = NULL;
    int index;
    char *value;

    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time == 0) {
        return 1;
    }
    if (object->ai_packet.opponent != NULL) {
        victim = (GAMEOBJECT *)object->ai_packet.opponent->objptr;
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "victim=");
        if (value != NULL) {
            victim = GetNamedGameObject(system, value + 7);
        }
    }
    if (victim != NULL) {
        GrabVictim(object, victim);
    }
    return 1;
}

int Action_EatVictim(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        EatVictim(((GAMEOBJECT *)packet->apiobj->objptr));
    }
    return 1;
}

int Action_ReleaseVictim(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        ReleaseEat(((GAMEOBJECT *)packet->apiobj->objptr));
    }
    return 1;
}

int Action_FollowDirection(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *target;
    APIOBJECT *opponent;
    AILOCATOR *start;
    AILOCATOR *end;
    float random;
    float distance_squared;
    int index;
    char *value;
    NUVEC destination;
    NUVEC difference;
    start = NULL;
    end = NULL;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        processor->action_pos.x = 0.0f;
        processor->action_pos.y = 0.0f;
        processor->action_pos.z = 1.0f;
        random = NuRandFloat();
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "start=");
            if (value != NULL) {
                start = AIPathFindLocator(system, value + 6);
            } else if ((value = NuStrIStr(params[index], "end=")) != NULL) {
                end = AIPathFindLocator(system, value + 4);
            } else if ((value = NuStrIStr(params[index], "firerange")) != NULL) {
                processor->action_data4 = AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[index], "fireinterval")) != NULL) {
                processor->action_data5 = AIParamToFloat(&packet->processor, value + 13);
            }
        }
        if (start != NULL && end != NULL) {
            NuVecSub(&processor->action_pos, &end->pos, &start->pos);
            NuVecNorm(&processor->action_pos, &processor->action_pos);
        }
        processor->action_timer = random * processor->action_data5;
        NuVecScale(&processor->action_pos, &processor->action_pos, g_unk006457f8);
    }
    NuVecAdd(&destination, &object->position, &processor->action_pos);
    AIMoveInstruction(packet, &destination, 0.0f, NULL, 1, 0.0f);
    if (processor->action_data4 > 0.0f && packet->opponent != NULL && packet->opponent->ai != NULL) {
        distance_squared = NuVecDistSqr(&packet->apiobj->pos, &packet->opponent->pos, &difference);
        opponent = packet->opponent;
        if ((((u64)1 << opponent->objid) & WORLD->object_sys->line_of_sight[object->object_id]) != 0 && object->model_draw_result != 0 &&
            distance_squared < processor->action_data4 * processor->action_data4) {
            target = ((GAMEOBJECT *)opponent->objptr);
            if (opponent->dead == 0 || target->invulnerable_timer > 0.0f) {
                processor->action_timer -= elapsed;
                if (packet->opponent->dead == 0 && processor->action_timer <= 0.0f) {
                    processor->action_timer = (float)((double)(NuRandFloat() * processor->action_data5) + processor->action_data5 * 0.5f);
                    object->player.pad->buttons_pressed |= 0x80;
                    object->script_fire_target = ((GAMEOBJECT *)packet->opponent->objptr);
                }
            }
        }
    }
    return 0;
}

int Action_PressSpecialButton(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    GAMEOBJECT *object = packet != NULL && packet->apiobj != NULL ? (GAMEOBJECT *)packet->apiobj->objptr : NULL;
    if (object != NULL) {
        object->player.pad->buttons_pressed |= GAMEPAD_SPECIAL;
    }
    return 1;
}

int Action_PressTagButton(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object;
    object = packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL
                 ? ((GAMEOBJECT *)packet->apiobj->objptr)
                 : NULL;
    if (object != NULL) {
        object->player.pad->buttons_pressed |= GAMEPAD_TAG;
    }
    return 1;
}

int Action_PressActionButton(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                             float elapsed) {
    GAMEOBJECT *object = packet != NULL && packet->apiobj != NULL ? (GAMEOBJECT *)packet->apiobj->objptr : NULL;
    if (object != NULL) {
        object->player.pad->buttons_pressed |= GAMEPAD_ACTION;
        object->portal_flags |= 0x80;
        object->portal_flags |= 8;
    }
    return 1;
}

int Action_UseWeapon(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    GAMEOBJECT *object = packet != NULL && packet->apiobj != NULL ? (GAMEOBJECT *)packet->apiobj->objptr : NULL;
    if (object != NULL) {
        object->portal_flags |= 0x4000000;
    }
    return 1;
}

int Action_SetInvulnerable(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int types[10];
    int type_count;
    int still_take_hit;
    GAMEOBJECT *object;
    int enabled;
    char *value;
    int local_type;
    int global_type;
    GAMEOBJECT *candidate;
    int index;
    int object_index;
    int type_index;
    enabled = 1;
    type_count = 0;
    still_take_hit = 0;
    object = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "type");
            if (value != NULL) {
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    local_type = LevelCharacterTypeIDFn(value + 5);
                    if (local_type != 0xff) {
                        global_type = LevelCharacterGlobalIDFn(local_type);
                        if (global_type != 0xff && type_count < 10) {
                            types[type_count++] = global_type;
                        }
                    }
                }
                continue;
            }
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                enabled = 0;
            } else if (NuStrICmp(params[index], "still_do_take_hit_anim") == 0) {
                still_take_hit = 1;
            }
        }

        if (type_count != 0) {
            candidate = Obj;

            for (object_index = 0; object_index < HIGHGAMEOBJECT; ++object_index, ++candidate) {
                if (!(candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) ||
                    !candidate->creature) {
                    continue;
                }
                for (type_index = 0; type_index < type_count; ++type_index) {
                    if (candidate->id == types[type_index]) {
                        if (enabled) {
                            candidate->invulnerable = 1;
                            candidate->still_take_hit = still_take_hit;
                        } else {
                            candidate->invulnerable = 0;
                        }
                    }
                }
            }
        } else if (object != NULL && object->creature) {
            if (enabled) {
                object->invulnerable = 1;
                object->still_take_hit = still_take_hit;
            } else {
                object->invulnerable = 0;
            }
        }
    }
    return 1;
}

int Action_DontAvoidCharacter(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    int index;
    GAMEOBJECT *object;
    GAMEOBJECT *dont_avoid;
    int enabled;
    char *value;

    enabled = 1;
    dont_avoid = NULL;
    object = NULL;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
                continue;
            }
            value = NuStrIStr(params[index], "dont_avoid=");
            if (value != NULL) {
                dont_avoid = GetNamedGameObject(system, value + 11);
                continue;
            }
            if (NuStrICmp(params[index], "FALSE") == 0) {
                enabled = 0;
            }
        }
        if (object != NULL && dont_avoid != NULL) {
            if (enabled != 0) {
                object->ai_packet.dont_avoid_mask |= (u64)1 << dont_avoid->object_id;
            } else {
                object->ai_packet.dont_avoid_mask &= ~((u64)1 << dont_avoid->object_id);
            }
        }
    }
    return 1;
}

int Action_DontPush(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int types[10];
    int type_count;
    int enabled;
    GAMEOBJECT *object;
    GAMEOBJECT *candidate;
    char *value;
    int type;
    int index;
    int type_index;

    enabled = 1;
    type_count = 0;
    object = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "type");
            if (value != NULL) {
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    type = LevelCharacterTypeIDFn(value + 5);
                    if (type != 0xff) {
                        type = LevelCharacterGlobalIDFn(type);
                        if (type != 0xff && type_count < 10) {
                            types[type_count++] = type;
                        }
                    }
                }
            } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                enabled = 0;
            }
        }
        if (type_count != 0) {
            candidate = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; ++index, ++candidate) {
                if ((candidate->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
                    candidate->creature) {
                    for (type_index = 0; type_index < type_count; ++type_index) {
                        if (candidate->id == types[type_index]) {
                            candidate->flags_1fc_bit_1 = enabled;
                        }
                    }
                }
            }
        } else {
            object->flags_1fc_bit_1 = enabled;
        }
    }
    return 1;
}

int Action_PressJumpButton(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    GAMEOBJECT *object;
    object = packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL
                 ? ((GAMEOBJECT *)packet->apiobj->objptr)
                 : NULL;
    if (object != NULL) {
        object->player.pad->buttons_pressed |= GAMEPAD_JUMP;
    }
    return 1;
}

int Action_AddToSet(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object;
    int creature_set;
    if (first_time == 0 || packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    for (index = 0; index < count; ++index) {
        if (NuStrICmp(params[index], "Reset") == 0) {
            object->creature_set = 0;
            continue;
        }
        creature_set = (int)(AIParamToFloat(&packet->processor, params[index]));
        if (creature_set > 0 && creature_set <= 16) {
            object->creature_set = (unsigned char)(creature_set);
            ++aicreature_sets_alive[creature_set - 1];
        }
    }
    return 1;
}

int Action_SetControlSystem(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->ai_packet.control_system = 0;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "rotational") == 0) {
                object->ai_packet.control_system = 1;
            }
        }
    }
    return 1;
}

int Action_SetSpline(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object;
    NUGSPLINE *spline;
    int looping;
    char *value;
    SPLINEPOS *position;

    spline = NULL;
    looping = 0;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "spline=");
            if (value != NULL) {
                spline = NuSplineFind(WORLD->current_gscn, value + 7);
            } else if (NuStrICmp(params[index], "looping") == 0) {
                looping = 1;
            }
        }

        position = &object->movement_spline_position;
        memset(position, 0, sizeof(*position));
        if (spline != NULL) {
            InitSplinePosition(position, spline, 0.0f, looping);
        }
    }
    return 1;
}

int Action_SetZeroAcceleration(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    int index;
    GAMEOBJECT *object;
    int enabled;

    enabled = 1;
    object = NULL;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        for (index = 0; index < count; ++index) {
            if (NuStrIStr(params[index], "player1") != NULL || NuStrIStr(params[index], "player") != NULL) {
                object = player;
            } else if (NuStrIStr(params[index], "player2") != NULL) {
                object = player2;
            } else if (NuStrIStr(params[index], "FALSE") != NULL) {
                enabled = 0;
            }
        }
        if (object != NULL) {
            object->ai_packet.flags = (object->ai_packet.flags & ~AIPACKET_ZERO_ACCELERATION) | ((enabled & 1) << 18);
        }
    }
    return 1;
}

int Action_BreakFormation(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    if (packet != NULL && packet->group != NULL) {
        packet->group->in_formation = 0;
    }
    return 1;
}

int Action_FormationMove(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    if (packet != NULL && packet->group != NULL) {
        packet->group->in_formation = 1;
    }
    return 1;
}

static ZIPUP *LocalGetRandomSpawnZipUp(ZIPUP **zipups, int count) {
    int candidate_count = 0;
    ZIPUP *result = NULL;
    int candidates[32];
    int selected;
    int i;

    if (count > 32) {
        count = 32;
    }
    for (i = 0; i < count; i++) {
        if (zipups[i] != NULL && zipups[i]->active != 0) {
            candidates[candidate_count++] = i;
        }
    }
    if (candidate_count != 0) {
        selected = NuRandInt() % candidate_count;
        result = zipups[selected];
        zipups[selected] = NULL;
    }
    return result;
}

static ZIPUP *FindSpawnZipUp(char *name) {
    int i;
    ZIPUP *zipup = WORLD->zipups;

    for (i = 0; i < WORLD->zipup_count; i++, zipup++) {
        if (zipup->active != 0 && zipup->path != NULL && zipup->path->name != NULL && NuStrICmp(name, zipup->path->name) == 0) {
            return zipup;
        }
    }
    return NULL;
}

int Action_CreateCreatures(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int param_count, int first_time,
                           float elapsed) {
    NUVEC position;
    int index;
    int minimum = -1;
    int maximum = -1;
    int model_count = 0;
    int grouped = 1;
    int count = 1;
    int offset_applied = 0;
    int surface = 1;
    int onscreen = 0;
    int cheap = 0;
    AILOCATOR *locators[32] = {NULL};
    int locator_count = 0;
    int creature_set = 0;
    ZIPUP *zipups[32];
    unsigned char models[10];
    char script[64] = "default";
    GAMEOBJECT *rider = NULL;
    int across = 2;
    float xspacing = 0.8f;
    float zspacing = 0.8f;
    NUVEC offset = {0.0f, 0.0f, 0.0f};
    AIPATHINFO *path = NULL;
    int yaw = 0;
    float crate_height = 0.0f;
    float crate_delay = 0.0f;
    int zipup_count = 0;
    float delay = 0.0f;
    int zipdown = 0;
    float fall_chance = 0.0f;
    int nearest = 0;
    int offscreen = 0;
    float max_range = 1000000000.0f;
    AILOCATORGROUP *locator_group = NULL;
    char *value;
    unsigned char model;
    AILOCATOR *locator;
    ZIPUP *zipup;
    float clip_radius;
    AIGROUP *group;
    int member;
    int members;
    GAMEOBJECT *object;
    int i;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            path = &packet->pathinfo;
            position = packet->apiobj->pos;
            yaw = packet->apiobj->unk_28a;
        }
        for (index = 0; index < param_count; ++index) {
            if ((value = NuStrIStr(params[index], "mingroupsize")) != NULL) {
                minimum = (int)AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[index], "maxgroupsize")) != NULL) {
                maximum = (int)AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[index], "groupsize")) != NULL) {
                count = (int)AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[index], "locator_group=")) != NULL) {
                locator_group = AILocatorGroupSysFindGroup(WORLD->locator_groups, value + 14);
                if (locator_group != NULL) {
                    AILocatorGroup_CheckLocatorsStillAssigned(locator_group);
                    for (i = 0; i < locator_group->count && locator_count < 32; ++i) {
                        if (locator_group->owners[i] == 0xff) {
                            locators[locator_count++] = locator_group->locators[i];
                        }
                    }
                }
            } else if (NuStrIStr(params[index], "locator=mylocator") != NULL) {
                if (packet != NULL && packet->locator != NULL && locator_count < 32) {
                    locators[locator_count++] = packet->locator;
                }
            } else if ((value = NuStrIStr(params[index], "locator")) != NULL) {
                if (locator_count < 32) {
                    locator = AIPathFindLocator(system, value + 8);
                    if (locator != NULL) {
                        locators[locator_count++] = locator;
                    }
                }
            } else if ((value = NuStrIStr(params[index], "max_range_to_player=")) != NULL) {
                max_range = AIParamToFloat(&packet->processor, value + 20);
            } else if ((value = NuStrIStr(params[index], "zipup")) != NULL) {
                if (locator_count < 32) {
                    zipup = FindSpawnZipUp(value + 6);
                    if (zipup != NULL) {
                        zipups[zipup_count++] = zipup;
                    }
                }
            } else if (NuStrIStr(params[index], "type=randommap") != NULL) {
                if (WORLD->level_idx == 0xb0) {
                    model = GetRandomMapType();
                    if (model != 0xff && model_count < 10) {
                        models[model_count++] = model;
                    }
                }
            } else if ((value = NuStrIStr(params[index], "type")) != NULL) {
                value += 5;
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    if (WORLD->level_idx == 0xb0) {
                        if (NuStrICmp("Barman", value) == 0) {
                            if (apicharsys->playermodelids[0x10] != -1 && model_count < 10) {
                                models[model_count++] = 0x10;
                            }
                        } else if (NuStrICmp("JABBA", value) == 0) {
                            if (apicharsys->playermodelids[0xb2] != -1 && model_count < 10) {
                                models[model_count++] = 0xb2;
                            }
                        }
                    } else {
                        model = LevelCharacterTypeIDFn(value);
                        if (model != 0xff) {
                            model = LevelCharacterGlobalIDFn(model);
                            if (model != 0xff && model_count < 10) {
                                models[model_count++] = model;
                            }
                        }
                    }
                }
            } else if ((value = NuStrIStr(params[index], "script")) != NULL) {
                NuStrCpy(script, value + 7);
            } else if ((value = NuStrIStr(params[index], "xspacing")) != NULL) {
                xspacing = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "zspacing")) != NULL) {
                zspacing = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "xoffset")) != NULL) {
                offset.x = AIParamToFloat(&packet->processor, value + 8);
            } else if ((value = NuStrIStr(params[index], "yoffset")) != NULL) {
                offset.y = AIParamToFloat(&packet->processor, value + 8);
            } else if ((value = NuStrIStr(params[index], "zoffset")) != NULL) {
                offset.z = AIParamToFloat(&packet->processor, value + 8);
            } else if ((value = NuStrIStr(params[index], "nacross")) != NULL) {
                across = (int)AIParamToFloat(&packet->processor, value + 8);
            } else if ((value = NuStrIStr(params[index], "addtoset=")) != NULL) {
                creature_set = (int)AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "crate_height=")) != NULL) {
                crate_height = AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[index], "crate_delay=")) != NULL) {
                crate_delay = AIParamToFloat(&packet->processor, value + 12);
            } else if (NuStrICmp("not_grouped", params[index]) == 0) {
                grouped = 0;
            } else if (NuStrICmp("dont_set_on_surface", params[index]) == 0) {
                surface = 0;
            } else if (NuStrICmp("zipdown", params[index]) == 0) {
                zipdown = 1;
            } else if (NuStrICmp("nearest_player", params[index]) == 0) {
                nearest = 1;
            } else if (NuStrICmp("off_screen", params[index]) == 0) {
                offscreen = 1;
            } else if (NuStrICmp("on_screen", params[index]) == 0) {
                onscreen = 1;
            } else if ((value = NuStrIStr(params[index], "fall_chance=")) != NULL) {
                fall_chance = AIParamToFloat(&packet->processor, value + 12);
            } else if (NuStrICmp("CheapAsChips", params[index]) == 0) {
                cheap = 1;
            } else if (NuStrIStr(params[index], "ridden_by=myself") != NULL) {
                if (packet != NULL && packet->apiobj != NULL) {
                    rider = (GAMEOBJECT *)packet->apiobj->objptr;
                }
            } else if ((value = NuStrIStr(params[index], "ridden_by=")) != NULL) {
                rider = GetNamedGameObject(system, value + 10);
            }
        }
        if (minimum >= 0) {
            if (maximum > minimum) {
                count = minimum + NuRand(NULL) % (maximum - minimum + 1);
            } else if (maximum == minimum) {
                count = minimum;
            }
        }
        while (count != 0) {
            if (locator_count == 0 && zipup_count == 0 && rider == NULL) {
                break;
            }
            if (model_count == 0) {
                break;
            }
            model = models[NuRand(NULL) % model_count];
            locator = NULL;
            zipup = NULL;
            if (locator_count != 0) {
                if (offscreen != 0) {
                    clip_radius = apicharsys->char_data[model].collision_radius + 0.5f;
                } else {
                    clip_radius = 0.0f;
                }
                if (nearest != 0) {
                    locator = LocalGetNearestLocator(locators, locator_count, clip_radius, &player->position, max_range, onscreen);
                } else if (max_range == 1000000000.0f) {
                    locator = LocalGetRandomLocator(locators, locator_count, clip_radius, NULL, 1000000000.0f, onscreen);
                } else {
                    locator = LocalGetRandomLocator(locators, locator_count, clip_radius, &player->collision_position, max_range, onscreen);
                }
                if (locator == NULL) {
                    break;
                }
                path = &locator->pathinfo;
                position = locator->pos;
                yaw = locator->roty;
                offset_applied = 0;
            } else if (zipup_count != 0) {
                zipup = LocalGetRandomSpawnZipUp(zipups, zipup_count);
                if (zipup == NULL) {
                    break;
                }
                path = NULL;
                position = *(NUVEC *)zipup->path->pts;
                surface = 0;
            } else if (rider != NULL) {
                path = &rider->ai_packet.pathinfo;
                position = rider->ai_packet.pathpos;
                yaw = rider->movement_angle;
            }
            if (offset_applied == 0 && (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f)) {
                NuVecRotateY(&offset, &offset, yaw);
                NuVecAdd(&position, &position, &offset);
                offset_applied = 1;
            }
            if (count > 0) {
                group = NULL;
                if (grouped != 0) {
                    members = count;
                } else {
                    members = 1;
                }
                count -= members;
                for (member = 0; member < members; ++member) {
                    if (member == 0 && members > 1) {
                        group = CreateAIGroup(system, across, xspacing, zspacing, apicharsys->char_data[model].game_character->run_speed);
                    }
                    object = AddDynamicCreature(model, &position, yaw, script, path, group, surface, NULL, NULL, 0, creature_set);
                    if (object != NULL) {
                        object->ai_packet.locator = locator;
                        if (crate_height != 0.0f) {
                            SpawnCreatureFromCrate(object, crate_height, delay);
                        }
                        delay += crate_delay;
                        if (locator_group != NULL && object->ai_packet.locator != NULL) {
                            for (i = 0; i < locator_group->count; ++i) {
                                if (locator_group->locators[i] == object->ai_packet.locator) {
                                    locator_group->owners[i] = object->object_id;
                                    break;
                                }
                            }
                        }
                        if (zipup != NULL) {
                            NUVEC *lower;
                            NUVEC *hook;
                            float dx;
                            float dz;
                            int rotation;
                            int angle;

                            object->player.attached_zipup = zipup;
                            zipup->in_use = 1;
                            object->player.flags_e24 |= 0x100;
                            object->player.character_context = 0x11;
                            object->player.context_animation = 0x2a;
                            lower = (NUVEC *)object->player.attached_zipup->path->pts;
                            object->movement_facing_angle = NuAtan2D(lower[2].x - lower[0].x, lower[2].z - lower[0].z);
                            object->velocity.y = 0.0f;
                            if (object->id != 2) {
                                object->player.weapon_out = 1;
                                if (object->player.weapon_scale < 1.0f) {
                                    object->player.weapon_draw_state = 1;
                                } else {
                                    object->player.weapon_draw_state = 0;
                                }
                            }
                            object->player.context_timer = 0.0f;
                            PlaySfx("ZipUp", &object->collision_position);
                            PlayJumpSfx(object, 0);
                            object->player.jump_variant_state = 0;
                            hook = (NUVEC *)object->player.attached_zipup->path->pts + 1;
                            dx = hook->x - lower->x;
                            dz = hook->z - lower->z;
                            angle = NuAtan2D(hook->y - lower->y, NuFsqrt(dx * dx + dz * dz));
                            rotation = 0x4000 - abs(angle);
                            if (angle < 0) {
                                rotation = -rotation;
                            }
                            object->player.unknown_662 = rotation;
                        } else if (zipdown != 0 && !(fall_chance > 0.0f && NuRandFloat() < fall_chance)) {
                            object->player.character_context = 0x36;
                            object->player.context_animation = 0x2a;
                            object->player.external_force = object->upper_position;
                            SetWeaponOut(object);
                        }
                        if (cheap != 0) {
                            object->flags_1fc_word |= 0x420;
                        }
                        if (rider != NULL) {
                            TakeOverGameObject(rider, object, 0, 1);
                        }
                    }
                }
            }
        }
    }
    return 1;
}

int Action_Launch(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    if (first_time != 0 && packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        StartLaunch(((GAMEOBJECT *)packet->apiobj->objptr));
    }
    return 1;
}

int Action_SelectRandomSpline(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int param_count, int first_time,
                              float elapsed) {
    int index;
    NUGSPLINE *splines[32];
    NUGSPLINE *unused_splines[32];
    int unused_count = 0;
    int count = 0;
    int unused = 0;
    char *value;
    NUGSPLINE *spline;
    GAMEOBJECT *object;
    if (first_time) {
        g_unk00669b00 = NULL;
        for (index = 0; index < param_count; ++index) {
            value = NuStrIStr(params[index], "splines=");
            if (value != NULL) {
                count += NuSplineFindAllBeg(WORLD->current_gscn, value + 8, &splines[count], 32 - count);
            } else if ((value = NuStrIStr(params[index], "spline=")) != NULL) {
                spline = NuSplineFind(WORLD->current_gscn, value + 7);
                if (spline != NULL && count < 32) {
                    splines[count++] = spline;
                }
            } else if (NuStrIStr(params[index], "unused") != NULL) {
                unused = 1;
            }
        }
        if (count != 0) {
            if (unused) {
                object = Obj;
                for (index = 0; index < HIGHGAMEOBJECT; ++index, ++object) {
                    if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
                        object->dead == 0 && object->movement_spline_position.spline != NULL) {
                        object->movement_spline_position.spline->len |= 0x8000;
                    }
                }
                for (index = 0; index < count; ++index) {
                    if (!(splines[index]->len & 0x8000)) {
                        unused_splines[unused_count++] = splines[index];
                    }
                }
                object = Obj;
                for (index = 0; index < HIGHGAMEOBJECT; ++index, ++object) {
                    if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
                        object->dead == 0 && object->movement_spline_position.spline != NULL) {
                        object->movement_spline_position.spline->len &= 0x7fff;
                    }
                }
                if (unused_count != 0) {
                    g_unk00669b00 = unused_splines[qrand() / (0xffff / unused_count + 1)];
                }
            } else {
                g_unk00669b00 = splines[qrand() / (0xffff / count + 1)];
            }
        }
    }
    return 1;
}

int Action_CreateSplineCreatures(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int param_count,
                                 int first_time, float elapsed) {
    int minimum = -1;
    int maximum = -1;
    int count = 1;
    int model_count = 0;
    int use_selected = 0;
    int looping = 0;
    int relative_to_player = 0;
    char script[64] = "default";
    float distance = 0.0f;
    GAMEOBJECT *rider = NULL;
    float min_distance = 1000000000.0f;
    float max_distance = 1000000000.0f;
    int spline_count = 0;
    int creature_set = 0;
    NUVEC spline_offset = {0.0f, 0.0f, 0.0f};
    AILOCATOR *relative_locator = NULL;
    unsigned char models[10];
    NUGSPLINE *splines[32];
    NUGSPLINE *spline;
    unsigned char model;
    char *value;
    NUVEC position;
    NUVEC offset;
    u16 angle;
    u16 pitch;
    int i;

    if (first_time != 0) {
        for (i = 0; i < param_count; i++) {
            if ((value = NuStrIStr(params[i], "mingroupsize")) != NULL) {
                minimum = (int)AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[i], "maxgroupsize")) != NULL) {
                maximum = (int)AIParamToFloat(&packet->processor, value + 13);
            } else if ((value = NuStrIStr(params[i], "groupsize")) != NULL) {
                count = (int)AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[i], "type")) != NULL) {
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    model = LevelCharacterTypeIDFn(value + 5);
                    if (model != 0xff) {
                        model = LevelCharacterGlobalIDFn(model);
                        if (model != 0xff && model_count < 10) {
                            models[model_count++] = model;
                        }
                    }
                }
            } else if ((value = NuStrIStr(params[i], "script")) != NULL) {
                NuStrCpy(script, value + 7);
            } else if ((value = NuStrIStr(params[i], "mindistance")) != NULL) {
                min_distance = AIParamToFloat(&packet->processor, value + 12);
            } else if ((value = NuStrIStr(params[i], "maxdistance")) != NULL) {
                max_distance = AIParamToFloat(&packet->processor, value + 12);
            } else if ((value = NuStrIStr(params[i], "distance")) != NULL) {
                distance = AIParamToFloat(&packet->processor, value + 9);
            } else if (g_unk00669b00 != NULL && NuStrICmp("use_selected_spline", params[i]) == 0) {
                use_selected = 1;
            } else if ((value = NuStrIStr(params[i], "splines=")) != NULL) {
                spline_count += NuSplineFindAllBeg(WORLD->current_gscn, value + 8, &splines[spline_count], 32 - spline_count);
            } else if ((value = NuStrIStr(params[i], "spline=")) != NULL) {
                spline = NuSplineFind(WORLD->current_gscn, value + 7);
                if (spline != NULL && spline_count < 32) {
                    splines[spline_count++] = spline;
                }
            } else if ((value = NuStrIStr(params[i], "x_offset=")) != NULL) {
                spline_offset.x = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[i], "y_offset=")) != NULL) {
                spline_offset.y = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[i], "z_offset=")) != NULL) {
                spline_offset.z = AIParamToFloat(&packet->processor, value + 9);
            } else if (NuStrICmp(params[i], "looping") == 0) {
                looping = 1;
            } else if ((value = NuStrIStr(params[i], "addtoset=")) != NULL) {
                creature_set = (int)AIParamToFloat(&packet->processor, value + 9);
            } else if (NuStrICmp(params[i], "relative_to_player") == 0) {
                relative_to_player = 1;
            } else if ((value = NuStrIStr(params[i], "relative_to_locator=")) != NULL) {
                relative_locator = AIPathFindLocator(system, value + 20);
            } else if (NuStrIStr(params[i], "ridden_by=myself") != NULL) {
                if (packet != NULL && packet->apiobj != NULL) {
                    rider = (GAMEOBJECT *)packet->apiobj->objptr;
                }
            } else if ((value = NuStrIStr(params[i], "ridden_by=")) != NULL) {
                rider = GetNamedGameObject(system, value + 10);
            }
        }
        if (minimum >= 0 && maximum > minimum) {
            count = NuRand(NULL) % (maximum - minimum + 1) + minimum;
        }
        if (min_distance != 1000000000.0f && max_distance != 1000000000.0f) {
            float fraction = NuRandFloat();
            distance = (1.0f - fraction) * min_distance + fraction * max_distance;
        }
        if ((use_selected != 0 || spline_count != 0) && model_count != 0 && count > 0) {
            spline = use_selected != 0 ? g_unk00669b00 : splines[qrand() / (0xffff / spline_count + 1)];
            model = models[NuRand(NULL) % model_count];
            for (i = 0; i < count; i++) {
                GAMEOBJECT *object =
                    AddDynamicCreature(model, NULL, 0, script, NULL, NULL, 0, spline, &spline_offset, looping, creature_set);
                if (object != NULL) {
                    if (relative_to_player != 0) {
                        SPLINEPOS nearest;

                        GetNearestSplinePos(&player->collision_position, &nearest, spline, looping);
                        object->movement_spline_position = nearest;
                    } else if (relative_locator != NULL) {
                        SPLINEPOS nearest;

                        GetNearestSplinePos(&relative_locator->pos, &nearest, spline, looping);
                        object->movement_spline_position = nearest;
                    }
                    if (distance != 0.0f) {
                        MoveSplinePosition(&object->movement_spline_position, distance);
                        PointAlongSpline(object->movement_spline_position.spline, object->movement_spline_position.along, &position, &angle,
                                         &pitch, object->movement_spline_position.looping);
                        object->movement_facing_angle = angle;
                        object->facing_angle = angle;
                        object->movement_angle = angle;
                        object->pitch_angle = -pitch;
                        if (object->movement_spline_offset.x != 0.0f || object->movement_spline_offset.y != 0.0f ||
                            object->movement_spline_offset.z != 0.0f) {
                            NuVecRotateX(&offset, &object->movement_spline_offset, object->pitch_angle);
                            NuVecRotateY(&offset, &offset, object->movement_angle);
                            NuVecAdd(&position, &position, &offset);
                        }
                        object->position = position;
                        object->initial_position = position;
                        object->collision_position = position;
                        plr_lastpos = position;
                        object->start_position = plr_lastpos;
                        GameObjectOrigin(object);
                        object->last_safe_position = object->position;
                        object->ai_update_position = object->position;
                    }
                    if (rider != NULL) {
                        TakeOverGameObject(rider, object, 0, 1);
                    }
                }
            }
        }
    }
    return 1;
}

int Action_SetSpeed(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    if (packet == NULL || first_time == 0) {
        return 1;
    }
    packet->speed_override = 0.0f;
    if (count == 0) {
        return 1;
    }
    if (NuStrICmp(params[0], "default") != 0) {
        packet->speed_override = AIParamToFloat(&packet->processor, params[0]);
    }
    return 1;
}

int Action_SetRunSpeed(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    GAMEOBJECT *object;
    int i;
    char *value;
    float multiplier = 1.0f;
    float maximum = 1000000000.0f;
    float speed;
    int multiply = 0;

    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time) {
        speed = 1000000000.0f;
        if (count != 0) {
            for (i = 0; i < count; i++) {
                value = NuStrIStr(params[i], "multiply=");
                if (value != NULL) {
                    multiplier = AIParamToFloat(&packet->processor, value + 9);
                    multiply = 1;
                } else if (NuStrICmp(params[i], "max=default") == 0) {
                    maximum = object->character_data->game_character->run_speed;
                } else if (NuStrICmp(params[i], "default") == 0) {
                    speed = object->character_data->game_character->run_speed;
                } else if (NuStrICmp(params[i], "clear") != 0) {
                    if ((value = NuStrIStr(params[i], "max=")) != NULL) {
                        maximum = AIParamToFloat(&packet->processor, value + 4);
                    } else if ((value = NuStrIStr(params[i], "seek=")) != NULL) {
                        processor->action_data4 = AIParamToFloat(&packet->processor, value + 5);
                    } else if (NuStrIStr(params[i], "player_run_speed") != NULL) {
                        speed = player->character_data->game_character->run_speed;
                    } else {
                        speed = AIParamToFloat(&packet->processor, params[i]);
                    }
                }
            }
        }
        if (processor->action_data4 == 0.0f) {
            if (multiply) {
                if (object->run_speed_override == 1000000000.0f) {
                    object->run_speed_override = object->character_data->game_character->run_speed;
                }
                object->run_speed_override *= multiplier;
                if (object->run_speed_override > maximum) {
                    object->run_speed_override = maximum;
                }
            } else {
                object->run_speed_override = speed;
            }
            return 1;
        }
        if (multiply) {
            if (object->run_speed_override == 1000000000.0f) {
                processor->action_data5 = object->character_data->game_character->run_speed;
            }
            processor->action_data5 *= multiplier;
            if (processor->action_data5 > maximum) {
                processor->action_data5 = maximum;
            }
        } else {
            processor->action_data5 = speed;
        }
    }
    if (processor->action_data4 > 0.0f && object->run_speed_override < 1000000000.0f) {
        object->run_speed_override = SeekValF(object->run_speed_override, processor->action_data5, processor->action_data4);
        if (NuFabs(object->run_speed_override - processor->action_data5) < 0.01f) {
            object->run_speed_override = processor->action_data5;
            return 1;
        }
        return 0;
    }
    return 1;
}

int Action_SetWalkSpeed(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        object->walk_speed_override = 1000000000.0f;
        if (count != 0 && NuStrICmp(params[0], "default") != 0) {
            object->walk_speed_override = AIParamToFloat(&packet->processor, params[0]);
        }
    }
    return 1;
}

int Action_SetHitPoints(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int i;

    GAMEOBJECT *object;
    int hitpoints;
    int set_max;
    char *value;
    AIMESSAGE *message;

    object = NULL;
    set_max = 1;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        hitpoints = object->character_data->game_character->hitpoints;
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[i], "messageval=")) != NULL) {
                message = CheckAIMessage(gizaimessagesys, value + 11, NULL);
                if (message != NULL) {
                    hitpoints = (int)message->val;
                }
            } else if (NuStrICmp(params[i], "dont_set_max") == 0) {
                set_max = 0;
            } else if (NuStrICmp(params[i], "default") != 0) {
                hitpoints = (int)AIParamToFloat(&packet->processor, params[i]);
            }
        }
        if (object != NULL) {
            if (set_max) {
                object->max_hitpoints = (unsigned char)hitpoints;
            }
            object->current_hp = (signed char)hitpoints;
        }
    }
    return 1;
}

int Action_ActivateTurret(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int active = 1;
    GIZTURRET *turret = NULL;
    int index;

    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            if (NuStrIStr(params[index], "name") != NULL) {
                index++;
                if (index < count) {
                    turret = FindTurret(WORLD->turret_sys, params[index]);
                }
            } else if (NuStrIStr(params[index], "FALSE") != NULL) {
                active = 0;
            }
        }
        if (turret != NULL) {
            if (active != 0) {
                turret->disabled = 0;
            } else {
                turret->disabled = 1;
            }
        }
    }
    return 1;
}

int Action_SetMessage(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    int operation = 0;
    float amount = 0.0f;
    char *name = NULL;
    int index;
    char *value;
    AIMESSAGE *message;
    if (first_time != 0 && gizaimessagesys != NULL && count > 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "name=");
            if (value != NULL) {
                name = value + 5;
            } else if ((value = NuStrIStr(params[index], "value=")) != NULL) {
                amount = AIParamToFloat(&packet->processor, value + 6);
            } else if ((value = NuStrIStr(params[index], "increment=")) != NULL) {
                amount = AIParamToFloat(&packet->processor, value + 10);
                operation = 1;
            } else if ((value = NuStrIStr(params[index], "decrement=")) != NULL) {
                amount = AIParamToFloat(&packet->processor, value + 10);
                operation = -1;
            }
        }
        if (name != NULL) {
            message = CheckAIMessage(gizaimessagesys, name, NULL);
            if (message != NULL) {
                switch (operation) {
                    case -1:
                        message->val -= amount;
                        break;
                    case 0:
                        message->val = amount;
                        break;
                    case 1:
                        message->val = message->val + amount;
                        break;
                }
            }
        }
    }
    return 1;
}

int Action_CopyMessage(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    char *from = NULL;
    char *to = NULL;
    if (first_time != 0 && gizaimessagesys != NULL && count != 0) {
        AIMESSAGE *source;
        AIMESSAGE *destination;
        int index;
        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], "from=");
            if (value != NULL) {
                from = value + 5;
            } else {
                value = NuStrIStr(params[index], "to=");
                if (value != NULL) {
                    to = value + 3;
                }
            }
        }
        if (from != NULL && to != NULL) {
            source = CheckAIMessage(gizaimessagesys, from, NULL);
            destination = CheckAIMessage(gizaimessagesys, to, NULL);
            if (source != NULL && destination != NULL) {
                destination->val = source->val;
            }
        }
    }
    return 1;
}

int Action_AddPart(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    if (first_time != 0) {
        NUHSPECIAL special;
        NUVEC position;
        int index;
        char *value;
        memset(&special, 0, sizeof(special));
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "name");
            if (value != NULL) {
                NuSpecialFind(WORLD->current_gscn, &special, value + 5, 1);
            } else if ((value = NuStrIStr(params[index], "x")) != NULL) {
                position.x = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "y")) != NULL) {
                position.y = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "z")) != NULL) {
                position.z = AIParamToFloat(&packet->processor, value + 2);
            }
        }
        if (NuSpecialExistsFn(&special)) {
            NUVEC velocity;
            NUMTX matrix;
            ADDPART part;
            MakeThrowVector(&velocity, &position, &player->collision_position, &player->velocity, GameDeflectPartSpeed,
                            GameDeflectPartGravity);
            NuMtxSetTranslation(&matrix, &position);
            part = Default_ADDPART;
            part.mtx = &matrix;
            part.mom = &velocity;
            part.radius = 0.1f;
            part.collide_radius = 0.1f;
            part.gravity = GameDeflectPartGravity;
            part.hspecial = &special;
            part.flags = 0x29b;
            part.CollideFn = PartCollide_3D;
            part.frametime = FRAMETIME;
            AddPart(&part);
            NewRumble(player->player.pad->bound_pad, 0.5f);
        }
    }
    return 1;
}

int Action_AddPartDebris(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int i;
    NUVEC offset;
    NUVEC position;
    int type;
    char *value;
    GAMEOBJECT *object;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    type = -1;
    if (first_time) {
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "name");
            if (value != NULL) {
                type = PARTLookupType(value + 5);
            } else if ((value = NuStrIStr(params[i], "dx=")) != NULL) {
                offset.x = AIParamToFloat(&packet->processor, value + 3);
            } else if ((value = NuStrIStr(params[i], "dy=")) != NULL) {
                offset.y = AIParamToFloat(&packet->processor, value + 3);
            } else if ((value = NuStrIStr(params[i], "dz=")) != NULL) {
                offset.z = AIParamToFloat(&packet->processor, value + 3);
            } else if ((value = NuStrIStr(params[i], "x=")) != NULL) {
                position.x = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[i], "y=")) != NULL) {
                position.y = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[i], "z=")) != NULL) {
                position.z = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[i], "character=")) != NULL) {
                object = GetNamedGameObject(system, value + 10);
                if (object != NULL) {
                    position = object->collision_position;
                }
            }
        }
        if (type != -1) {
            NuVecAdd(&position, &position, &offset);
            AddFiniteShotPART(type, &position, 1);
        }
    }
    return 1;
}

/* A missile that turns to its target once it has flown for a while. */
void GuidedMissile_Move(PART *part, float time) {
    NUVEC position;
    NUVEC scale;
    GAMEOBJECT *target;
    float drop;
    int yaw;
    int pitch;
    int count;

    target = (GAMEOBJECT *)part->target;
    if (part->life > guided_life) {
        part->rotate_speed[0] = (int)SeekValF((float)part->rotate_speed[0], 0.0f, 2.0f);
    } else if (target != NULL && part->life > guided_start_time) {
        NUVEC direction;

        NuVecSub(&direction, &target->collision_position, (NUVEC *)&part->mtx._30);
        yaw = NuAtan2D(direction.x, direction.z);
        NuVecRotateY(&direction, &direction, -yaw);
        direction.y = target->collision_position.y + 0.5f - part->mtx._31;
        pitch = -NuAtan2D(direction.y, direction.z);
        part->xrot = SeekRot(part->xrot, pitch, 1.0f);
        part->yrot = SeekRot(part->yrot, yaw, 3.0f);
        part->rotate_speed[0] = guided_rotate_speed;
    } else {
        part->rotate_speed[0] = guided_rotate_speed;
    }
    part->zrot += (int)(part->rotate_speed[0] * FRAMETIME);
    part->mom.x = 0.0f;
    part->mom.y = 0.0f;
    part->mom.z = guided_speed;
    NuVecRotateX(&part->mom, &part->mom, part->xrot);
    NuVecRotateY(&part->mom, &part->mom, part->yrot);
    position.x = part->mtx._30 + part->mom.x * time;
    drop = part->gravity * time;
    position.y = drop + part->mom.y * time + part->mtx._31;
    position.z = part->mtx._32 + part->mom.z * time;
    NuMtxSetRotationX(&part->mtx, NuAngAdd(part->xrot, 0x4000));
    NuMtxRotateY(&part->mtx, part->yrot);
    NuMtxPreRotateY(&part->mtx, part->zrot);
    NuMtxTranslate(&part->mtx, &position);
    if (part->life < 0.2f) {
        scale.x = scale.y = scale.z = part->life / 0.2f;
        NuMtxPreScale(&part->mtx, &scale);
    }
    if (part->use_target_pos) {
        NUVEC momentum;

        count = ParticlesPerFrame(1.0f, FRAMETIME);
        momentum.x = -part->mom.x;
        momentum.y = -part->mom.y;
        momentum.z = -part->mom.z;
        AddGameDebrisMom(WORLD->game_debris_sys, 10, &position, count, &momentum);
    }
}

void GuidedMissile_Kill(PART *part, int reason) {
    AddGameDebris(WORLD->game_debris_sys, 0x7a, (NUVEC *)&part->mtx._30);
    AddGameDebris(WORLD->game_debris_sys, 0x1f, (NUVEC *)&part->mtx._30);
    GameCam_Judder(GameCam, 0.2f, 0, NULL);
    Game_KillPart(part, reason);
    NewRumbleAllPlayers(0.7f, 0.1f, 0);
}

int Action_LaunchGuidedMissile(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    NUVEC offset = {0.0f, 0.0f, 0.0f};
    NUMTX matrix;
    NUVEC scale;
    NUVEC direction;
    NUVEC centre;
    ADDPART part;
    NUHSPECIAL source;
    int index;
    char *value;

    if (first_time) {
        memset(&source, 0, sizeof(source));
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "from=");
            if (value != NULL) {
                NuSpecialFind(WORLD->current_gscn, &source, value + 5, 1);
            } else if ((value = NuStrIStr(params[index], "dx=")) != NULL) {
                offset.x = AIParamToFloat(&packet->processor, value + 3);
            } else if ((value = NuStrIStr(params[index], "dy=")) != NULL) {
                offset.y = AIParamToFloat(&packet->processor, value + 3);
            } else if ((value = NuStrIStr(params[index], "dz=")) != NULL) {
                offset.z = AIParamToFloat(&packet->processor, value + 3);
            }
        }
        if (NuSpecialExistsFn(&source)) {
            matrix = *NuSpecialGetDrawMtx(&source);
            scale = NuMtxGetScale(&matrix);
            scale.x = 1.0f / scale.x;
            scale.y = 1.0f / scale.y;
            scale.z = 1.0f / scale.z;
            NuMtxPreScale(&matrix, &scale);
            if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f) {
                NuMtxTranslate(&matrix, &offset);
            }
            direction.x = 0.0f;
            direction.y = 0.0f;
            direction.z = 1.0f;
            NuVecMtxRotate(&direction, &direction, &matrix);
            part = Default_ADDPART;
            part.mtx = &matrix;
            part.mom = &direction;
            NuSpecialGetRadius(&WORLD->level_objects[0x20a].special, &centre, &part.radius);
            part.i_obj = 0x20a;
            part.radius *= test_missile_scale;
            part.collide_radius = part.radius;
            part.hspecial = &WORLD->level_objects[0x20a].special;
            part.target = player;
            part.flags = 0x831b;
            part.KillFn = GuidedMissile_Kill;
            part.MoveFn = GuidedMissile_Move;
            part.DeflectFn = BobaRocket_Deflect;
            part.CollideFn = (PartFn_Collide *)PartCollide_3D;
            part.frametime = FRAMETIME;
            part.gravity = 0.0f;
            part.draw_scale = test_missile_scale;
            AddPart(&part);
        }
    }
    return 1;
}

int Action_SetHoverPhase(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if ((object->character_data->game_character)->variant != CHARVARIANT_FETT) {
        return 1;
    }

    if (first_time != 0) {
        processor->action_data1 = 1;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                processor->action_data1 = 0;
            }
        }
    }

    if (processor->action_data1 != 0) {
        if (object->player.jump_variant_state == 1) {
            return 1;
        }
        object->player.pad->buttons_pressed |= 0x40;
    } else {
        if (object->player.jump_variant_state != 1) {
            return 1;
        }
        object->player.pad->buttons_pressed |= 0x40;
    }
    return 0;
}

int Action_SetMaxMovementRange(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    int index;
    int range_type;
    float range;
    int all_non_party;
    GAMEOBJECT *object;
    all_non_party = 0;
    range_type = 1;
    range = 0.0f;
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            if (NuStrICmp("Default", params[index]) == 0) {
                range = DEFAULT_MOVE_RANGE;
            } else if (NuStrICmp("All_Non_Party", params[index]) == 0) {
                all_non_party = 1;
            } else if (NuStrICmp("Locator", params[index]) == 0) {
                range_type = 2;
            } else {
                range = AIParamToFloat(processor, params[index]);
            }
        }
        if (all_non_party != 0) {
            object = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
                if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 &&
                    object->creature) {
                    object->ai_packet.move_range = range;
                    if (range > 0.0f) {
                        object->ai_packet.move_range_type = 1;
                    } else {
                        object->ai_packet.move_range_type = 0;
                    }
                }
            }
        } else if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
            object->ai_packet.move_range = range;
            if (range > 0.0f) {
                object->ai_packet.move_range_type = range_type;
            } else {
                object->ai_packet.move_range_type = 0;
            }
        }
    }
    return 1;
}

int Action_SetDefaultMovementRange(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                   float elapsed) {
    int index;
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            DEFAULT_MOVE_RANGE = AIParamToFloat(processor, params[index]);
        }
    }
    return 1;
}

int Action_SetGravityHeight(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    int index;
    GAMEOBJECT *object;
    float minimum;
    float maximum;
    char *value;
    float random;

    minimum = 1.0e9f;
    maximum = 1.0e9f;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags &= ~0x10000000;
        object->gravity_height = 1.0e9f;

        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "reset") == 0) {
                continue;
            }
            value = NuStrIStr(params[index], "min=");
            if (value != NULL) {
                minimum = AIParamToFloat(processor, value + 4);
                continue;
            }
            value = NuStrIStr(params[index], "max=");
            if (value != NULL) {
                maximum = AIParamToFloat(processor, value + 4);
            } else {
                object->gravity_height = AIParamToFloat(processor, params[index]);
            }
        }
        if (minimum != 1.0e9f && maximum != 1.0e9f) {
            random = NuRandFloat();
            object->gravity_height = (1.0f - random) * minimum + random * maximum;
        }
    }
    return 1;
}

int Action_SetScaleOverride(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    int index;
    GAMEOBJECT *object;
    float minimum;
    float maximum;
    char *value;
    float random;

    minimum = 1.0e9f;
    maximum = 1.0e9f;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->scale_override = 1.0e9f;

        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "reset") == 0) {
                continue;
            }
            value = NuStrIStr(params[index], "min=");
            if (value != NULL) {
                minimum = AIParamToFloat(processor, value + 4);
                continue;
            }
            value = NuStrIStr(params[index], "max=");
            if (value != NULL) {
                maximum = AIParamToFloat(processor, value + 4);
            } else {
                object->scale_override = AIParamToFloat(processor, params[index]);
            }
        }
        if (minimum != 1.0e9f && maximum != 1.0e9f) {
            random = NuRandFloat();
            object->scale_override = (1.0f - random) * minimum + random * maximum;
        }
    }
    return 1;
}

int Action_ApplyGravity(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags &= ~APIOBJECT_NO_GRAVITY;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->portal_flags |= APIOBJECT_NO_GRAVITY;
            }
        }
    }
    return 1;
}

int Action_IgnoreShoveSystem(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                             float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time) {
        object->portal_flags |= APIOBJECT_IGNORE_SHOVE_SYSTEM;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->portal_flags &= ~APIOBJECT_IGNORE_SHOVE_SYSTEM;
            }
        }
    }
    return 1;
}

int Action_CannotBeForcedBack(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time) {
        object->flags_ef0 |= APIOBJECT_CANNOT_BE_FORCED_BACK;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->flags_ef0 &= ~APIOBJECT_CANNOT_BE_FORCED_BACK;
            }
        }
    }
    return 1;
}

int Action_CannotBeSeen(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (first_time != 0) {
        object->portal_flags |= APIOBJECT_CANNOT_BE_SEEN;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->portal_flags &= ~APIOBJECT_CANNOT_BE_SEEN;
            }
        }
    }
    return 1;
}

int Action_SetVisibility(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int visible = 1;
    if (first_time != 0) {
        int index;
        NUHSPECIAL special;
        memset(&special, 0, sizeof(special));
        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], (char *)"name");
            if (value != NULL) {
                NuSpecialFind(WORLD->current_gscn, &special, value + 5, 1);
            } else if (NuStrIStr(params[index], (char *)"FALSE") != NULL) {
                visible = 0;
            }
        }
        if (NuSpecialExistsFn(&special) != 0) {
            NuSpecialSetVisibility(&special, visible);
        }
    }
    return 1;
}

int Action_EnableSock(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    int sock_index;
    int enabled;
    enabled = 1;
    sock_index = -1;
    if (first_time != 0) {
        int index;
        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], (char *)"ix=");
            if (value != NULL) {
                sock_index = (int)(AIParamToFloat(&packet->processor, value + 3));
            } else if ((value = NuStrIStr(params[index], (char *)"name=")) != NULL) {
                SOCK *sock = FindSock(WORLD->sock_sys, value + 5);
                if (sock != NULL) {
                    sock_index = sock - WORLD->sock_sys->socks;
                }
            } else if (NuStrIStr(params[index], (char *)"FALSE") != NULL) {
                enabled = 0;
            }
        }
        if (enabled != 0) {
            SockOn(WORLD->sock_sys, sock_index);
        } else {
            SockOff(WORLD->sock_sys, sock_index);
        }
    }
    return 1;
}

int Action_AddDebris(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;

    int handle;
    NUVEC position;
    GAMEOBJECT *object;
    int debris_type;
    char *value;

    handle = -1;
    debris_type = 31;
    position.x = 1000000000.0f;
    position.y = 1000000000.0f;
    position.z = 1000000000.0f;
    object = NULL;
    if (packet != NULL && packet->apiobj != NULL && ((GAMEOBJECT *)packet->apiobj->objptr) != NULL) {
        object = ((GAMEOBJECT *)packet->apiobj->objptr);
    }

    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[index], "x=")) != NULL) {
                position.x = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "y=")) != NULL) {
                position.y = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "z=")) != NULL) {
                position.z = AIParamToFloat(&packet->processor, value + 2);
            } else if ((value = NuStrIStr(params[index], "type")) != NULL) {
                debris_type = FindGameDebris(perm_debrissys, value + 5);
            }
        }

        if (position.x != 1000000000.0f && position.y != 1000000000.0f && position.z != 1000000000.0f) {
            AddFiniteShotDebrisEffect(&handle, WORLD->game_debris_sys->entries[debris_type].effect, &position, 1);
        } else if (object != NULL) {
            AddFiniteShotDebrisEffect(&handle, WORLD->game_debris_sys->entries[debris_type].effect, &object->collision_position, 1);
        }
    }
    return 1;
}

int Action_JudderGameCamera(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    float time = 0.1f;
    int axis = 0;
    if (first_time != 0) {
        int index;
        for (index = 0; index < count; ++index) {
            if (NuStrIStr(params[index], "axis=x") != NULL) {
                axis = 0;
            } else if (NuStrIStr(params[index], "axis=y") != NULL) {
                axis = 1;
            } else if (NuStrIStr(params[index], "axis=z") != NULL) {
                axis = 2;
            } else {
                char *parameter = NuStrIStr(params[index], "time");
                if (parameter != NULL) {
                    time = AIParamToFloat(&packet->processor, parameter + 5);
                }
            }
        }
        if (axis == 2 && qrand() < 0x8000) {
            time = -time;
        }
        GameCam_Judder(GameCam, time, axis, NULL);
    }
    return 1;
}

int Action_CameraShake(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    int index;
    float amount;
    float duration;
    float speed;
    char *value;

    amount = 1.0f;
    duration = 0.0f;
    speed = 1.0f;
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "mul=");
            if (value != NULL) {
                amount = AIParamToFloat(&packet->processor, value + 4);
            } else if ((value = NuStrIStr(params[index], "time=")) != NULL) {
                duration = AIParamToFloat(&packet->processor, value + 5);
            } else if ((value = NuStrIStr(params[index], "speed=")) != NULL) {
                speed = AIParamToFloat(&packet->processor, value + 6);
            }
        }
        GameCam_NewShake(GameCam, amount, duration, speed);
    }
    return 1;
}

int Action_ResetGameCamera(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    if (first_time != 0) {
        GameCam_Reset(GameCam);
    }
    return 1;
}

int Action_PlayCutScene(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    char *name = NULL;
    if (first_time != 0) {
        int i;
        for (i = 0; i < count; ++i) {
            char *value = NuStrIStr(params[i], "name");
            if (value != NULL) {
                name = value + 5;
            }
        }
        if (name != NULL) {
            NewCutScene(NULL, WORLD, name);
        }
    }
    return 1;
}

int Action_SetLevelPath(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    char *path_name;
    char *value;
    GAMEOBJECT *object;
    AIPACKET *object_packet;
    path_name = NULL;
    if (first_time == 0 || system->aipathsys == NULL) {
        return 1;
    }

    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "name");
        if (value != NULL) {
            path_name = value + 5;
        }
    }

    if (AISysSetLevelPath(system, path_name) == 0) {
        return 1;
    }

    for (index = 0; index < 8; ++index) {
        object = Player[index];
        if (object != NULL && (object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
            (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
            object_packet = &object->ai_packet;
            AISysCharacterSetPath(object_packet, system->aipathsys->levelpath);
            AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)object, object_packet, 0xff, (signed char)(object->ground_flags));
        }
    }
    return 1;
}

int Action_SetHint(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int hint_id = -1;
    if (first_time != 0) {
        int index;
        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], "id");
            if (value != NULL) {
                hint_id = (int)AIParamToFloat(&packet->processor, value + 3);
            }
        }
        SetHint(hint_id, 0);
    }
    return 1;
}

int Action_SetHintComplete(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int hint_id = -1;
    int index;
    char *value;
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "id");
            if (value != NULL) {
                hint_id = (int)AIParamToFloat(&packet->processor, value + 3);
            }
        }
        SetHintComplete(hint_id);
    }
    return 1;
}

int Action_CancelHint(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    CancelHint();
    return 1;
}

int Action_DisableNarrowSocks(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    if (params != NULL && count != 0 && params[0] != NULL && NuStrICmp("FALSE", params[0]) == 0) {
        disable_narrow_socks = 0;
        return 1;
    }
    disable_narrow_socks = 1;
    return 1;
}

int Action_CycleCharacter(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object;
    int single_switch;
    int category;
    single_switch = 0;
    if (packet == NULL || packet->apiobj == NULL || ((GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }
    object = ((GAMEOBJECT *)packet->apiobj->objptr);
    if (FreePlay == 0 || object->player_index == -1) {
        return 1;
    }

    if (first_time != 0) {
        int index;
        processor->action_data1 = CHARCATEGORYCOUNT;
        processor->action_data2 = CHARCATEGORYCOUNT;

        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], "time");
            if (value != NULL) {
                processor->action_data4 = AIParamToFloat(&packet->processor, value + 5);
                continue;
            }

            value = NuStrIStr(params[index], "Category");
            if (value != NULL) {
                value += 9;
                for (category = 0; category < CHARCATEGORYCOUNT; category++) {
                    if (NuStrICmp(CharCategory[category].name, value) == 0) {
                        if (processor->action_data1 < CHARCATEGORYCOUNT) {
                            processor->action_data2 = (unsigned char)category;
                        } else {
                            processor->action_data1 = (unsigned char)category;
                        }
                        break;
                    }
                }
                continue;
            }

            value = NuStrIStr(params[index], "min_speed=");
            if (value != NULL) {
                processor->action_data5 = AIParamToFloat(&packet->processor, value + 10);
                continue;
            }

            if (NuStrICmp(params[index], "SingleSwitch") == 0) {
                single_switch = 1;
            }
        }
    }

    if (object->player.character_context == 11) {
        return 0;
    }

    if (processor->action_data1 < CHARCATEGORYCOUNT) {
        if (processor->action_data5 == 0.0f || packet->apiobj->character_data->game_character->run_speed >= processor->action_data5) {
            if (IsCategory(object, processor->action_data1) != 0) {
                return 1;
            }

            if (processor->action_data2 < CHARCATEGORYCOUNT && IsCategory(object, processor->action_data2) != 0) {
                return 1;
            }
        }

        processor->action_timer += elapsed;
        if (processor->action_timer > processor->action_data4) {
            processor->action_timer = 0.0f;
            object->player.pad->buttons_pressed |= 5;
        }
        return 0;
    }

    if (processor->action_data5 != 0.0f) {
        if (packet->apiobj->character_data->game_character->run_speed >= processor->action_data5) {
            return 1;
        }
        processor->action_timer += elapsed;
        if (processor->action_timer > processor->action_data4) {
            processor->action_timer = 0.0f;
            object->player.pad->buttons_pressed |= 5;
        }
    } else if (single_switch != 0) {
        object->player.pad->buttons_pressed |= 5;
        return 1;
    }
    return 1;
}

static unsigned int ParseAIPathCnxFlag(char *name) {
    if (NuStrICmp(name, "JUMP") == 0) {
        return 1;
    }
    if (NuStrICmp(name, "DBLJUMP") == 0) {
        return 2;
    }
    if (NuStrICmp(name, "R2D2GLIDE") == 0) {
        return 4;
    }
    if (NuStrICmp(name, "ZIPUP") == 0) {
        return 8;
    }
    if (NuStrICmp(name, "USEHATCH") == 0) {
        return 0x10;
    }
    if (NuStrICmp(name, "HOVERTUBE") == 0) {
        return 0x40;
    }
    if (NuStrICmp(name, "FORGOODIES") == 0) {
        return LEGO_AIPATHCNX_FORGOODIES;
    }
    if (NuStrICmp(name, "FORBADDIES") == 0) {
        return LEGO_AIPATHCNX_FORBADDIES;
    }
    if (NuStrICmp(name, "OBSTACLE") == 0) {
        return 0x20000000;
    }
    if (NuStrICmp(name, "JUMP_NOW") == 0) {
        return 0x400;
    }
    if (NuStrICmp(name, "DONT_JUMP_NOW") == 0) {
        return 0x800;
    }
    if (NuStrICmp(name, "BLOCK") == 0) {
        return 0x80000000;
    }
    if (NuStrICmp(name, "BIGJUMP") == 0) {
        return 0x1000;
    }
    if (NuStrICmp(name, "REQUIRESPERMISSION") == 0) {
        return 0x2000;
    }
    if (NuStrICmp(name, "NO_DESTINATION_CHECK") == 0) {
        return 0x200;
    }
    return 0;
}

int Action_CnxController(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    AIPATH *path;
    char *from;
    char *to;
    char *object_name;
    char *cutscene_name;
    char *buildit_name;
    int fake_animation_id;
    unsigned int on_flags;
    unsigned int off_flags;
    int both_ways;
    int check_visible;
    int on_obstacle_open;
    int off_obstacle_open;
    int index;
    struct AIPATHCNXCONTROLLER_s *controller;
    from = NULL;
    to = NULL;
    object_name = NULL;
    cutscene_name = NULL;
    buildit_name = NULL;
    check_visible = 0;
    on_flags = 0;
    off_flags = 0;
    both_ways = 0;
    on_obstacle_open = 0;
    off_obstacle_open = 0;
    fake_animation_id = -1;
    path = NULL;
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            char *match;
            unsigned int *flag_target;
            int is_on;
            if (NuStrIStr(params[index], "on_frames") != NULL) {
                continue;
            }
            match = NuStrIStr(params[index], "from=");
            if (match != NULL) {
                from = match + 5;
                continue;
            }
            match = NuStrIStr(params[index], "to=");
            if (match != NULL) {
                to = match + 3;
                continue;
            }
            match = NuStrIStr(params[index], "obj=");
            if (match != NULL) {
                object_name = match + 4;
                continue;
            }
            match = NuStrIStr(params[index], "cutscene=");
            if (match != NULL) {
                cutscene_name = match + 9;
                continue;
            }
            match = NuStrIStr(params[index], "buildit=");
            if (match != NULL) {
                buildit_name = match + 8;
                continue;
            }
            match = NuStrIStr(params[index], "fakeanimid=");
            if (match != NULL) {
                fake_animation_id = (int)AIParamToFloat(&packet->processor, match + 11);
                continue;
            }
            match = NuStrIStr(params[index], "pathname=");
            if (match != NULL) {
                path = AISysFindPath(system, match + 9);
                continue;
            }
            if (NuStrIStr(params[index], "CheckVisible") != NULL) {
                check_visible = 1;
                continue;
            }
            if (NuStrIStr(params[index], "bothways") != NULL) {
                both_ways = 1;
                continue;
            }

            match = NuStrIStr(params[index], "on_flag");
            if (match == NULL) {
                match = NuStrIStr(params[index], "off_flag");
            }
            if (match == NULL) {
                continue;
            } else {
                if (NuStrIStr(params[index], "on_flag") != NULL) {
                    is_on = 1;
                    flag_target = &on_flags;
                    match += 8;
                } else {
                    is_on = 0;
                    flag_target = &off_flags;
                    match += 9;
                }
                if (NuStrIStr(params[index], "OBSTACLE_OPEN") != NULL) {
                    if (is_on) {
                        on_obstacle_open = 1;
                    } else {
                        off_obstacle_open = 1;
                    }
                } else if (NuStrIStr(params[index], "OBSTACLE_CLOSED") != NULL) {
                    if (is_on) {
                        on_obstacle_open = 0;
                    } else {
                        off_obstacle_open = 0;
                    }
                } else {
                    *flag_target |= ParseAIPathCnxFlag(match);
                }
            }
        }

        controller = AIPathCnxControllerCreate(WORLD->ai_path_cnx_control_sys, WORLD->ai_sys, path, from, to, object_name, cutscene_name,
                                               buildit_name, fake_animation_id);
        if (controller != NULL) {
            controller->on_flags = on_flags;
            controller->off_flags = off_flags;
            controller->bothways = both_ways;
            controller->checkvisible = check_visible;
            controller->on_open = on_obstacle_open;
            controller->off_open = off_obstacle_open;
            for (index = 0; index < count; ++index) {
                char range[64];
                char *separator;
                int start_frame;
                int end_frame;
                char *match = NuStrIStr(params[index], "on_frames");
                if (match == NULL) {
                    continue;
                }
                NuStrCpy(range, match + 10);
                separator = NuStrIStr(range, "to");
                if (separator == NULL) {
                    continue;
                }
                *separator = '\0';
                separator += 2;
                start_frame = NuStrICmp(range, "lastframe-1") == 0 ? -2
                              : NuStrICmp(range, "lastframe") == 0 ? -1
                                                                   : (int)(AIParamToFloat(&packet->processor, range));
                end_frame = NuStrICmp(separator, "lastframe-1") == 0 ? -2
                            : NuStrICmp(separator, "lastframe") == 0 ? -1
                                                                     : (int)(AIParamToFloat(&packet->processor, separator));
                if (end_frame >= start_frame || end_frame == -1 || end_frame == -2) {
                    AIPathCnxControllerSetOnRange(controller, start_frame, end_frame);
                }
            }
        }
    }
    return 1;
}

int Action_SetPath(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    AIPATHSYS *path_system;
    GAMEOBJECT *object;
    AIPATH *path;
    char *value;

    int index;
    int path_index;

    path = NULL;
    object = NULL;
    if (first_time != 0 && system != NULL && system->aipathsys != NULL) {
        path_system = system->aipathsys;
        if (packet != NULL && packet->apiobj != NULL) {
            object = ((GAMEOBJECT *)packet->apiobj->objptr);
        }
        if (count != 0) {
            for (index = 0; index < count; ++index) {
                value = NuStrIStr(params[index], "character=");
                if (value != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                } else if (NuStrIStr(params[index], "path=LevelPath") != NULL) {
                    path = system->aipathsys->levelpath;
                } else if ((value = NuStrIStr(params[index], "path")) != NULL) {
                    value += 5;
                    for (path_index = 0; path_index < path_system->npaths; ++path_index) {
                        if (NuStrICmp(path_system->paths[path_index]->name, value) == 0) {
                            path = path_system->paths[path_index];
                            break;
                        }
                    }
                }
            }
        }
        if (object != NULL && path != NULL) {
            AISysCharacterSetPath(&object->ai_packet, path);
            AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, 0xff, 1);
        }
    }
    return 1;
}

int Action_GoToLevelPath(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    AIPATHNODE *node;
    NUVEC difference;
    float distance_squared;
    if (packet == NULL || packet->apiobj == NULL) {
        return 1;
    }
    if (first_time != 0) {
        if (system != NULL && packet->pathinfo.path != NULL && packet->pathinfo.cnx != NULL) {
            if (packet->pathinfo.path != system->aipathsys->levelpath) {
                AISysCharacterSetPath(packet, system->aipathsys->levelpath);
                AISysGetCharacterPathPos(WORLD->ai_sys, packet->apiobj, packet, 0xff, 1);
            }
            return 1;
        }
    } else {
        node = (AIPATHNODE *)processor->action_data3;
        if (node != NULL) {
            distance_squared = NuVecXZDistSqr(&packet->apiobj->pos, &node->p, &difference);
            if (distance_squared < node->r2) {
                memset(&packet->pathinfo, 0, sizeof(packet->pathinfo));
                AISysCharacterSetPath(packet, system->aipathsys->levelpath);
                if ((node->flags & 1) != 0) {
                    AISysCharacterSetPathCnx(packet, &packet->apiobj->pos, &packet->pathinfo.path->cnxs[node->levelcnx], 0);
                }
                return 1;
            }
            AIMoveInstruction(packet, &node->p, 0.0f, &processor->action_pathinfo, 1, packet->goalrange);
        }
    }
    return 0;
}

int Action_MoveAwayFromLastAttacker(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                    float elapsed) {
    int index;
    GAMEOBJECT *object;

    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;

    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            if (AIActionParseSpeedFn != NULL && AIActionParseSpeedFn(params[index], &packet->speed) != 0) {
                continue;
            }
            if (NuStrICmp(params[index], "face") == 0) {
                processor->action_data1 = 1;
            } else {
                packet->goalrange = AIParamToFloat(processor, params[index]);
            }
        }
    }

    if (object != NULL && object->last_attacker != NULL) {
        AIMoveInstruction(packet, &object->last_attacker->ai_packet.pathpos, object->last_attacker->ai_packet.mover,
                          &object->last_attacker->ai_packet.pathinfo, 2, packet->goalrange);
        if (processor->action_data1 != 0) {
            packet->facepos = &object->last_attacker->position;
        }
    }
    return 0;
}

int Action_GoToOriginalPath(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    NUVEC difference;
    GAMEOBJECT *object;
    AIPATH *original_path;
    AIPATH *current_path;
    AIPATHNODE *node;
    AIPATHNODE *target_node;
    AIPATHCNX *connection;
    int index;
    int node_index;
    float distance;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (system == NULL || system->aipathsys == NULL || !object->creature || object->ai_packet.creatdataix == 0xff) {
        return 0;
    }
    original_path = system->creatures[packet->creatdataix].pathinfo.path;
    current_path = packet->pathinfo.path;
    if (first_time != 0) {
        if (current_path == original_path) {
            return 1;
        }
        for (index = 0; index < count; ++index) {
            if (AIActionParseSpeedFn != NULL) {
                AIActionParseSpeedFn(params[index], &packet->speed);
            }
        }
        current_path = packet->pathinfo.path;
        packet->goalnode = NULL;
        if (current_path == NULL) {
            return 0;
        }
        if (current_path != system->aipathsys->levelpath || packet->pathinfo.cnx == NULL || (original_path->flags & 2) == 0) {
            return 0;
        }
        for (node_index = 0; node_index < original_path->nnodes; ++node_index) {
            node = &original_path->nodes[node_index];
            if (node->flags & 1) {
                processor->action_data3 = node;
                AISysCharacterSetPath(packet, packet->pathinfo.path);
                processor->action_pathinfo.cnx = &system->aipathsys->levelpath->cnxs[node->levelcnx];
                processor->action_pathinfo.onpath = 1;
                processor->action_pathinfo.dir = 0;
                connection = processor->action_pathinfo.cnx;
                target_node = &processor->action_pathinfo.path->nodes[connection->ix[0]];
                difference.x = node->p.x - target_node->p.x;
                difference.z = node->p.z - target_node->p.z;
                NuVecRotateY(&difference, &difference, -connection->roty);
                processor->action_pathinfo.dist = difference.z / processor->action_pathinfo.cnx->xzdist;
                processor->action_pathinfo.width = difference.x;
                AIMoveInstruction(packet, &node->p, 0.0f, &processor->action_pathinfo, 1, packet->goalrange);
                return 0;
            }
        }
        return 1;
    }
    node = (AIPATHNODE *)processor->action_data3;
    if (node == NULL) {
        return 0;
    }
    distance = NuVecXZDistSqr(&packet->apiobj->pos, &node->p, &difference);
    if (distance < node->r2) {
        memset(&packet->pathinfo, 0, sizeof(packet->pathinfo));
        AISysCharacterSetPath(packet, original_path);
        AISysCharacterSetPathCnx(packet, &packet->apiobj->pos, packet->dest_pathinfo.cnx, 0);
        return 1;
    }
    AIMoveInstruction(packet, &node->p, 0.0f, &processor->action_pathinfo, 1, packet->goalrange);
    return 0;
}

int Action_SetAnimation(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object;
    i16 animation;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0 && count == 1) {
        animation = FindAnimIX(object->character_data, params[0]);
        if (animation != -1) {
            ResetAnimPacket(&object->anim_packet, animation);
        }
    }
    return 1;
}

int Action_AnimTimeRandom(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object;
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        SetAnimTimeRandom(object->character_model, &object->anim_packet);
    }
    return 1;
}

int Action_LockDoor(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    if (first_time != 0 && count != 0) {
        Obstacle_Lock(params[0], 0);
    }
    return 1;
}

int Action_UnLockDoor(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    if (first_time != 0 && count != 0) {
        Obstacle_Unlock(params[0], 0);
    }
    return 1;
}

int Action_CloseDoor(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    if (first_time != 0 && count != 0) {
        Obstacle_PlayBackwards(params[0], NULL);
    }
    return 1;
}

int Action_OpenDoor(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int i;
    char *name = NULL;
    OBSTACLE *obstacle;
    int stay_open = 0;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            if (NuStrICmp(params[i], "stayopen") == 0) {
                stay_open = 1;
            } else {
                name = params[i];
            }
        }
        if (name != NULL) {
            obstacle = Obstacle_Find(WORLD, name);
            if (obstacle != NULL) {
                Obstacle_PlayForwards(NULL, obstacle, 1, stay_open);
                obstacle->door_close_timer = obstacle->door_close_delay;
            }
        }
    }
    return 1;
}

int Action_ActivateGadget(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int i;
    OBSTACLE *obstacle = NULL;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            obstacle = Obstacle_Find(WORLD, params[i]);
        }
        if (obstacle != NULL) {
            Obstacle_PlayForwards(NULL, obstacle, 1, 0);
        }
    }
    return 1;
}

int Action_PlayObstacle(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int i;
    char *value;
    OBSTACLE *obstacle = NULL;
    int backwards = 0;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "name=");
            if (value != NULL) {
                obstacle = Obstacle_Find(WORLD, value + 5);
            } else if (NuStrICmp(params[i], "backwards") == 0) {
                backwards = 1;
            }
        }
        if (obstacle != NULL) {
            if (backwards != 0) {
                Obstacle_PlayBackwards(NULL, obstacle);
            } else {
                Obstacle_PlayForwards(NULL, obstacle, 1, 0);
            }
        }
    }
    return 1;
}

int Action_DisableObstacle(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int i;
    char *value;
    OBSTACLE *obstacle = NULL;
    int disabled = 1;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "name=");
            if (value != NULL) {
                obstacle = Obstacle_Find(WORLD, value + 5);
            } else if (NuStrICmp(params[i], "FALSE") == 0) {
                disabled = 0;
            }
        }
        if (obstacle != NULL) {
            obstacle->disabled = disabled;
        }
    }
    return 1;
}

int Action_ResetObstacle(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int i;
    char *value;
    OBSTACLE *obstacle = NULL;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "name=");
            if (value != NULL) {
                obstacle = Obstacle_Find(WORLD, value + 5);
            }
        }
        if (obstacle != NULL) {
            Obstacle_Reset(WORLD, obstacle, 0, 0);
        }
    }
    return 1;
}

int Action_SetObstacleToEnd(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    int i;
    char *value;
    OBSTACLE *obstacle = NULL;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "name=");
            if (value != NULL) {
                obstacle = Obstacle_Find(WORLD, value + 5);
            }
        }
        if (obstacle != NULL) {
            Obstacle_SetToEnd(obstacle);
        }
    }
    return 1;
}

int Action_SetObstacleChainPhase(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                 float elapsed) {
    int i;
    char *value;
    int phase = -1;
    OBSTACLE *obstacle = NULL;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            value = NuStrIStr(params[i], "phase");
            if (value != NULL) {
                phase = (int)AIParamToFloat(&packet->processor, value + 6);
            } else {
                obstacle = Obstacle_Find(WORLD, params[i]);
            }
        }
        if (obstacle != NULL && obstacle->chain != -1) {
            ObstacleChain_SetPhase(WORLD, obstacle->chain, phase - 1, 0);
        }
    }
    return 1;
}

int Action_SetObstacleVisbility(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                float elapsed) {
    int visible = 1;
    OBSTACLE *obstacle = NULL;
    int i;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            if (NuStrICmp(params[i], "FALSE") == 0) {
                visible = 0;
            } else {
                obstacle = Obstacle_Find(WORLD, params[i]);
            }
        }
        if (obstacle != NULL) {
            Obstacle_SetVisibility(obstacle, visible);
        }
    }
    return 1;
}

int Action_SetObstacleRepeating(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                float elapsed) {
    int repeating = 1;
    OBSTACLE *obstacle = NULL;
    int i;

    if (first_time != 0 && count != 0) {
        for (i = 0; i < count; i++) {
            if (NuStrICmp(params[i], "FALSE") == 0) {
                repeating = 0;
            } else {
                obstacle = Obstacle_Find(WORLD, params[i]);
            }
        }
        if (obstacle != NULL) {
            Obstacle_SetRepeating(obstacle, repeating);
        }
    }
    return 1;
}

int Action_CanOpenDoors(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        object->flags_1044 |= 1;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "TRUE") == 0) {
                object->flags_1044 |= 1u;
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                object->flags_1044 &= ~1u;
            }
        }
    }
    return 1;
}

int Action_CanShootOffScreen(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                             float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        object->flags_1044 |= 4u;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "TRUE") == 0) {
                object->flags_1044 |= 4u;
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                object->flags_1044 &= ~4u;
            }
        }
    }
    return 1;
}

int Action_KeepWeaponOut(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int index;
    GAMEOBJECT *object = NULL;
    int keep_out = 1;
    char *value;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; ++index) {
                if (NuStrICmp(params[index], "FALSE") == 0) {
                    keep_out = 0;
                } else {
                    value = NuStrIStr(params[index], "character=");
                    if (value != NULL) {
                        object = GetNamedGameObject(system, value + 10);
                    }
                }
            }
        }
        if (object != NULL) {
            object->keep_weapon_out = keep_out;
        }
    }
    return 1;
}

int Action_SnapWeaponOut(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int index;
    GAMEOBJECT *object;
    int enabled;
    int keep_out;
    char *value;

    object = NULL;
    keep_out = -1;
    enabled = 1;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; ++index) {
                value = NuStrIStr(params[index], "character=");
                if (value != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                } else if ((value = NuStrIStr(params[index], "keep_out=")) != NULL) {
                    keep_out = NuStrICmp(value + 9, "TRUE") == 0;
                } else if (NuStrICmp(params[index], "FALSE") == 0) {
                    enabled = 0;
                }
            }
        }

        if (object != NULL) {
            if (enabled != 0) {
                object->player.weapon_out = 1;
                object->player.weapon_scale = 1.0f;
                if (keep_out != -1) {
                    object->keep_weapon_out = keep_out;
                }
            } else {
                object->player.weapon_out = 0;
                object->player.weapon_scale = 0.0f;
                object->keep_weapon_out = 0;
            }
        }
    }
    return 1;
}

int Action_ResetContext(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object;
    char *value;
    int index;
    object = NULL;
    if (!first_time) {
        return 1;
    }
    if (packet != NULL && packet->apiobj != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    if (count != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            }
        }
    }
    if (object != NULL) {
        ClearPlayerContext(object, 1);
        ResetPlayerContexts(&object->player);
    }
    return 1;
}

int Action_PrefersPlayers(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    object->prefers_players = 1;
    if (count != 0) {
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->prefers_players = 0;
            }
        }
    }
    return 1;
}

int Action_SetBoltsDontGetDeflectedBack(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count,
                                        int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    object->bolts_dont_get_deflected_back = 1;
    if (count != 0) {
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->bolts_dont_get_deflected_back = 0;
            }
        }
    }
    return 1;
}

int Action_CanShootObstructions(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    object->can_shoot_obstructions = 1;
    if (count != 0) {
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->can_shoot_obstructions = 0;
            }
        }
    }
    return 1;
}

int Action_CanHitForceObjects(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    object->can_hit_force_objects = 1;
    if (count != 0) {
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->can_hit_force_objects = 0;
            }
        }
    }
    return 1;
}

int Action_CatchUpForbidden(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    int index;
    GAMEOBJECT *object;
    int forbidden;
    char *parameter;

    object = NULL;
    forbidden = 1;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; ++index) {
                parameter = NuStrIStr(params[index], "character=");
                if (parameter != NULL) {
                    object = GetNamedGameObject(system, parameter + 10);
                } else if (NuStrICmp(params[index], "FALSE") == 0) {
                    forbidden = 0;
                }
            }
        }
        if (object != NULL) {
            object->catch_up_forbidden = forbidden;
        }
    }
    return 1;
}

int Action_SetTaggable(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *target = NULL;
    char *value;
    int index;
    int disabled = 0;
    object = NULL;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count > 0) {
            for (index = 0; index < count; ++index) {
                value = NuStrIStr(params[index], "character=");
                if (value != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                } else if ((value = NuStrIStr(params[index], "tag_to=")) != NULL) {
                    target = GetNamedGameObject(system, value + 7);
                } else if (NuStrICmp(params[index], "FALSE") == 0) {
                    disabled = 1;
                }
            }
        }
        if (object != NULL) {
            if (disabled && object->player_controlled) {
                if (TagCharacter(object, target) == 0) {
                    disabled = 0;
                }
                SetPlayer();
            }
            object->tag_disabled = disabled;
        }
    }
    return 1;
}

int Action_CannotDropIn(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object;
    int enabled;
    char *value;

    object = NULL;
    enabled = 1;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[index], "tag_to=")) != NULL) {
                GetNamedGameObject(system, value + 7);
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                enabled = 0;
            }
        }
        if (object != NULL) {
            object->cannot_drop_in = enabled;
        }
    }
    return 1;
}

int Action_NotWithParty(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    char *name;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            name = NuStrIStr(params[index], "character=");
            if (name != NULL) {
                object = GetNamedGameObject(system, name + 10);
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                enabled = 0;
            }
        }
        if (object != NULL) {
            object->not_with_party = enabled;
        }
    }
    return 1;
}

int Action_CanAttack(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    char *name;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            name = NuStrIStr(params[index], "character=");
            if (name != NULL) {
                object = GetNamedGameObject(system, name + 10);
            } else if (NuStrICmp(params[index], "FALSE") == 0) {
                enabled = 0;
            }
        }
        if (object != NULL) {
            object->can_attack = enabled;
        }
    }
    return 1;
}

int Action_TakeDamage(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *hitter;
    GAMEOBJECT *candidate;
    char *value;
    int index;
    int damage;
    int creature_set;
    object = NULL;
    hitter = NULL;
    damage = 1;
    creature_set = 0;
    if (first_time) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count > 0) {
            for (index = 0; index < count; ++index) {
                value = NuStrIStr(params[index], "character=");
                if (value != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                } else if ((value = NuStrIStr(params[index], "hitter=")) != NULL) {
                    hitter = GetNamedGameObject(system, value + 7);
                } else if ((value = NuStrIStr(params[index], "damage=")) != NULL) {
                    damage = (int)AIParamToFloat(&packet->processor, value + 7);
                } else if (NuStrIStr(params[index], "opponent") != NULL) {
                    if (packet != NULL && packet->opponent != NULL) {
                        if (packet->opponent->objptr != NULL) {
                            object = (GAMEOBJECT *)packet->opponent->objptr;
                            if (packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
                                hitter = (GAMEOBJECT *)packet->apiobj->objptr;
                            }
                        }
                    }
                } else if ((value = NuStrIStr(params[index], "set=")) != NULL) {
                    creature_set = (int)AIParamToFloat(&packet->processor, value + 4);
                    if (creature_set < 0 || creature_set > 16) {
                        creature_set = 0;
                    }
                }
            }
        }
        if (creature_set != 0) {
            candidate = Obj;
            for (index = 0; index < HIGHGAMEOBJECT; ++index, ++candidate) {
                if (candidate->flags_1fc_bit_0 && candidate->creature_set == creature_set) {
                    ObjHitObj(hitter, candidate, damage, 0);
                }
            }
        } else if (object != NULL) {
            ObjHitObj(hitter, object, damage, 0);
        }
    }
    return 1;
}

int Action_TagCharacter(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *target = NULL;
    char *value;
    int index;
    object = NULL;
    if (!first_time) {
        return 1;
    }
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    if (count == 0) {
        return 1;
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "character=");
        if (value != NULL) {
            object = GetNamedGameObject(system, value + 10);
        } else if ((value = NuStrIStr(params[index], "tag_to=")) != NULL) {
            target = GetNamedGameObject(system, value + 7);
        }
    }
    if (object != NULL) {
        TagCharacter(object, target);
        SetPlayer();
    }
    return 1;
}

int Action_UseForce(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    GAMEOBJECT *object;
    GIZFORCE *force;
    GIZFORCE *candidates[16];
    char *name;
    int index;
    int candidate_count = 0;

    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        processor->action_data3 = NULL;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "throwable") == 0) {
                processor->action_data1 = 1;
            } else if (NuStrICmp(params[index], "inrange") == 0) {
                processor->action_data2 = 1;
            } else {
                name = NuStrIStr(params[index], "name");
                name = name != NULL ? name + 5 : params[index];
                if (name != NULL && candidate_count < 16) {
                    candidates[candidate_count] = FindForceObject(WORLD, name, 0);
                    if (candidates[candidate_count] != NULL && NuSpecialGetVisibilityFn(&candidates[candidate_count]->special) != 0) {
                        ++candidate_count;
                    }
                }
            }
        }
        if (candidate_count != 0) {
            processor->action_data3 = candidates[NuRandInt() % candidate_count];
        }
    }
    force = (GIZFORCE *)processor->action_data3;
    if (force == NULL || NuSpecialExistsFn(&force->special) == 0) {
        return 1;
    }
    if (((force->config->flags & 8) != 0 || IsCategory(object, 0) == 0) && IsCategory(object, 1) == 0) {
        if (FreePlay != 0) {
            processor->action_timer -= elapsed;
            if (processor->action_timer < 0.0f) {
                processor->action_timer = 0.5f;
                object->player.pad->buttons_pressed |= 5;
            }
        }
    } else if (NuSpecialExistsFn(&force->special) != 0) {
        packet->facepos = NuSpecialGetDrawPos(&force->special);
        object->player.pad->runtime_flags |= 4;
        object->player.gizforce_target = force;
        if (processor->action_data1 != 0) {
            if (packet->nearest_opponent == NULL) {
                object->player.pad->runtime_flags &= ~4;
                object->player.gizforce_target = NULL;
            }
            return 1;
        }
        if (force->complete) {
            return 1;
        }
    }
    return 0;
}

int Action_TriggerBlowUp(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int index;
    char *name;
    GIZFORCE *force = NULL;

    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            name = NuStrIStr(params[index], "name=");
            if (name != NULL) {
                name += 5;
                if (WORLD->level_idx == 0x86 && IsSRHacked3() != 0 && NuStrICmp(name, "boba_pop") == 0) {
                    force = NULL;
                } else {
                    force = FindForceObject(WORLD, name, 0);
                }
            }
        }
        if (force != NULL) {
            BlowUpForceObject(force, 1, -1);
        }
    }
    return 1;
}

int Action_ForcePush(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *action_object;
    int index;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        processor->action_data3 = NULL;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "target=opponent") == 0) {
                processor->action_data3 = packet->opponent;
                if (processor->action_data3 == NULL) {
                    return 1;
                }
            } else {
                char *value = NuStrIStr(params[index], "target=");
                if (value != NULL) {
                    processor->action_data3 = GetNamedGameObject(system, value + 7);
                    if (processor->action_data3 == NULL) {
                        return 1;
                    }
                } else if (NuStrICmp(params[index], "forcepush_highlight_only") == 0) {
                    processor->action_data1 = 1;
                }
            }
        }
        if (object->player.character_context == 0x1c && processor->action_data1 == 0 && object->player.force_target != NULL &&
            processor->action_data3 == NULL) {
            object->player.pad->runtime_flags |= 0x10;
            object->player.force_action_target = (unsigned int)object->player.force_target;
            object->player.force_highlight_only = processor->action_data1;
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.unknown_e20_22 = 0;
            FindForcePushTarget(object, 0, 0);
        }
    }
    if (IsCategory(object, 0) == 0 && IsCategory(object, 1) == 0) {
        if (FreePlay != 0) {
            float timer = processor->action_timer - elapsed;
            processor->action_timer = timer;
            if (timer < 0.0f) {
                processor->action_timer = 0.5f;
                object->player.pad->buttons_pressed |= 5;
            }
        }
    } else {
        object->player.pad->runtime_flags |= 0x10;
        object->player.force_action_target = (unsigned int)processor->action_data3;
        object->player.force_highlight_only = processor->action_data1;
        action_object = *(GAMEOBJECT **)&processor->action_data4;
        if (action_object != NULL) {
            if (action_object != object->player.force_target) {
                return 1;
            }
        } else if (object->player.character_context == 0x1c && object->player.force_target != NULL) {
            *(GAMEOBJECT **)&processor->action_data4 = object->player.force_target;
        }
    }
    return 0;
}

int Action_DeflectPlayersPart(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL || !first_time) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    object->deflect_players_part = 1;
    if (count != 0) {
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "FALSE") == 0) {
                object->deflect_players_part = 0;
            }
        }
    }
    return 1;
}

int Action_SetPathCnxFlag(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    char *from;
    char *to;
    unsigned int add_flags;
    unsigned int remove_flags;
    int set;
    int both_ways;
    int index;
    int direction;
    both_ways = 0;
    set = 1;
    add_flags = 0;
    remove_flags = 0;
    from = NULL;
    to = NULL;
    if (system == NULL || system->aipathsys == NULL || system->aipathsys->npaths == 0 || first_time == 0) {
        return 1;
    }

    for (index = 0; index < count; ++index) {
        unsigned int flag;
        char *match = NuStrIStr(params[index], (char *)"from");
        if (match != NULL) {
            from = match + 5;
            continue;
        }
        match = NuStrIStr(params[index], "to");
        if (match != NULL) {
            to = match + 3;
            continue;
        }
        flag = ParseAIPathCnxFlag(params[index]);
        if (flag != 0) {
            add_flags |= flag;
            if (flag == 0x400) {
                remove_flags |= 0x800;
            } else if (flag == 0x800) {
                remove_flags |= 0x400;
            } else if (flag == 0x20000000u) {
                both_ways = 1;
            }
            continue;
        }
        if (NuStrICmp(params[index], "bothways") == 0) {
            both_ways = 1;
        } else if (NuStrICmp(params[index], "FALSE") == 0) {
            set = 0;
        }
    }

    if (from != NULL && to != NULL) {
        AIPATHCNX *connection = (AIPATHCNX *)AIPAthFindPathCnx(system, system->aipathsys->levelpath, from, to, &direction);
        if (connection != NULL) {
            if (set) {
                connection->flags[direction] |= add_flags;
                connection->flags[direction] &= ~remove_flags;
            } else {
                connection->flags[direction] &= ~add_flags;
            }
            if (both_ways) {
                if (set) {
                    connection->flags[!direction] |= add_flags;
                    connection->flags[!direction] &= ~remove_flags;
                } else {
                    connection->flags[!direction] &= ~add_flags;
                }
            }
        }
    }
    return 1;
}

int Action_PlaySfx(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    NUVEC position;
    NUVEC *position_ptr;
    char *name;
    char play_count;
    float repeat_delay;
    float start_delay;
    int index;

    play_count = 1;
    start_delay = 0.0f;
    repeat_delay = 0.0f;
    position_ptr = NULL;
    name = NULL;
    position.x = 1000000000.0f;
    position.y = 1000000000.0f;
    position.z = 1000000000.0f;
    if (first_time == 0) {
        return 1;
    }

    for (index = 0; index < count; ++index) {
        char *value;

        value = NuStrIStr(params[index], "name=");
        if (value != NULL) {
            name = value + 5;
            continue;
        }
        value = NuStrIStr(params[index], "playcount=");
        if (value != NULL) {
            play_count = (char)AIParamToFloat(&packet->processor, value + 10);
            continue;
        }
        value = NuStrIStr(params[index], "repdelay=");
        if (value != NULL) {
            repeat_delay = AIParamToFloat(&packet->processor, value + 9);
            continue;
        }
        value = NuStrIStr(params[index], "startdelay=");
        if (value != NULL) {
            start_delay = AIParamToFloat(&packet->processor, value + 11);
            continue;
        }
        value = NuStrIStr(params[index], "x=");
        if (value != NULL) {
            position.x = AIParamToFloat(&packet->processor, value + 2);
            continue;
        }
        value = NuStrIStr(params[index], "y=");
        if (value != NULL) {
            position.y = AIParamToFloat(&packet->processor, value + 2);
            continue;
        }
        value = NuStrIStr(params[index], "z=");
        if (value != NULL) {
            position.z = AIParamToFloat(&packet->processor, value + 2);
            continue;
        }
        value = NuStrIStr(params[index], "character_pos=");
        if (value != NULL) {
            GAMEOBJECT *object;
            object = GetNamedGameObject(system, value + 14);
            position_ptr = &object->collision_position;
        }
    }

    if (position_ptr == NULL && position.x != 1000000000.0f && position.y != 1000000000.0f && position.z != 1000000000.0f) {
        position_ptr = &position;
    }
    if (name != NULL) {
        PlayRepeatSfx(name, -1, start_delay, play_count, repeat_delay, position_ptr);
    }
    return 1;
}

int Action_CameraCut(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    NUVEC target_position;
    NUVEC camera_position;
    NUVEC camera_delta;
    float range;
    int rotation_x;
    int rotation_y;
    char *target_locator;
    char *target_character;
    char *target_object;
    char *camera_locator;
    int follow_target;
    int borders;
    int use_current_camera;
    float start;
    float end;
    float blend_in;
    float blend_out;
    char *value;
    NUVEC *target;
    AILOCATOR *locator;
    GAMEOBJECT *object;
    nuhspecial_s special;
    NUMTX *matrix;
    int index;

    follow_target = 0;
    use_current_camera = 0;
    borders = 1;
    start = 0.0f;
    end = 1000000000.0f;
    blend_in = 0.0f;
    blend_out = 0.0f;
    target_position.x = 1000000000.0f;
    target_position.y = 1000000000.0f;
    target_position.z = 1000000000.0f;
    camera_position.x = 1000000000.0f;
    camera_position.y = 1000000000.0f;
    camera_position.z = 1000000000.0f;
    camera_delta.x = 0.0f;
    camera_delta.y = 0.0f;
    camera_delta.z = 0.0f;
    target_locator = NULL;
    target_character = NULL;
    target_object = NULL;
    camera_locator = NULL;
    rotation_y = 0;
    rotation_x = 0;
    range = 1.0f;
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            if (NuStrICmp("Reset", params[index]) == 0) {
                GameCameraMakeMiniCut2(NULL, NULL, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0);
                return 1;
            } else if (NuStrICmp("use_current_campos", params[index]) == 0) {
                use_current_camera = 1;
            } else if ((value = NuStrIStr(params[index], "start_time=")) != NULL) {
                start = AIParamToFloat(&packet->processor, value + 11);
            } else if (NuStrICmp("end_time=infinite", params[index]) == 0) {
                end = 1000000000.0f;
            } else if ((value = NuStrIStr(params[index], "end_time=")) != NULL) {
                end = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "blend_in_time=")) != NULL) {
                blend_in = AIParamToFloat(&packet->processor, value + 14);
            } else if ((value = NuStrIStr(params[index], "blend_out_time=")) != NULL) {
                blend_out = AIParamToFloat(&packet->processor, value + 15);
            } else if ((value = NuStrIStr(params[index], "tgt_locator=")) != NULL) {
                target_locator = value + 12;
            } else if ((value = NuStrIStr(params[index], "tgt_character=")) != NULL) {
                target_character = value + 14;
            } else if ((value = NuStrIStr(params[index], "tgt_obj=")) != NULL) {
                target_object = value + 8;
            } else if ((value = NuStrIStr(params[index], "cam_locator=")) != NULL) {
                camera_locator = value + 12;
            } else if ((value = NuStrIStr(params[index], "range=")) != NULL) {
                range = AIParamToFloat(&packet->processor, value + 6);
            } else if ((value = NuStrIStr(params[index], "roty=")) != NULL) {
                rotation_y = (int)AIParamToFloat(&packet->processor, value + 5) * (65536 / 360.0f);
            } else if ((value = NuStrIStr(params[index], "rotx=")) != NULL) {
                rotation_x = -(int)AIParamToFloat(&packet->processor, value + 5) * (65536 / 360.0f);
            } else if (NuStrICmp(params[index], "FollowTgt") == 0) {
                follow_target = 1;
            } else if ((value = NuStrIStr(params[index], "dcampos_x=")) != NULL) {
                camera_delta.x = AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[index], "dcampos_y=")) != NULL) {
                camera_delta.y = AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[index], "dcampos_z=")) != NULL) {
                camera_delta.z = AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[index], "campos_x=")) != NULL) {
                camera_position.x = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "campos_y=")) != NULL) {
                camera_position.y = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "campos_z=")) != NULL) {
                camera_position.z = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "tgtpos_x=")) != NULL) {
                target_position.x = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "tgtpos_y=")) != NULL) {
                target_position.y = AIParamToFloat(&packet->processor, value + 9);
            } else if ((value = NuStrIStr(params[index], "tgtpos_z=")) != NULL) {
                target_position.z = AIParamToFloat(&packet->processor, value + 9);
            } else if (NuStrICmp("no_borders", params[index]) == 0) {
                borders = 0;
            }
        }

        target = NULL;
        if (target_locator != NULL) {
            locator = AIPathFindLocator(system, target_locator);
            if (locator == NULL) {
                return 1;
            }
            target = &locator->pos;
        } else if (target_character != NULL) {
            if (packet != NULL && packet->apiobj != NULL && NuStrICmp(target_character, "myself") == 0) {
                object = (GAMEOBJECT *)packet->apiobj->objptr;
            } else {
                object = GetNamedGameObject(system, target_character);
            }
            if (object == NULL) {
                return 1;
            }
            target = &object->collision_position;
        } else if (target_object != NULL) {
            if (NuSpecialFind(WORLD->current_gscn, &special, target_object, 1) == 0) {
                return 1;
            }
            target = NuSpecialGetDrawPos(&special);
        } else {
            if (target_position.x == 1000000000.0f || target_position.y == 1000000000.0f || target_position.z == 1000000000.0f) {
                return 1;
            }
            target = &target_position;
        }
        if (target == NULL) {
            return 1;
        }

        if (use_current_camera != 0) {
            matrix = NuCameraGetMtx();
            if (matrix != NULL) {
                camera_position = (*(NUVEC *)&matrix->_30);
                NuVecAdd(&camera_position, &camera_position, &camera_delta);
                goto camera_ready;
            }
        } else {
            if (camera_position.x != 1000000000.0f && camera_position.y != 1000000000.0f && camera_position.z != 1000000000.0f) {
                goto camera_ready;
            }
            if (camera_locator != NULL) {
                locator = AIPathFindLocator(system, camera_locator);
                if (locator != NULL) {
                    camera_position = locator->pos;
                    goto camera_ready;
                }
            }
        }
        camera_position.x = 0.0f;
        camera_position.y = 0.0f;
        camera_position.z = range;
        NuVecRotateX(&camera_position, &camera_position, rotation_x);
        NuVecRotateY(&camera_position, &camera_position, rotation_y);
        NuVecAdd(&camera_position, &camera_position, target);
    camera_ready:
        GameCameraMakeMiniCut2(&camera_position, target, start, end, blend_in, blend_out, follow_target, borders);
    }
    return 1;
}

int Action_EndCameraCut(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    char *value;
    int i;

    if (first_time != 0 && MiniCutCam != 0) {
        for (i = 0; i < count; ++i) {
            value = NuStrIStr(params[i], "end_time=");
            if (value != NULL) {
                ObstacleCamEnd = AIParamToFloat(&packet->processor, value + 9);
                ObstacleCamEnd += ObstacleCamTime;
            } else {
                value = NuStrIStr(params[i], "blend_out_time=");
                if (value != NULL) {
                    ObstacleCamBlendOutTime = AIParamToFloat(&packet->processor, value + 15);
                }
            }
        }
    }
    return 1;
}

int Action_DontRaycastLOS(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int index;
    if (first_time != 0 && WORLD->object_sys != NULL) {
        WORLD->object_sys->flags_word |= 1u;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp(params[index], "false") == 0) {
                WORLD->object_sys->flags_word &= ~1u;
            }
        }
    }
    return 1;
}

int Action_SetForceBack(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    GAMEOBJECT *object;
    NUVEC *position;
    float radius;
    int type;
    int enabled;
    char *value;
    AILOCATOR *locator;

    object = NULL;
    enabled = 1;
    type = 0;
    radius = 1.5f;
    position = NULL;
    if (first_time == 0) {
        return 1;
    }

    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "character=");
        if (value != NULL) {
            object = GetNamedGameObject(system, value + 10);
        } else if ((value = NuStrIStr(params[index], "locator=")) != NULL) {
            locator = AIPathFindLocator(system, value + 8);
            if (locator != NULL) {
                position = &locator->pos;
            }
        } else if ((value = NuStrIStr(params[index], "radius=")) != NULL) {
            radius = AIParamToFloat(&packet->processor, value + 7);
        } else if (NuStrICmp(params[index], "FALSE") == 0) {
            enabled = 0;
        } else if (NuStrICmp(params[index], "type=CHOKE") == 0) {
            type = 1;
        } else if (NuStrICmp(params[index], "type=DROID") == 0) {
            type = 2;
        } else if (NuStrICmp(params[index], "type=ComboOpponent") == 0) {
            type = 3;
        }
    }

    if (enabled != 0) {
        if (object != NULL || position != NULL) {
            SetForceBack(object, position, radius, type);
        }
    } else {
        ResetForceBack();
    }
    return 1;
}

int Action_FaceCamera(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    GAMEOBJECT *object;
    NUMTX *camera;
    float minimum_time = 0.0f;
    float maximum_time = 0.0f;
    if (packet == NULL || packet->apiobj == NULL || (GAMEOBJECT *)packet->apiobj->objptr == NULL) {
        return 1;
    }

    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        int index;
        for (index = 0; index < count; ++index) {
            if (NuStrICmp("look_at_camera", params[index]) == 0) {
                processor->action_data1 = 1;
            } else {
                char *value = NuStrIStr(params[index], (char *)"mintime");
                if (value != NULL) {
                    minimum_time = AIParamToFloatEx(packet, processor, value + 8);
                } else if ((value = NuStrIStr(params[index], (char *)"maxtime")) != NULL) {
                    maximum_time = AIParamToFloatEx(packet, processor, value + 8);
                } else {
                    processor->action_timer = AIParamToFloat(processor, params[index]);
                }
            }
        }
        if (processor->action_timer == 0.0f && maximum_time > minimum_time) {
            processor->action_timer = NuRandFloat() * (maximum_time - minimum_time) + minimum_time;
        }
    }

    camera = NuCameraGetMtx();
    if (camera != NULL) {
        packet->facepos = &(*(NUVEC *)&camera->_30);
        if (processor->action_data1 != 0) {
            SetHeadTarget(object, object->ai_packet.facepos, 5, 1.0f, 0.0f, 0.0f);
        }
    }
    if (processor->action_timer > 0.0f) {
        processor->action_timer -= elapsed;
        if (processor->action_timer <= 0.0f) {
            processor->action_timer = 0.0f;
            return 1;
        }
    }
    return 0;
}

int Action_FaceCharacter(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    if (first_time != 0) {
        int index;
        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                processor->action_data3 = GetNamedGameObject(system, value + 10);
            } else {
                processor->action_timer = AIParamToFloat(processor, params[index]);
            }
        }
    }
    if (packet != NULL && processor->action_data3 != NULL) {
        packet->facepos = &((GAMEOBJECT *)processor->action_data3)->position;
    }
    if (processor->action_timer > 0.0f) {
        processor->action_timer -= elapsed;
        if (processor->action_timer <= 0.0f) {
            processor->action_timer = 0.0f;
            return 1;
        }
    }
    return 0;
}

int Action_FollowCharacter(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int index;
    char *value;
    GAMEOBJECT *target;
    GAMEOBJECT *owner;
    if (packet == NULL) {
        return 1;
    }
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            if (AIActionParseSpeedFn != NULL && AIActionParseSpeedFn(params[index], &packet->speed) != 0) {
                continue;
            }
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                processor->action_data3 = GetNamedGameObject(system, value + 10);
            } else if (NuStrICmp(params[index], "ignore_radius") == 0) {
                processor->action_data1 |= 2;
            } else if (NuStrICmp(params[index], "can_go_off_path") == 0) {
                processor->action_data1 |= 1;
            } else if (NuStrICmp(params[index], "Opponent") == 0) {
                processor->action_data3 = packet->opponent;
            } else if (NuStrICmp(params[index], "TakeOverTarget") == 0) {
                owner = (GAMEOBJECT *)packet->apiobj->objptr;
                processor->action_data3 = owner->takeover_target;
            } else {
                packet->goalrange = AIParamToFloat(processor, params[index]);
            }
        }
    }
    target = (GAMEOBJECT *)processor->action_data3;
    if (target != NULL) {
        FollowAPIObject((APIOBJECT *)packet->apiobj, (APIOBJECT *)target, processor->action_data1, packet->goalrange);
    }
    return 0;
}

int Action_FollowPlayer(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int index;
    float goalrange;
    GAMEOBJECT *target;
    if (packet == NULL || system == NULL || system->player == NULL) {
        return 1;
    }
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            if (AIActionParseSpeedFn != NULL && AIActionParseSpeedFn(params[index], &packet->speed) != 0) {
                continue;
            }
            if (NuStrICmp(params[index], "ignore_radius") == 0) {
                processor->action_data1 |= 2;
            } else if (NuStrICmp(params[index], "can_go_off_path") == 0) {
                processor->action_data1 |= 1;
            } else if (NuStrICmp(params[index], "nearest") == 0) {
                if (player != NULL && player2 != NULL) {
                    if (NuVecDist(&packet->apiobj->pos, &player->position, NULL) <=
                        NuVecDist(&packet->apiobj->pos, &player2->position, NULL)) {
                        processor->action_data3 = player;
                    } else {
                        processor->action_data3 = player2;
                    }
                } else {
                    processor->action_data3 = player;
                }
            } else if (packet->goalrange == 0.0f) {
                packet->goalrange = AIParamToFloat(processor, params[index]);
            }
        }
    }
    target = processor->action_data3 != NULL ? (GAMEOBJECT *)processor->action_data3 : player;
    if (target != NULL) {
        if (((GAMEOBJECT *)packet->apiobj)->player_index != -1 && drop_back_in_timer > 0.0f) {
            FollowAPIObject(packet->apiobj, (APIOBJECT *)player, processor->action_data1, 0.01f);
        } else if (((GAMEOBJECT *)packet->apiobj)->player_index != -1) {
            FollowAPIObject(packet->apiobj, (APIOBJECT *)player, processor->action_data1,
                            party_follow_offsets[((GAMEOBJECT *)packet->apiobj)->player_index] + packet->goalrange);
        } else {
            FollowAPIObject(packet->apiobj, (APIOBJECT *)player, processor->action_data1, packet->goalrange);
        }
    }
    return 0;
}

int Action_MoveForward(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    GAMEOBJECT *object;
    int random_direction = 0;
    int minimum_turn = 0;
    int maximum_turn = 0;
    int turn;
    int index;
    char *value;
    NUVEC destination;
    if (player != NULL && packet != NULL && packet->apiobj != NULL && (GAMEOBJECT *)packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (first_time != 0) {
            processor->action_data4 = (float)object->movement_angle;
            turn = 0;
            for (index = 0; index < count; index++) {
                if (AIActionParseSpeedFn != NULL && AIActionParseSpeedFn(params[index], &packet->speed) != 0) {
                    continue;
                }
                value = NuStrIStr(params[index], "min_turn");
                if (value != NULL) {
                    minimum_turn = (int)((int)AIParamToFloat(&packet->processor, value + 9) * 182.04445f);
                    continue;
                }
                value = NuStrIStr(params[index], "max_turn");
                if (value != NULL) {
                    maximum_turn = (int)((int)AIParamToFloat(&packet->processor, value + 9) * 182.04445f);
                    continue;
                }
                if (NuStrIStr(params[index], "rand_turn_dir") != NULL) {
                    random_direction = 1;
                    continue;
                }
                value = NuStrIStr(params[index], "turn");
                if (value != NULL) {
                    turn = (int)((int)AIParamToFloat(&packet->processor, value + 5) * 182.04445f);
                }
            }
            if (maximum_turn != 0) {
                turn = (int)((float)(maximum_turn - minimum_turn) * NuRandFloat()) + minimum_turn;
            }
            if (turn != 0) {
                if (random_direction != 0 && (NuRand(NULL) & 1) != 0) {
                    turn = -turn;
                }
                processor->action_data4 = (float)NuAngAdd((NUANG)processor->action_data4, turn);
            }
        }
        if (packet->pathinfo.onpath) {
            destination.x = 0.0f;
            destination.y = 0.0f;
            destination.z = 10.0f;
            NuVecRotateY(&destination, &destination, (NUANG)processor->action_data4);
            NuVecAdd(&destination, &destination, &object->position);
            AIMoveInstruction(packet, &destination, 0.0f, &packet->pathinfo, 1, 0.01f);
        }
    }
    return 0;
}

int Action_HelpWithTriggers(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    AITRIGGERSET *set;
    AILOCATOR *target;
    GAMEOBJECT *object;
    NUVEC difference;
    int trigger;
    float distance;
    if (WORLD->ai_trigger_set != NULL && packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (((GAMEOBJECT *)packet->apiobj)->player_index != -1 &&
            WORLD->ai_trigger_set->assigned_trigger[((GAMEOBJECT *)packet->apiobj)->player_index] != -1) {
            set = &WORLD->ai_trigger_set->sets[WORLD->ai_trigger_set->assigned_set[((GAMEOBJECT *)packet->apiobj)->player_index]];
            trigger = WORLD->ai_trigger_set->assigned_trigger[((GAMEOBJECT *)packet->apiobj)->player_index];
            target = &set->targets[trigger];
            AIMoveInstruction(packet, &target->pos, 0.0f, &target->pathinfo, 1, 0.0f);
            if (set->triggers[trigger] != NULL && set->triggers[trigger]->lever != NULL) {
                if (!object->can_pull_levers) {
                    if (FreePlay != 0) {
                        processor->action_timer -= elapsed;
                        if (processor->action_timer < 0.0f) {
                            processor->action_timer = 0.5f;
                            object->player.pad->buttons_pressed |= 5;
                        }
                    }
                } else {
                    distance = NuVecXZDistSqr(&packet->aipos, &target->pos, &difference);
                    if (distance < ai_moveradius * ai_moveradius) {
                        packet->facepos = (NUVEC *)set->triggers[trigger]->lever->pts + 1;
                        object->player.pad->buttons_pressed |= 0x20;
                    }
                }
            }
        }
    }
    return 0;
}

int Action_PullLever(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    char *name;
    GAMEOBJECT *object;
    OBSTACLE *obstacle;
    NUVEC *points;
    NUVEC direction;
    float height;
    float distance;
    int can_pull;
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            name = NuStrIStr(params[index], "name=");
            if (name != NULL) {
                obstacle = Obstacle_Find(WORLD, name + 5);
                processor->action_data3 = obstacle;
                if (obstacle != NULL && obstacle->lever != NULL && Obstacle_Finished(obstacle) == 0) {
                    points = (NUVEC *)obstacle->lever->pts;
                    direction.x = points[0].x - points[1].x;
                    direction.y = 0.0f;
                    direction.z = points[0].z - points[1].z;
                    NuVecNorm(&direction, &direction);
                    NuVecScale(&direction, &direction, 0.1f);
                    NuVecAdd(&processor->action_pos, points, &direction);
                    height = GameShadow(NULL, &processor->action_pos, 5.0f, -1);
                    if (height != 2000000.0f) {
                        processor->action_pos.y = height;
                    }
                    AISysGetPathPos2(system, &processor->action_pos, &processor->action_pathinfo, &processor->action_pos, NULL, 0xff);
                }
            }
        }
    }
    obstacle = (OBSTACLE *)processor->action_data3;
    if (obstacle != NULL) {
        AIMoveInstruction(packet, &processor->action_pos, 0.0f, &processor->action_pathinfo, 1, 0.0f);
        can_pull = 0;
        if ((obstacle->flags & OBSTACLE_NEEDS_PULLER) != 0) {
            if (IsCategory(object, 4) != 0) {
                can_pull = 1;
            }
        } else {
            can_pull = object->can_pull_levers;
        }
        if (can_pull == 0) {
            if (FreePlay != 0) {
                processor->action_timer -= elapsed;
                if (processor->action_timer < 0.0f) {
                    processor->action_timer = 0.5f;
                    object->player.pad->buttons_pressed |= 5;
                }
            }
        } else {
            distance = NuVecDistSqr(&packet->aipos, &processor->action_pos, &direction);
            if (distance < ai_moveradius * ai_moveradius) {
                packet->facepos = (NUVEC *)obstacle->lever->pts + 1;
                object->player.pad->buttons_pressed |= 0x20;
            }
        }
        if (object->player.character_context == 0xb && object->player.obstacle == obstacle) {
            return 1;
        }
        return 0;
    }
    return 1;
}

int Action_AddLocatorGroup(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int locator_count = 0;
    AILOCATOR *locators[32];
    char *name = NULL;
    char *group_name = NULL;
    AILOCATORGROUP *group;
    AILOCATOR *swap;
    int length;
    int index;
    int other;
    if (first_time == 0) {
        return 1;
    }
    if (system == NULL) {
        return 1;
    }
    if (system->nlocators == 0) {
        return 1;
    }
    index = 0;
    if (count <= 0) {
        return 1;
    }
    for (; index < count; index++) {
        char *value = NuStrIStr(params[index], "name=");
        if (value != NULL) {
            name = value + 5;
        } else if ((value = NuStrIStr(params[index], "addtogroup=")) != NULL) {
            group_name = value + 11;
        }
    }
    if (name != NULL) {
        length = NuStrLen(name);
        for (index = 0; index < system->nlocators && locator_count < 32; index++) {
            if (NuStrNICmp(name, system->locators[index].name, length) == 0) {
                locators[locator_count++] = &system->locators[index];
            }
        }
        for (index = 0; index < locator_count - 1; index++) {
            for (other = index; other >= 0; other--) {
                if (NuStrICmp(locators[other]->name, locators[other + 1]->name) > 0 &&
                    NuStrLen(locators[other]->name) >= NuStrLen(locators[other + 1]->name)) {
                    swap = locators[other];
                    locators[other] = locators[other + 1];
                    locators[other + 1] = swap;
                }
            }
        }
        if (locator_count != 0) {
            if (group_name != NULL) {
                group = AILocatorGroupSysFindGroup(WORLD->locator_groups, group_name);
                if (group == NULL) {
                    group = AILocatorGroupCreate(WORLD->locator_groups);
                    if (group == NULL) {
                        return 1;
                    }
                    NuStrNCpy(group->name, group_name, 16);
                }
            } else {
                group = AILocatorGroupCreate(WORLD->locator_groups);
                if (group == NULL) {
                    return 1;
                }
                NuStrNCpy(group->name, name, 16);
            }
            for (index = 0; index < locator_count; index++) {
                AILocatorGroupAddLocator(group, locators[index]);
            }
        }
    }
    return 1;
}

int Action_ReleaseLocator(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int index;
    GAMEOBJECT *object = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            char *value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + sizeof("character=") - 1);
            }
        }
        if (object != NULL) {
            object->ai_packet.locator = NULL;
        }
    }
    return 1;
}

int Action_GetLocatorFromGroup(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    int random = 0;
    int next = 0;
    int from_player = 0;
    int from_opponent = 0;
    int furthest = 0;
    int from_either_player = 0;
    char *name = NULL;
    float max_range = 0.0f;
    float clip_radius = 0.0f;
    GAMEOBJECT *object = NULL;
    AILOCATORGROUP *group;
    NUVEC *position;
    NUVEC *other_position = NULL;
    char *value;
    int index;

    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + sizeof("character=") - 1);
            } else if ((value = NuStrIStr(params[index], "max_range=")) != NULL) {
                max_range = AIParamToFloat(&packet->processor, value + sizeof("max_range=") - 1);
            } else if ((value = NuStrIStr(params[index], "max_player_range=")) != NULL) {
                max_range = AIParamToFloat(&packet->processor, value + sizeof("max_player_range=") - 1);
                from_player = 1;
            } else if ((value = NuStrIStr(params[index], "max_opponent_range=")) != NULL) {
                max_range = AIParamToFloat(&packet->processor, value + sizeof("max_opponent_range=") - 1);
                from_opponent = 1;
            } else if ((value = NuStrIStr(params[index], "off_screen_radius=")) != NULL) {
                clip_radius = AIParamToFloat(&packet->processor, value + sizeof("off_screen_radius=") - 1);
            } else if ((value = NuStrIStr(params[index], "name=")) != NULL) {
                name = value + sizeof("name=") - 1;
            } else if (NuStrICmp(params[index], "random") == 0) {
                random = 1;
            } else if (NuStrICmp(params[index], "next") == 0) {
                next = 1;
            } else if (NuStrICmp(params[index], "furthest_from_opponent") == 0) {
                furthest = from_opponent = 1;
            } else if (NuStrICmp(params[index], "furthest_from_either_player") == 0) {
                furthest = from_player = from_either_player = 1;
            }
        }
        if (object != NULL && name != NULL) {
            group = AILocatorGroupSysFindGroup(WORLD->locator_groups, name);
            if (group != NULL) {
                if (from_player != 0) {
                    position = &player->position;
                } else if (from_opponent != 0 && object->ai_packet.opponent != NULL) {
                    position = &((GAMEOBJECT *)object->ai_packet.opponent)->position;
                } else {
                    position = &object->position;
                }
                if (from_either_player != 0 && player2 != NULL) {
                    other_position = &player2->position;
                }
                if (random != 0) {
                    FUN_0044e990(group, object, max_range, position, clip_radius);
                } else if (next != 0) {
                    FUN_0044e8a0(group, object, 0);
                } else if (furthest != 0) {
                    FUN_0044e700(group, object, max_range, position, other_position, clip_radius);
                } else {
                    FUN_0044e600(group, object, max_range, position, clip_radius);
                }
            }
        }
    }
    return 1;
}

int Action_ObstacleTriggerSet(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    OBSTACLE *triggers[8];
    OBSTACLE *obstacle = NULL;
    AITRIGGERSET *set;
    char *name;
    int trigger_count = 0;
    int check_phase = 0;
    int index;
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            name = NuStrIStr(params[index], "trigger=");
            if (name != NULL) {
                if (trigger_count < 8) {
                    triggers[trigger_count] = Obstacle_Find(WORLD, name + 8);
                    if (triggers[trigger_count] != NULL) {
                        trigger_count++;
                    }
                }
            } else if ((name = NuStrIStr(params[index], "obstacle=")) != NULL) {
                obstacle = Obstacle_Find(WORLD, name + 9);
            } else if (NuStrICmp(params[index], "check_phase") == 0) {
                check_phase = 1;
            }
        }
        if (trigger_count > 1) {
            set = AITriggerSetCreate(WORLD->ai_trigger_set, obstacle, check_phase);
            if (set != NULL) {
                for (index = 0; index < trigger_count; index++) {
                    AITriggerSetSysAddPair(WORLD->ai_sys, set, triggers[index]);
                }
            }
        }
    }
    return 1;
}

int Action_ProbeDroid(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                      float elapsed) {
    GAMEOBJECT *object;
    GAMEOBJECT *towing_player;
    GAMEOBJECT *bomb;
    NUVEC difference;
    float distance;
    char *engage_params[2];
    if (packet == NULL || packet->apiobj == NULL || packet->apiobj->objptr == NULL) {
        return 1;
    }
    object = (GAMEOBJECT *)packet->apiobj->objptr;
    if (player->cable != NULL && player->cable->target != NULL && player->cable->target->id == 0x31) {
        bomb = player->cable->target;
        towing_player = player;
    } else if (player2 != NULL && player2->cable != NULL && player2->cable->target != NULL && player2->cable->target->id == 0x31) {
        bomb = player2->cable->target;
        towing_player = player2;
    } else {
        bomb = NULL;
        towing_player = NULL;
    }
    if (bomb != NULL && towing_player != NULL) {
        if (object->cable != NULL && object->cable->target != bomb) {
            object->cable->source = NULL;
            object->cable = NULL;
        }
        if (object->cable == NULL) {
            distance = NuVecXZDistSqr(&object->collision_position, &bomb->collision_position, &difference);
            if (distance < max_cable_length * max_cable_length) {
                object->cable = CreateCable(object, bomb, 1);
            }
        }
        if (object->cable != NULL) {
            if (object->ai_packet.locator != NULL) {
                AIMoveInstruction(packet, &object->ai_packet.locator->pos, 0.0f, &object->ai_packet.locator->pathinfo, 1, 0.0f);
            } else {
                AIMoveInstruction(packet, &towing_player->ai_packet.pathpos, towing_player->ai_packet.mover,
                                  &towing_player->ai_packet.pathinfo, 2, 99.0f);
            }
        } else {
            AIMoveInstruction(packet, &bomb->ai_packet.pathpos, bomb->ai_packet.mover, &bomb->ai_packet.pathinfo, 1, 0.0f);
        }
    } else {
        if (object->cable != NULL) {
            object->cable->source = NULL;
            object->cable = NULL;
        }
        AIMoveInstruction(packet, NULL, 0.0f, NULL, 4, packet->goalrange);
    }
    engage_params[0] = "goalrange 10";
    engage_params[1] = "firerange 15";
    Action_EngageOpponent(system, processor, packet, engage_params, 2, first_time, elapsed);
    return 0;
}

int Action_AlertCreatures(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object = NULL;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            }
        }
        if (object != NULL) {
            AlertSurroundingCreatures(object, &object->collision_position);
        }
    }
    return 1;
}

int Action_SetLastAttacker(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int index;
    GAMEOBJECT *victim;
    GAMEOBJECT *attacker;
    char *value;

    victim = NULL;
    attacker = NULL;
    if (first_time == 0) {
        return 1;
    }

    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        victim = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "victim=");
        if (value != NULL) {
            victim = GetNamedGameObject(system, value + 7);
            continue;
        }
        if (NuStrICmp(params[index], "attacker=opponent") == 0) {
            if (packet != NULL && packet->opponent != NULL) {
                attacker = (GAMEOBJECT *)packet->opponent->objptr;
            }
            continue;
        }
        value = NuStrIStr(params[index], "attacker=");
        if (value != NULL) {
            attacker = GetNamedGameObject(system, value + 9);
        } else if (NuStrICmp(params[index], "attacker=player") == 0) {
            attacker = (GAMEOBJECT *)system->player->objptr;
        }
    }
    if (victim != NULL && attacker != NULL) {
        victim->last_attacker = attacker;
    }
    return 1;
}

int Action_LinkTurretToController(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                  float elapsed) {
    int index;
    GIZTURRET *turret = NULL;
    GAMEOBJECT *controller = NULL;
    char *value;
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "turret=");
            if (value != NULL) {
                turret = FindTurret(WORLD->turret_sys, value + 7);
            } else if ((value = NuStrIStr(params[index], "controller=")) != NULL) {
                controller = GetNamedGameObject(system, value + 11);
            }
        }
        if (turret != NULL) {
            turret->controller = controller;
        }
    }
    return 1;
}

int Action_TakeOver(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    int release = 0;
    GAMEOBJECT *object = NULL;
    GAMEOBJECT *target = NULL;
    char *value;
    int player_index;
    if (first_time == 0) {
        return 1;
    }
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        target = object->takeover_target;
    }
    for (index = 0; index < count; ++index) {
        value = NuStrIStr(params[index], "character=");
        if (value != NULL) {
            object = GetNamedGameObject(system, value + 10);
        } else if ((value = NuStrIStr(params[index], "player=")) != NULL) {
            player_index = (int)AIParamToFloat(&packet->processor, value + 7) - 1;
            if (player_index >= 0 && player_index < 2) {
                object = Player[player_index];
            }
        } else if ((value = NuStrIStr(params[index], "target=")) != NULL) {
            target = GetNamedGameObject(system, value + 7);
        } else if (NuStrIStr(params[index], "Opponent") != NULL) {
            if (packet->opponent != NULL) {
                target = (GAMEOBJECT *)packet->opponent->objptr;
            }
        } else if (NuStrIStr(params[index], "release") != NULL) {
            release = 1;
        }
    }
    if (object != NULL) {
        if (target != NULL && release == 0) {
            if ((target->character_data->model_flags & 0x40000000) != 0 &&
                (target->player.character_context == 0x18 || target->player.character_context == 0x40)) {
                return 0;
            }
            if (target->player.takeover_source == NULL && (target->character_data->game_character->flags & 0x40) != 0 &&
                (object->character_data->model_flags & 0x10) == 0) {
                TakeOverGameObject(object, target, 1, 0);
            }
        } else if (release != 0) {
            ReleaseTakeOver(object);
        }
    }
    return 1;
}

int Action_ReleaseTakeOver(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    GAMEOBJECT *object = NULL;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            }
        }
        if (object != NULL && object->player.takeover_source != NULL) {
            ReleaseTakeOver(object);
        }
    }
    return 1;
}

int Action_RegisterTakeOverObject(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                  float elapsed) {
    GAMEOBJECT *object = NULL;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; index++) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            }
        }
        if (object != NULL) {
            RegisterTakeOverObject(object);
        }
    }
    return 1;
}

int Action_EnablePickup(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    int pickup;
    int index;
    if (first_time != 0) {
        pickup = -1;
        for (index = 0; index < count; index++) {
            pickup = (int)AIParamToFloat(processor, params[index]);
        }
        if (pickup > -1) {
            SetLevPickupFlag(pickup);
        }
    }
    return 1;
}

int Action_AddGameMsgCount(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                           float elapsed) {
    int index;
    int current = 0;
    int total = 0;
    unsigned char red = 0;
    unsigned char green = 0;
    unsigned char blue = 0;
    NUVEC *position = NULL;
    GAMEOBJECT *object = NULL;
    char *value;
    AIMESSAGE *message;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            if (NuStrICmp("mypos", params[index]) == 0 && object != NULL) {
                position = &object->collision_position;
            } else if ((value = NuStrIStr(params[index], "total=")) != NULL) {
                total = (int)AIParamToFloat(&packet->processor, value + 6);
            } else if ((value = NuStrIStr(params[index], "count=")) != NULL) {
                current = (int)AIParamToFloat(&packet->processor, value + 6);
            } else if ((value = NuStrIStr(params[index], "messageval=")) != NULL) {
                message = CheckAIMessage(gizaimessagesys, value + 11, NULL);
                if (message != NULL) {
                    current = (int)message->val;
                }
            } else if ((value = NuStrIStr(params[index], "Red=")) != NULL) {
                red = (int)AIParamToFloat(&packet->processor, value + 4);
            } else if ((value = NuStrIStr(params[index], "Green=")) != NULL) {
                green = (int)AIParamToFloat(&packet->processor, value + 6);
            } else if ((value = NuStrIStr(params[index], "Blue=")) != NULL) {
                blue = (int)AIParamToFloat(&packet->processor, value + 5);
            }
        }
        if (current != 0 && current <= total) {
            AddGameMsgCount(position, current, total, red, green, blue);
        }
    }
    return 1;
}

int Action_SetCanTakeOver(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int index;
    GAMEOBJECT *object;
    object = NULL;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (object != NULL) {
            for (index = 0; index < count; ++index) {
                if (NuStrICmp("True", params[index]) == 0) {
                    object->can_take_over = 1;
                } else if (NuStrIStr(params[index], "false") != NULL) {
                    object->can_take_over = 0;
                }
            }
            return 1;
        }
    }
    return 1;
}

int Action_CanBeCarried(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; index++) {
                if (NuStrICmp(params[index], "FALSE") == 0) {
                    enabled = 0;
                } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                }
            }
        }
        if (object != NULL) {
            if (object->player.character_context == 0x3e || object->player.takeover_source != NULL) {
                ClearPlayerContext(object, 1);
            }
            object->can_be_carried = enabled;
        }
    }
    return 1;
}

int Action_AwkwardShapeOverride(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                                float elapsed) {
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; index++) {
                if (NuStrICmp(params[index], "FALSE") == 0) {
                    enabled = 0;
                } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                }
            }
        }
        if (object != NULL) {
            if (object->player.character_context == 0x3e || object->player.takeover_source != NULL) {
                ClearPlayerContext(object, 1);
            }
            object->awkward_shape_override = enabled;
        }
    }
    return 1;
}

int Action_IgnoreSlideTerrain(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; index++) {
                if (NuStrICmp(params[index], "FALSE") == 0) {
                    enabled = 0;
                } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                }
            }
        }
        if (object != NULL) {
            object->ignore_slide_terrain = enabled;
        }
    }
    return 1;
}

int Action_SplineFollowTerrain(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                               float elapsed) {
    GAMEOBJECT *object = NULL;
    int enabled = 1;
    char *value;
    int index;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        if (count != 0) {
            for (index = 0; index < count; index++) {
                if (NuStrICmp(params[index], "FALSE") == 0) {
                    enabled = 0;
                } else if ((value = NuStrIStr(params[index], "character=")) != NULL) {
                    object = GetNamedGameObject(system, value + 10);
                }
            }
        }
        if (object != NULL) {
            object->spline_follow_terrain = enabled;
        }
    }
    return 1;
}

int Action_AddMiscPickups(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    int value = 0;
    int torpedo = 0;
    GAMEOBJECT *object = NULL;
    NUVEC *position;
    int index;
    char *parameter;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            parameter = NuStrIStr(params[index], "character=");
            if (parameter != NULL) {
                object = GetNamedGameObject(system, parameter + 10);
            } else if ((parameter = NuStrIStr(params[index], "value=")) != NULL) {
                value = (int)AIParamToFloat(&packet->processor, parameter + 6);
            } else if ((parameter = NuStrIStr(params[index], "torpedo=")) != NULL) {
                torpedo = (int)AIParamToFloat(&packet->processor, parameter + 8);
            }
        }
        if (object != NULL) {
            position = &object->collision_position;
            if (position != NULL && (value != 0 || torpedo != 0)) {
                AddMiscPickups(position, -1, value, torpedo);
            }
        }
    }
    return 1;
}

int Action_SetLayer(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time, float elapsed) {
    int index;
    unsigned int set_layers = 0;
    unsigned int clear_layers = 0;
    GAMEOBJECT *object = NULL;
    char *value;
    int layer;
    if (first_time != 0) {
        if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
            object = (GAMEOBJECT *)packet->apiobj->objptr;
        }
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "character=");
            if (value != NULL) {
                object = GetNamedGameObject(system, value + 10);
            } else if ((value = NuStrIStr(params[index], "set_layer=")) != NULL) {
                layer = (int)AIParamToFloat(&packet->processor, value + 10);
                if (layer > 0 && layer <= 32) {
                    set_layers |= 1 << (layer - 1);
                }
            } else if ((value = NuStrIStr(params[index], "clear_layer=")) != NULL) {
                layer = (int)AIParamToFloat(&packet->processor, value + 12);
                if (layer > 0 && layer <= 32) {
                    clear_layers |= 1 << (layer - 1);
                }
            }
        }
        if (object != NULL) {
            object->extra_layer_mask = (object->extra_layer_mask | set_layers) & ~clear_layers;
        }
    }
    return 1;
}

int Action_CreateRider(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                       float elapsed) {
    int index;
    GAMEOBJECT *vehicle = NULL;
    GAMEOBJECT *rider;
    int model = -1;
    char *script = NULL;
    char *value;
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        vehicle = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "type");
            if (value != NULL) {
                if (LevelCharacterTypeIDFn != NULL && LevelCharacterGlobalIDFn != NULL) {
                    model = LevelCharacterTypeIDFn(value + 5);
                    if (model != 0xff) {
                        model = LevelCharacterGlobalIDFn(model);
                    }
                }
            } else if ((value = NuStrIStr(params[index], "script")) != NULL) {
                script = value + 7;
            }
        }
        if (model != -1 && vehicle->player.takeover_source == NULL) {
            if (script != NULL) {
                rider = AddDynamicCreature(model, &vehicle->collision_position, 0, script, NULL, NULL, 0, NULL, NULL, 0, 0);
            } else {
                rider = AddDynamicCreature(model, &vehicle->collision_position, 0, "default", NULL, NULL, 0, NULL, NULL, 0, 0);
            }
            if (rider != NULL) {
                TakeOverGameObject(rider, vehicle, 0, 1);
            }
        }
    }
    return 1;
}

int Action_AddTorpedoPacket(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                            float elapsed) {
    GAMEOBJECT *object = NULL;
    int torpedoes = 0;
    int index;
    char *value;
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    if (first_time != 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "torpedo");
            if (value != NULL) {
                torpedoes = (int)AIParamToFloat(&packet->processor, value + 8);
                if (torpedoes < 0) {
                    torpedoes = 0;
                } else if (torpedoes > getMaxTorpedos(NULL)) {
                    torpedoes = getMaxTorpedos(NULL);
                }
            }
        }
    }
    if (object != NULL) {
        if (object->player.torpedo != NULL) {
            FreeTorpedoPacket(object->player.torpedo);
        }
        object->player.torpedo = GetTorpedoPacket();
        if (object->player.torpedo != NULL && torpedoes != 0) {
            object->player.torpedo->count = torpedoes;
            for (index = 0; index < torpedoes; ++index) {
                object->player.torpedo->pickup_positions[index] = object->collision_position;
                object->player.torpedo->pickup_timer = 0.8f;
            }
        }
    }
    return 1;
}

int Action_ThrowThermal(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    GAMEOBJECT *object;
    if (packet != NULL && packet->apiobj != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        object->player.character_context = 0x2f;
        if (object->player.jump_variant_state == 1) {
            object->player.context_animation = 0x71;
        } else if (object->player.weapon_out) {
            object->player.context_animation = 0x70;
        } else {
            object->player.context_animation = 0x67;
        }
        if (object->character_model->action_animations[object->player.context_animation] == NULL) {
            object->player.context_animation = 0x67;
        }
        object->player.unknown_e20_25 = 0;
        if (object->character_model->action_animations[object->player.context_animation] != NULL) {
            object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0, 0, 1);
        } else {
            object->player.context_timer = 1.0f;
        }
    }
    return 1;
}

int Action_EngageTurret(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                        float elapsed) {
    float nearest_distance = 1000000000.0f;
    NUVEC *position = NULL;
    int random = 0;
    int explicit_fire_range = 0;
    GIZTURRET *turret = NULL;
    GAMEOBJECT *object;
    float initial_fire_fraction;
    float distance_squared;
    float goal_range;
    NUVEC difference;
    char *value;
    int i;
    int j;

    if (packet == NULL || packet->apiobj == NULL || (object = (GAMEOBJECT *)packet->apiobj->objptr) == NULL) {
        return 1;
    }

    if (first_time != 0) {
        processor->action_data5 = g_unk006457f0;
        packet->goalrange = g_unk006457ec;
        initial_fire_fraction = NuRandFloat();

        for (i = 0; i < count; ++i) {
            if ((value = NuStrIStr(params[i], "firerange")) != NULL) {
                processor->action_data4 = AIParamToFloat(&packet->processor, value + 10);
                explicit_fire_range = 1;
            } else if ((value = NuStrIStr(params[i], "goalrange")) != NULL) {
                packet->goalrange = AIParamToFloat(&packet->processor, value + 10);
            } else if ((value = NuStrIStr(params[i], "minrange")) != NULL) {
                packet->goalrange = AIParamToFloat(&packet->processor, value + 9);
                processor->action_data1 |= AIENGAGE_KEEP_RANGE;
            } else if (NuStrIStr(params[i], "static") != NULL) {
                packet->goalrange = 0.0f;
            } else if (NuStrIStr(params[i], "offscreen") != NULL) {
                processor->action_data1 |= AIENGAGE_OFFSCREEN;
            } else if (NuStrIStr(params[i], "no_fire_in_minicut") != NULL) {
                processor->action_data1 |= AIENGAGE_NO_FIRE_IN_MINICUT;
            } else if (NuStrIStr(params[i], "circle") != NULL) {
                packet->clockwise = !packet->clockwise;
                processor->action_data1 |= AIENGAGE_CIRCLE;
            } else if ((value = NuStrIStr(params[i], "fireinterval")) != NULL) {
                processor->action_data5 = AIParamToFloat(&packet->processor, value + 13);
            } else if (NuStrIStr(params[i], "random") != NULL) {
                random = 1;
            } else if ((value = NuStrIStr(params[i], "turret")) != NULL) {
                value += 7;
                for (i = 0; i < WORLD->turret_sys->count && turret == NULL; ++i) {
                    if (NuStrIStr(WORLD->turret_sys->turrets[i].name, value) == 0) {
                        turret = &WORLD->turret_sys->turrets[i];
                    }
                }
            } else if (NuStrIStr(params[i], "instant") != NULL) {
                initial_fire_fraction = 0.0f;
            }
        }
        processor->action_timer = initial_fire_fraction * processor->action_data5;
        if (!explicit_fire_range) {
            if (packet->goalrange == 0.0f) {
                processor->action_data4 = 9999.9f;
            } else {
                processor->action_data4 = packet->goalrange + g_unk006457f4;
            }
        }
        if (turret == NULL) {
            if (random != 0) {
                for (j = 0; j < WORLD->turret_sys->count; ++j) {
                    int index = (int)(NuFloatRand(&GAMERAND) * WORLD->turret_sys->count);

                    turret = &WORLD->turret_sys->turrets[index];
                    position = GetTurretPos(turret);
                    if (((turret->flags == 0) & 0x80) && NuSpecialGetVisibilityFn(&turret->special) != 0) {
                        break;
                    }
                }
            } else {
                for (j = 0; j < WORLD->turret_sys->count; ++j) {
                    GIZTURRET *nearby = &WORLD->turret_sys->turrets[j];
                    NUVEC *candidate = GetTurretPos(nearby);

                    if (candidate != NULL) {
                        float distance = NuVecDistSqr(&packet->apiobj->pos, candidate, NULL);

                        if (distance < nearest_distance && !nearby->destroyed && NuSpecialGetVisibilityFn(&nearby->special) != 0) {
                            turret = nearby;
                            position = GetTurretPos(turret);
                            nearest_distance = distance;
                        }
                    }
                }
            }
            if (turret != NULL && position != NULL) {
                AISysGetPathPos2(system, position, &processor->action_pathinfo, position, 0, 0xff);
                processor->action_data3 = turret;
                processor->action_pos = *position;
            }
        }
    }

    if (processor->action_data3 != NULL) {
        turret = (GIZTURRET *)processor->action_data3;
        if ((turret->state & 0x80) != 0 || NuSpecialGetVisibilityFn(&turret->special) == 0) {
            return 0;
        }
    }
    if (turret == NULL) {
        return 0;
    }

    distance_squared = NuVecDistSqr(&processor->action_pos, &packet->apiobj->pos, &difference);
    goal_range = packet->goalrange;
    if (goal_range == 0.0f) {
        if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) == 0) {
            packet->facepos = &processor->action_pos;
        }
    } else {
        if (!object->head_turn_restricted) {
            processor->action_data1 &= ~AIENGAGE_BACKING_OFF;
        }
        if (object->head_turn_restricted && (object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) != 0) {
            if ((processor->action_data1 & AIENGAGE_BACKING_OFF) != 0) {
                if (distance_squared > (goal_range + g_unk006457f4) * (goal_range + g_unk006457f4)) {
                    processor->action_data1 &= ~AIENGAGE_BACKING_OFF;
                }
            } else if (distance_squared < (goal_range - g_unk006457f4) * (goal_range - g_unk006457f4)) {
                processor->action_data1 |= AIENGAGE_BACKING_OFF;
            }
            if ((processor->action_data1 & AIENGAGE_BACKING_OFF) != 0) {
                AIMoveInstruction(packet, &processor->action_pos, 0.0f, &processor->action_pathinfo, 2, goal_range);
                packet->speed = 1;
                object->walk_backwards = 1;
            } else {
                AIMoveInstruction(packet, &processor->action_pos, 0.0f, &processor->action_pathinfo, 1, 0.01f);
                packet->speed = 0;
            }
        } else if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) != 0 &&
                   distance_squared < (goal_range - g_unk006457f4) * (goal_range - g_unk006457f4)) {
            AIMoveInstruction(packet, &processor->action_pos, 0.0f, &processor->action_pathinfo, 2, goal_range);
            packet->speed = 1;
            if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) != 0) {
                object->walk_backwards = 1;
            }
        } else if (distance_squared > (goal_range + g_unk006457f4) * (goal_range + g_unk006457f4) &&
                   (processor->action_data1 & AIENGAGE_KEEP_RANGE) == 0) {
            AIMoveInstruction(packet, &processor->action_pos, 0.0f, &processor->action_pathinfo, 1, goal_range);
            packet->speed = 0;
        } else if ((processor->action_data1 & AIENGAGE_CIRCLE) != 0) {
            AIMoveInstruction(packet, &processor->action_pos, 0.0f, &processor->action_pathinfo, 3, goal_range);
            packet->speed = 0;
        } else if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) == 0) {
            packet->facepos = &processor->action_pos;
        }
    }
    object->portal_flags |= 8;
    if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) == 0) {
        packet->facepos = &processor->action_pos;
    }
    if (MiniCutCam != 0 && (processor->action_data1 & AIENGAGE_NO_FIRE_IN_MINICUT) != 0) {
        processor->action_timer = NuRandFloat() * processor->action_data5 + 2.0f;
    } else {
        processor->action_timer -= elapsed;
    }
    if ((turret->state & 0x80) != 0 || NuSpecialGetVisibilityFn(&turret->special) == 0) {
        return 1;
    }
    if (processor->action_timer <= 0.0f) {
        processor->action_timer = (NuRandFloat() * processor->action_data5) + (processor->action_data5 * 0.5f);
        object->player.pad->buttons_pressed |= 0x80;
        object->script_target_position = processor->action_pos;
        object->player.attack_target_position = processor->action_pos;
        object->portal_flags |= 0x1000;
    }
    return 0;
}

int Action_UseTimeBasedUpdate(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                              float elapsed) {
    int index;
    GAMEOBJECT *object;
    int enabled = 0;
    if (packet != NULL && packet->apiobj != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (first_time != 0) {
            for (index = 0; index < count; ++index) {
                if (NuStrICmp(params[index], "TRUE") == 0) {
                    enabled = 1;
                } else if (NuStrICmp(params[index], "FALSE") == 0) {
                    enabled = 0;
                }
            }
        }
        object->no_time_based_update = enabled == 0;
    }
    return 1;
}

int Action_WalkBackwards(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                         float elapsed) {
    int index;
    GAMEOBJECT *object;
    if (packet == NULL) {
        return 1;
    }
    if (first_time != 0) {
        packet->goalrange = 1.0f;
        for (index = 0; index < count; ++index) {
            if (AIActionParseSpeedFn == NULL || AIActionParseSpeedFn(params[index], &packet->speed) == 0) {
                packet->goalrange = AIParamToFloatEx(packet, processor, params[index]);
            }
        }
    }
    if (packet->opponent != NULL && packet->opponent->ai != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        AIMoveInstruction(packet, &packet->opponent->ai->pathpos, packet->opponent->ai->mover, &packet->opponent->ai->pathinfo, 2,
                          packet->goalrange);
        object->walk_backwards = 1;
        object->ai_packet.speed = 1;
    }
    return 0;
}

int Action_ForceLightning(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int count, int first_time,
                          float elapsed) {
    GAMEOBJECT *object = NULL;
    NUVEC target;
    NUVEC direction;
    NUVEC origins[2];
    AILOCATOR *locator;
    char *value;
    float distance;
    int index;
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
    }
    if (first_time != 0 && count > 0) {
        for (index = 0; index < count; ++index) {
            value = NuStrIStr(params[index], "locator=");
            if (value != NULL) {
                locator = AIPathFindLocator(system, value + 8);
                if (locator != NULL) {
                    processor->action_pos = locator->pos;
                    processor->action_data1 = 1;
                }
            } else {
                value = NuStrIStr(params[index], "randxz=");
                if (value != NULL) {
                    processor->action_data4 = AIParamToFloat(&packet->processor, value + 7);
                }
            }
        }
    }
    if (object != NULL && processor->action_data1 != 0) {
        ForceLightning_Origin(object, &origins[0], &origins[1]);
        target = processor->action_pos;
        if (processor->action_data4 > 0.0f) {
            target.x += processor->action_data4 - 2.0f * (NuRandFloat() * processor->action_data4);
            target.z += processor->action_data4 - 2.0f * (NuRandFloat() * processor->action_data4);
        }
        for (index = 0; index < 2; ++index) {
            if (origins[index].y != 1000000000.0f) {
                distance = NuVecDist(&target, &origins[index], &direction);
                NuLgtLaser(lightning_type, lightning_sizew[0], lightning_sizel[0], lightning_sizewab[0], &origins[index], &direction,
                           lightning_col[0], lightning_endw[0], distance);
                PlaySfx("ForceLightningLp", &processor->action_pos);
            }
        }
        packet->facepos = &processor->action_pos;
    }
    return 0;
}

void GameAIScriptAddLevelSfx(WORLDINFO *world, NULISTHDR *scripts) {
    AISCRIPT *script;
    AISTATE *state;
    AIACTION *action;
    char *name;
    int index;
    if (scripts != NULL) {
        for (script = (AISCRIPT *)NuListGetHead(scripts); script != NULL; script = (AISCRIPT *)NuListGetNext(scripts, &script->lnk)) {
            for (state = (AISTATE *)NuListGetHead(&script->states); state != NULL;
                 state = (AISTATE *)NuListGetNext(&script->states, &state->lnk)) {
                for (action = (AIACTION *)NuListGetHead(&state->actions); action != NULL;
                     action = (AIACTION *)NuListGetNext(&state->actions, &action->lnk)) {
                    if (action->actiondef != NULL && action->actiondef->fn == Action_PlaySfx) {
                        for (index = 0; index < action->nparams; index++) {
                            name = NuStrIStr(action->params[index], "name=");
                            if (name != NULL) {
                                AddLevelSfx(world, NULL, name + 5, -1);
                            }
                        }
                    }
                }
            }
        }
    }
}

extern "C" {}
float Condition_CanHearRadio(AISYS *system, AISCRIPTPROCESS *process, AIPACKET *packet, char *name, void *argument);
int Action_SpeederBeingChased(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int param_count, int first_time,
                              float elapsed);
extern "C" {

    AICONDITIONDEF lego_aiconditiondefs[136] = {
        {"GlynTest", Condition_GlynTest},
        {"Debug", Condition_Debug},
        {"Active", Condition_Active},
        {"GotBlaster", Condition_GotBlaster},
        {"IsAlive", Condition_IsAlive, Condition_IsOnScreenInit},
        {"IsOnScreen", Condition_IsOnScreen, Condition_IsOnScreenInit},
        {"OffScreenTimer", Condition_OffScreenTimer, Condition_OffScreenTimerInit},
        {"OnObject", Condition_OnObject, Condition_OnObjectInit},
        {"OnSameObjectAsPlayer", Condition_OnSameObjectAsPlayer},
        {"PlayerOnObject", Condition_PlayerOnObject, Condition_OnObjectInit},
        {"EitherPlayerOnObject", Condition_EitherPlayerOnObject, Condition_OnObjectInit},
        {"OnGround", Condition_OnGround},
        {"BeenAlerted", Condition_BeenAlerted},
        {"PlayerOnGround", Condition_PlayerOnGround},
        {"SpawnCount", Condition_SpawnCount},
        {"BehindCamera", Condition_BehindCamera},
        {"LocatorOnScreen", Condition_LocatorOnScreen, Condition_LocatorOnScreenInit},
        {"Blocking", Condition_Blocking},
        {"BeenHit", Condition_BeenHit, Condition_OffScreenTimerInit},
        {"HoverPhase", Condition_HoverPhase},
        {"HitPoints", Condition_HitPoints, Condition_HitPointsInit},
        {"YPos", Condition_YPos, Condition_HitPointsInit},
        {"CollidingWithOpponent", Condition_CollidingWithOpponent},
        {"DoorLocked", Condition_DoorLocked, Condition_ObstacleFinishedInit},
        {"DoorClosed", Condition_DoorClosed, Condition_ObstacleFinishedInit},
        {"DoorOpened", Condition_DoorOpened, Condition_ObstacleFinishedInit},
        {"DoorOpenedByPlayer", Condition_DoorOpenedByPlayer, Condition_ObstacleFinishedInit},
        {"ObstacleFinished", Condition_ObstacleFinished, Condition_ObstacleFinishedInit},
        {"ObstacleAtStart", Condition_ObstacleAtStart, Condition_ObstacleFinishedInit},
        {"ObstacleChainPhase", Condition_ObstacleChainPhase, Condition_ObstacleFinishedInit},
        {"ObstacleVisible", Condition_ObstacleVisible, Condition_ObstacleFinishedInit},
        {"AnimationFinished", Condition_AnimationFinished, Condition_AnimationFinishedInit},
        {"ObstaclePlaying", Condition_ObstaclePlaying, Condition_ObstacleFinishedInit},
        {"EitherPlayerPullingLever", Condition_EitherPlayerPullingLever},
        {"EitherPlayerUsingLock", Condition_EitherPlayerUsingLock, Condition_ObstacleFinishedInit},
        {"EitherPlayerWearingHelmet", Condition_EitherPlayerWearingHelmet},
        {"PartyUnderCover", Condition_PartyUnderCover},
        {"NumBaddiesThatCanSeePlayers", Condition_NumBaddiesThatCanSeePlayers},
        {"PlayerUsingForce", Condition_PlayerUsingForce, Condition_UsingForceInit},
        {"PlayerDeflectingPart", Condition_PlayerDeflectingPart},
        {"EitherPlayerUsingForce", Condition_EitherPlayerUsingForce, Condition_UsingForceInit},
        {"ForceBeingUsed", Condition_ForceBeingUsed, Condition_UsingForceInit},
        {"UsingForce", Condition_UsingForce, Condition_UsingForceInit},
        {"ForcePushing", Condition_ForcePushing, Condition_IsOnScreenInit},
        {"TurretAlive", Condition_TurretAlive, Condition_TurretAliveInit},
        {"ForceComplete", Condition_ForceComplete, Condition_UsingForceInit},
        {"ForceFinished", Condition_ForceFinished, Condition_UsingForceInit},
        {"BuildItComplete", Condition_BuildItComplete, Condition_BuildItCompleteInit},
        {"IAmA", Condition_IAmA, Condition_CharacterTypeExistsInit},
        {"OpponentIsA", Condition_OpponentIsA, Condition_CharacterTypeExistsInit},
        {"OpponentIsAThreat", Condition_OpponentIsAThreat},
        {"CanFightLikeAJedi", Condition_CanFightLikeAJedi},
        {"IAmAGoody", Condition_IAmAGoody},
        {"IAmABaddy", Condition_IAmABaddy},
        {"IAmANeutral", Condition_IAmANeutral},
        {"IAmAGoodyBaddy", Condition_IAmAGoodieBaddie},
        {"IAmAPartyCharacter", Condition_IAmAPartyCharacter},
        {"CategoryIs", Condition_CategoryIs, Condition_CategoryIsInit},
        {"PlayerCategoryIs", Condition_PlayerCategoryIs, Condition_CategoryIsInit},
        {"EitherPlayerIs", Condition_EitherPlayerIs, Condition_IsOnScreenInit},
        {"Player1Is", Condition_Player1Is, Condition_IsOnScreenInit},
        {"Player2Is", Condition_Player2Is, Condition_IsOnScreenInit},
        {"IsSetAlive", Condition_IsSetAlive, Condition_IsSetAliveInit},
        {"NumInSetAlive", Condition_NumInSetAlive, Condition_IsSetAliveInit},
        {"Context", Condition_Context},
        {"InContext", Condition_InContext, Condition_InContextInit},
        {"OpponentContext", Condition_OpponentContext, Condition_InContextInit},
        {"Player2Active", Condition_Player2Active},
        {"NumBaddies", Condition_NumBaddies, Condition_NumBaddiesInit},
        {"NumForceObjects", Condition_NumForceObjects, Condition_NumForceObjectsInit},
        {"BeenToLevel", Condition_BeenToLevel, Condition_BeenToLevelInit},
        {"LastLevel", Condition_LastLevel, Condition_LastLevelInit},
        {"Message", Condition_Message, Condition_MessageInit},
        {"CutSceneStarted", Condition_CutSceneStarted, Condition_CutSceneStartedInit},
        {"CutSceneFinished", Condition_CutSceneFinished, Condition_CutSceneStartedInit},
        {"CutSceneExists", Condition_CharacterExists, Condition_CutSceneStartedInit},
        {"PlayerInSock", Condition_PlayerInSock, Condition_PlayerInSockInit},
        {"CutScenePlaying", Condition_PSP, Condition_CutSceneStartedInit},
        {"RigidAnimFrame", Condition_RigidAnimFrame, Condition_AnimationFinishedInit},
        {"SockDistanceToPlayer", Condition_SockDistanceToPlayer},
        {"SockDistanceToOpponent", Condition_SockDistanceToOpponent},
        {"SockXDistanceToPlayer", Condition_SockXDistanceToPlayer},
        {"PlayerDistanceAlongSock", Condition_PlayerDistanceAlongSock},
        {"FurthestPlayerDistanceAlongSock", Condition_FurthestPlayerDistanceAlongSock},
        {"FinishedSpline", Condition_FinishedSpline},
        {"CurrentHintId", Condition_CurrentHintId},
        {"HintAvailable", Condition_HintAvailable, Condition_HintAvailableInit},
        {"HintComplete", Condition_HintComplete, Condition_HintAvailableInit},
        {"Freeplay", Condition_Freeplay},
        {"MissionMode", Condition_MissionMode},
        {"MissionWon", Condition_MissionWon},
        {"PSP", Condition_PSP},
        {"AIOverrideControl", Condition_AIOverrideControl, Condition_IsOnScreenInit},
        {"BoltsDontGetDeflectedBack", Condition_BoltsDontGetDeflectedBack},
        {"CheatProgress", Condition_PSP},
        {"BigJumpComplete", Condition_BigJumpComplete},
        {"RespawnLocatorIs", Condition_RespawnLocatorIs, Condition_RespawnLocatorIsInit},
        {"InMiniCut", Condition_InMiniCut},
        {"MaulShouldRunAway", Condition_MaulShouldRunAway},
        {"DropBackInTimer", Condition_DropBackInTimer},
        {"HelpWithTriggers", Condition_HelpWithTriggers},
        {"EitherPlayerPushingSpinner", Condition_EitherPlayerPushingSpinner, Condition_EitherPlayerPushingSpinnerInit},
        {"CharacterRange", Condition_CharacterRange, Condition_HitPointsInit},
        {"BeenSpawned", Condition_BeenSpawned},
        {"LastAttackerRange", Condition_LastAttackerRange},
        {"LastAttackerIsActivePlayer", Condition_LastAttackerIsActivePlayer},
        {"PartyContainsDroids", Condition_PartyContainsDroids},
        {"CannotReachDestination", Condition_CannotReachDestination},
        {"TakenOver", Condition_TakenOver, Condition_HitPointsInit},
        {"PlayerTakenOver", Condition_PlayerTakenOver},
        {"BeenTakenOver", Condition_BeenTakenOver, Condition_HitPointsInit},
        {"OnSpeederBike", Condition_OnSpeederBike, Condition_HitPointsInit},
        {"UnderPlayerControl", Condition_UnderPlayerControl, Condition_HitPointsInit},
        {"CharacterExists", Condition_CharacterExists, Condition_HitPointsInit},
        {"CharacterTypeExists", Condition_CharacterTypeExists, Condition_CharacterTypeExistsInit},
        {"GotLocatorInGroup", Condition_GotLocatorInGroup},
        {"GotOpponentLOS", Condition_GotOpponentLOS},
        {"PickUpEnabled", Condition_PickUpEnabled, Condition_PickUpEnabledInit},
        {"EmptyTakeOver", Condition_EmptyTakeOver},
        {"HasTakeOverTarget", Condition_HasTakeOver},
        {"TakeOverRange", Condition_TakeOverRange},
        {"TakeOverTargetInTriggerArea", Condition_TakeOverTargetInTriggerArea, Condition_TriggerAreaInit},
        {"GotVictim", Condition_GotVictim},
        {"CanHearRadio", Condition_CanHearRadio},
        {"IsVisible", Condition_IsVisible, Condition_IsVisibleInit},
        {"MySet", Condition_MySet},
        {"HothBattleWaveCreature", Condition_HothBattleWaveCreature},
        {"ScreenWipe", Condition_ScreenWipe},
        {"IAmPlayer2", Condition_IAmPlayer2},
        {"HeadTurnRestricted", Condition_HeadTurnRestricted},
        {"ShopActive", Condition_ShopActive},
        {"Side", Condition_Side, Condition_SideInit},
        {"NearestPartyRange", Condition_NearestPartyRange},
        {"NearestPartyXZRange", Condition_NearestPartyXZRange},
        {"BeingTowed", Condition_BeingTowed},
        {0},
    };
}

extern "C" {
    AIACTIONDEF lego_aiactiondefs[167] = {
        {"Activate", Action_Activate},
        {"DeActivate", Action_DeActivate},
        {"GoToLevelPath", Action_GoToLevelPath},
        {"SetPath", Action_SetPath},
        {"GoToOriginalPath", Action_GoToOriginalPath},
        {"SnapToLocator", Action_SnapToLocator},
        {"SetLocator", Action_SetLocator},
        {"SnapToOrigin", Action_SnapToOrigin},
        {"BigJumpToLocator", Action_BigJumpToLocator},
        {"BigJump", Action_BigJump},
        {"SetDoomedEscapeLocator", Action_SetDoomedEscapeLocator},
        {"SnapToPosition", Action_SnapToPosition},
        {"SnapToSockPosition", Action_SnapToSockPosition},
        {"SetAnimation", Action_SetAnimation},
        {"AnimTimeRandom", Action_AnimTimeRandom},
        {"LockDoor", Action_LockDoor},
        {"UnLockDoor", Action_UnLockDoor},
        {"CloseDoor", Action_CloseDoor},
        {"OpenDoor", Action_OpenDoor},
        {"ActivateGadget", Action_ActivateGadget},
        {"SetObstacleChainPhase", Action_SetObstacleChainPhase},
        {"SetObstacleVisbility", Action_SetObstacleVisbility},
        {"CanOpenDoors", Action_CanOpenDoors},
        {"SetObstacleRepeating", Action_SetObstacleRepeating},
        {"CanShootOffScreen", Action_CanShootOffScreen},
        {"KeepWeaponOut", Action_KeepWeaponOut},
        {"SnapWeaponOut", Action_SnapWeaponOut},
        {"ResetContext", Action_ResetContext},
        {"PrefersPlayers", Action_PrefersPlayers},
        {"SetBoltsDontGetDeflectedBack", Action_SetBoltsDontGetDeflectedBack},
        {"CanShootObstructions", Action_CanShootObstructions},
        {"SetTaggable", Action_SetTaggable},
        {"CatchUpForbidden", Action_CatchUpForbidden},
        {"CannotDropIn", Action_CannotDropIn},
        {"CanAttack", Action_CanAttack},
        {"NotWithParty", Action_NotWithParty},
        {"TakeDamage", Action_TakeDamage},
        {"TagCharacter", Action_TagCharacter},
        {"CanHitForceObjects", Action_CanHitForceObjects},
        {"SetSide", Action_SetSide},
        {"SetStateArea", Action_SetStateArea},
        {"SetOpponent", Action_SetOpponent},
        {"AttackOpponent", Action_AttackOpponent},
        {"EngageOpponent", Action_EngageOpponent},
        {"ShootAtOpponent", Action_ShootAtOpponent},
        {"EngageObject", Action_EngageObject},
        {"GrabVictim", Action_GrabVictim},
        {"EatVictim", Action_EatVictim},
        {"ReleaseVictim", Action_ReleaseVictim},
        {"CanDefend", Action_CanDefend},
        {"DontAimAt", Action_DontAimAt},
        {"SetShootOpponents", Action_SetShootOpponents},
        {"SetBoss", Action_SetBoss},
        {"UpdateSockPos", Action_UpdateSockPos},
        {"UseForce", Action_UseForce},
        {"TriggerBlowUp", Action_TriggerBlowUp},
        {"ForcePush", Action_ForcePush},
        {"DeflectPlayersPart", Action_DeflectPlayersPart},
        {"Kill", Action_Kill},
        {"SetScriptState", Action_SetScriptState},
        {"SetAIOverrideControl", Action_SetAIOverrideControl},
        {"SetLastSafePathPos", Action_SetLastSafePathPos},
        {"SetDontMove", Action_SetDontMove},
        {"DontSetStoppedFlag", Action_DontSetStoppedFlag},
        {"PressSpecialButton", Action_PressSpecialButton},
        {"PressTagButton", Action_PressTagButton},
        {"PressActionButton", Action_PressActionButton},
        {"UseWeapon", Action_UseWeapon},
        {"SetInvulnerable", Action_SetInvulnerable},
        {"DontPush", Action_DontPush},
        {"DontAvoidCharacter", Action_DontAvoidCharacter},
        {"PressJumpButton", Action_PressJumpButton},
        {"AddToSet", Action_AddToSet},
        {"SetSpline", Action_SetSpline},
        {"SetControlSystem", Action_SetControlSystem},
        {"SetZeroAcceleration", Action_SetZeroAcceleration},
        {"FollowDirection", Action_FollowDirection},
        {"BreakFormation", Action_BreakFormation},
        {"FormationMove", Action_FormationMove},
        {"CreateCreatures", Action_CreateCreatures},
        {"SelectRandomSpline", Action_SelectRandomSpline},
        {"CreateSplineCreatures", Action_CreateSplineCreatures},
        {"Launch", Action_Launch},
        {"SetSpeed", Action_SetSpeed},
        {"SetRunSpeed", Action_SetRunSpeed},
        {"SetWalkSpeed", Action_SetWalkSpeed},
        {"SetHitPoints", Action_SetHitPoints},
        {"SetMessage", Action_SetMessage},
        {"CopyMessage", Action_CopyMessage},
        {"AddPart", Action_AddPart},
        {"AddPartDebris", Action_AddPartDebris},
        {"LaunchGuidedMissile", Action_LaunchGuidedMissile},
        {"ActivateTurret", Action_ActivateTurret},
        {"SetHoverPhase", Action_SetHoverPhase},
        {"SetMaxMovementRange", Action_SetMaxMovementRange},
        {"SetDefaultMovementRange", Action_SetDefaultMovementRange},
        {"SetGravityHeight", Action_SetGravityHeight},
        {"ApplyGravity", Action_ApplyGravity},
        {"IgnoreShoveSystem", Action_IgnoreShoveSystem},
        {"CannotBeSeen", Action_CannotBeSeen},
        {"CannotBeForcedBack", Action_CannotBeForcedBack},
        {"SetVisibility", Action_SetVisibility},
        {"EnableSock", Action_EnableSock},
        {"AddDebris", Action_AddDebris},
        {"JudderGameCamera", Action_JudderGameCamera},
        {"CameraShake", Action_CameraShake},
        {"ResetGameCamera", Action_ResetGameCamera},
        {"PlayCutScene", Action_PlayCutScene},
        {"SetLevelPath", Action_SetLevelPath},
        {"ImmuneToKillTerrain", Action_ImmuneToKillTerrain},
        {"Respawnable", Action_Respawnable},
        {"SetPathCnxFlag", Action_SetPathCnxFlag},
        {"SetHint", Action_SetHint},
        {"SetHintComplete", Action_SetHintComplete},
        {"CancelHint", Action_CancelHint},
        {"CycleCharacter", Action_CycleCharacter},
        {"CnxController", Action_CnxController},
        {"PlaySfx", Action_PlaySfx},
        {"CameraCut", Action_CameraCut},
        {"EndCameraCut", Action_EndCameraCut},
        {"DontRaycastLOS", Action_DontRaycastLOS},
        {"SetForceBack", Action_SetForceBack},
        {"FaceCamera", Action_FaceCamera},
        {"FaceCharacter", Action_FaceCharacter},
        {"FollowCharacter", Action_FollowCharacter},
        {"FollowPlayer", Action_FollowPlayer},
        {"MoveForward", Action_MoveForward},
        {"PlayObstacle", Action_PlayObstacle},
        {"DisableObstacle", Action_DisableObstacle},
        {"ResetObstacle", Action_ResetObstacle},
        {"SetObstacleToEnd", Action_SetObstacleToEnd},
        {"HelpWithTriggers", Action_HelpWithTriggers},
        {"PullLever", Action_PullLever},
        {"AddLocatorGroup", Action_AddLocatorGroup},
        {"ReleaseLocator", Action_ReleaseLocator},
        {"GetLocatorFromGroup", Action_GetLocatorFromGroup},
        {"ObstacleTriggerSet", Action_ObstacleTriggerSet},
        {"MoveAwayFromLastAttacker", Action_MoveAwayFromLastAttacker},
        {"ProbeDroid", Action_ProbeDroid},
        {"AlertCreatures", Action_AlertCreatures},
        {"SetLastAttacker", Action_SetLastAttacker},
        {"LinkTurretToController", Action_LinkTurretToController},
        {"TakeOver", Action_TakeOver},
        {"ReleaseTakeOver", Action_ReleaseTakeOver},
        {"RegisterTakeOverObject", Action_RegisterTakeOverObject},
        {"EnablePickup", Action_EnablePickup},
        {"SetTakeOverTarget", Action_SetTakeOverTarget},
        {"ClearTakeOverTarget", Action_ClearTakeOverTarget},
        {"AddGameMsgCount", Action_AddGameMsgCount},
        {"AddMiscPickups", Action_AddMiscPickups},
        {"SetCanTakeOver", Action_SetCanTakeOver},
        {"CanBeCarried", Action_CanBeCarried},
        {"AwkwardShapeOverride", Action_AwkwardShapeOverride},
        {"IgnoreSlideTerrain", Action_IgnoreSlideTerrain},
        {"SplineFollowTerrain", Action_SplineFollowTerrain},
        {"SetLayer", Action_SetLayer},
        {"CreateRider", Action_CreateRider},
        {"AddTorpedoPacket", Action_AddTorpedoPacket},
        {"SpeederBeingChased", Action_SpeederBeingChased},
        {"EngageTurret", Action_EngageTurret},
        {"ThrowThermal", Action_ThrowThermal},
        {"SetScaleOverride", Action_SetScaleOverride},
        {"DisableNarrowSocks", Action_DisableNarrowSocks},
        {"UseTimeBasedUpdate", Action_UseTimeBasedUpdate},
        {"ForceLightning", Action_ForceLightning},
        {"WalkBackwards", Action_WalkBackwards},
        {0},
    };
}
