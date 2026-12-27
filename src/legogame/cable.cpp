// from saga-pc src/legogame/cable.cpp
#include "legogame/cable.h"
#include "legoapi/audio.h"
#include "legogame/gamecam.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "nu2api/numath/nuvec.h"
}

#include <string.h>

#define MAX_CABLES 8

extern "C" {
    void PlaySfx(char *name, NUVEC *position);
}

void IncrementMinikitCounter(GAMEOBJECT *object);

extern "C" void InitCables(void) {
    memset(g_unk03735fe0, 0, sizeof(g_unk03735fe0));
}

extern "C" CABLE *CreateCable(GAMEOBJECT *source, GAMEOBJECT *target, int sound) {
    CABLE *cable;
    int i;

    if (source && target) {
        cable = g_unk03735fe0;
        for (i = 0; i < MAX_CABLES; i++, cable++) {
            if (!cable->active) {
                cable->active = 1;
                cable->source = source;
                cable->target = target;
                if (source == player || source == player2) {
                    GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
                }
                if (sound) {
                    PlaySfx("TowCable_Fire", &source->collision_position);
                }
                return cable;
            }
        }
    }
    return NULL;
}

/* A walker that the cable has tied up falls over. */
static void FUN_00409280(GAMEOBJECT *object) {
    object->player.character_context = CHARACTER_CONTEXT_FLATTEN;
    object->player.context_animation = 0x8c;
    object->player.context_duration = AnimDuration(object->id, 0x8c, 0.0f, 0.0f, 1);
    object->player.context_timer = 0.0f;
    IncrementMinikitCounter(object);
}

extern "C" GAMEOBJECT *CableTargetGameObject(GAMEOBJECT *source, NUVEC *position, float radius) {
    NUVEC delta;
    NUVEC minimum;
    NUVEC maximum;
    float radius_squared = radius * radius;
    float nearest_distance = 1.0e8f;
    float distance;
    GAMEOBJECT *nearest = NULL;
    GAMEOBJECT *candidate = Obj;
    int i;

    minimum.x = position->x - radius;
    minimum.z = position->z - radius;
    maximum.x = position->x + radius;
    maximum.z = position->z + radius;
    for (i = 0; i < HIGHGAMEOBJECT; i++, candidate++) {
        if (candidate == source || !(candidate->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || candidate->dead || candidate == Player[0] ||
            candidate == Player[1] || candidate->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER ||
            candidate->player.character_context == CHARACTER_CONTEXT_DEACTIVATED ||
            candidate->player.character_context == CHARACTER_CONTEXT_ACTIVATE ||
            candidate->player.character_context == CHARACTER_CONTEXT_FLATTEN) {
            continue;
        }
        if (candidate->id != 0x31 && candidate->id != 0x2a && candidate->id != 0xa0 && candidate->id != 0xe1) {
            continue;
        }
        if (candidate->collision_position.x < minimum.x || candidate->collision_position.x > maximum.x ||
            candidate->collision_position.z < minimum.z || candidate->collision_position.z > maximum.z) {
            continue;
        }
        distance = NuVecDistSqr(&candidate->collision_position, position, &delta);
        switch (candidate->id) {
            case 0x31:
                distance *= 0.8f;
                break;
            case 0x2a:
                distance *= 0.9f;
                break;
        }
        if (distance < radius_squared && distance < nearest_distance) {
            nearest_distance = distance;
            nearest = candidate;
        }
    }
    return nearest;
}

extern "C" void Unk_InlineUser_0040aaf0(GAMEOBJECT *object) {
    FUN_00409280(object);
}
