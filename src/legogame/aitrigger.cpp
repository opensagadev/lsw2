// from saga-pc src/legogame/aitrigger.cpp
#include "legogame/aitrigger.h"
#include "legoapi/gameobject.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <string.h>

extern "C" void AITriggerSetSysReset(AITRIGGERSETSYS *system) {
    int i;

    if (!system) {
        return;
    }
    memset(system, 0, sizeof(*system));
    for (i = 0; i < 8; i++) {
        system->assigned_set[i] = -1;
        system->assigned_trigger[i] = -1;
    }
    for (i = 0; i < MAX_AITRIGGERSETS; i++) {
        memset(system->sets[i].trigger_indices, -1, sizeof(system->sets[i].trigger_indices));
    }
}

extern "C" AITRIGGERSET *AITriggerSetCreate(AITRIGGERSETSYS *system, OBSTACLE *obstacle, int check_phase) {
    int i;

    if (system) {
        for (i = 0; i < MAX_AITRIGGERSETS; i++) {
            if (!system->sets[i].active) {
                system->sets[i].active = 1;
                system->sets[i].obstacle = obstacle;
                system->sets[i].check_phase = check_phase;
                return &system->sets[i];
            }
        }
    }
    return NULL;
}

extern "C" void AITriggerSetSysProcess(AITRIGGERSETSYS *system) {
    u64 character_mask = 0;
    AITRIGGERSET *set;
    OBSTACLE *lever1;
    OBSTACLE *lever2;
    GAMEOBJECT *object;
    int complete;
    int assigned;
    int triggers;
    int count;
    int i;
    int j;
    int k;

    if (!system || !player) {
        return;
    }
    lever1 = player->player.character_context == CHARACTER_CONTEXT_INTERFACE ? player->player.obstacle : NULL;
    lever2 = player2 && player2->player.character_context == CHARACTER_CONTEXT_INTERFACE ? player2->player.obstacle : NULL;
    set = system->sets;
    for (i = 0; i < MAX_AITRIGGERSETS; i++, set++) {
        if (!set->active) {
            continue;
        }
        complete = assigned = 0;
        if (set->obstacle) {
            if (set->obstacle->chain != -1) {
                if (ObstacleChain_GetPhase(WORLD, set->obstacle->chain) != set->obstacle->chain_phase) {
                    complete = 1;
                }
            } else if (set->obstacle->next_chain != -1) {
                if (ObstacleChain_GetPhase(WORLD, set->obstacle->next_chain) == set->obstacle->next_chain_phase) {
                    complete = 1;
                }
            } else if (!Obstacle_AtStart(set->obstacle)) {
                complete = 1;
            }
        }
        triggers = 0;
        for (j = 0; j < MAX_AITRIGGERS; j++) {
            if (set->trigger_indices[j] != -1) {
                assigned = 1;
            }
            if (set->triggers[j] && (set->occupied & (1 << j)) && set->triggers[j]->opened_by &&
                !(set->triggers[j]->opened_by->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                set->occupied &= ~(1 << j);
            }
            if (set->triggers[j] &&
                (set->triggers[j]->chain == -1 || WORLD->chain_phase[set->triggers[j]->chain] == set->triggers[j]->chain_phase) &&
                (set->triggers[j]->next_chain == -1 ||
                 ObstacleChain_GetPhase(WORLD, set->triggers[j]->next_chain) == set->triggers[j]->next_chain_phase)) {
                triggers++;
                if (lever1 == set->triggers[j] || player == set->triggers[j]->opened_by) {
                    set->occupied |= 1 << j;
                } else if (player2 && (lever2 == set->triggers[j] || player2 == set->triggers[j]->opened_by)) {
                    set->occupied |= 1 << j;
                } else if (set->occupied & (1 << j)) {
                    if (set->triggers[j]->anim_state == 0 || set->triggers[j]->anim_state == 3 || set->triggers[j]->anim_state == 4) {
                        set->occupied &= ~(1 << j);
                    }
                } else if (set->triggers[j]->lever && set->triggers[j]->anim_state == 2) {
                    if (set->trigger_indices[j] != -1) {
                        system->assigned_set[set->trigger_indices[j]] = -1;
                        system->assigned_trigger[set->trigger_indices[j]] = -1;
                        set->trigger_indices[j] = -1;
                    }
                }
            } else {
                set->occupied &= ~(1 << j);
                if (set->trigger_indices[j] != -1) {
                    system->assigned_set[set->trigger_indices[j]] = -1;
                    system->assigned_trigger[set->trigger_indices[j]] = -1;
                    set->trigger_indices[j] = -1;
                }
            }
        }
        int players;
        if (player2) {
            players = 2;
        } else {
            players = 1;
        }
        if (set->occupied && !complete) {
            count = players;
            for (j = 0; j < MAX_AITRIGGERS && triggers > count; j++) {
                if (!(set->occupied & (1 << j)) && set->triggers[j] &&
                    (set->triggers[j]->chain == -1 || WORLD->chain_phase[set->triggers[j]->chain] == set->triggers[j]->chain_phase) &&
                    set->trigger_indices[j] == -1 && set->triggers[j]->anim_state == 0 &&
                    (set->triggers[j]->next_chain == -1 ||
                     ObstacleChain_GetPhase(WORLD, set->triggers[j]->next_chain) == set->triggers[j]->next_chain_phase)) {
                    u16 routes = set->targets[j].pathinfo.cnx->routes;
                    AILOCATOR *target = &set->targets[j];
                    int best = -1;
                    float best_distance = 1.0e9f;

                    if (routes) {
                        AIPATH *path = target->pathinfo.path;

                        for (k = 0; k < path->nspecialroutes; k++) {
                            if ((i64)routes & ((i64)1 << k)) {
                                character_mask |= path->specialroutes[k].users;
                            }
                        }
                    }
                    for (k = 0; k < 8; k++) {
                        NUVEC difference;
                        float distance;

                        if (system->assigned_trigger[k] != -1) {
                            continue;
                        }
                        object = Player[k];
                        if (!object || !(object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) ||
                            !(object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || object->dead ||
                            (object->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) || object->not_with_party) {
                            continue;
                        }
                        if (character_mask && !(object->ai_packet.typemask & character_mask)) {
                            continue;
                        }
                        if (set->triggers[j]->lever && !FreePlay && !object->can_pull_levers) {
                            continue;
                        }
                        distance = NuVecDistSqr(&target->pos, &object->ai_packet.aipos, &difference);
                        if (distance < best_distance) {
                            best_distance = distance;
                            best = k;
                        }
                    }
                    if (best != -1) {
                        set->trigger_indices[j] = best;
                        system->assigned_set[best] = i;
                        system->assigned_trigger[best] = j;
                    }
                }
                if (set->trigger_indices[j] != -1) {
                    count++;
                }
            }
        } else if (assigned) {
            for (j = 0; j < MAX_AITRIGGERS; j++) {
                if (set->trigger_indices[j] != -1) {
                    system->assigned_set[set->trigger_indices[j]] = -1;
                    system->assigned_trigger[set->trigger_indices[j]] = -1;
                    set->trigger_indices[j] = -1;
                }
            }
        }
    }
}

/* The lever obstacle that moves a special object. */
extern "C" OBSTACLE *FUN_00401670(WORLDINFO *world, NUHSPECIAL *special) {
    OBSTACLE *obstacle;
    GAMEANIMOBJ *object;
    int i;
    int j;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->anim_set && obstacle->lever && (obstacle->flags & OBSTACLE_LEVER)) {
            object = obstacle->anim_set->objects;
            for (j = 0; j < obstacle->anim_set->num_objects; j++, object++) {
                if (NuSpecialCompare(special, &object->special)) {
                    return obstacle;
                }
            }
        }
    }
    return NULL;
}

extern "C" void AISysGetPathPos2(AISYS *system, NUVEC *position, AIPATHINFO *pathinfo, NUVEC *path_position, void *unknown, int flags) {
    struct {
        APIOBJECT object;
        AIPACKET packet;
    } walker;

    if (system && position && pathinfo) {
        memset(&walker.object, 0, sizeof(walker.object));
        memset(&walker.packet, 0, sizeof(walker.packet));
        walker.object.ai = &walker.packet;
        walker.object.pos = *position;
        walker.packet.aipos = *position;
        AISysGetCharacterPathPos(system, &walker.object, &walker.packet, 0xff, 1);
        *pathinfo = walker.packet.pathinfo;
        if (path_position) {
            *path_position = walker.packet.pathpos;
        }
    }
}

extern "C" AITRIGGERSETSYS *AITriggerSetSysCreate(VARIPTR *buffer, VARIPTR *end) {
    AITRIGGERSETSYS *system = (AITRIGGERSETSYS *)AISysBufferAlloc(buffer, end, sizeof(*system));

    AITriggerSetSysReset(system);
    return system;
}

extern "C" int AITriggerSetSysAddPair(AISYS *system, AITRIGGERSET *set, OBSTACLE *trigger) {
    NUVEC *position;
    NUVEC *lever;
    NUVEC offset;
    int i;

    if (system && set && set->active && trigger && (!FreePlay || !(trigger->flags & 0x400000))) {
        for (i = 0; i < MAX_AITRIGGERS; i++) {
            if (!set->triggers[i]) {
                set->triggers[i] = trigger;
                if (trigger->lever) {
                    position = (NUVEC *)trigger->lever->pts;
                    lever = (NUVEC *)(trigger->lever->pts + sizeof(NUVEC));
                } else {
                    position = &trigger->position;
                    lever = position;
                }
                set->targets[i].pos = *position;
                if (trigger->lever) {
                    offset.x = position->x - lever->x;
                    offset.y = 0.0f;
                    offset.z = position->z - lever->z;
                    NuVecNorm(&offset, &offset);
                    NuVecScale(&offset, &offset, 0.1f);
                    NuVecAdd(&set->targets[i].pos, &set->targets[i].pos, &offset);
                }
                AISysGetPathPos2(system, &set->targets[i].pos, &set->targets[i].pathinfo, &set->targets[i].pos, NULL, 0xff);
                set->targets[i].roty = NuAtan2D(lever->x - position->x, lever->z - position->z);
                return 1;
            }
        }
    }
    return 0;
}

extern "C" void AITriggerSysAutoSetUp(WORLDINFO *world, AITRIGGERSETSYS *system) {
    OBSTACLE *triggers[2];
    OBSTACLE *obstacle;
    OBSTACLE *trigger;
    AITRIGGERSET *set;
    int count;
    int i;
    int j;

    for (i = 0; i < world->obstacle_count; i++) {
        obstacle = world->obstacles[i];
        if (obstacle->trigger_set) {
            count = 0;
            for (j = 0; j < obstacle->trigger_set->num_objects; j++) {
                NUHSPECIAL *special = &obstacle->trigger_set->objects[j].special;

                trigger = FUN_00401670(world, special);
                if (trigger) {
                    if (count < 2) {
                        triggers[count] = trigger;
                    }
                    count++;
                }
            }
            if (count == 2) {
                set = AITriggerSetCreate(system, obstacle, 0);
                if (set) {
                    AITriggerSetSysAddPair(world->ai_sys, set, triggers[0]);
                    AITriggerSetSysAddPair(world->ai_sys, set, triggers[1]);
                }
            }
        }
    }
}
