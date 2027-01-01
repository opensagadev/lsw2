// from saga-pc src/legoapi/gizobstacle.cpp
#include "legoapi/obstacles.h"

#include <string.h>

#include "legoapi/areas.h"
#include "legoapi/gameanim.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizmo.h"
#include "legogame/players.h"
#include "legoapi/gamepads.h"
#include "legoapi/minikits.h"
#include "legoapi/pushblocks.h"
#include "legoapi/spinners.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/gamecam.h"
#include "legogame/gizbombgen.h"
#include "legogame/grabber.h"
#include "legogame/levels.h"
#include "legogame/torpedo.h"

extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "gameapi/ai/aisys/socksys.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/vumtx.h"
#include "nu2api/nu3d/nurndr.h"

    extern int g_unk0066ac14; /* a player opens an obstacle */
    extern int g_unk0066ac58;
    extern int g_unk037060b0; /* a player is near a panel for stormtroopers */
    extern int g_unk037060b4; /* for droids */
    extern int g_unk037060bc; /* for bounty hunters */
    extern int Done_AnyDroidPanel;
    extern int Done_AnyStormTrooperPanel;
    extern int Done_AnyBountyHunterPanel;
    extern GAMEOBJECT *CarWashHack;
    extern unsigned char g_unk03735f0c;
    int ActivePlayerInRange(NUVEC *position, float range, float *distance);
    void AddShoveObject(NUHSPECIAL *special, u16 platform);
    void Move_BEAST(GAMEOBJECT *object);
    void PlaySfx(char *name, NUVEC *pos);
    extern NUMTX g_unk03735d98;
    extern NUVEC g_unk03735dfc;
    extern float g_unk0064e53c;
    extern unsigned char g_unk00643a4a;
    extern float g_unk0066ac18;
    extern float AreaMinikitScale;
    extern int Done_FirstTag;
    int Draw3DObject(int object, NUVEC *position, u16 x_rotation, u16 y_rotation, u16 z_rotation, float x_scale, float y_scale,
                     float z_scale, int unknown);
    int Draw3DObjectMtx(int object, NUMTX *matrix);
    int AvailableToPlayer(unsigned int model_flags, int variant, unsigned int helper_type, int all);
    void CheckOverflow(WORLDINFO *world);
    int GetSettingI(char *text, char *name, int *value);
    int GetSettingF(char *text, char *name, float *value);
    int ExtractConfigString(char *text, char *dest, int max, int spaces, int any, int slashes);
    int ExtractMultipleInts(char *text, int *values, int max);
    int ExtractMultipleFloats(char *text, float *values, int max);
    struct GIZBUILDIT *BuildIt_Find(WORLDINFO *world, char *name);
    extern OBSTACLE *LevGizObst[];
    int BuildIt_AtStart(struct GIZBUILDIT *buildit);
    int BuildIt_AtEnd(struct GIZBUILDIT *buildit);
    void NuSpecialUpdate(NUHSPECIAL *special);
    extern unsigned char LevPickup[];
    void BuildIt_TurnOff(struct GIZBUILDIT *buildit);
    void BuildIt_SetToEnd(struct GIZBUILDIT *buildit);
    void GameCameraMakeMiniCut(NUGSPLINE *spline, float start, float end, float blend_in, float blend_out, int borders, int unknown);
    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);
    int ResetObjectAnim(NUHSPECIAL *special);
}
void EvalAnim2(NUHSPECIAL *special, float frame);

extern "C" {
    float g_unk0064d5b4 = 1.0f;
    int g_unk0064d5b8 = -2184;
    float g_unk0064d5bc = 0.1f;
    float g_unk0064d5c0 = -0.3f;
    float g_unk0064d5c4 = -0.1f;
    float g_unk0064d5c8 = 74.0f;
    float g_unk0064d5cc = 0.01f;
    float g_unk0064d5d0 = 1.0f;
    float g_unk0064d5d4 = 50.0f;
}

static __inline float ObstacleFabs(float value) {
    float result;
    *(int *)&result = *(int *)&value & 0x7fffffff;
    return result;
}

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
    SCENESTATEOBJ *state;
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
        obstacle->door_close_timer = 0.0f;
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
                    if (world->scene_state != NULL) {
                        state = FindSceneStateObj(world->current_gscn, world->scene_state, &object->special);
                        if (state != NULL && state->playing) {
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
        if (obstacle->magnet_spline) {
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

extern "C" void Obstacles_Configure(WORLDINFO *world, char *text) {
    char start[64];
    char end[64];
    char key[64];
    char option[64];
    char value[128];
    char push_name[16];
    int values[16];
    float settings[16];
    NUHSPECIAL special;
    NUVEC minimum;
    NUVEC maximum;
    NUVEC low;
    NUVEC high;
    NUVEC corner;
    OBSTACLE *obstacle;
    OBSTACLE *first;
    GAMEANIMOBJ *object;
    OBSTACLEOBJECT *data;
    PUSH_BLOCK *block;
    char *next;
    char *section_end;
    char *cursor;
    char *string;
    char *found;
    float setting;
    float ratio;
    float first_ratio;
    char saved;
    int length;
    int number;
    int object_count;
    int chain_count;
    int trigger_count;
    int kind;
    int x_only;
    int z_only;
    int platform_contact;
    int solid_count;

    if (text == NULL) {
        return;
    }
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->obstacle_buffer = obstacle = (OBSTACLE *)world->giz_buffer.voidptr;
    NuStrCpy(start, "obstacle_start");
    NuStrCpy(end, "obstacle_end");
    while (world->obstacle_count < 256) {
        text = NuStrIStr(text, start);
        if (text == NULL) {
            break;
        }
        string = text + NuStrLen(start);
        next = NuStrIStr(string, start);
        section_end = NuStrIStr(string, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = 0;
            NuStrCpy(key, "obj=\"");
            length = NuStrLen(key);
            object_count = 0;
            trigger_count = 0;
            while (object_count < 255) {
                found = NuStrIStr(string, key);
                if (found == NULL) {
                    break;
                }
                number = ExtractConfigString(found + length, value, 31, 0, 0, 0);
                string = found + number + length + 1;
                if (number > 0 && NuSpecialFind(world->current_gscn, &special, value, 1)) {
                    kind = 0;
                    NuStrCpy(option, ",story_only_trigger");
                    if (NuStrIStr(string, option) == string) {
                        kind = FreePlay ? 2 : 1;
                    } else {
                        NuStrCpy(option, ",trigger");
                        if (NuStrIStr(string, option) == string) {
                            kind = 1;
                        }
                    }
                    switch (kind) {
                        case 0:
                            object_count++;
                            break;
                        case 1:
                            trigger_count++;
                            break;
                    }
                }
            }
            world->giz_buffer.voidptr = obstacle + 1;
            if (object_count > 0) {
                obstacle->anim_set =
                    GameAnimSet_Create(world->game_anim_sys, &world->giz_buffer, &world->buffer_end, sizeof(OBSTACLEOBJECT), object_count);
            }
            if (trigger_count > 0) {
                obstacle->trigger_set =
                    GameAnimSet_Create(world->game_anim_sys, &world->giz_buffer, &world->buffer_end, sizeof(OBSTACLEOBJECT), trigger_count);
            }
            cursor = text + NuStrLen(start);
            string = cursor;
            while ((obstacle->anim_set != NULL && obstacle->anim_set->num_objects < obstacle->anim_set->max_objects) ||
                   (obstacle->trigger_set != NULL && obstacle->trigger_set->num_objects < obstacle->trigger_set->max_objects)) {
                found = NuStrIStr(string, key);
                if (found == NULL) {
                    break;
                }
                number = ExtractConfigString(found + length, value, 31, 0, 0, 0);
                if (number > 0) {
                    string = found + number + length + 1;
                    kind = 0;
                    NuStrCpy(option, ",story_only_trigger");
                    if (NuStrIStr(string, option) == string) {
                        if (FreePlay) {
                            continue;
                        }
                        kind = 1;
                    } else {
                        NuStrCpy(option, ",trigger");
                        if (NuStrIStr(string, option) == string) {
                            kind = 1;
                        }
                    }
                    if (kind) {
                        if (obstacle->trigger_set != NULL) {
                            GameAnimSet_AddSpecialByName(obstacle->trigger_set, world->current_gscn, value);
                        }
                    } else if (obstacle->anim_set != NULL && GameAnimSet_AddSpecialByName(obstacle->anim_set, world->current_gscn, value)) {
                        object = &obstacle->anim_set->objects[obstacle->anim_set->num_objects - 1];
                        if (object != NULL) {
                            for (;;) {
                                NuStrCpy(option, ",no_collision");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= OBSTACLEOBJECT_NO_COLLISION;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",stop");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 2;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",cam_follow");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= OBSTACLEOBJECT_CAMERA_TARGET;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",shove");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 8;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",lever");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 0x10;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",noleversparks");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 0x100;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",reset_force_flags");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= OBSTACLEOBJECT_RESET_FORCE;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",draw_minikit_rot");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 0xc0;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",draw_minikit");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 0x40;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",off_at_end");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= 0x200;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",story_visible");
                                if (NuStrIStr(string, option) == string) {
                                    ((OBSTACLEOBJECT *)object->data)->flags |= OBSTACLEOBJECT_NOT_FREE_PLAY;
                                    string += NuStrLen(option);
                                    continue;
                                }
                                break;
                            }
                        }
                    }
                } else {
                    string = found + length;
                }
            }

            obstacle->camera_blend_in = 1.0f;
            obstacle->camera_blend_out = 1.0f;
            obstacle->buildit = NULL;
            obstacle->flags = 0;
            obstacle->name[0] = 0;
            obstacle->terrain_type = -1;
            obstacle->lever = NULL;
            obstacle->camera_spline = NULL;
            obstacle->camera_start = 0.0f;
            obstacle->camera_end = 0.0f;
            obstacle->range_squared = 0.0f;
            obstacle->door_close_delay = 0.0f;
            obstacle->finish_type = 2;
            obstacle->magnet_spline = NULL;
            obstacle->trigger_sock = -1;
            obstacle->chain = -1;
            obstacle->chain_phase = 1;
            obstacle->next_phase = -1;
            obstacle->next_chain = -1;
            obstacle->next_chain_phase = 1;
            obstacle->level_pickup = 0;
            chain_count = 0;
            for (number = 0; number < 6; number++) {
                obstacle->trigger_chains[number].phase = -1;
                obstacle->trigger_chains[number].chain = -1;
            }
            obstacle->disabled = 0;
            obstacle->bits[0] = 0;
            obstacle->bits[1] = 0;
            platform_contact = 0;
            if (NuStrIStr(cursor, "locked") != NULL) {
                obstacle->flags |= OBSTACLE_START_LOCKED;
                obstacle->locked = 1;
            }
            if (NuStrIStr(cursor, "check_ground") != NULL) {
                obstacle->flags |= 2;
            }
            if (NuStrIStr(cursor, "astromech_droid") != NULL) {
                obstacle->flags |= OBSTACLE_NEEDS_PULLER;
            }
            if (NuStrIStr(cursor, "protocol_droid") != NULL) {
                obstacle->flags |= 4;
            }
            if (NuStrIStr(cursor, "hat_machine") != NULL) {
                obstacle->machine = 0;
                obstacle->flags |= OBSTACLE_HELMET | OBSTACLE_LEVER;
            } else if (NuStrIStr(cursor, "helmet_machine") != NULL) {
                obstacle->machine = 5;
                obstacle->flags |= OBSTACLE_HELMET | OBSTACLE_LEVER;
            } else if (NuStrIStr(cursor, "bounty_machine") != NULL) {
                obstacle->machine = 6;
                obstacle->flags |= OBSTACLE_HELMET | OBSTACLE_LEVER;
            }
            if (NuStrIStr(cursor, "pull_lever") != NULL) {
                obstacle->flags |= OBSTACLE_LEVER;
            }
            if (NuStrIStr(cursor, "stormtrooper") != NULL) {
                obstacle->flags |= 0x1000;
            }
            if (NuStrIStr(cursor, "bountyhunter") != NULL) {
                obstacle->flags |= 0x10000;
            }
            if (NuStrIStr(cursor, "auto_start") != NULL) {
                obstacle->flags |= 0x20;
            }
            if (NuStrIStr(cursor, "players_only") != NULL) {
                obstacle->flags |= 0x40;
            }
            if (NuStrIStr(cursor, "active_players_only") != NULL) {
                obstacle->flags |= 0x80;
            }
            if (NuStrIStr(cursor, "vehicles_only") != NULL) {
                obstacle->flags |= 0x80000;
            }
            if (NuStrIStr(cursor, "grabber_only") != NULL) {
                obstacle->flags |= 0x100000;
            }
            if (NuStrIStr(cursor, "players_1_and_2_only") != NULL) {
                obstacle->flags |= 0x100;
            }
            if (NuStrIStr(cursor, "reset_pushblocks") != NULL) {
                obstacle->flags |= 0x8000;
            }
            if (NuStrIStr(cursor, "chain_check_all") != NULL) {
                obstacle->flags |= 0x200000;
            }
            x_only = 0;
            z_only = 0;
            if (NuStrIStr(cursor, "push_x_only") != NULL) {
                x_only = 1;
            }
            if (NuStrIStr(cursor, "push_z_only") != NULL) {
                z_only = 1;
            }
            if (NuStrIStr(cursor, "tie_only") != NULL) {
                obstacle->flags |= 0x40000;
            }
            if (NuStrIStr(cursor, "torpedo_machine") != NULL) {
                obstacle->flags |= OBSTACLE_TORPEDO_MACHINE | 0x80;
            }
            if (NuStrIStr(cursor, "story_mode_only") != NULL) {
                obstacle->flags |= OBSTACLE_NOT_FREE_PLAY;
            }
            if (NuStrIStr(cursor, "beast_only") != NULL) {
                obstacle->flags |= 0x800000;
            }
            if (NuStrIStr(cursor, "non_takeover_only") != NULL) {
                obstacle->flags |= 0x10000000;
            } else if (NuStrIStr(cursor, "takeover_only") != NULL) {
                obstacle->flags |= 0x8000000;
            }
            if (NuStrIStr(cursor, "dynamic_shadow") != NULL) {
                obstacle->flags |= 0x40000000;
            }
            if (NuStrIStr(cursor, "pressure_pad") != NULL) {
                obstacle->flags |= 0x80000000;
            }
            if (NuStrIStr(cursor, "play_once") != NULL) {
                obstacle->finish_type = 0;
            } else if (NuStrIStr(cursor, "play_startstop") != NULL) {
                obstacle->finish_type = 1;
            } else if (NuStrIStr(cursor, "play_openclose") != NULL) {
                obstacle->finish_type = 2;
            }
            if (GetSettingI(cursor, "ter_type=", &number) && number >= 0 && number < 32) {
                obstacle->terrain_type = number;
            }
            if (GetSettingI(cursor, "hack=", &number)) {
                obstacle->level_pickup = number;
            }
            obstacle->name[0] = 0;
            NuStrCpy(key, "name=\"");
            found = NuStrIStr(cursor, key);
            if (found != NULL) {
                length = NuStrLen(key);
                number = ExtractConfigString(found + length, value, 15, 0, 0, 0);
                if (number > 0) {
                    NuStrCpy(obstacle->name, value);
                }
            }
            NuStrCpy(key, "camera_spline=\"");
            found = NuStrIStr(cursor, key);
            if (found != NULL) {
                length = NuStrLen(key);
                number = ExtractConfigString(found + length, value, 31, 0, 0, 0);
                if (number > 0) {
                    obstacle->camera_spline = NuSplineFind(world->current_gscn, value);
                    if (obstacle->camera_spline != NULL && obstacle->camera_spline->len != 2) {
                        obstacle->camera_spline = NULL;
                    }
                }
            }
            if (GetSettingF(cursor, "cam_start_time=", &setting) && setting >= 0.0f) {
                obstacle->camera_start = obstacle->camera_end = setting;
            }
            if (GetSettingF(cursor, "cam_end_time=", &setting) && setting >= obstacle->camera_start) {
                obstacle->camera_end = setting;
            }
            if (GetSettingF(cursor, "cam_blend_in_time=", &setting) && setting >= 0.0f) {
                obstacle->camera_blend_in = setting;
            }
            if (GetSettingF(cursor, "cam_blend_out_time=", &setting) && setting >= 0.0f) {
                obstacle->camera_blend_out = setting;
            }
            if (GetSettingF(string, "anim_speed=", &setting)) {
                GameAnimSet_ScaleFParam1(obstacle->anim_set, setting);
            }
            if (GetSettingF(cursor, "range_out=", &setting)) {
                obstacle->range_squared = setting * setting;
                obstacle->flags |= 0x20000;
            } else if (GetSettingF(cursor, "range=", &setting)) {
                obstacle->range_squared = setting * setting;
            }
            if (GetSettingF(cursor, "door_close_delay=", &setting)) {
                obstacle->door_close_delay = NuFabs(setting);
            }
            NuStrCpy(key, "lock_spline=\"");
            found = NuStrIStr(cursor, key);
            if (found != NULL) {
                length = NuStrLen(key);
                number = ExtractConfigString(found + length, value, 31, 0, 0, 0);
                if (number > 0) {
                    obstacle->lever = NuSplineFind(world->current_gscn, value);
                    if (obstacle->lever != NULL && obstacle->lever->len < 2) {
                        obstacle->lever = NULL;
                    }
                }
            }
            NuStrCpy(key, "magnet_spline=\"");
            found = NuStrIStr(cursor, key);
            if (found != NULL) {
                length = NuStrLen(key);
                number = ExtractConfigString(found + length, value, 31, 0, 0, 0);
                if (number > 0) {
                    obstacle->magnet_spline = NuSplineFind(world->current_gscn, value);
                    if (obstacle->magnet_spline != NULL && obstacle->magnet_spline->len < 2) {
                        obstacle->magnet_spline = NULL;
                    }
                }
            }
            if (NuStrIStr(cursor, "reset_anims") != NULL) {
                obstacle->flags |= 0x10;
            }
            NuStrCpy(key, "trigger_sock=");
            found = NuStrIStr(cursor, key);
            if (found != NULL && ExtractMultipleFloats(found + NuStrLen(key), settings, 2) == 2) {
                number = (int)settings[0];
                if (number >= 0 && number < 32 && world->sock_sys->socks[number].valid && settings[1] >= 0.0f) {
                    obstacle->trigger_sock = number;
                    obstacle->sock_position = settings[1];
                }
            }
            NuStrCpy(key, "buildit=\"");
            found = NuStrIStr(cursor, key);
            if (found != NULL) {
                length = NuStrLen(key);
                number = ExtractConfigString(found + length, value, 15, 0, 0, 0);
                if (number > 0) {
                    obstacle->buildit = BuildIt_Find(world, value);
                }
            }
            NuStrCpy(key, "chain=");
            found = NuStrIStr(cursor, key);
            if (found != NULL) {
                kind = ExtractMultipleInts(found + NuStrLen(key), values, 3);
                if (kind >= 2 && values[0] >= 1 && values[0] <= 64 && values[1] >= 1 && values[1] <= 127) {
                    obstacle->chain = values[0] - 1;
                    obstacle->chain_phase = values[1] - 1;
                    if (kind >= 3 && values[2] >= 1 && values[2] <= 127) {
                        obstacle->next_phase = values[2] - 1;
                    }
                }
            }
            if (NuStrLen(obstacle->name) > 0) {
                string = cursor;
                NuStrCpy(key, "name=\"");
                found = NuStrIStr(string, key);
                while (found != NULL) {
                    length = NuStrLen(key);
                    number = ExtractConfigString(found + length, value, 15, 0, 0, 0);
                    if (number <= 0 || NuStrCmp(value, obstacle->name) == 0) {
                        NuStrCpy(key, "push=\"");
                        found = NuStrIStr(cursor, key);
                        while (found != NULL) {
                            length = NuStrLen(key);
                            next = found + length;
                            number = ExtractConfigString(next, push_name, 15, 0, 0, 0);
                            block = NULL;
                            if (world->push_blocks != NULL) {
                                for (number = 0; number < world->push_block_count; number++) {
                                    if (NuStrCmp(world->push_blocks[number].force->name, push_name) == 0) {
                                        block = &world->push_blocks[number];
                                        break;
                                    }
                                }
                            }
                            if (block != NULL) {
                                if (x_only) {
                                    block->x_axis_only = 1;
                                }
                                if (z_only) {
                                    block->z_axis_only = 1;
                                }
                                if (ExtractMultipleInts(found + NuStrLen(push_name) + length + 2, values, 1) >= 1 && values[0] < 6 &&
                                    values[0] <= 5) {
                                    block->snap_obstacles[values[0]] = obstacle;
                                }
                            }
                            NuStrCpy(key, "push=\"");
                            found = NuStrIStr(next, key);
                        }
                        break;
                    }
                    string += NuStrLen(key);
                    NuStrCpy(key, "name=\"");
                    found = NuStrIStr(string, key);
                }
            }
            NuStrCpy(key, "chain_interface=");
            found = NuStrIStr(cursor, key);
            if (found != NULL && ExtractMultipleInts(found + NuStrLen(key), values, 2) == 2 && values[0] >= 1 && values[0] <= 64 &&
                values[1] >= 1 && values[1] <= 127) {
                obstacle->next_chain = values[0] - 1;
                obstacle->next_chain_phase = values[1] - 1;
            }
            if (GetSettingF(cursor, "chain_reverse_time=", &setting) && setting >= 0.0f) {
                obstacle->chain_reverse_time = setting;
            }
            string = cursor;
            NuStrCpy(key, "chain_trigger=");
            length = NuStrLen(key);
            while (chain_count < 6) {
                found = NuStrIStr(string, key);
                if (found != NULL) {
                    if (ExtractMultipleInts(found + length, values, 2) == 2 && values[0] >= 1 && values[0] <= 64 && values[1] >= 1 &&
                        values[1] <= 127) {
                        obstacle->trigger_chains[chain_count].chain = values[0] - 1;
                        obstacle->trigger_chains[chain_count].phase = values[1] - 1;
                        chain_count++;
                    }
                    string = found + length;
                } else {
                    break;
                }
            }
            if (NuStrIStr(cursor, "platform_contact") != NULL) {
                platform_contact = 1;
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
            first_ratio = 0.0f;
            solid_count = 0;
            if (obstacle->anim_set != NULL) {
                object = obstacle->anim_set->objects;
                for (number = 0; number < obstacle->anim_set->num_objects; number++, object++) {
                    object->instanim = NuSpecialGetInstAnim(&object->special);
                    NuSpecialGetBounds(&object->special, &minimum, &maximum);
                    data = (OBSTACLEOBJECT *)object->data;
                    data->center.x = (minimum.x + maximum.x) * 0.5f;
                    ((OBSTACLEOBJECT *)object->data)->center.y = (minimum.y + maximum.y) * 0.5f;
                    ((OBSTACLEOBJECT *)object->data)->center.z = (minimum.z + maximum.z) * 0.5f;
                    ((OBSTACLEOBJECT *)object->data)->radius = maximum.x - ((OBSTACLEOBJECT *)object->data)->center.x;
                    data = (OBSTACLEOBJECT *)object->data;
                    ratio = data->radius != 0.0f ? (maximum.y - data->center.y) / data->radius : 0.0f;
                    if (first_ratio == 0.0f) {
                        first_ratio = ratio;
                    }
                    data->half_height = ratio * data->radius;
                    NuVecAdd(&((OBSTACLEOBJECT *)object->data)->center, &((OBSTACLEOBJECT *)object->data)->center,
                             NuSpecialGetDrawPos(&object->special));
                    data = (OBSTACLEOBJECT *)object->data;
                    if (!(data->flags & OBSTACLEOBJECT_NO_COLLISION)) {
                        corner.x = ((OBSTACLEOBJECT *)object->data)->center.x - ((OBSTACLEOBJECT *)object->data)->radius;
                        corner.y = ((OBSTACLEOBJECT *)object->data)->center.y - ((OBSTACLEOBJECT *)object->data)->half_height;
                        corner.z = ((OBSTACLEOBJECT *)object->data)->center.z - ((OBSTACLEOBJECT *)object->data)->radius;
                        if (solid_count > 0) {
                            if (corner.x < low.x) {
                                low.x = corner.x;
                            }
                            if (corner.y < low.y) {
                                low.y = corner.y;
                            }
                            if (corner.z < low.z) {
                                low.z = corner.z;
                            }
                        } else {
                            low = corner;
                        }
                        corner.x = data->center.x + data->radius;
                        corner.y = ((OBSTACLEOBJECT *)object->data)->center.y + ((OBSTACLEOBJECT *)object->data)->half_height;
                        corner.z = ((OBSTACLEOBJECT *)object->data)->radius + ((OBSTACLEOBJECT *)object->data)->center.z;
                        if (solid_count > 0) {
                            if (corner.x > high.x) {
                                high.x = corner.x;
                            }
                            if (corner.y > high.y) {
                                high.y = corner.y;
                            }
                            if (corner.z > high.z) {
                                high.z = corner.z;
                            }
                        } else {
                            high = corner;
                        }
                        solid_count++;
                    }
                }
            }
            if (solid_count == 0) {
                if (obstacle->anim_set != NULL && obstacle->anim_set->num_objects > 0) {
                    data = (OBSTACLEOBJECT *)obstacle->anim_set->objects->data;
                    low.x = data->center.x - data->radius;
                    low.y = data->center.y - data->half_height;
                    low.z = data->center.z - data->radius;
                    high.x = data->radius + data->center.x;
                    high.y = data->center.y + data->half_height;
                    high.z = data->center.z + data->radius;
                } else {
                    low = high = v000;
                }
            }
            obstacle->position.x = (high.x + low.x) * 0.5f;
            obstacle->position.y = (high.y + low.y) * 0.5f;
            obstacle->position.z = (high.z + low.z) * 0.5f;
            if (platform_contact) {
                obstacle->trigger_type = 8;
            } else if (obstacle->flags & OBSTACLE_TORPEDO_MACHINE) {
                obstacle->trigger_type = 0;
            } else if (obstacle->flags & 0x20) {
                obstacle->trigger_type = 1;
            } else if (obstacle->trigger_sock != -1) {
                obstacle->trigger_type = 2;
            } else if (obstacle->trigger_set != NULL && obstacle->trigger_set->num_objects > 0) {
                obstacle->trigger_type = 5;
            } else if (chain_count > 0) {
                obstacle->trigger_type = 7;
            } else if (obstacle->terrain_type != -1) {
                obstacle->trigger_type = 4;
            } else if (obstacle->lever != NULL) {
                obstacle->trigger_type = 6;
            } else if (obstacle->range_squared > 0.0f) {
                obstacle->trigger_type = 3;
            } else {
                obstacle->trigger_type = 0;
            }
            obstacle->size = world->giz_buffer.intaddr - (int)obstacle;
            world->obstacle_count++;
            obstacle = (OBSTACLE *)world->giz_buffer.voidptr;
        } else {
            text += NuStrLen(start);
        }
    }
    if (world->obstacle_count > 0) {
        first = world->obstacle_buffer;
        world->giz_buffer.intaddr = ((int)obstacle + 3) & ~3;
        world->obstacles = (OBSTACLE **)world->giz_buffer.voidptr;
        for (number = 0; number < world->obstacle_count; number++) {
            world->obstacles[number] = first;
            first = (OBSTACLE *)((char *)first + first->size);
        }
        world->giz_buffer.voidptr = &world->obstacles[number];
    } else {
        world->obstacle_buffer = NULL;
    }
    CheckOverflow(world);
}

extern "C" void Obstacles_Init(WORLDINFO *world) {
    OBSTACLE *obstacle;
    OBSTACLE *other;
    OBSTACLE *nearest;
    GAMEANIMOBJ *object;
    NUVEC position;
    NUVEC min;
    NUVEC max;
    float distance;
    float nearest_distance;
    int i;
    int j;

    memset(world->chain_phase_count, 0, sizeof(world->chain_phase_count));
    memset(world->chain_phase, 0, sizeof(world->chain_phase));
    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->lever != NULL) {
            position = *(NUVEC *)obstacle->lever->pts;
            min.x = position.x - 0.6f;
            min.y = position.y - 0.6f;
            min.z = position.z - 0.6f;
            max.x = position.x + 0.6f;
            max.y = position.y + 0.6f;
            max.z = position.z + 0.6f;
            nearest_distance = 1.0f;
            nearest = NULL;
            for (j = 0; j < world->obstacle_count; j++) {
                other = world->obstacles[j];
                if (j != i && other->anim_set != NULL && other->anim_set->num_objects == 2 && other->trigger_set == NULL &&
                    other->trigger_type == 3 && other->finish_type == 2 && other->position.x >= min.x && other->position.x <= max.x &&
                    other->position.y >= min.y && other->position.y <= max.y && other->position.z >= min.z && other->position.z <= max.z) {
                    distance = NuVecDistSqr(&other->position, &position, NULL);
                    if (distance < nearest_distance) {
                        nearest_distance = distance;
                        nearest = other;
                    }
                }
            }
            if (nearest != NULL) {
                if (obstacle->flags & 4) {
                    nearest->flags |= 0x200;
                    if (nearest->trigger_sock == -1) {
                        nearest->needed_for = obstacle;
                    }
                } else if (obstacle->flags & OBSTACLE_NEEDS_PULLER) {
                    nearest->flags |= 0x400;
                    if (nearest->trigger_sock == -1) {
                        nearest->needed_for = obstacle;
                    }
                } else if (obstacle->flags & 0x1000) {
                    nearest->flags |= 0x1000000;
                    if (nearest->trigger_sock == -1) {
                        nearest->needed_for = obstacle;
                    }
                } else if (obstacle->flags & 0x10000) {
                    nearest->flags |= 0x2000000;
                    if (nearest->trigger_sock == -1) {
                        nearest->needed_for = obstacle;
                    }
                }
            }
        }
        if (obstacle->chain_phase + 1 > world->chain_phase_count[obstacle->chain]) {
            world->chain_phase_count[obstacle->chain] = obstacle->chain_phase + 1;
        }
        obstacle->unknown_8b_6 = 0;
        obstacle->has_free_play_objects = 0;
        if (obstacle->anim_set != NULL) {
            GameAnimSet_Reset(obstacle->anim_set);
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                if (object->instanim != NULL) {
                    ((OBSTACLEOBJECT *)object->data)->position = *(NUVEC *)&object->instanim->mtx._30;
                } else {
                    ((OBSTACLEOBJECT *)object->data)->position = *NuSpecialGetPos(&object->special);
                }
                if (object->instanim != NULL && object->anim != NULL) {
                    if (((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_NOT_FREE_PLAY) {
                        obstacle->has_free_play_objects = 1;
                    } else {
                        obstacle->unknown_8b_6 = 1;
                    }
                }
            }
        }
        if (obstacle->finish_type == 1) {
            GameAnimSet_SetRepeating(obstacle->anim_set, 1);
        }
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
        found->chain_reverse_timer = found->chain_reverse_time;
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

static int Obstacle_ChainBackwards(WORLDINFO *world, OBSTACLE *obstacle) {
    int phase = obstacle->chain_phase - 1;
    OBSTACLE *previous = ObstacleChains_FindPhase(world, obstacle->chain, phase, NULL);

    if (previous != NULL) {
        Obstacle_SetVisibility(obstacle, 0);
        Obstacle_Reset(world, obstacle, NULL, 0);
        if (obstacle->buildit != NULL) {
            BuildIt_SetToStart(obstacle->buildit, 0, 0);
        }
        Obstacle_SetVisibility(previous, 1);
        Obstacle_ResetForce(world, previous);
        if (previous->buildit != NULL) {
            BuildIt_SetToStart(previous->buildit, 0, 0);
        }
        previous->chain_reverse_timer = previous->chain_reverse_time;
        GameAnimSet_JumpToAnimPos(previous->anim_set, 1.0f);
        GameAnimSet_EvalAnim(previous->anim_set);
        GameAnimSet_SetTFactor(previous->anim_set, -1.0f);
        GameAnimSet_Play(previous->anim_set);
        world->chain_phase[obstacle->chain] = phase;
        return 1;
    }
    return 0;
}

static GIZSPINNER *Spinner_FindFromObstacle(WORLDINFO *world, OBSTACLE *obstacle) {
    int i;

    for (i = 0; i < world->spinner_count; i++) {
        if (world->spinners[i].obstacle == obstacle) {
            return &world->spinners[i];
        }
    }
    return NULL;
}

static int PushBlock_HasObstacle(OBSTACLE **obstacles, OBSTACLE *obstacle) {
    int i;

    if (obstacles != NULL) {
        for (i = 0; i < 6; i++, obstacles++) {
            if (*obstacles != NULL && *obstacles == obstacle) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" void ObstacleChains_Update(WORLDINFO *world) {
    OBSTACLE *obstacle;
    OBSTACLE *found;
    PUSH_BLOCK *block;
    NUMTX *matrix;
    GAMEANIMOBJ *object;
    GIZSPINNER *spinner;
    float amount;
    int ready;
    int next;
    int i;
    int j;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->chain == -1 || obstacle->invisible || obstacle->disabled) {
            continue;
        }
        ready = 0;
        if (obstacle->flags & 0x4000) {
            obstacle->flags &= ~0x4000;
            ready = 1;
        } else {
            if (FreePlay && obstacle->anim_set != NULL && obstacle->has_free_play_objects) {
                object = obstacle->anim_set->objects;
                for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                    if (((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_NOT_FREE_PLAY) {
                        object->instanim->playing = 0;
                        object->instanim->ltime = object->end_frame;
                    }
                }
            }
            if (obstacle->anim_set != NULL && GameAnimSet_IsAnimationFinished(obstacle->anim_set, obstacle->flags & 0x200000)) {
                if (obstacle->has_spinner) {
                    spinner = Spinner_FindFromObstacle(WORLD, obstacle);
                    if (spinner != NULL && spinner->flags & SPINNER_RESETS) {
                        Spinner_SetToStart(spinner);
                        spinner->flags &= ~SPINNER_RESETS;
                        ready = 1;
                    }
                } else if (obstacle->buildit == NULL || BuildIt_AtEnd(obstacle->buildit)) {
                    ready = 1;
                }
            } else if ((obstacle->anim_set == NULL || obstacle->anim_set->num_animated == 0) && obstacle->buildit != NULL &&
                       BuildIt_AtEnd(obstacle->buildit)) {
                ready = 1;
            }
        }
        if (ready) {
            if (obstacle->flags & 0x8000) {
                for (j = 0; j < world->push_block_count; j++) {
                    block = &world->push_blocks[j];
                    if (PushBlock_HasObstacle(block->snap_obstacles, obstacle)) {
                        SetAnimFrame(&block->force->special, 1.0f);
                        matrix = NuSpecialGetInstanceMtx(&block->force->special);
                        matrix->_30 = block->snap_positions->x;
                        matrix->_31 = block->snap_positions->y;
                        matrix->_32 = block->snap_positions->z;
                        matrix = NuSpecialGetDrawMtx(&block->force->special);
                        matrix->_30 = block->snap_positions->x;
                        matrix->_31 = block->snap_positions->y;
                        matrix->_32 = block->snap_positions->z;
                        NuSpecialUpdate(&block->force->special);
                        block->snapped = 0;
                        ResetSinglePushBlock(world, block, -1);
                        ResetSinglePushBlockHeight(world, block, j);
                    }
                }
            }
            next = obstacle->next_phase;
            if (next == -1) {
                next = obstacle->chain_phase + 1;
                if (obstacle->level_pickup != 0) {
                    switch (world->level_idx) {
                        case 0x71:
                            HitForceJudder();
                            GameCam_NewShake(GameCam, 0.75f, 0.75f, 1.0f);
                            NewRumbleAllPlayers(0.75f, 0.0f, 2);
                            break;
                        case 0x58:
                            NewRumbleAllPlayers(1.0f, 0.2f, 0);
                            amount = qrand() < 0x8000 ? -1.0f : 1.0f;
                            GameCam_Judder(GameCam, amount, 2, NULL);
                            break;
                        case 0x4f:
                            if (obstacle->level_pickup == 1 && next == 2 && qrand() < 0x5555) {
                                next = 4;
                            }
                            break;
                    }
                }
            }
            found = ObstacleChains_FindPhase(world, obstacle->chain, next, NULL);
            if (found != NULL) {
                Obstacle_SetVisibility(obstacle, 0);
                Obstacle_Reset(world, obstacle, NULL, 1);
                if (obstacle->buildit != NULL) {
                    BuildIt_TurnOff(obstacle->buildit);
                }
                Obstacle_SetVisibility(found, 1);
                Obstacle_ResetForce(world, found);
                if (found->buildit != NULL) {
                    BuildIt_SetToStart(found->buildit, 0, 0);
                }
                found->chain_reverse_timer = found->chain_reverse_time;
                world->chain_phase[obstacle->chain] = next;
                if (next == 0 && world->level_idx == 0x93 && obstacle->chain == 9) {
                    Obstacle_Reset(world, LevGizObst[1], NULL, 0);
                }
            } else if (GameAnimSet_GetVisibility(obstacle->anim_set) && obstacle->chain_reverse_timer > 0.0f) {
                obstacle->chain_reverse_timer -= FRAMETIME;
                if (obstacle->chain_reverse_timer <= 0.0f) {
                    Obstacle_ChainBackwards(world, obstacle);
                }
            } else if (UpdateLevChainChar(obstacle->chain)) {
                Obstacle_SetVisibility(obstacle, 0);
            }
        } else {
            if (obstacle->anim_set != NULL && GameAnimSet_IsAnimationReset(obstacle->anim_set)) {
                if (obstacle->buildit != NULL && !BuildIt_AtEnd(obstacle->buildit)) {
                    continue;
                }
            } else if ((obstacle->anim_set != NULL && obstacle->anim_set->num_animated != 0) || obstacle->buildit == NULL ||
                       !BuildIt_AtStart(obstacle->buildit)) {
                continue;
            }
            if (obstacle->chain_reverse_timer > 0.0f) {
                obstacle->chain_reverse_timer -= FRAMETIME;
                if (obstacle->chain_reverse_timer <= 0.0f) {
                    Obstacle_ChainBackwards(world, obstacle);
                }
            }
        }
    }
}

/* With a next chain, the chain must be in the phase that the obstacle leads to. */
#define OBSTACLE_IN_PHASE(world, obstacle)                                                                                                 \
    ((obstacle)->next_chain == -1 || (world)->chain_phase[(obstacle)->next_chain] == (obstacle)->next_chain_phase)

extern "C" void Obstacles_Update(WORLDINFO *world) {
    OBSTACLE *obstacle;
    GAMEOBJECT *character;
    GAMEOBJECT *found;
    GAMEANIMOBJ *object;
    PUSH_BLOCK *block;
    NUMTX *source;
    NUMTX *matrix;
    NUVEC *target;
    NUVEC *point;
    float nearest;
    float distance;
    float position;
    float dx;
    float dz;
    float scale;
    int blocked;
    int in_range;
    int playing;
    int standing;
    int done;
    int platform;
    u16 angle;
    int i;
    int j;
    int k;

    g_unk037060b4 = 0;
    g_unk037060b0 = 0;
    g_unk037060bc = 0;
    g_unk0066ac14 = 0;
    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        obstacle->opened_by = NULL;
        if (obstacle->invisible || obstacle->disabled) {
            continue;
        }
        if (obstacle->anim_state && OBSTACLE_IN_PHASE(world, obstacle) && (!obstacle->buildit || obstacle->buildit->complete == 2)) {
            if (!Done_AnyDroidPanel && (obstacle->flags & 0x600)) {
                if (!g_unk037060b4 && (!obstacle->needed_for || obstacle->needed_for->locked) &&
                    ActivePlayerInRange(&obstacle->position, 1.0f, NULL)) {
                    g_unk037060b4 = 1;
                }
            } else if (!Done_AnyStormTrooperPanel && (obstacle->flags & 0x1000000)) {
                if (!g_unk037060b0 && (!obstacle->needed_for || obstacle->needed_for->locked) &&
                    ActivePlayerInRange(&obstacle->position, 1.0f, NULL)) {
                    g_unk037060b0 = 1;
                }
            } else if (!Done_AnyBountyHunterPanel && (obstacle->flags & 0x2000000)) {
                if (!g_unk037060bc && (!obstacle->needed_for || obstacle->needed_for->locked) &&
                    ActivePlayerInRange(&obstacle->position, 1.0f, NULL)) {
                    g_unk037060bc = 1;
                }
            }
        }
        if (FreePlay && obstacle->anim_set && obstacle->has_free_play_objects && obstacle->unknown_8b_6) {
            /* The objects that free play hides follow the first of the others. */
            playing = 0;
            position = 0.0f;
            object = obstacle->anim_set->objects;
            done = 0;
            j = 0;
            while (!done && j < obstacle->anim_set->num_objects) {
                if (!(((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_NOT_FREE_PLAY)) {
                    playing = object->instanim->playing;
                    position = GameAnimSet_GetAnimPos(obstacle->anim_set, j);
                    done = 1;
                } else {
                    j++;
                    object++;
                }
            }
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                if (((OBSTACLEOBJECT *)object->data)->flags & OBSTACLEOBJECT_NOT_FREE_PLAY) {
                    object->instanim->playing = playing;
                    GameAnimSet_SetAnimPos(obstacle->anim_set, j, position);
                }
            }
        }
        obstacle->anim_state = GameAnimSet_GetState(obstacle->anim_set);
        if ((obstacle->flags & 0x11) == 0x10 && obstacle->anim_state == 2) {
            Obstacle_Reset(world, obstacle, NULL, 0);
        }
        if (obstacle->flags & OBSTACLE_TORPEDO_MACHINE) {
            if (obstacle->activation_time < 0.5f) {
                obstacle->activation_time += FRAMETIME;
                if (obstacle->activation_time > 0.5f) {
                    obstacle->activation_time = 0.5f;
                }
            }
        } else if (obstacle->flags & 0x11000) {
            if (obstacle->activation_time >= 0.0f) {
                obstacle->activation_time -= FRAMETIME;
            }
        }
        if ((obstacle->flags & OBSTACLE_HELMET) && !obstacle->helmet) {
            obstacle->activation_time = g_unk0064d5b4;
            if (obstacle->machine == 5) {
                obstacle->helmet = 5;
            } else if (obstacle->machine == 6) {
                obstacle->helmet = 6;
            } else {
                j = qrand() / 0x4000 + 1;
                obstacle->previous_helmet = obstacle->helmet = (obstacle->previous_helmet + j) % 5;
            }
        }
        if ((obstacle->flags & OBSTACLE_LEVER) && obstacle->lever) {
            if (OBSTACLE_IN_PHASE(world, obstacle) && obstacle->anim_state == 0) {
                if (obstacle->shake_timer > 0.0f) {
                    obstacle->shake_timer -= FRAMETIME;
                    if (obstacle->shake_timer < 0.0f) {
                        obstacle->shake_timer = 0.0f;
                    }
                    if (obstacle->anim_set) {
                        object = obstacle->anim_set->objects;
                        for (k = 0; k < obstacle->anim_set->num_objects; k++, object++) {
                            if ((((OBSTACLEOBJECT *)object->data)->flags & 0x10) && object->anim) {
                                source = NuSpecialGetInstanceMtx(&object->special);
                                matrix = NuSpecialGetDrawMtx(&object->special);
                                *matrix = *source;
                                NuMtxPreRotateX(
                                    matrix, (int)(g_unk0064d5b8 * NU_SIN_LUT((int)((obstacle->shake_timer * 32768.0f) / g_unk0064d5bc))));
                                NuSpecialUpdate(&object->special);
                            }
                        }
                    }
                } else if (qrand() < 0x800) {
                    obstacle->shake_timer = g_unk0064d5bc;
                }
            } else {
                obstacle->shake_timer = 0.0f;
            }
            if (obstacle->anim_set && qrand() < 0x800 && !OBSTACLE_IN_PHASE(world, obstacle)) {
                object = obstacle->anim_set->objects;
                for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                    if ((((OBSTACLEOBJECT *)object->data)->flags & 0x110) == 0x10) {
                        AddGameDebris(world->game_debris_sys, 0x54, NuSpecialGetDrawPos(&object->special));
                        AddGameDebris(world->game_debris_sys, 0x55, NuSpecialGetDrawPos(&object->special));
                    }
                }
            }
        }
        blocked = 0;
        switch (world->level_idx) {
            case 0x6b:
                if (obstacle == LevGizObst[0] && LevGizObst[1] && LevGizObst[1]->anim_state == 2) {
                    blocked = 1;
                }
                break;
            case 0xb0:
                if (obstacle == LevGizObst[1]) {
                    if (!Game.area_save[EDataList[1].areas[0]].unlocked) {
                        blocked = 1;
                    }
                } else if (obstacle == LevGizObst[2]) {
                    if (!Game.area_save[EDataList[2].areas[0]].unlocked) {
                        blocked = 1;
                    }
                } else if (obstacle == LevGizObst[3]) {
                    if (!GotAllBountyHunters()) {
                        blocked = 1;
                    }
                }
                break;
        }
        switch (obstacle->trigger_type) {
            case 3:
                if (!blocked && !(obstacle->range_squared <= 0.0f) && !obstacle->locked &&
                    (obstacle->anim_state == 0 || obstacle->anim_state == 2) && (obstacle->anim_state != 2 || obstacle->finish_type)) {
                    target = NULL;
                    nearest = 1000000.0f;
                    if (g_unk03735f0c != 0xff && !(obstacle->flags & 0x9e01c2)) {
                        distance = NuVecDistSqr(&g_unk03735dfc, &obstacle->position, NULL);
                        if (distance < nearest) {
                            nearest = distance;
                            target = &g_unk03735dfc;
                        }
                    }
                    found = NULL;
                    if (obstacle->flags & 0x100000) {
                        if (world->grabber) {
                            distance = NuVecDistSqr(&world->grabber->grab_position, &obstacle->position, NULL);
                            if (distance < nearest) {
                                nearest = distance;
                                target = &world->grabber->grab_position;
                            }
                        }
                    } else {
                        character = Obj;
                        for (j = 0; j < HIGHGAMEOBJECT; j++, character++) {
                            if (!character->flags_1fc_bit_0 || !character->character || character->dead ||
                                character->player.character_context == 0x2c || !(character->flags_1044 & 1) ||
                                (character->player.flags_e20 & 0x40)) {
                                continue;
                            }
                            if ((obstacle->flags & 0x40) && character->player_index == -1) {
                                continue;
                            }
                            if ((obstacle->flags & 0x100) && character->player_index != 0 && character->player_index != 1) {
                                continue;
                            }
                            if (obstacle->flags & 0x80) {
                                if (!character->player_controlled) {
                                    continue;
                                }
                                if (obstacle->level_pickup && WORLD->level_idx == 0x23 && character->id != 11 && character->id != 67) {
                                    continue;
                                }
                            }
                            if ((obstacle->flags & 0x40000) && character->character_data->game_character->variant != 9) {
                                continue;
                            }
                            if ((obstacle->flags & 0x800000) && character->character_data->move_fn != Move_BEAST) {
                                continue;
                            }
                            if ((obstacle->flags & 0x10000000) && character->player.takeover_source) {
                                continue;
                            }
                            if ((obstacle->flags & 0x8000000) && !character->player.takeover_source) {
                                continue;
                            }
                            if ((obstacle->flags & 0x80000) && !(character->character_data->model_flags & 0x2000)) {
                                continue;
                            }
                            if ((obstacle->flags & 2) && !character->ground_flags && character->player.jump_variant_state != 1) {
                                /* It must stand on one of the objects. */
                                standing = 0;
                                if (obstacle->anim_set) {
                                    object = obstacle->anim_set->objects;
                                    for (k = 0; k < obstacle->anim_set->num_objects; k++, object++) {
                                        if (((OBSTACLEOBJECT *)object->data)->platform != -1 &&
                                            character->supporting_platform_id == ((OBSTACLEOBJECT *)object->data)->platform) {
                                            standing = 1;
                                            break;
                                        }
                                    }
                                }
                                if (!standing) {
                                    continue;
                                }
                            }
                            distance = NuVecDistSqr(&obstacle->position, &character->lower_position, NULL);
                            if (distance < nearest) {
                                nearest = distance;
                                target = &character->lower_position;
                                found = character;
                            }
                        }
                        if (!(obstacle->flags & 0x20000)) {
                            for (j = 0; j < world->push_block_count; j++) {
                                block = &world->push_blocks[j];
                                if (!block->force || !(block->force->config->flags & 0x2000)) {
                                    distance = NuVecDistSqr(&obstacle->position, block->position, NULL);
                                    if (distance < nearest) {
                                        nearest = distance;
                                        target = block->force->origin;
                                        found = NULL;
                                    }
                                }
                            }
                        }
                    }
                    in_range = 0;
                    if (target) {
                        if (obstacle->flags & 0x20000) {
                            if (nearest > obstacle->range_squared) {
                                in_range = 1;
                            }
                        } else if (nearest <= obstacle->range_squared) {
                            in_range = 1;
                        }
                    }
                    if (found && target && in_range) {
                        obstacle->opened_by = found;
                        if (player == found || player2 == found) {
                            g_unk0066ac14 = 1;
                        }
                    }
                    if (obstacle->anim_state == 0) {
                        if (in_range) {
                            Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                            if (obstacle->flags & 0x3000600) {
                                PlaySfx("DPanelAct", &obstacle->position);
                            } else if (obstacle->flags & 0x80000000) {
                                PlaySfx("SwPPad", &obstacle->position);
                            }
                            obstacle->door_close_timer = obstacle->door_close_delay;
                            if (obstacle->level_pickup == 1 && (WORLD->level_idx == 0x28 || WORLD->level_idx == 0x2a) && found &&
                                !found->player.takeover_source) {
                                obstacle->door_close_timer = 0.5f;
                            }
                        }
                    } else if (!in_range) {
                        if (obstacle->door_close_timer > 0.0f) {
                            if (obstacle->anim_state == 2) {
                                obstacle->door_close_timer -= FRAMETIME;
                            }
                        } else {
                            Obstacle_PlayBackwards(NULL, obstacle);
                            if (obstacle->flags & 0x3000600) {
                                PlaySfx("DPanelDis", &obstacle->position);
                            }
                        }
                    }
                }
                break;
            case 1:
                if (!blocked && obstacle->anim_state == 0) {
                    Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                }
                break;
            case 2:
                if (!blocked && obstacle->anim_state == 0) {
                    for (j = 0; j < 8; j++) {
                        character = Player[j];
                        if (character && character->player_controlled && character->sock_index == obstacle->trigger_sock &&
                            character->sock_position.distance >= obstacle->sock_position) {
                            Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                        }
                    }
                }
                break;
            case 4:
                if (!blocked && obstacle->anim_state == 0) {
                    for (j = 0; j < 8; j++) {
                        character = Player[j];
                        if (character && !character->dead && character->player.character_context != 0x2c &&
                            ((character->contact_count && (signed char)character->contact_material[0] == obstacle->terrain_type) ||
                             (character->floor_height != 2000000.0f &&
                              (signed char)character->player.raw_surface == obstacle->terrain_type &&
                              (character->ground_flags || GameObjectNearFloor(character, NULL))))) {
                            if (obstacle->range_squared > 0.0f) {
                                dx = obstacle->position.x - character->collision_position.x;
                                dz = obstacle->position.z - character->collision_position.z;
                                distance = dx * dx + dz * dz;
                                if (obstacle->flags & 0x20000) {
                                    if (!(distance >= obstacle->range_squared)) {
                                        break;
                                    }
                                } else if (!(distance < obstacle->range_squared)) {
                                    break;
                                }
                            }
                            Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                            break;
                        }
                    }
                }
                break;
            case 8:
                if (obstacle->anim_set && obstacle->anim_state == 0) {
                    done = 0;
                    for (j = 0; !done && j < 2; j++) {
                        character = Player[j];
                        if (character && !character->dead && character->player.character_context != 0x2c && character->player_controlled &&
                            character->supporting_platform_id != -1) {
                            object = obstacle->anim_set->objects;
                            k = 0;
                            while (!done && k < obstacle->anim_set->num_objects) {
                                platform = ((OBSTACLEOBJECT *)object->data)->platform;
                                if (platform != -1 && character->supporting_platform_id == platform) {
                                    done = 1;
                                } else {
                                    k++;
                                    object++;
                                }
                            }
                        }
                    }
                    if (done) {
                        Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                    }
                }
                break;
            case 5:
                if (blocked) {
                    break;
                }
                if (obstacle->finish_type == 1) {
                    if (!GameAnimSet_Playing(obstacle->anim_set)) {
                        if (Obstacle_TriggersFinished(obstacle)) {
                            Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                        }
                    } else if (GameAnimSet_IsAnimationReset(obstacle->trigger_set)) {
                        Obstacle_Stop(NULL, obstacle);
                    }
                } else if (obstacle->anim_state == 0 && Obstacle_TriggersFinished(obstacle)) {
                    if (world->level_idx == 0x15 && obstacle == LevGizObst[0] && !CarWashHack) {
                        break;
                    }
                    if (obstacle->level_pickup == 1 && obstacle->anim_set) {
                        if (world->level_idx == 0x93) {
                            if (!GameAnimSet_GetVisibility(obstacle->anim_set)) {
                                break;
                            }
                        } else if (world->level_idx == 0x8c) {
                            if (GameAnimSet_GetVisibility(obstacle->anim_set) != 2) {
                                break;
                            }
                        }
                    }
                    Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                }
                break;
            case 6:
                if (blocked) {
                    break;
                }
                if (obstacle->being_used) {
                    Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                    obstacle->door_close_timer = obstacle->door_close_delay;
                    obstacle->being_used = 0;
                } else if (obstacle->anim_state == 0) {
                    obstacle->door_close_timer = obstacle->door_close_delay;
                } else if (obstacle->anim_state == 2) {
                    if (obstacle->door_close_timer > 0.0f) {
                        obstacle->door_close_timer -= FRAMETIME;
                        if (obstacle->door_close_timer <= 0.0f) {
                            if (obstacle->flags & 0x10) {
                                Obstacle_Reset(world, obstacle, NULL, 0);
                            } else {
                                Obstacle_PlayBackwards(NULL, obstacle);
                            }
                        }
                    } else if (obstacle->flags & 0x10) {
                        Obstacle_Reset(world, obstacle, NULL, 0);
                    }
                }
                break;
            case 7:
                if (blocked) {
                    break;
                }
                done = 0;
                j = 0;
                while (!done && j < 6) {
                    if (obstacle->trigger_chains[j].chain != -1 &&
                        world->chain_phase[obstacle->trigger_chains[j].chain] != obstacle->trigger_chains[j].phase) {
                        done = 1;
                    } else {
                        j++;
                    }
                }
                if (!done && obstacle->anim_state == 0) {
                    if (obstacle->level_pickup == 10 && GameTimer.time_elapsed == 0.0f) {
                        Obstacle_PlayForwards(NULL, obstacle, 0, 0);
                    } else {
                        Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                    }
                }
                break;
        }
        if (obstacle->magnet_spline && obstacle->anim_state && obstacle->anim_state != 2) {
            PlaySfx("NegC_MagnetCoil", &obstacle->position);
            character = Obj;
            for (j = 0; j < HIGHGAMEOBJECT; j++, character++) {
                if (!character->flags_1fc_bit_0 || !character->character || character->dead || character->id == 60 ||
                    !(character->character_data->model_flags & 0x10)) {
                    continue;
                }
                point = &((NUVEC *)obstacle->magnet_spline->pts)[1];
                if (obstacle->magnet_spline->len >= 3 &&
                    (character->collision_min.y > ((NUVEC *)obstacle->magnet_spline->pts)[2].y || character->collision_max.y < point->y)) {
                    continue;
                }
                dx = point->x - character->collision_position.x;
                dz = point->z - character->collision_position.z;
                distance = dx * dx + dz * dz;
                if (distance < obstacle->range_squared) {
                    angle = NuAtan2D(dx, dz);
                    character->movement_direction_x = NU_SIN_LUT(angle);
                    character->movement_direction_z = NU_COS_LUT(angle);
                    character->context_target_position = point;
                    if (!Obstacle_BitSet(obstacle, character->object_id) && character->contact_count && distance < 0.35f * 0.35f &&
                        ObstacleFabs(character->contact_normal.y) < NU_COS_LUT(80 * 65536 / 360)) {
                        scale = 1.0f / NuFsqrt(distance);
                        dx *= scale;
                        dz *= scale;
                        if (dx * character->contact_normal.x + dz * character->contact_normal.z < -NU_COS_LUT(10 * 65536 / 360)) {
                            PlaySfx("NegC_MagnetCoilH", &character->collision_position);
                            Obstacle_SetBit(obstacle, character->object_id);
                        }
                    }
                }
            }
        }
        if (obstacle->anim_set && obstacle->anim_set->playing) {
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                if (((OBSTACLEOBJECT *)object->data)->platform != -1 && (((OBSTACLEOBJECT *)object->data)->flags & 8)) {
                    AddShoveObject(&object->special, ((OBSTACLEOBJECT *)object->data)->platform);
                } else if (((OBSTACLEOBJECT *)object->data)->flags & 0x200) {
                    if (GameAnimSet_GetAnimPos(obstacle->anim_set, j) >= 1.0f) {
                        NuSpecialSetVisibility(&object->special, 0);
                    } else {
                        NuSpecialSetVisibility(&object->special, 1);
                    }
                }
            }
        }
    }
}

extern "C" void Obstacles_Draw(WORLDINFO *world) {
    NUVEC position;
    NUVEC scale;
    NUVEC delta;
    NUMTX matrix;
    NUVEC direction;
    NUMTX helmet_matrix;
    NUMTX *source;
    OBSTACLE *obstacle;
    GAMEANIMOBJ *object;
    BOMBGENERATOR *generator;
    float pulse;
    float bob;
    float distance;
    float distance2;
    float alpha;
    float turn;
    float t;
    u16 angle;
    u16 tilt;
    int i;
    int j;
    int i_obj;
    pulse = NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) / 0.5f)) * 0.15f + 0.85f;
    turn = NuFmod(GameTimer.time_elapsed, 3.0f);
    if (turn < 1.5f) {
        bob = (1.0f - NU_COS_LUT_F(65536.0f * (turn / 1.5f))) * 0.5f;
    } else {
        bob = 0.0f;
    }
    bob *= 1.2f;
    for (i = 0; i < world->obstacle_count; ++i) {
        obstacle = world->obstacles[i];
        if (obstacle->invisible || obstacle->disabled) {
            continue;
        }
        if (!GAMEDEMO && (obstacle->flags & 0x600) && bob > 0.0f && obstacle->level_pickup == 0x63 && Done_FirstTag &&
            OBSTACLE_IN_PHASE(world, obstacle) && (!obstacle->buildit || obstacle->buildit->complete == 2)) {
            if (!((obstacle->flags & 0x400) ? AvailableToPlayer(0x40, -1, 0, 0) : AvailableToPlayer(0x20, -1, 0, 0))) {
                continue;
            }
            if (obstacle->needed_for && obstacle->needed_for->locked) {
                matrix = g_unk03735d98;
                position = obstacle->position;
                NuVecSub(&delta, &g_unk03735dfc, &position);
                NuVecNorm(&direction, &delta);
                NuVecScale(&delta, &direction, 0.2f);
                NuVecAdd(&position, &position, &delta);
                distance = NuVecDistSqr(&g_unk03735dfc, &obstacle->position, &delta);
                if (distance > 16.0f) {
                    if (distance >= 36.0f) {
                        alpha = 1.0f;
                    } else {
                        alpha = (NuFsqrt(distance) - 4.0f) * 0.5f;
                    }
                    alpha = (1.0f - GameAnimSet_GetAnimPos(obstacle->anim_set, 0)) * (alpha * 0.75f);
                    *(NUVEC *)&matrix._30 = position;
                    delta.x = delta.y = bob;
                    delta.z = 1.0f;
                    NuMtxPreScale(&matrix, &delta);
                    i_obj = (obstacle->flags & 0x400) ? 0x65 : 0x69;
                    if (world->level_objects[i_obj].active) {
                        NuSpecialDrawAtAlpha(&world->level_objects[i_obj].special, &matrix, alpha);
                    }
                    if (world->level_objects[0x1c7].active) {
                        matrix._30 -= direction.x * 0.0125f;
                        matrix._31 -= direction.y * 0.0125f;
                        matrix._32 -= direction.z * 0.0125f;
                        NuSpecialDrawAtAlpha(&world->level_objects[0x1c7].special, &matrix, alpha);
                    }
                }
            }
        } else if (obstacle->flags & OBSTACLE_TORPEDO_MACHINE) {
            if (obstacle->activation_time > 0.0f) {
                distance = obstacle->activation_time * 2.0f;
                if (distance >= 0.3f) {
                    GetTorpedoMachinePos((TORPEDOMACHINE *)obstacle, &position);
                    distance = NU_SIN_LUT_F(16384.0f * ((distance - 0.3f) / 0.7f)) * (g_unk0064e53c * 4.0f);
                    distance *= NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed_mod_seconds, 0.2f) / 0.2f)) * 0.1f + 1.0f;
                    if (WORLD->level_objects[0x35].active) {
                        Draw3DObject(0x35, &position, 0, 0, 0, distance, distance, distance, 2);
                    }
                    if (WORLD->level_objects[0x37].active) {
                        Draw3DObject(0x37, &position, 0, 0, 0, distance, distance, distance, 2);
                    }
                }
            }
        } else if (obstacle->flags & OBSTACLE_HELMET) {
            if (obstacle->helmet && obstacle->anim_set && OBSTACLE_IN_PHASE(world, obstacle)) {
                distance = GameAnimSet_GetCurrentFrame(obstacle->anim_set, 0);
                if (distance < g_unk0064d5c8) {
                    source = NuSpecialGetMtx(&obstacle->anim_set->objects->special);
                    if (source) {
                        helmet_matrix = *source;
                        if (obstacle->activation_time > 0.0f) {
                            obstacle->activation_time -= FRAMETIME;
                            if (obstacle->activation_time < 0.0f) {
                                obstacle->activation_time = 0.0f;
                            }
                            turn = NuFdiv(obstacle->activation_time, g_unk0064d5b4);
                            if (turn > 1.0f) {
                                turn = 1.0f;
                            } else if (turn < 0.0f) {
                                turn = 0.0f;
                            }
                            t = 1.0f - turn;
                            helmet_matrix._31 += g_unk0064d5c0 * t + g_unk0064d5c4 * turn;
                            helmet_matrix._31 += g_unk0064d5cc * NU_SIN_LUT_F(g_unk0064d5d0 * GameTimer.time_elapsed * 32768.0f);
                            scale.x = scale.y = scale.z = (g_unk0066ac18 * turn) + t;
                            NuMtxPreScale(&helmet_matrix, &scale);
                        } else if (distance < g_unk0064d5c8) {
                            helmet_matrix._31 += g_unk0064d5c0;
                            t = NuFdiv(distance, g_unk0064d5d4);
                            if (t > 1.0f) {
                                t = 1.0f;
                            }
                            helmet_matrix._31 +=
                                (g_unk0064d5cc * (1.0f - t)) * NU_SIN_LUT_F(g_unk0064d5d0 * GameTimer.time_elapsed * 32768.0f);
                        }
                        source = NuSpecialGetDrawMtx(&obstacle->anim_set->objects->special);
                        if (source) {
                            helmet_matrix._30 = source->_30;
                            helmet_matrix._32 = source->_32;
                        }
                    }
                    Draw3DObjectMtx(obstacle->helmet + 0x214, &helmet_matrix);
                }
            }
        } else if ((obstacle->flags & 0x4000000) && g_unk00643a4a && obstacle->anim_set && obstacle->anim_set->num_objects > 0 &&
                   WORLD->level_objects[0x5a].active) {
            if (obstacle->chain == -1 || world->chain_phase[obstacle->chain] != obstacle->chain_phase ||
                !(generator = FindBombGenerator(world->bomb_generators, NULL, obstacle->chain)) || !generator->bomb) {
                NuSpecialDrawAt(&WORLD->level_objects[0x5a].special, NuSpecialGetDrawMtx(&obstacle->anim_set->objects->special));
            }
        } else if ((obstacle->flags & OBSTACLE_START_LOCKED) && (obstacle->flags & 0x11000) &&
                   (obstacle->locked || obstacle->activation_time > 0.0f) && obstacle->lever && obstacle->shadow_y != 2000000.0f &&
                   OBSTACLE_IN_PHASE(world, obstacle)) {
            i_obj = (obstacle->flags & 0x1000) ? 0x14 : 0x15;
            if (WORLD->level_objects[i_obj].active) {
                position = *(NUVEC *)obstacle->lever->pts;
                position.y = obstacle->shadow_y;
                if (obstacle->flags & 0x40000000) {
                    t = GameShadow(NULL, (NUVEC *)obstacle->lever->pts, 5.0f, -1);
                    if (t != 2000000.0f) {
                        position.y = t + 0.005f;
                    }
                }
                distance = NuVecDist(&g_unk03735dfc, &position, NULL);
                if (distance < 10.0f) {
                    if (distance < 2.0f) {
                        distance = 1.0f;
                    } else {
                        distance = 1.0f - (distance - 2.0f) * 0.125f;
                    }
                    distance =
                        (NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) / 0.5f)) * 0.2f + 0.8f) * distance;
                    if (obstacle->activation_time > 0.0f) {
                        t = obstacle->activation_time / 0.6f;
                        distance = t * distance;
                    }
                    scale.x = scale.y = scale.z = 0.8f;
                    NuMtxSetScale(&matrix, &scale);
                    VuMtxRotateY(&matrix, (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 5.0f) / 5.0f)));
                    NuMtxTranslate(&matrix, &position);
                    NuSpecialDrawAtAlpha(&WORLD->level_objects[i_obj].special, &matrix, distance);
                }
            }
        } else if (obstacle->anim_set && !Obstacle_Finished(obstacle) && WORLD->level_objects[0x1f0].active) {
            turn = NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f;
            angle = (int)(turn * 65536.0f);
            tilt = (int)(NU_SIN_LUT(angle * 2) * 1820.0f);
            scale.x = scale.y = scale.z = AreaMinikitScale;
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; ++j, ++object) {
                if ((((OBSTACLEOBJECT *)object->data)->flags & 0x40) &&
                    (obstacle->level_pickup == 0xff || !(obstacle->level_pickup & 0x20) || !LevPickup[obstacle->level_pickup & 0x1f])) {
                    NuMtxSetScale(&matrix, &scale);
                    NuMtxRotateY(&matrix, angle);
                    NuMtxRotateX(&matrix, tilt);
                    if (((OBSTACLEOBJECT *)object->data)->flags & 0x80) {
                        NuMtxMul(&matrix, &matrix, NuSpecialGetDrawMtx(&object->special));
                    } else {
                        NuMtxTranslate(&matrix, NuSpecialGetDrawPos(&object->special));
                    }
                    NuSpecialDrawAt(&WORLD->level_objects[0x1f0].special, &matrix);
                }
            }
        }
        if ((obstacle->flags & OBSTACLE_LEVER) && obstacle->anim_set && obstacle->anim_state == 0 && OBSTACLE_IN_PHASE(world, obstacle) &&
            player && world->level_objects[0x16].active) {
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; ++j, ++object) {
                if (NuSpecialGetVisibilityFn(&object->special) && (((OBSTACLEOBJECT *)object->data)->flags & 0x10)) {
                    matrix = *NuSpecialGetDrawMtx(&object->special);
                    distance = NuVecDistSqr((NUVEC *)&matrix._30, &player->position, NULL);
                    if (player2) {
                        distance2 = NuVecDistSqr((NUVEC *)&matrix._30, &player2->position, NULL);
                        if (distance2 < distance) {
                            distance = distance2;
                        }
                    }
                    if (distance < 36.0f) {
                        distance = (1.0f - NuFsqrt(distance) / 6.0f) * pulse;
                        NuSpecialDrawAtAlpha(&world->level_objects[0x16].special, &matrix, distance);
                    }
                }
            }
        }
    }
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
