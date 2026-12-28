// from saga-pc src/legoapi/explosions.cpp
#include "legoapi/explosions.h"

#include <string.h>

#include "legoapi/bolts.h"
#include "legoapi/cheats.h"
#include "legoapi/fx.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/creature.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"

extern "C" {
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
}

EXPLOSION Explosions[8];
static int i_explosion;
static float ExplosionKnockbackScale = 2.0f;

extern "C" void ResetExplosions(void) {
    memset(Explosions, 0, sizeof(Explosions));
    i_explosion = 0;
}

extern "C" EXPLOSION *AddExplosion(NUVEC *position, float radius, float duration, GAMEOBJECT *owner, int effect, int flags) {
    EXPLOSION *explosion;

    explosion = &Explosions[i_explosion];
    explosion->position = *position;
    explosion->radius = radius;
    explosion->time = 0.0f;
    explosion->duration = duration;
    explosion->owner = owner;
    explosion->hit_identity_mask = 0;
    explosion->random_angle = qrand();
    explosion->effect_id = effect;
    explosion->flags = flags;
    explosion->hit_flags = ObjHitObj_Flags(owner);
    i_explosion++;
    if (i_explosion == 8) {
        i_explosion = 0;
    }
    return explosion;
}

extern "C" void UpdateExplosion_Generic(EXPLOSION *explosion) {
    float progress;
    float radius;
    u16 angle;
    int i;
    int hit_character;
    int damage;
    int hit_type;
    float x;
    float z;
    float inverse;
    float rise;
    GAMEOBJECT *object;
    NUVEC minimum;
    NUVEC maximum;
    NUVEC position;
    NUVEC points[3];
    BOLT bolt;

    hit_character = 0;
    progress = explosion->time / explosion->duration;
    angle = explosion->random_angle;
    radius = progress * explosion->radius;
    if (explosion->flags & EXPLOSION_AS_BOLT) {
        rise = progress * 0.1f;
        for (i = 0; i < 5; i++) {
            position.x = (NU_SIN_LUT(angle) * radius) + explosion->position.x;
            position.y = explosion->position.y + rise;
            position.z = (NU_COS_LUT(angle) * radius) + explosion->position.z;
            AddGameDebrisRot(WORLD->game_debris_sys, explosion->effect_id, &position, ParticlesPerSecond(40.0f, FRAMETIME), 0, 0);
            angle += 0x3333;
        }
    }
    minimum.x = explosion->position.x - radius;
    minimum.z = explosion->position.z - radius;
    maximum.x = explosion->position.x + radius;
    maximum.z = explosion->position.z + radius;
    minimum.y = explosion->position.y - radius;
    maximum.y = explosion->position.y + radius;
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (!(object->flags_1fc_word & 1) || !(object->flags_1fc_word & 0x1000) || object->dead) {
            continue;
        }
        if (object->id == 0x82 || object->id == 0x9f || object->id == 0xcb) {
            continue;
        }
        if (object->player.character_context == 0x3d || object->player.character_context == 0x3b ||
            object->player.character_context == 0x3e) {
            continue;
        }
        if (object->character_data->game_character->flags & 0x8000) {
            continue;
        }
        if (explosion->flags & EXPLOSION_SPARES_DROIDS && object->character_data->model_flags & 0x10) {
            continue;
        }
        if (!(explosion->flags & EXPLOSION_KNOCKBACK) &&
            (object->collision_identity_mask & explosion->hit_identity_mask || explosion->owner == object)) {
            continue;
        }
        if (object->collision_min.x > maximum.x || object->collision_max.x < minimum.x || object->collision_min.y > maximum.y ||
            object->collision_max.y < minimum.y || object->collision_min.z > maximum.z || object->collision_max.z < minimum.z) {
            continue;
        }
        if (!SphereSphereOverlapScaleY(&object->collision_position, object->bounds_radius, object->bounds_half_height, &explosion->position,
                                       radius, radius)) {
            continue;
        }
        if (explosion->flags & EXPLOSION_KNOCKBACK) {
            x = object->collision_position.x - explosion->position.x;
            z = object->collision_position.z - explosion->position.z;
            if (x == 0.0f && z == 0.0f) {
                x = (qrand() * (1.0f / 65535.0f)) - 0.5f;
                z = (qrand() * (1.0f / 65535.0f)) - 0.5f;
            }
            inverse = 1.0f / NuFsqrt((x * x) + (z * z));
            object->movement_direction_x = ExplosionKnockbackScale * (x * inverse);
            object->movement_direction_z = ExplosionKnockbackScale * (z * inverse);
        }
        if (hit_character || !(explosion->flags & EXPLOSION_HITS_CHARACTERS)) {
            continue;
        }
        if (explosion->hit_identity_mask & object->collision_identity_mask || object == explosion->owner ||
            object->spawn_protection_timer > 0.0f || object->flags_ef0 & 0x80000 ||
            object->player_index != -1 && !(object->vehicle_hit_timer <= 0.0f)) {
            continue;
        }
        if (explosion->owner != NULL && (object->player_index != -1 || explosion->owner->player_index == -1) &&
            (object->player_index == -1 || explosion->owner->player_index != -1 && object->player.shield_scale != 1.0f)) {
            continue;
        }
        explosion->hit_identity_mask |= object->collision_identity_mask;
        if (object->player.shield_scale == 1.0f) {
            ObjHitShield(explosion->owner, object, object->player.shield_hitpoints);
        } else if (!CannotKill(object)) {
            if (object->player_controlled && ExtrasCheats[11].on) {
                damage = 0;
            } else if (explosion->flags & EXPLOSION_KILLS_NON_BOSS && !object->unknown_dcc_24 &&
                       (!(object->character_data->game_character->flags & 0x40) || object->id != 0x2a || WORLD->level_idx != 0x8c)) {
                damage = -1;
            } else {
                damage = 1;
            }
            if (ObjHitObj(explosion->owner, object, damage, explosion->hit_flags) == 2) {
                if (explosion->flags & EXPLOSION_SHAKE) {
                    NewRumbleAllPlayers(0.5f, 0.0f, 0);
                    HitForceJudder();
                } else if (explosion->owner != NULL) {
                    NewRumble(explosion->owner->player.pad->bound_pad, 0.5f);
                }
            }
            if (explosion->flags & EXPLOSION_SHAKE) {
                NewRumbleAllPlayers(0.5f, 0.1f, 0);
            } else if (explosion->owner != NULL) {
                NewBuzz(explosion->owner->player.pad->bound_pad, 0.1f);
            }
        }
        hit_character = 1;
    }
    if (!hit_character && explosion->flags & EXPLOSION_HITS_BLOWUPS) {
        if (explosion->flags & EXPLOSION_BLOWUP_EXPLOSION) {
            hit_type = 5;
        } else if (explosion->flags & EXPLOSION_AS_BOLT) {
            hit_type = 3;
        } else {
            hit_type = 2;
        }
        if (HitForce(explosion->owner, &explosion->position, 1, radius, &minimum, &maximum, NULL, hit_type, NULL)) {
            if (explosion->flags & EXPLOSION_SHAKE) {
                NewRumbleAllPlayers(0.5f, 0.1f, 0);
                HitForceJudder();
            } else if (explosion->owner != NULL) {
                NewBuzz(explosion->owner->player.pad->bound_pad, 0.1f);
            }
            return;
        }
    }
    if (explosion->flags & EXPLOSION_HITS_PARTS) {
        bolt.owner = explosion->owner;
        bolt.active = 0;
        bolt.flags = 0x100;
        points[1] = explosion->position;
        bolt.position = explosion->position;
        bolt.type_id = 1;
        if (BoltHitParts(&bolt, points, &minimum, &maximum, radius, 0)) {
            if (explosion->flags & EXPLOSION_SHAKE) {
                NewRumbleAllPlayers(0.4f, 0.1f, 0);
            } else if (explosion->owner != NULL) {
                NewBuzz(explosion->owner->player.pad->bound_pad, 0.1f);
            }
        }
    }
}

extern "C" void UpdateExplosions(void) {
    EXPLOSION *explosion;
    int i;

    explosion = Explosions;
    for (i = 0; i < 8; i++, explosion++) {
        if (explosion->time < explosion->duration) {
            explosion->time += FRAMETIME;
            if (explosion->time >= explosion->duration) {
                explosion->time = explosion->duration;
            } else {
                if (explosion->owner != NULL && !(explosion->owner->flags_1fc & 1)) {
                    explosion->owner = NULL;
                }
                UpdateExplosion_Generic(explosion);
            }
        }
    }
}
