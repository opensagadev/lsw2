// from saga-pc src/legoapi/gizobstacle.cpp
#include "legoapi/obstacles.h"

#include <string.h>

#include "legoapi/gameanim.h"
#include "legoapi/gizforce.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/torpedo.h"

extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"

    extern int FreePlay;
    extern int g_unk0066ac58;
    extern unsigned char LevPickup[];
    void BuildIt_TurnOff(struct GIZBUILDIT *buildit);
    void BuildIt_SetToStart(struct GIZBUILDIT *buildit, int a, int b);
    void BuildIt_SetToEnd(struct GIZBUILDIT *buildit);
    void GameCameraMakeMiniCut(NUGSPLINE *spline, float start, float end, float blend_in, float blend_out, int borders, int unknown);
    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);
    void ResetForceObject(GIZFORCE *force, int unknown);
    int ResetObjectAnim(NUHSPECIAL *special);
    unsigned char *FindSceneStateObj(NUGSCN *scene, NUGSCN *states, NUHSPECIAL *special);
}
void EvalAnim2(NUHSPECIAL *special, float frame);

extern "C" void Obstacle_SetBit(OBSTACLE *obstacle, int bit) {
    obstacle->bits[bit / 32] |= 1 << (bit & 31);
}

extern "C" int Obstacle_BitSet(OBSTACLE *obstacle, int bit) {
    return obstacle->bits[bit / 32] & 1 << (bit & 31);
}

extern "C" void Obstacle_SetVisibility(OBSTACLE *obstacle, int visible) {
    GAMEANIMOBJ *object;
    int i;
    int show;

    if (visible) {
        obstacle->invisible = 0;
    } else {
        obstacle->invisible = 1;
    }
    if (obstacle->anim_set != NULL) {
        object = obstacle->anim_set->objects;
        for (i = 0; i < obstacle->anim_set->num_objects; i++, object++) {
            show = visible;
            if (show && FreePlay && ((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_NOT_FREE_PLAY) {
                show = 0;
            }
            NuSpecialSetVisibility(&object->special, show);
        }
    }
}

extern "C" OBSTACLE *Obstacle_Find(WORLDINFO *world, char *name) {
    OBSTACLE *obstacle;
    int i;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (NuStrICmp(obstacle->name, name) == 0) {
            return obstacle;
        }
    }
    return NULL;
}

extern "C" TORPEDOMACHINE *Obstacle_FindTorpedoMachine(WORLDINFO *world, NUVEC *position, float *distance) {
    OBSTACLE *obstacle;
    OBSTACLE *nearest = NULL;
    NUVEC machine_position;
    float nearest_distance = 2500.0f;
    float d;
    int i;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (!obstacle->invisible && obstacle->flags & OBSTACLE_TORPEDO_MACHINE) {
            GetTorpedoMachinePos((TORPEDOMACHINE *)obstacle, &machine_position);
            d = NuVecDistSqr(position, &machine_position, NULL);
            if (d < nearest_distance) {
                nearest_distance = d;
                nearest = obstacle;
            }
        }
    }
    if (distance != NULL) {
        *distance = nearest_distance;
    }
    return (TORPEDOMACHINE *)nearest;
}

extern "C" OBSTACLE *Obstacle_FindFromHSpecial(WORLDINFO *world, NUHSPECIAL *special, int *index) {
    OBSTACLE *obstacle;
    GAMEANIMOBJ *object;
    int i;
    int j;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->anim_set != NULL) {
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                if (NuSpecialCompare(special, &object->special)) {
                    if (index != NULL) {
                        *index = i;
                    }
                    return obstacle;
                }
            }
        }
    }
    if (index != NULL) {
        *index = -1;
    }
    return NULL;
}

static void Obstacle_ResetForceObject(WORLDINFO *world, GIZFORCE *force) {
    GIZFORCEBLOWUP *blowup;

    ResetForceObject(force, 0);
    blowup = FindForceBlowUp(world, force, NULL, NULL);
    if (blowup != NULL) {
        blowup->unknown_54 = blowup->unknown_55;
    }
}

static void Obstacle_ResetForce(WORLDINFO *world, OBSTACLE *obstacle) {
    GAMEANIMOBJ *object;
    GIZFORCE *force;
    int i;
    int j;

    if (obstacle != NULL && obstacle->anim_set != NULL) {
        object = obstacle->anim_set->objects;
        for (i = 0; i < obstacle->anim_set->num_objects; i++, object++) {
            force = world->forces;
            for (j = 0; j < world->force_count; j++, force++) {
                if (NuSpecialCompare(&force->special, &object->special)) {
                    Obstacle_ResetForceObject(world, force);
                    break;
                }
            }
        }
    }
}

extern "C" OBSTACLE *Obstacle_Reset(WORLDINFO *world, OBSTACLE *obstacle, char *name, int mode) {
    GAMEANIMOBJ *object;
    GIZFORCE *force;
    unsigned char *state;
    int i;
    int j;
    int found;

    if (obstacle == NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        if (FreePlay && obstacle->flags & OBSTACLE_NOT_FREE_PLAY) {
            obstacle->disabled = 1;
            Obstacle_SetVisibility(obstacle, 0);
        }
        obstacle->unknown_54 = 0.0f;
        obstacle->opened_by = NULL;
        if (obstacle->flags & OBSTACLE_START_LOCKED) {
            obstacle->locked = 1;
        }
        if (obstacle->anim_set != NULL) {
            object = obstacle->anim_set->objects;
            for (i = 0; i < obstacle->anim_set->num_objects; i++, object++) {
                found = 0;
                force = world->forces;
                for (j = 0; j < world->force_count; j++, force++) {
                    if (NuSpecialCompare(&force->special, &object->special)) {
                        if (mode == 2) {
                            Obstacle_ResetForceObject(world, force);
                        } else if (mode == 1 && ((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_RESET_FORCE) {
                            force->flags &= 0xfc64;
                            force->unknown_00_3 = 0;
                        }
                        if (force->config->type == 0x2000 || force->config->type == 0x1000) {
                            found = 1;
                            break;
                        }
                    }
                }
                if (!found && ResetObjectAnim(&object->special)) {
                    object->instanim->ltime = 1.0f;
                    EvalAnim2(&object->special, object->instanim->ltime);
                    if (world->secondary_gscn != NULL) {
                        state = FindSceneStateObj(world->current_gscn, world->secondary_gscn, &object->special);
                        if (state != NULL && *state & 2) {
                            object->instanim->playing = 1;
                        }
                    }
                }
            }
        }
        return obstacle;
    }
    return NULL;
}

extern "C" int Obstacle_AtStart(OBSTACLE *obstacle) {
    return obstacle != NULL && obstacle->anim_state == 0;
}

extern "C" int Obstacle_Finished(OBSTACLE *obstacle) {
    switch (obstacle->finish_type) {
        case 0:
        case 2:
            if (obstacle->anim_state == 2) {
                return 1;
            }
            break;
        case 1:
            if (obstacle->anim_state != 0 && obstacle->anim_state != 2) {
                return 1;
            }
            break;
    }
    return 0;
}

static void Obstacle_ShowOpening(OBSTACLE *obstacle) {
    GAMEANIMSET *set;
    GAMEANIMOBJ *object;
    int i;

    if (obstacle->level_pickup != 0xff && obstacle->level_pickup & 0x20 && LevPickup[obstacle->level_pickup & 0x1f]) {
        return;
    }
    if (obstacle->camera_spline != NULL && obstacle->camera_end - obstacle->camera_start > 0.0f) {
        if (obstacle->camera_start == 0.0f && obstacle->camera_blend_in == 0.0f) {
            GameCam_Reset(GameCam);
        }
        set = obstacle->anim_set;
        if (set != NULL) {
            object = set->objects;
            for (i = 0; i < set->num_objects; i++, object++) {
                if (((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_CAMERA_TARGET) {
                    GameCameraMakeMiniCut2((NUVEC *)obstacle->camera_spline->pts, NuSpecialGetDrawPos(&object->special),
                                           obstacle->camera_start, obstacle->camera_end, obstacle->camera_blend_in,
                                           obstacle->camera_blend_out, 1, 1);
                    return;
                }
            }
            GameCameraMakeMiniCut(obstacle->camera_spline, obstacle->camera_start, obstacle->camera_end, obstacle->camera_blend_in,
                                  obstacle->camera_blend_out, 1, 0);
        }
    }
}

extern "C" void Obstacle_Lock(char *name, OBSTACLE *obstacle) {
    if (obstacle == NULL && name != NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        obstacle->locked = 1;
    }
}

extern "C" void Obstacle_Unlock(char *name, OBSTACLE *obstacle) {
    if (obstacle == NULL && name != NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        obstacle->locked = 0;
    }
}

extern "C" int Obstacle_LockState(char *name, OBSTACLE *obstacle) {
    if (obstacle == NULL && name != NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        return obstacle->locked;
    }
    return -1;
}

extern "C" void Obstacle_PlayForwards(char *name, OBSTACLE *obstacle, int show, int stay_open) {
    if (name != NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        GameAnimSet_SetTFactor(obstacle->anim_set, 1.0f);
        GameAnimSet_Play(obstacle->anim_set);
        if (show) {
            Obstacle_ShowOpening(obstacle);
        }
        if (obstacle->unknown_2c) {
            obstacle->bits[0] = 0;
            obstacle->bits[1] = 0;
        }
        if (obstacle->flags & OBSTACLE_TORPEDO_MACHINE) {
            obstacle->activation_time = 0.0f;
        }
    }
}

extern "C" void Obstacle_PlayBackwards(char *name, OBSTACLE *obstacle) {
    if (name != NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        GameAnimSet_SetTFactor(obstacle->anim_set, -1.0f);
        GameAnimSet_Play(obstacle->anim_set);
    }
}

extern "C" void Obstacle_Stop(char *name, OBSTACLE *obstacle) {
    if (name != NULL) {
        obstacle = Obstacle_Find(WORLD, name);
    }
    if (obstacle != NULL) {
        GameAnimSet_Stop(obstacle->anim_set);
    }
}

extern "C" void Obstacle_SetToEnd(OBSTACLE *obstacle) {
    if (obstacle != NULL) {
        obstacle->locked = 0;
        GameAnimSet_JumpToEnd(obstacle->anim_set);
    }
}

extern "C" void Obstacle_SetToStart(OBSTACLE *obstacle) {
    if (obstacle != NULL) {
        if (obstacle->flags & OBSTACLE_START_LOCKED) {
            obstacle->locked = 1;
        }
        GameAnimSet_JumpToStart(obstacle->anim_set);
    }
}

extern "C" void Obstacle_SetRepeating(OBSTACLE *obstacle, int repeating) {
    if (obstacle != NULL) {
        GameAnimSet_SetRepeating(obstacle->anim_set, repeating);
    }
}

extern "C" void Obstacles_FixUp(WORLDINFO *world) {
    OBSTACLE *obstacle;
    GAMEANIMOBJ *object;
    int i;
    int j;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->trigger_set != NULL) {
            for (j = 0; j < obstacle->trigger_set->num_objects; j++) {
                object = &obstacle->trigger_set->objects[j];
                ((OBSTACLEOBJECT *)object->data)->force = FindForceObject(world, NULL, &object->special);
            }
        }
    }
}

extern "C" int Obstacle_TriggersFinished(OBSTACLE *obstacle) {
    GAMEANIMOBJ *object;
    GIZFORCE *force;
    NUINSTANIM *instanim;
    struct nuanimdata_s *anim;
    int i;

    if (obstacle->trigger_set != NULL) {
        for (i = 0; i < obstacle->trigger_set->num_objects; i++) {
            object = &obstacle->trigger_set->objects[i];
            force = ((OBSTACLEOBJECT *)object->data)->force;
            if (force != NULL) {
                if (!(force->flags & 0x101)) {
                    return 0;
                }
            } else {
                if (!NuSpecialGetVisibilityFn(&object->special)) {
                    return 0;
                }
                instanim = object->instanim;
                if (instanim != NULL) {
                    anim = object->anim;
                    if (anim != NULL) {
                        if (instanim->playing) {
                            return 0;
                        }
                        if (NuAnimEndFrameOld(anim) > instanim->ltime) {
                            return 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

extern "C" void Obstacles_Reset(WORLDINFO *world) {
    OBSTACLE *obstacle;
    GAMEANIMOBJ *object;
    int i;
    int j;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        Obstacle_Reset(world, obstacle, NULL, 2);
        if (obstacle->lever != NULL) {
            NewTerrPlatformsOff();
            obstacle->shadow_y = GameShadow(NULL, (NUVEC *)obstacle->lever->pts, 5.0f, -1);
            if (obstacle->shadow_y != 2000000.0f) {
                obstacle->shadow_y += 0.005f;
            }
            obstacle->activation_time = 0.0f;
        } else {
            obstacle->shadow_y = 2000000.0f;
        }
        obstacle->unknown_8b_4 = 0;
        if (world->level_progress != NULL && world->level_progress->obstacles_finished[i / 64] & (u64)1 << (i % 64)) {
            Obstacle_SetToEnd(obstacle);
            obstacle->unknown_8b_4 = 1;
        }
        if (obstacle->anim_set != NULL) {
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                ((OBSTACLEOBJECT *)object->data)->platform = -1;
                if (world->terrain != NULL && NuSpecialExistsFn(&object->special)) {
                    ((OBSTACLEOBJECT *)object->data)->platform = FindPlatInst(NuSpecialGetInstanceix(&object->special));
                }
            }
        }
    }
}

extern "C" void Obstacles_ResetProgress(WORLDINFO *world) {
    if (world->level_progress != NULL) {
        memset(world->level_progress->obstacles_finished, 0, sizeof(world->level_progress->obstacles_finished));
        memset(world->level_progress->obstacle_chain_phase, 0, sizeof(world->level_progress->obstacle_chain_phase));
    }
}

extern "C" void Obstacles_StoreProgress(WORLDINFO *world) {
    OBSTACLE *obstacle;
    int finished;
    int i;

    if (world->level_progress == NULL) {
        return;
    }
    Obstacles_ResetProgress(world);
    for (i = 0; i < world->obstacle_count && i < 256; i++) {
        obstacle = world->obstacles[i];
        finished = 0;
        switch (obstacle->finish_type) {
            case 1:
                if (obstacle->anim_state != 0 && obstacle->anim_state != 2) {
                    finished = 1;
                }
                break;
            case 0:
                if (obstacle->anim_state == 1) {
                    finished = 1;
                    break;
                }
            case 2:
                if (obstacle->anim_state == 2) {
                    finished = 1;
                }
                break;
        }
        if (finished) {
            world->level_progress->obstacles_finished[i / 64] |= (u64)1 << (i % 64);
        }
    }
    for (i = 0; i < 64; i++) {
        world->level_progress->obstacle_chain_phase[i] = world->chain_phase[i];
    }
}

extern "C" int ObstacleChain_GetPhase(WORLDINFO *world, int chain) {
    return world->chain_phase[chain];
}

extern "C" void ObstacleChain_SetPhase(WORLDINFO *world, int chain, int phase, int keep_built) {
    OBSTACLE *obstacle;
    OBSTACLE *found = NULL;
    int i;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->chain == chain) {
            Obstacle_Reset(world, obstacle, NULL, 2);
            if (obstacle->chain_phase == phase) {
                found = obstacle;
            } else {
                Obstacle_SetVisibility(obstacle, 0);
                if (obstacle->buildit != NULL) {
                    if (obstacle->chain_phase != phase) {
                        BuildIt_TurnOff(obstacle->buildit);
                    } else if (!keep_built) {
                        BuildIt_SetToStart(obstacle->buildit, 0, 0);
                    }
                }
            }
        }
    }
    if (found != NULL) {
        Obstacle_SetVisibility(found, 1);
        found->unknown_5c = found->unknown_60;
        found->flags &= ~0x4000;
        if (found->chain_phase + 1 == world->chain_phase_count[found->chain] && found->flags & 0x20) {
            Obstacle_SetToEnd(found);
            if (found->buildit != NULL) {
                BuildIt_SetToEnd(found->buildit);
            }
        }
    }
    world->chain_phase[chain] = phase;
}

extern "C" OBSTACLE *ObstacleChains_FindPhase(WORLDINFO *world, int chain, int phase, int *count) {
    OBSTACLE *obstacle;
    OBSTACLE *first = NULL;
    int found = 0;
    int i;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->chain == chain && obstacle->chain_phase == phase) {
            if (count == NULL) {
                return obstacle;
            }
            if (first == NULL) {
                first = obstacle;
            }
            found++;
        }
    }
    if (count != NULL) {
        *count = found;
    }
    return first;
}

extern "C" void ObstacleChains_Reset(WORLDINFO *world) {
    int i;

    if (world->level_progress != NULL) {
        for (i = 0; i < 64; i++) {
            ObstacleChain_SetPhase(world, i, world->level_progress->obstacle_chain_phase[i], 1);
        }
    }
}

extern "C" void Obstacles_OpenAllDoors(void) {
    g_unk0066ac58 = 1;
}
