// from saga-pc src/legogame/gizbombgen.cpp
#include "legogame/gizbombgen.h"
#include "legoapi/parts.h"
#include "legoapi/utilities.h"
#include "legogame/cable.h"
#include "legogame/players.h"

extern "C" {
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"
}

#include <string.h>

#define CHARACTER_DRAG_BOMB 0x31

extern "C" {
    extern GAMEOBJECT *g_unk03737328[2];

    GAMEOBJECT *AddDynamicCreature(int model, NUVEC *position, int unknown_1, char *script, void *unknown_2, void *unknown_3, int unknown_4,
                                   void *unknown_5, void *unknown_6, int unknown_7, int unknown_8);
}

extern "C" BOMBGENERATORSYS *CreateBombGeneratorSys(VARIPTR *buffer, VARIPTR *buffer_end, NUGSCN *scene) {
    BOMBGENERATORSYS *system;

    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    system = (BOMBGENERATORSYS *)buffer->intaddr;
    if (buffer->intaddr + sizeof(BOMBGENERATORSYS) >= buffer_end->intaddr) {
        return NULL;
    }
    buffer->intaddr += sizeof(BOMBGENERATORSYS);
    if (system) {
        memset(system, 0, sizeof(BOMBGENERATORSYS));
    }
    return system;
}

extern "C" BOMBGENERATOR *CreateBombGenerator(WORLDINFO *world, char *special_name, char *obstacle_name) {
    BOMBGENERATOR *generator = NULL;
    BOMBGENERATORSYS *system;
    OBSTACLE *obstacle;
    int chain;
    int i;

    if (world) {
        system = world->bomb_generators;
        if (system && special_name && obstacle_name && system->count < MAX_BOMB_GENERATORS) {
            generator = &system->generators[system->count];
            NuSpecialFind(world->current_gscn, &generator->special, special_name, 1);
            generator->obstacle = Obstacle_Find(world, obstacle_name);
            if (generator->obstacle && NuSpecialExistsFn(&generator->special)) {
                system->count++;
                generator->obstacle->flags |= 0x4000000;
                chain = generator->obstacle->chain;
                if (chain != -1) {
                    for (i = 0; i < world->obstacle_count; i++) {
                        obstacle = world->obstacles[i];
                        if (obstacle->chain == chain) {
                            obstacle->flags |= 0x4000000;
                        }
                    }
                }
            }
        }
    }
    return generator;
}

extern "C" void ResetBombGenerators(BOMBGENERATORSYS *system) {
    NUVEC position;
    int same_bomb;
    int i;

    if (system) {
        for (i = 0; i < system->count; i++) {
            if (system->generators[i].obstacle) {
                ObstacleChain_SetPhase(WORLD, system->generators[i].obstacle->chain, 0, 0);
                system->generators[i].obstacle->disabled = 1;
            }
            if (system->generators[i].bomb && WORLD->reset_flags) {
                KillGameObject(system->generators[i].bomb, 4);
            }
            system->generators[i].bomb = NULL;
        }
    }
    same_bomb = g_unk03737328[0] && g_unk03737328[0] == g_unk03737328[1];
    for (i = 0; i < 2; i++) {
        if (Player[i] && g_unk03737328[i] && Player[i]->cable && Player[i]->cable->target &&
            Player[i]->cable->target->id == CHARACTER_DRAG_BOMB) {
            KillGameObject(Player[i]->cable->target, 4);
            Player[i]->cable = NULL;
        }
        if (Player[i] && (Player[i]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && g_unk03737328[i] && !Player[i]->cable) {
            GAMEOBJECT *bomb;

            if (i != 0 && same_bomb && Player[0]->cable && Player[0]->cable->target &&
                Player[0]->cable->target->id == CHARACTER_DRAG_BOMB) {
                bomb = Player[0]->cable->target;
            } else {
                position.x = 0.0f;
                position.y = 0.0f;
                position.z = -2.0f;
                NuVecRotateY(&position, &position, Player[i]->movement_angle);
                NuVecAdd(&position, &position, &Player[i]->collision_position);
                bomb = AddDynamicCreature(CHARACTER_DRAG_BOMB, &position, 0, "dragbomb", NULL, NULL, 0, NULL, NULL, 0, 0);
            }
            if (bomb) {
                Player[i]->cable = CreateCable(Player[i], bomb, 0);
                if (Player[i]->cable) {
                    Player[i]->cable->max_length = 1.0e9f;
                }
            }
        }
    }
}

extern "C" void UpdateBombGeneratorSys(BOMBGENERATORSYS *system, float elapsed) {
    int i;

    for (i = 0; i < system->count; i++) {
        if (!system->generators[i].active) {
            continue;
        }
        system->generators[i].obstacle->disabled = 0;
        if (system->generators[i].bomb) {
            if (NuSpecialGetVisibilityFn(&system->generators[i].special)) {
                NuSpecialSetVisibility(&system->generators[i].special, 0);
            }
            if (system->generators[i].bomb->dead || !(system->generators[i].bomb->flags_1fc_word & APIOBJECT_FLAG_CHARACTER)) {
                system->generators[i].bomb = NULL;
                ObstacleChain_SetPhase(WORLD, system->generators[i].obstacle->chain, 0, 0);
            }
        } else if (!system->generators[i].obstacle->chain_phase && Obstacle_Finished(system->generators[i].obstacle)) {
            system->generators[i].bomb = AddDynamicCreature(CHARACTER_DRAG_BOMB, NuSpecialGetDrawPos(&system->generators[i].special), 0,
                                                            "dragbomb", NULL, NULL, 1, NULL, NULL, 0, 0);
            if (system->generators[i].bomb) {
                system->generators[i].bomb->ai_packet.dont_avoid_mask = -1;
            }
        }
    }
    g_unk03737328[0] = NULL;
    if (Player[0] && Player[0]->cable && Player[0]->cable->target && Player[0]->cable->target->id == CHARACTER_DRAG_BOMB) {
        g_unk03737328[0] = Player[0]->cable->target;
    }
    g_unk03737328[1] = NULL;
    if (Player[1] && Player[1]->cable && Player[1]->cable->target && Player[1]->cable->target->id == CHARACTER_DRAG_BOMB) {
        g_unk03737328[1] = Player[1]->cable->target;
    }
}

extern "C" BOMBGENERATOR *FindBombGenerator(BOMBGENERATORSYS *system, char *name, int chain) {
    BOMBGENERATOR *generator;
    int i;

    if (system) {
        for (i = 0, generator = system->generators; i < system->count; i++, generator++) {
            if (name && !NuStrICmp(name, generator->obstacle->name)) {
                return generator;
            }
            if (chain != -1 && generator->obstacle->chain == chain) {
                return generator;
            }
        }
    }
    return NULL;
}
