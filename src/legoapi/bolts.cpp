// from saga-pc src/legoapi/bolts.cpp
#include "legoapi/bolts.h"
#include "legoapi/fx.h"
#include "legoapi/spinners.h"
#include "legoapi/world.h"
#include "legoapi/areas.h"
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/characters.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizturret.h"
#include "legoapi/parts.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/levels.h"
#include "legogame/move.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"

extern PLAYERCHARACTERCONFIG g_unk037135c0[];

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}

#include <string.h>

#define NO_TERRAIN 2000000.0f
#define BOLT_RAY_TIME 0.2f /* how far ahead a bolt looks for terrain, in seconds */

struct GIZSPINNER_s;

extern "C" {
    extern NUVEC ShadNorm;
    extern int IgnoreWallSplines;

    void PlaySfx(char *name, NUVEC *position);
    int LineIntersectCircle(NUVEC *origin, NUVEC *direction, NUVEC *center, float radius_squared);
    void ThermalDetonate(NUVEC *position);
    int TerrainPlatId(void);
    extern NUHSPECIAL LevHSpecial[];
    extern BOLT *objhitobj_bolt; /* the bolt that ObjHitObj is called for */
    extern int g_unk006620bc;
    extern int g_unk00660c48;   /* the next AddBolt does not add the speed of the owner */
    extern int g_unk03737330;   /* the sound of the last bolt */
    extern NUVEC g_unk03737340; /* and where it is */
    extern float g_unk0064e53c;
    int FindPlayerID(GAMEOBJECT *object);
    int SmashForce(GAMEOBJECT *object, GIZFORCE *force, BOLT *bolt, int player, int damage, GIZFORCEBLOWUP **blowup);
    void CalculateInterceptVector(NUVEC *origin, NUVEC *target, NUVEC *velocity, float speed, NUVEC *direction, NUVEC *intercept);
    void NewRayCastGetImpactNormal(NUVEC *normal);
    void NewTerrHitInfo(unsigned char *info);
    float FindReflectionNoPlatforms(NUVEC *position);
    u16 GetShootDirection(GAMEOBJECT *object);
    float TargetPosYAdjust(GAMEOBJECT *object);
    void GetFireOrigin(GAMEOBJECT *object, NUVEC *origin, int bolt_id);
    int MatrixReflectionVU0_AXISY(NUMTX *mtx, float height, NUMTX *reflection);
}

static int g_unk00660c40;
extern "C" {}
void EndBolt_PhotonTorpedo(BOLT *bolt);
void EndBolt_EwokTorpedo(BOLT *bolt);
extern "C" {

    BOLTTYPE g_unk0063b060[GLOBAL_BOLT_TYPES] = {
        {"red", 4.0f, 2.0f, 0.0f, 0.125f, 1.0f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster"},
        {"green", 4.0f, 2.0f, 0.0f, 0.125f, 1.0f, 0.1f, 27, -1, 1, 1, 0, 0, NULL, NULL, "Blaster"},
        {"blue", 4.0f, 2.0f, 0.0f, 0.125f, 1.0f, 0.1f, 29, -1, 2, 1, 0, 0, NULL, NULL, "Blaster"},
        {"trainingremote", 4.0f, 0.5f, 0.0f, 0.125f, 1.0f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster"},
        {"walker", 8.0f, 1.0f, 0.0f, 0.125f, 3.0f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster", 128},
        {"spaceship", 40.0f, 0.75f, 0.0f, 0.125f, 8.0f, 0.1f, 25, -1, 86, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"xwing", 40.0f, 0.75f, 0.0f, 0.125f, 5.0f, 0.1f, 45, -1, 86, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"falcon", 40.0f, 0.75f, 0.0f, 0.125f, 5.0f, 0.1f, 45, -1, 86, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"falcon_a", 45.0f, 1.5f, 0.0f, 0.125f, 5.0f, 0.1f, 45, -1, 86, 1, 0, 0, NULL, NULL, "Blaster", 66176},
        {"falcon360", 40.0f, 0.75f, 0.0f, 0.125f, 5.0f, 0.1f, 45, -1, 86, 1, 0, 0, NULL, NULL, "Blaster", 8832},
        {"speederbike", 15.0f, 0.75f, 0.0f, 0.125f, 2.5f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster", 128},
        {"snowspeeder", 30.0f, 0.75f, 0.0f, 0.125f, 5.0f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"tiefighter", 40.0f, 0.75f, 0.0f, 0.125f, 5.0f, 0.1f, 47, -1, 87, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"tiefighter_d", 60.0f, 1.0f, 0.0f, 0.125f, 5.0f, 0.1f, 47, -1, 87, 1, 0, 0, NULL, NULL, "Blaster", 644},
        {"photontorpedo", 20.0f, 2.0f, -2.5f, 0.1f, 3.0f, 0.4f, 53, -1, 69, 10, 0, 0, NULL, EndBolt_PhotonTorpedo, "Blaster", 19844},
        {"dd_double", 4.0f, 2.0f, 0.0f, 0.125f, 1.0f, 0.1f, 31, -1, 0, 2, 0, 0, NULL, NULL, "Blaster", 4096},
        {"dd_deflected", 4.0f, 2.0f, 0.0f, 0.125f, 1.0f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster", 4096},
        {"geonosian", 4.0f, 2.0f, 0.0f, 0.1f, 1.0f, 0.1f, 49, -1, 1, 1, 0, 0, NULL, NULL, "Blaster"},
        {"cannon", 8.0f, 2.0f, 0.0f, 0.125f, 2.0f, 0.1f, 25, -1, 0, 1, 0, 0, NULL, NULL, "Blaster"},
        {"minikitred", 12.0f, 0.75f, 0.0f, 0.125f, 2.0f, 0.1f, 45, -1, 0, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"minifalcon360", 12.0f, 0.75f, 0.0f, 0.125f, 2.0f, 0.1f, 45, -1, 86, 1, 0, 0, NULL, NULL, "Blaster", 8832},
        {"minikitgreen", 12.0f, 0.75f, 0.0f, 0.125f, 2.0f, 0.1f, 47, -1, 1, 1, 0, 0, NULL, NULL, "Blaster", 640},
        {"atat", 30.0f, 1.0f, 0.0f, 0.125f, 5.0f, 0.1f, 25, -1, 86, 2, 0, 0, NULL, NULL, "Blaster", 640},
        {"bobafett", 6.0f, 1.34f, 0.0f, 0.125f, 2.0f, 0.1f, 25, -1, 0, 2, 0, 0, NULL, NULL, "Blaster"},
        {"ewokpebble", 4.0f, 2.0f, -6.0f, 0.06f, 1.0f, 0.0f, 527, -1, 113, 1, 0, 0, NULL, NULL, "Blaster", 264452},
        {"wicketpebble", 4.0f, 2.0f, -6.0f, 0.06f, 1.0f, 0.0f, 530, -1, 113, 1, 0, 0, NULL, NULL, "Blaster", 264452},
        {"boulder", 6.0f, 1.34f, -6.0f, 0.18f, 1.0f, 0.0f, 526, -1, 113, 1, 0, 0, NULL, NULL, "Blaster", 264580},
        {"ewoktorpedo", 4.0f, 2.0f, -6.0f, 0.06f, 1.0f, 0.0f, 528, -1, 113, 1, 0, 0, NULL, EndBolt_EwokTorpedo, "Blaster", 2308},
        {"wickettorpedo", 4.0f, 2.0f, -6.0f, 0.06f, 1.0f, 0.0f, 531, -1, 113, 1, 0, 0, NULL, EndBolt_EwokTorpedo, "Blaster", 2308},
    };
}
static float MiniKitBoltPush = 1.0f;

static void MtxSetRotationXY(NUMTX *mtx, int xrot, int yrot) {
    NUANGVEC angles;

    angles.x = xrot;
    angles.y = yrot;
    NuMtxSetRotationXYVU0(mtx, &angles);
}

extern "C" void InitBoltTypes(WORLDINFO *world) {
    BOLTTYPE *type = g_unk0063b060;
    int i;
    int id;
    unsigned int no_glow;

    for (i = 0; i < GLOBAL_BOLT_TYPES; i++, type++) {
        memset(&type->object_special, 0, sizeof(NUHSPECIAL));
        memset(&type->glow_special, 0, sizeof(NUHSPECIAL));
        memset(&type->reflected_object_special, 0, sizeof(NUHSPECIAL));
        memset(&type->reflected_glow_special, 0, sizeof(NUHSPECIAL));
        id = type->object_id;
        if (id != -1) {
            type->object_special = world->level_objects[id].special;
            no_glow = type->flags & BOLTTYPE_NO_GLOW;
            if (!no_glow) {
                type->glow_special = world->level_objects[id + 1].special;
            }
            if (id >= 23 && id < 56) {
                type->reflected_object_special = world->level_objects[id + 33].special;
                if (!no_glow) {
                    type->reflected_glow_special = world->level_objects[id + 34].special;
                }
            } else {
                type->reflected_object_special = type->object_special;
                type->reflected_glow_special = type->glow_special;
            }
        }
        if (type->shadow_id != -1) {
            type->shadow_special = world->level_objects[type->shadow_id].special;
        } else {
            memset(&type->shadow_special, 0, sizeof(NUHSPECIAL));
        }
    }
}

extern "C" void ResetBoltTypes(WORLDINFO *world) {
    memset(world->bolt_types, 0, sizeof(world->bolt_types));
}

extern "C" void ResetBolts(void) {
    memset(Bolt, 0, sizeof(Bolt));
    g_unk00660c40 = 0;
}

extern "C" void AddBoltType(BOLTTYPE *type, WORLDINFO *world) {
    int i;

    if (!type) {
        return;
    }
    for (i = 0; i < LEVEL_BOLT_TYPES; i++) {
        if (!NuStrLen(world->bolt_types[i].name)) {
            world->bolt_types[i] = *type;
            return;
        }
    }
}

extern "C" BOLT *FindBolt(int type_id, NUVEC *position, GAMEOBJECT *owner) {
    BOLT *bolt = Bolt;
    BOLT *best = NULL;
    float best_distance = 1000000.0f;
    float distance;
    int i;

    for (i = 0; i < MAX_BOLTS; i++, bolt++) {
        if (bolt->active && (type_id == -1 || bolt->type_id == type_id) && (!owner || bolt->owner == owner)) {
            if (!position) {
                return bolt;
            }
            distance = NuVecDistSqr(&bolt->position, position, NULL);
            if (distance < best_distance) {
                best_distance = distance;
                best = bolt;
            }
        }
    }
    return best;
}

extern "C" BOLTTYPE *GetBoltTypeByID(int id, WORLDINFO *world) {
    if (id >= 0 && id < GLOBAL_BOLT_TYPES) {
        return &g_unk0063b060[id];
    }
    if (id >= GLOBAL_BOLT_TYPES && id < GLOBAL_BOLT_TYPES + LEVEL_BOLT_TYPES) {
        return &world->bolt_types[id - GLOBAL_BOLT_TYPES];
    }
    return NULL;
}

extern "C" int GetBoltTypeIDByName(char *name, WORLDINFO *world) {
    int i;

    if (NuStrLen(name)) {
        for (i = LEVEL_BOLT_TYPES - 1; i >= 0; i--) {
            if (!NuStrICmp(name, world->bolt_types[i].name)) {
                return i + GLOBAL_BOLT_TYPES;
            }
        }
        for (i = GLOBAL_BOLT_TYPES + LEVEL_BOLT_TYPES - 1; i >= 0; i--) {
            if (!NuStrICmp(name, g_unk0063b060[i].name)) {
                return i;
            }
        }
    }
    return 0;
}

extern "C" int GetBoltTypeIDByCreature(int id) {
    if (g_unk037135c0[id].variant == 7) {
        return 2;
    }
    if (g_unk037135c0[id].weapon_model == 0xf) {
        return 2;
    }
    switch (id) {
        case 0x2:
        case 0xdc:
            return 0x17;
        case 0xe:
            return 3;
        case 0xd:
        case 0x2a:
            return 0x16;
        case 0xa0:
        case 0xe1:
            return 4;
        case 0x3c:
        case 0x70:
            return 0xf;
        case 0xc2:
            return ExtrasCheats[22].on ? 0x1b : 0x18;
        case 0xda:
            return ExtrasCheats[22].on ? 0x1c : 0x19;
        case 0x9b:
            return 0x1a;
    }
    return 0;
}

extern "C" void BoltDebris(BOLT *bolt, NUVEC *points, int point, NUVEC *velocity) {
    int i;

    for (i = 0; i < 3; i++) {
        if ((bolt->flags & BOLT_SINGLE_POINT) && point == -1) {
            if (i != 1) {
                continue;
            }
        } else if (point != -1 && point != i) {
            continue;
        }
        AddGameDebris(WORLD->game_debris_sys, bolt->hit_debris, &points[i]);
        if (ExtrasCheats[7].on && (bolt->flags & 1) &&
            ((bolt->flags & BOLT_SINGLE_POINT) || (point == -1 && i == 1) || (point != -1 && point == i))) {
            AddGameDebris(WORLD->game_debris_sys, 0x48, &points[i]);
        }
    }
    if (bolt->type_id == 0x1a) {
        AddGameDebris(WORLD->game_debris_sys, 0x7c, &bolt->position);
        AddPartDebris(WORLD->part_debris_sys, 6, &bolt->position);
        GameCam_NewShake(GameCam, 0.75f, 0.75f, 1.0f);
        NewRumbleAllPlayers(0.5f, 0.0f, 0);
    }
}

void EndBolt_EwokTorpedo(BOLT *bolt) {
    ThermalDetonate(&bolt->position);
}

void EndBolt_PhotonTorpedo(BOLT *bolt) {
    float amount;

    TorpedoHitTarget(bolt);
    if (qrand() < 0x8000) {
        amount = 0.4f;
    } else {
        amount = -0.4f;
    }
    GameCam_Judder(GameCam, amount, 2, NULL);
    NewRumbleAllPlayers(0.7f, 0.0f, 0);
}

extern "C" void EndBolt(BOLT *bolt, int run_callback) {
    BOLTTYPE *type = GetBoltTypeByID(bolt->type_id, WORLD);

    bolt->active = 0;
    if (run_callback && type && type->end_callback) {
        type->end_callback(bolt);
    }
}

static int BoltHitGameObject(BOLT *bolt, GAMEOBJECT *object, NUVEC *points, float radius, unsigned char *hit_flags) {
    NUMTX mtx;
    NUVEC direction;
    GAMEOBJECT *real;
    GAMEOBJECT *target;
    BOLTTYPE *type;
    float speed;
    int damage;
    int index;
    int i;

    real = GetRealObj(object);
    for (i = 2; i >= 0; i--) {
        if ((bolt->flags & BOLT_SINGLE_POINT) && i != 1) {
            continue;
        }
        if (!SphereSphereOverlapScaleY(&object->collision_position, object->bounds_radius, object->bounds_half_height, &points[i], radius,
                                       radius)) {
            continue;
        }
        target = GetRealObj(object);
        if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            AlertSurroundingCreatures(bolt->owner, &bolt->position);
        }
        BoltDebris(bolt, points, i, &object->velocity);
        NewRumble(object->player.pad->bound_pad, 0.5f);
        if (!(bolt->flags & BOLT_NO_DEFLECT) &&
            (object->player.character_context == 12 || object->player.character_context == 25 || object->player.character_context == 5 ||
             object->player.character_context == 16 || CannotKill(object) || object->player.character_context == 13 ||
             object->player.character_context == 14 ||
             (object->player.character_context == 0 &&
              (object->player.action_movement_state == 4 ||
               ((object->id == 5 || object->id == 0xde) && object->player.action_movement_state == 3))))) {
            if (object->player.character_context == 25) {
                NewBlockAction(object);
            }
            PlaySfx("SabDefBlas", &points[i]);
            BoltNoSfx = 1;
            if ((object->player.character_context == 12 || bolt->time >= 0.1f) && !(bolt->flags & BOLT_NO_DEFLECT)) {
                if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_IN_USE)) {
                    CalculateInterceptVector(&points[i], &bolt->owner->collision_position, &bolt->owner->velocity, bolt->speed, &direction,
                                             NULL);
                } else {
                    NuVecSub(&direction, &bolt->previous_position, &points[i]);
                }
                FindAnglesXY(&direction, NULL, NULL);
                if ((bolt->flags & BOLT_DEFLECTS_ANYWHERE) || !(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) ||
                    object->player.character_context != 12 || object->id == 0x61 ||
                    (bolt->owner && (bolt->owner->flags_1fc_word & APIOBJECT_FLAG_IN_USE) &&
                     (!(bolt->owner->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || bolt->owner->dead))) {
                    temp_yrot += 16384.0f * (qrand() * (1.0f / 65535.0f)) - 8192.0f;
                    i_temp_xrot += 16384.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
                    if (i_temp_xrot < -8192) {
                        i_temp_xrot = -8192;
                    } else if (i_temp_xrot > 8192) {
                        i_temp_xrot = 8192;
                    }
                    temp_zrot = i_temp_xrot;
                }
                NewBuzz(object->player.pad->bound_pad, 0.1f);
                MtxSetRotationXY(&mtx, temp_zrot, temp_yrot);
                index = AddBolt(object, &points[i], &mtx, bolt->type_id == 0xf ? 0x10 : bolt->type_id, 0);
                if (hit_flags && index != -1) {
                    hit_flags[index] = 1;
                }
            }
        } else if (object->player.shield_scale != 1.0f && object->id != 0x90 &&
                   (object->current_hp != 0 || (!(object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) && object->id != 0x2a)) &&
                   (!(object->character_data->model_flags & CHARACTER_MODEL_ONLY_ACTIVE_WHEN_TAKEN_OVER) || object->player.rider)) {
            if (bolt->type_id == 3 && object->id != 0xe) {
                damage = 0;
            } else {
                damage = GetBoltTypeByID(bolt->type_id, WORLD)->damage;
                if (ExtrasCheats[7].on && (bolt->flags & 1)) {
                    damage += damage;
                }
            }
            PlayBoltHitSfx(bolt);
            if (!(bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_IN_USE) &&
                  !(real && (real->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) && (bolt->owner->flags_1f8 & APIOBJECT_SIDE_BADDIE) &&
                  (bolt->owner->flags_1f8 & APIOBJECT_SIDE_BADDIE) == (target->flags_1f8 & APIOBJECT_SIDE_BADDIE))) {
                objhitobj_bolt = bolt;
                if (object->id == 0xa0 && bolt->type_id == 0x1a) {
                    ObjHitObj(bolt->owner, object, -1, bolt->hit_flags);
                } else {
                    ObjHitObj(bolt->owner, object, damage, bolt->hit_flags);
                }
                if (bolt->type_id == 3 && object->player.character_context != 24 && object->player.character_context != 22 &&
                    (object->character_data->model_flags & CHARACTER_MODEL_DROID) && object->character_model->action_animations[67]) {
                    DeactivatePlayer(object, 8.0f, NULL);
                    if (real) {
                        NewBuzz(real->player.pad->bound_pad, 0.1f);
                    }
                }
            }
            if (real) {
                NewRumble(real->player.pad->bound_pad, 0.7f);
            }
        } else {
            type = GetBoltTypeByID(bolt->type_id, WORLD);
            if (object->id == 0x3c && (type->flags & BOLTTYPE_HURTS_SHIELDS)) {
                ObjHitShield(bolt->owner, object, type->damage);
                PlayBoltHitSfx(bolt);
            } else {
                ObjHitShield(bolt->owner, object, 0);
                PlaySfx("BlastRic", &bolt->position);
                NewBuzz(target->player.pad->bound_pad, 0.1f);
                if (bolt->type_id != 0x1a) {
                    temp_yrot = NuAtan2D(bolt->position.x - object->collision_position.x, bolt->position.z - object->collision_position.z);
                    temp_yrot += 16384.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
                    temp_zrot = -1820.0f - 6371.0f * (qrand() * (1.0f / 65535.0f));
                    MtxSetRotationXY(&mtx, temp_zrot, temp_yrot);
                    index = AddBolt(object, &points[i], &mtx, bolt->type_id, 0);
                    if (hit_flags && index != -1) {
                        hit_flags[index] = 1;
                    }
                }
            }
        }
        if (!object->dead && !(object->flags_1fc & 2)) {
            speed = object->character_data->game_character->walk_speed;
            if (object->scaled_radius > 1.0f) {
                speed /= object->scaled_radius;
            }
            object->velocity.x += bolt->direction.x * speed;
            object->velocity.z += bolt->direction.z * speed;
        }
        EndBolt(bolt, 1);
        return 1;
    }
    return 0;
}

static int BoltHitGameObjects(BOLT *bolt, NUVEC *points, NUVEC *minimum, NUVEC *maximum, float radius, unsigned char *hit_flags) {
    GAMEOBJECT *object = Obj;
    int i;

    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (!(object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || object->dead) {
            continue;
        }
        if (object == bolt->owner || (object->player.flags_e20 & 0x40)) {
            continue;
        }
        if (bolt->owner && bolt->owner->player.rider && object == bolt->owner->player.rider) {
            continue;
        }
        if ((bolt->flags & BOLT_CAN_ONLY_HIT_PLAYERS) && object->player_index == -1 &&
            (!object->player.rider || object->player.rider->player_index == -1)) {
            continue;
        }
        if (CInfo[object->player.character_context].flags & 0x80) {
            continue;
        }
        if (object->player.character_context == 0 && (object->player.flags_e20 & 0x1000)) {
            continue;
        }
        if (VehicleArea && !BonusArea && bolt->owner && bolt->owner->player_index != -1 && object->player_index != -1) {
            continue;
        }
        if (object->character_data->game_character->flags & CHARACTER_GAME_GHOST) {
            continue;
        }
        if (object->collision_max.x < minimum->x || object->collision_min.x > maximum->x || object->collision_max.z < minimum->z ||
            object->collision_min.z > maximum->z || object->collision_max.y < minimum->y || object->collision_min.y > maximum->y) {
            continue;
        }
        if (BoltHitGameObject(bolt, object, points, radius, hit_flags)) {
            return 1;
        }
    }
    return 0;
}

static int BoltHitForce(BOLT *bolt, NUVEC *points, NUVEC *minimum, NUVEC *maximum, float radius, unsigned char *hit_flags) {
    NUVEC *hit_points;
    int count;
    int hit;

    if (bolt->flags & BOLT_SINGLE_POINT) {
        hit_points = &points[1];
        count = 1;
    } else {
        hit_points = points;
        count = 3;
    }
    if (bolt->type_id == 0xe) {
        hit = HitForce(bolt->owner, hit_points, count, radius, minimum, maximum, bolt, 5, hit_flags);
    } else {
        hit = HitForce(bolt->owner, hit_points, count, radius, minimum, maximum, bolt, 1, hit_flags);
    }
    if (hit) {
        BoltDebris(bolt, points, -1, NULL);
        if (bolt->owner) {
            NewRumble(bolt->owner->player.pad->bound_pad, 0.6f);
        }
        EndBolt(bolt, 1);
        PlayBoltHitSfx(bolt);
        return 1;
    }
    return 0;
}

extern "C" PART *BoltHitParts(BOLT *bolt, NUVEC *points, NUVEC *minimum, NUVEC *maximum, float radius, int reason) {
    PART *part;
    int i;
    int j;

    part = Part;
    for (i = 0; i < MAXPARTS; i++, part++) {
        if (!part->active) {
            continue;
        }
        if (!(part->flags & 0x8000000) && (part->flags & 0xa) != 0xa) {
            continue;
        }
        if (part->max.x < minimum->x || part->min.x > maximum->x || part->max.z < minimum->z || part->min.z > maximum->z ||
            part->max.y < minimum->y || part->min.y > maximum->y) {
            continue;
        }
        for (j = 2; j >= 0; j--) {
            if ((bolt->flags & BOLT_SINGLE_POINT) && j != 1) {
                continue;
            }
            if (SphereSphereOverlapScaleY((NUVEC *)&part->mtx._30, part->collide_radius, part->collide_radius, &points[j], radius,
                                          radius)) {
                BoltDebris(bolt, points, j, &part->mom);
                PlayBoltHitSfx(bolt);
                if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_IN_USE)) {
                    NewRumble(bolt->owner->player.pad->bound_pad, 0.7f);
                }
                EndBolt(bolt, 1);
                if (!(part->id == 1 && part->life < 2.0f) && !(part->id == 2 && part->life < 1.0f)) {
                    KillPart(part, reason);
                }
                return part;
            }
        }
    }
    return NULL;
}

static int BoltHitMiniKits(BOLT *bolt, NUVEC *points, NUVEC *minimum, NUVEC *maximum, float radius, unsigned char *hit_flags) {
    NUMTX mtx;
    GAMEOBJECT *attacker;
    MINIKITSTAND *stand;
    int index;
    int i;
    int j;
    u16 xrot;
    u16 yrot;

    attacker = bolt ? GetRealObj(bolt->owner) : NULL;
    stand = WORLD->minikit_stands;
    for (i = 0; i < AREA_COUNT; i++, stand++) {
        if (!WORLD->minikits[i] || !WORLD->minikits[i]->piece_count || !Game.area_save[i].minikit_count || !stand->visible ||
            AData[i].minikit_id == -1) {
            continue;
        }
        if (bolt->deflected_by != -1 && i == bolt->deflected_by) {
            continue;
        }
        if (stand->maximum.x < minimum->x || stand->minimum.x > maximum->x || stand->maximum.z < minimum->z ||
            stand->minimum.z > maximum->z || stand->maximum.y < minimum->y || stand->minimum.y > maximum->y) {
            continue;
        }
        for (j = 2; j >= 0; j--) {
            if ((bolt->flags & BOLT_SINGLE_POINT) && j != 1) {
                continue;
            }
            if (SphereSphereOverlapScaleY(&stand->centre, stand->radius, stand->radius * stand->y_scale, &points[j], radius, radius)) {
                BoltDebris(bolt, points, j, NULL);
                PlaySfx("BlastRic", &bolt->position);
                if (attacker && (attacker->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                    AlertSurroundingCreatures(attacker, &bolt->position);
                    NewRumble(attacker->player.pad->bound_pad, 0.5f);
                }
                yrot = NuAtan2D(bolt->position.x - stand->centre.x, bolt->position.z - stand->centre.z);
                yrot += 16384.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
                xrot = -1820.0f - 6371.0f * (qrand() * (1.0f / 65535.0f));
                MtxSetRotationXY(&mtx, xrot, yrot);
                index = AddBolt(NULL, &points[j], &mtx, bolt->type_id, bolt->hit_flags);
                if (hit_flags && index != -1) {
                    hit_flags[index] = 1;
                }
                if (index != -1) {
                    Bolt[index].deflected_by = i;
                }
                stand->push_x += MiniKitBoltPush * bolt->direction.x;
                stand->push_z += MiniKitBoltPush * bolt->direction.z;
                EndBolt(bolt, 1);
                return 1;
            }
        }
    }
    return 0;
}

static void OrientateBolt(BOLT *bolt) {
    u16 xrot;
    u16 yrot;

    FindAnglesXY(&bolt->direction, &xrot, &yrot);
    NuMtxSetRotationX(&bolt->effect_orientation, xrot + 0x4000);
    NuMtxRotateY(&bolt->effect_orientation, yrot);
}

static int BoltRayCast(BOLT *bolt, NUVEC *start, NUVEC *movement, float radius) {
    NUVEC end;
    int hit;

    NuVecAdd(&end, start, movement);
    if (WORLD->area_index == 0x11) {
        IgnoreWallSplines = 1;
    }
    if (NewRayCast(start, movement, radius, 0)) {
        bolt->hit_platform = TerrainPlatId();
        bolt->impact_surface = NewRayCastGetImpactTerrainType();
        bolt->hit_normal = ShadNorm;
        hit = 1;
    } else {
        bolt->hit_platform = -1;
        bolt->impact_surface = -1;
        hit = 0;
    }
    bolt->ray_end = end;
    IgnoreWallSplines = 0;
    return hit;
}

static void GetBoltPoints(BOLT *bolt, NUVEC *points) {
    NUVEC offset;

    points[1] = bolt->position;
    if (!(bolt->flags & BOLT_SINGLE_POINT)) {
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = bolt->collision_radius + bolt->collision_radius;
        NuVecMtxRotate(&offset, &offset, &bolt->orientation);
        NuVecSub(&points[0], &bolt->position, &offset);
        NuVecAdd(&points[2], &bolt->position, &offset);
    }
}

/* Who shot down a part. */
static int GetBoltKillMode(BOLT *bolt) {
    if (bolt->owner) {
        if (bolt->owner->player_slot == 0) {
            return 4;
        }
        if (bolt->owner->player_slot == 1) {
            return 5;
        }
    }
    return 3;
}

extern "C" void BoltReflect(NUVEC *normal, NUVEC *incoming, NUVEC *out) {
    float twice_dot = ((normal->x * incoming->x + normal->z * incoming->z) + normal->y * incoming->y) * 2.0f;

    out->x = incoming->x - (normal->x * twice_dot);
    out->y = incoming->y - (normal->y * twice_dot);
    out->z = incoming->z - (normal->z * twice_dot);
}

static void VuMtxRotateZ(NUMTX *mtx, int angle) {
    float cosine = NU_COS_LUT(angle);
    float sine = NU_SIN_LUT(angle);
    float a = mtx->_00;
    float b = mtx->_10;
    float c = mtx->_20;
    float d = mtx->_30;

    mtx->_00 = a * cosine - mtx->_01 * sine;
    mtx->_01 = mtx->_01 * cosine + a * sine;
    mtx->_10 = b * cosine - mtx->_11 * sine;
    mtx->_11 = mtx->_11 * cosine + b * sine;
    mtx->_20 = c * cosine - mtx->_21 * sine;
    mtx->_21 = mtx->_21 * cosine + c * sine;
    mtx->_30 = d * cosine - mtx->_31 * sine;
    mtx->_31 = mtx->_31 * cosine + d * sine;
}

static void VuMtxRotateX(NUMTX *mtx, int angle) {
    float cosine = NU_COS_LUT(angle);
    float sine = NU_SIN_LUT(angle);
    float a = mtx->_01;
    float b = mtx->_11;
    float c = mtx->_21;
    float d = mtx->_31;

    mtx->_01 = a * cosine - mtx->_02 * sine;
    mtx->_02 = mtx->_02 * cosine + a * sine;
    mtx->_11 = b * cosine - mtx->_12 * sine;
    mtx->_12 = mtx->_12 * cosine + b * sine;
    mtx->_21 = c * cosine - mtx->_22 * sine;
    mtx->_22 = c * sine + mtx->_22 * cosine;
    mtx->_31 = d * cosine - mtx->_32 * sine;
    mtx->_32 = mtx->_32 * cosine + d * sine;
}

extern "C" void DrawBolts(void) {
    NUVEC scale = {0.0f, 0.0f, 0.0f};
    NUMTX mtx;
    NUMTX reflection;
    BOLT *bolt;
    BOLTTYPE *type;
    int drawn[2]; /* the object and its glow */
    int i;

    bolt = Bolt;
    for (i = 0; i < MAX_BOLTS; i++, bolt++) {
        if (!bolt->active) {
            continue;
        }
        type = GetBoltTypeByID(bolt->type_id, WORLD);
        mtx = bolt->effect_orientation;
        if (bolt->time < type->grow_time) {
            if (bolt->type_id == 0xe && bolt->owner) {
                float size = bolt->owner->bounds_radius + bolt->owner->bounds_radius;

                scale.x = scale.y = scale.z = (bolt->scale - size) * (bolt->time / type->grow_time) + size;
            } else {
                scale.y = bolt->time / type->grow_time * bolt->scale;
                if (bolt->flags & BOLT_SINGLE_POINT) {
                    scale.x = scale.z = scale.y;
                } else {
                    scale.x = scale.z = bolt->scale;
                }
            }
            NuMtxPreScale(&mtx, &scale);
        } else if (bolt->scale != 1.0f) {
            scale.x = scale.y = scale.z = bolt->scale;
            NuMtxPreScale(&mtx, &scale);
        }
        NuMtxTranslate(&mtx, &bolt->position);
        drawn[0] = NuSpecialExistsFn(&type->object_special) ? NuSpecialDrawAt(&type->object_special, &mtx) : 0;
        drawn[1] = NuSpecialExistsFn(&type->glow_special) ? NuSpecialDrawAt(&type->glow_special, &mtx) : 0;
        if (bolt->reflection_height != NO_TERRAIN && MatrixReflectionVU0_AXISY(&mtx, bolt->reflection_height, &reflection)) {
            if (NuSpecialExistsFn(&type->reflected_object_special)) {
                NuSpecialDrawAt(&type->reflected_object_special, &reflection);
            }
            if (NuSpecialExistsFn(&type->reflected_glow_special)) {
                NuSpecialDrawAt(&type->reflected_glow_special, &reflection);
            }
        }
        if (bolt->floor_height != NO_TERRAIN) {
            scale.x = scale.z = scale.y;
            NuMtxSetScale(&mtx, &scale);
            VuMtxRotateZ(&mtx, bolt->surface_z_rotation);
            VuMtxRotateX(&mtx, bolt->surface_x_rotation);
            mtx._30 = bolt->position.x;
            mtx._31 = bolt->floor_height + 0.005f;
            mtx._32 = bolt->position.z;
            NuSpecialDrawAt(&type->shadow_special, &mtx);
        }
        if (drawn[0] || drawn[1]) {
            bolt->drawn = 1;
        } else if (!Paused && bolt->drawn && !(bolt->flags & BOLT_KEEP_OFF_SCREEN)) {
            EndBolt(bolt, 0);
        }
    }
}

static void VuMtxSetRotationY(NUMTX *mtx, int angle) {
    float cosine = NU_COS_LUT(angle);
    float sine = NU_SIN_LUT(angle);

    mtx->_00 = cosine;
    mtx->_01 = 0.0f;
    mtx->_02 = -sine;
    mtx->_03 = 0.0f;
    mtx->_10 = numtx_identity._10;
    mtx->_11 = numtx_identity._11;
    mtx->_12 = numtx_identity._12;
    mtx->_13 = numtx_identity._13;
    mtx->_20 = sine;
    mtx->_21 = 0.0f;
    mtx->_22 = cosine;
    mtx->_23 = 0.0f;
    mtx->_30 = numtx_identity._30;
    mtx->_31 = numtx_identity._31;
    mtx->_32 = numtx_identity._32;
    mtx->_33 = numtx_identity._33;
}

extern "C" BOLT *FindIncomingBolt(GAMEOBJECT *object, int others_only, int mark_hit) {
    BOLT *bolt;
    BOLT *best;
    float best_distance;
    float distance;
    float radius;
    float range;
    int i;

    radius = object->bounds_half_height > object->bounds_radius ? object->bounds_half_height : object->bounds_radius;
    radius = radius * radius;
    bolt = Bolt;
    best = NULL;
    best_distance = 1.0e8f;
    for (i = 0; i < MAX_BOLTS; i++, bolt++) {
        if (!bolt->active) {
            continue;
        }
        if (others_only && bolt->owner && (bolt->owner->flags_1fc_word & APIOBJECT_FLAG_IN_USE) &&
            (bolt->owner->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) && !bolt->owner->dead && bolt->owner->player_index != -1) {
            continue;
        }
        range = bolt->speed * 0.5f;
        distance = NuVecDistSqr(&bolt->position, &object->collision_position, NULL);
        if (distance < range * range && LineIntersectSphere(&bolt->position, &bolt->direction, &object->collision_position, radius, NULL) &&
            distance < best_distance) {
            best = bolt;
            best_distance = distance;
        }
    }
    if (best && mark_hit) {
        radius = object->bounds_radius * 0.75f;
        if (LineIntersectCircle(&best->position, &best->direction, &object->collision_position, radius * radius)) {
            object->player.flags_e20 |= 0x8000;
        }
    }
    return best;
}

extern "C" void AddDeflectedBolt(BOLT *bolt, NUVEC *incoming, NUVEC *normal, unsigned char *processed) {
    NUVEC reflected;
    NUVEC position;
    NUMTX mtx;
    float offset;
    int index;
    int type_id;

    if (bolt->type_id == 0x1a) {
        return;
    }
    BoltReflect(normal, incoming, &reflected);
    NuVecNorm(&reflected, &reflected);
    FindAnglesXY(&reflected, NULL, NULL);
    if (bolt->impact_surface < 0 || bolt->impact_surface >= 32 || !(TerSurface[bolt->impact_surface].flags & TERSURFACE_BOLT_MIRROR)) {
        i_temp_xrot += 10922.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
        temp_yrot += 10922.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
    }
    MtxSetRotationXY(&mtx, i_temp_xrot, temp_yrot);
    type_id = bolt->type_id == 0xf ? 0x10 : bolt->type_id;
    position = bolt->position;
    offset = reflected.x * (bolt->ray_radius * 1.01f);
    position.x += offset;
    offset = reflected.y * (bolt->ray_radius * 1.01f);
    position.y += offset;
    offset = reflected.z * (bolt->ray_radius * 1.01f);
    position.z += offset;
    index = AddBolt(NULL, &position, &mtx, type_id, bolt->hit_flags);
    if (processed && index != -1) {
        processed[index] = 1;
    }
}

/* The platform that the bolt hit: a turret or an object of the Force. */
static int BoltHitPlat(BOLT *bolt, unsigned char *hit_flags) {
    BOLTTYPE *type;
    GIZTURRET *turret;
    GIZFORCE *force;
    GIZFORCEBLOWUP *blowup;

    type = GetBoltTypeByID(bolt->type_id, WORLD);
    PlayBoltHitSfx(bolt);
    turret = FindTurretPlatID(WORLD->turret_sys, bolt->hit_platform);
    if (turret) {
        if (WORLD->level_idx == 0x8c && bolt->owner && !bolt->owner->player.rider) {
            PlaySfx("BlastRic", &bolt->position);
            AddDeflectedBolt(bolt, &bolt->direction, &bolt->hit_normal, hit_flags);
            if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                NewRumble(bolt->owner->player.pad->bound_pad, 0.4f);
            }
            return 1;
        }
        HitTurret(WORLD->turret_sys, turret, &bolt->position, bolt->owner ? FindPlayerID(bolt->owner) : -1, type->damage);
        return 1;
    }
    force = FindForcePlatID(bolt->hit_platform);
    if (force) {
        if ((WORLD->level_idx == 0x33 || WORLD->level_idx == 0x34 || WORLD->level_idx == 0x35) &&
            NuSpecialGetVisibilityFn(&LevHSpecial[8]) &&
            (force == LevForceObj[0] || force == LevForceObj[1] || force == LevForceObj[2] || force == LevForceObj[3])) {
            return 0;
        }
        if (force->config->type == FORCE_TYPE_PUSH_BLOCK && !force->config->unknown_13) {
            KnockPushBlock(force, &bolt->hit_normal);
            return 1;
        }
        if (bolt->impact_surface != -1 && (TerSurface[bolt->impact_surface].flags & (TERSURFACE_BOLT_MIRROR | TERSURFACE_BOLT_DEFLECT))) {
            PlaySfx("BlastRic", &bolt->position);
            AddDeflectedBolt(bolt, &bolt->direction, &bolt->hit_normal, hit_flags);
            if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                NewRumble(bolt->owner->player.pad->bound_pad, 0.4f);
                HitForceJudder();
            }
        } else if (SmashForce(NULL, force, bolt, -1, type->damage, &blowup)) {
            if (bolt->owner) {
                NewRumble(bolt->owner->player.pad->bound_pad, 0.7f);
            }
        } else if (blowup && (g_unk006620bc || !blowup->unknown_55) && !(bolt->flags & BOLT_NO_RICOCHET)) {
            PlaySfx("BlastRic", &bolt->position);
            AddDeflectedBolt(bolt, &bolt->direction, &bolt->hit_normal, hit_flags);
        }
        return 1;
    }
    if (bolt->impact_surface != -1 && (TerSurface[bolt->impact_surface].flags & (TERSURFACE_BOLT_MIRROR | TERSURFACE_BOLT_DEFLECT))) {
        PlaySfx("BlastRic", &bolt->position);
        AddDeflectedBolt(bolt, &bolt->direction, &bolt->hit_normal, hit_flags);
        if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            NewRumble(bolt->owner->player.pad->bound_pad, 0.4f);
            HitForceJudder();
        }
    }
    return 0;
}

void updateBolt_PhotonTorpedo(BOLT *bolt) {
    if (bolt->owner && bolt->owner->player.torpedo) {
        HomeNearestTorpTarget(bolt, bolt->owner->player.torpedo);
        if (bolt->owner->player.torpedo->target) {
            NUVEC delta;

            NuVecSub(&delta, &bolt->owner->player.torpedo->target->position, &bolt->position);
            if (NuVecMagSqr(&delta) < bolt->owner->player.torpedo->target->radius) {
                EndBolt(bolt, 1);
            }
        }
    }
}

static int BoltHitSpinner(BOLT *bolt, unsigned char *processed) {
    GAMEOBJECT *owner;
    struct GIZSPINNER_s *spinner;
    int result;

    if ((bolt->impact_surface == 0x1e || bolt->impact_surface == 0x1f) && bolt->type_id != 0xe) {
        owner = bolt->owner;
        if (owner && owner->player_index != -1) {
            spinner = Spinner_Find(WORLD, &bolt->position, 0);
            if (spinner && !(((unsigned char *)spinner)[0x2c] & 8)) {
                result = Spinner_Spin(spinner, bolt->impact_surface);
                if ((result == 2 || result == 1) && processed) {
                    PlaySfx("BlastRic", &bolt->position);
                    AddDeflectedBolt(bolt, &bolt->velocity, &bolt->hit_normal, processed);
                }
                NewRumble(owner->player.pad->bound_pad, 0.5f);
                PlayBoltHitSfx(bolt);
                return 1;
            }
        }
    }
    return 0;
}

/* Gives its index in Bolt, or -1 when there is none or it hit something at once. */
extern "C" int AddBolt(GAMEOBJECT *owner, NUVEC *position, NUMTX *mtx, int type_id, int hit_flags) {
    NUVEC old_points[3];
    NUVEC points[3];
    NUVEC start;
    NUVEC movement;
    NUVEC back;
    BOLTTYPE *type;
    BOLT *bolt;
    float forward_speed;
    float distance;
    float radius;
    float reach;
    float time;
    unsigned int flags;
    int sfx;
    int index;
    int tries;

    type = GetBoltTypeByID(type_id, WORLD);
    index = -1;
    g_unk03737330 = -1;
    if (type && NuSpecialExistsFn(&type->object_special)) {
        tries = 0;
        while (Bolt[g_unk00660c40].active && (Bolt[g_unk00660c40].flags & BOLT_KEEP) && tries < MAX_BOLTS) {
            if (++g_unk00660c40 == MAX_BOLTS) {
                g_unk00660c40 = 0;
            }
            tries++;
        }
        if (tries != MAX_BOLTS) {
            index = g_unk00660c40;
            bolt = &Bolt[g_unk00660c40];
            if (bolt->active) {
                GetBoltPoints(bolt, old_points);
                BoltDebris(bolt, old_points, -1, NULL);
            }
            bolt->type_id = type_id;
            bolt->speed = type->speed;
            bolt->lifetime = type->lifetime;
            bolt->acceleration_y = type->acceleration_y;
            bolt->radius = type->radius;
            bolt->scale = type->scale;
            bolt->unknown_f4 = type->object_id;
            bolt->hit_debris = type->debris_id;
            if (bolt->type_id == 0xe && owner) {
                bolt->scale = owner->bounds_radius + owner->bounds_radius;
                bolt->speed *= g_unk0064e53c;
            }
            if (hit_flags) {
                bolt->hit_flags = hit_flags;
            } else {
                bolt->hit_flags = ObjHitObj_Flags(owner);
            }
            bolt->hit_flags |= 0x80;
            flags = type->flags;
            if (owner) {
                if (owner->player_controlled) {
                    flags |= 0x15;
                }
                if ((owner->character_data->model_flags & CHARACTER_MODEL_MINIKIT) ||
                    (owner->player_controlled && (owner->character_data->model_flags & CHARACTER_MODEL_VEHICLE)) ||
                    (WORLD->level_idx == 0x8c && owner->id == 0x19)) {
                    if (!g_unk00660c48) {
                        forward_speed = owner->facing_direction.x * owner->velocity.x + owner->facing_direction.z * owner->velocity.z;
                        if (forward_speed < 0.0f) {
                            forward_speed = 0.0f;
                        }
                        bolt->speed += forward_speed;
                    }
                }
                if (owner->player.rider) {
                    flags |= 0x20000;
                }
            }
            if (type_id == 0xe || type_id == 0x1b || type_id == 0x1c) {
                sfx = GetSfxId("XWing_Torpedo");
            } else if (owner) {
                sfx = owner->character_data->game_character->sfx_shoot;
            } else {
                sfx = -1;
            }
            if (sfx == -1) {
                sfx = GetSfxId(type->sfx_name);
            }
            g_unk03737330 = sfx;
            if (!BoltNoSfx && sfx != -1) {
                PlaySfxById(sfx, position);
            }
            g_unk03737340 = *position;
            bolt->owner = owner;
            bolt->position = *position;
            bolt->previous_position = bolt->position;
            bolt->time = 0.0f;
            bolt->flags = flags;
            bolt->active = 1;
            bolt->drawn = 0;
            bolt->hit_platform = -1;
            bolt->deflected_by = -1;
            bolt->floor_height = NO_TERRAIN;
            bolt->reflection_height = NO_TERRAIN;
            if (owner) {
                if (owner->floor_height != NO_TERRAIN) {
                    bolt->floor_height = owner->floor_height;
                    bolt->surface_x_rotation = owner->shadow_pitch;
                    bolt->surface_z_rotation = owner->shadow_roll;
                }
                if (owner->reflection_height != NO_TERRAIN && owner->reflection_enabled == 2) {
                    bolt->reflection_height = owner->reflection_height;
                }
            }
            if (bolt->flags & BOLT_SINGLE_POINT) {
                bolt->collision_radius = bolt->radius;
            } else {
                bolt->collision_radius = bolt->radius * (1.0f / 3.0f);
            }
            bolt->radius *= bolt->scale;
            bolt->collision_radius *= bolt->scale;
            if (type_id == 0xe && owner->player.torpedo) {
                bolt->velocity.x = bolt->velocity.y = bolt->velocity.z = 0.0f;
                HomeNearestTorpTarget(bolt, owner->player.torpedo);
            } else {
                bolt->velocity.x = bolt->velocity.y = 0.0f;
                bolt->velocity.z = bolt->speed;
            }
            NuMtxSetRotationX(&bolt->effect_orientation, 0x4000);
            bolt->orientation = *mtx;
            NuVecMtxRotate(&bolt->velocity, &bolt->velocity, &bolt->orientation);
            NuVecNorm(&bolt->direction, &bolt->velocity);
            if (bolt->flags & BOLT_ORIENTATE) {
                OrientateBolt(bolt);
            } else {
                NuMtxMulR(&bolt->effect_orientation, &bolt->effect_orientation, &bolt->orientation);
            }
            points[1] = bolt->position;
            if (!(bolt->flags & BOLT_SINGLE_POINT)) {
                NUVEC offset;

                offset.x = offset.y = 0.0f;
                offset.z = bolt->collision_radius + bolt->collision_radius;
                NuVecMtxRotate(&offset, &offset, &bolt->orientation);
                NuVecSub(&points[0], &bolt->position, &offset);
                NuVecAdd(&points[2], &bolt->position, &offset);
            }
            bolt->bounds_min.x = bolt->position.x - bolt->radius;
            bolt->bounds_min.y = bolt->position.y - bolt->radius;
            bolt->bounds_min.z = bolt->position.z - bolt->radius;
            bolt->bounds_max.x = bolt->position.x + bolt->radius;
            bolt->bounds_max.y = bolt->position.y + bolt->radius;
            bolt->bounds_max.z = bolt->position.z + bolt->radius;
            distance = bolt->lifetime * bolt->speed;
            NuVecScale(&movement, &bolt->direction, bolt->speed * BOLT_RAY_TIME);
            if (bolt->acceleration_y != 0.0f) {
                movement.y = bolt->acceleration_y * (0.5f * BOLT_RAY_TIME * BOLT_RAY_TIME) + bolt->velocity.y * BOLT_RAY_TIME;
            }
            if (owner) {
                if ((owner->character_data->model_flags & CHARACTER_MODEL_VEHICLE) ||
                    (owner->character_data->game_character->flags & CHARACTER_GAME_DONT_MOVE)) {
                    reach = owner->collision_radius;
                } else {
                    reach = owner->collision_radius * 3.0f;
                }
            } else {
                reach = 0.01f;
            }
            NuVecScale(&back, &bolt->direction, reach);
            NuVecSub(&start, &bolt->position, &back);
            NuVecAdd(&movement, &movement, &back);
            radius = bolt->collision_radius;
            bolt->ray_radius = radius;
            bolt->ray_time = BOLT_RAY_TIME;
            if (!(bolt->flags & BOLT_NO_TERRAIN) && BoltRayCast(bolt, &start, &movement, radius)) {
                time = bolt->lifetime * (reach / distance);
                bolt->lifetime = time + bolt->ray_time;
                bolt->lifetime = NewRayCastGetTOFI() * bolt->lifetime - time;
                if (bolt->lifetime <= 0.0f) {
                    NuVecAdd(&start, &start, &movement);
                    AddGameDebris(WORLD->game_debris_sys, bolt->hit_debris, &start);
                    AddGameDebris(WORLD->game_debris_sys, bolt->hit_debris, &bolt->position);
                    EndBolt(bolt, 1);
                    if (!(bolt->flags & BOLT_NO_COLLIDE) &&
                        !BoltHitGameObjects(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL)) {
                        if (!(((bolt->flags & 9) || (bolt->owner && bolt->owner->can_shoot_obstructions)) &&
                              (BoltHitSpinner(bolt, NULL) || (bolt->hit_platform != -1 && BoltHitPlat(bolt, NULL)) ||
                               BoltHitForce(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL) ||
                               BoltHitParts(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius,
                                            GetBoltKillMode(bolt)))) &&
                            !(WORLD->minikit_stands &&
                              BoltHitMiniKits(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL))) {
                            PlayBoltHitSfx(bolt);
                        }
                        if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                            AlertSurroundingCreatures(bolt->owner, &bolt->position);
                        }
                    }
                    return -1;
                }
            }
            g_unk00660c40 = (g_unk00660c40 + 1) % MAX_BOLTS;
        }
    }
    BoltNoSfx = 0;
    g_unk00660c48 = 0;
    return index;
}

extern "C" void UpdateBolts(void) {
    NUVEC normal = v010;
    unsigned char processed[MAX_BOLTS];
    unsigned char hit_info[4];
    NUVEC reflected;
    NUVEC movement;
    NUVEC points[3];
    NUVEC offset;
    BOLT *bolt;
    float height;
    int surface;
    int bounced;
    int ricochet;
    int hit;
    int effect;
    int i;
    GAMEOBJECT *object;
    int j;
    int reason;

    memset(processed, 0, sizeof(processed));
    bolt = Bolt;
    for (i = 0; i < MAX_BOLTS; bolt++, i++) {
        if (!bolt->active || processed[i]) {
            continue;
        }
        if (!(bolt->flags & BOLT_NO_TERRAIN)) {
            bolt->ray_time -= FRAMETIME;
            if (bolt->ray_time <= 0.0f) {
                NuVecScale(&movement, &bolt->direction, bolt->speed * BOLT_RAY_TIME);
                bolt->ray_time = BOLT_RAY_TIME;
                if (bolt->acceleration_y != 0.0f) {
                    movement.y = bolt->velocity.y * BOLT_RAY_TIME + bolt->acceleration_y * (0.5f * BOLT_RAY_TIME * BOLT_RAY_TIME);
                }
                NuVecAdd(&offset, &bolt->position, &movement);
                NuVecSub(&movement, &offset, &bolt->ray_end);
                if (BoltRayCast(bolt, &bolt->ray_end, &movement, bolt->ray_radius)) {
                    NewRayCastGetImpactNormal(&normal);
                    NewTerrHitInfo(hit_info);
                    if (bolt->type_id == 0xe && bolt->owner->player.torpedo && bolt->owner->player.torpedo->target) {
                        Torpedo_InitRicochet(bolt, bolt->owner->player.torpedo, normal);
                    }
                    bolt->lifetime = NewRayCastGetTOFI() * bolt->ray_time + bolt->time;
                }
                bolt->reflection_height = NO_TERRAIN;
                height = GameShadow(NULL, &bolt->position, 5.0f, -1);
                if (height != NO_TERRAIN) {
                    if (NuSpecialExistsFn(&GetBoltTypeByID(bolt->type_id, WORLD)->shadow_special)) {
                        bolt->floor_height = height;
                        FindAnglesZX(&ShadNorm, &bolt->surface_x_rotation, &bolt->surface_z_rotation);
                    }
                    surface = ShadowInfo();
                    if (surface >= 0 && surface < 32 && (TerSurface[surface].flags & TERSURFACE_REFLECTIVE)) {
                        bolt->reflection_height = height;
                    } else if (NewShadowOnPlatform() != -1.0f) {
                        bolt->reflection_height = FindReflectionNoPlatforms(&bolt->position);
                    }
                }
            }
        }
        bolt->time += FRAMETIME;
        if (bolt->type_id == 0xe) {
            updateBolt_PhotonTorpedo(bolt);
        }
        if (bolt->acceleration_y != 0.0f) {
            bolt->velocity.y += FRAMETIME * bolt->acceleration_y;
            bolt->speed = NuVecMag(&bolt->velocity);
            NuVecNorm(&bolt->direction, &bolt->velocity);
            if (bolt->flags & BOLT_ORIENTATE) {
                OrientateBolt(bolt);
            }
        }
        bolt->position.x += FRAMETIME * bolt->velocity.x;
        bolt->position.y += FRAMETIME * bolt->velocity.y;
        bolt->position.z += FRAMETIME * bolt->velocity.z;
        points[1] = bolt->position;
        if (!(bolt->flags & BOLT_SINGLE_POINT)) {
            offset.x = offset.y = 0.0f;
            offset.z = bolt->collision_radius + bolt->collision_radius;
            NuVecMtxRotate(&offset, &offset, &bolt->orientation);
            NuVecSub(&points[0], &bolt->position, &offset);
            NuVecAdd(&points[2], &bolt->position, &offset);
        }
        bolt->bounds_min.x = bolt->position.x - bolt->radius;
        bolt->bounds_min.y = bolt->position.y - bolt->radius;
        bolt->bounds_min.z = bolt->position.z - bolt->radius;
        bolt->bounds_max.x = bolt->position.x + bolt->radius;
        bolt->bounds_max.y = bolt->position.y + bolt->radius;
        bolt->bounds_max.z = bolt->position.z + bolt->radius;
        if (bolt->time >= bolt->lifetime) {
            if (bolt->type_id == 0xe && bolt->owner->player.torpedo && (bolt->owner->player.torpedo->flags & TORPEDO_RICOCHET)) {
                if (!BoltHitGameObjects(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL)) {
                    Torpedo_Ricochet(bolt, bolt->owner->player.torpedo);
                }
                continue;
            }
            ricochet = bounced = 0;
            if (BoltHitSpinner(bolt, processed)) {
                BoltDebris(bolt, points, -1, NULL);
            } else if (bolt->impact_surface != -1) {
                BoltReflect(&bolt->hit_normal, &bolt->velocity, &reflected);
                NuVecScale(&reflected, &reflected, 0.2f);
                BoltDebris(bolt, points, -1, &reflected);
                ricochet = bounced = 1;
            } else {
                BoltDebris(bolt, points, -1, NULL);
            }
            EndBolt(bolt, 1);
            if ((bolt->flags & BOLT_NO_COLLIDE) ||
                BoltHitGameObjects(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL)) {
                continue;
            }
            hit = 0;
            if ((bolt->flags & 9) || (bolt->owner && bolt->owner->can_shoot_obstructions)) {
                if (bolt->hit_platform != -1) {
                    BoltHitPlat(bolt, NULL);
                    hit = 1;
                } else if (BoltHitForce(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL) ||
                           BoltHitParts(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius,
                                        GetBoltKillMode(bolt))) {
                    hit = 1;
                }
            } else if (ricochet && bolt->hit_platform != -1 && bolt->impact_surface != -1 &&
                       (TerSurface[bolt->impact_surface].flags & TERSURFACE_BOLT_DEFLECT)) {
                PlaySfx("BlastRic", &bolt->position);
                AddDeflectedBolt(bolt, &bolt->direction, &bolt->hit_normal, processed);
            }
            if (!hit && !(WORLD->minikit_stands &&
                          BoltHitMiniKits(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, NULL))) {
                if (bounced && bolt->impact_surface >= 0 && bolt->impact_surface < 32 &&
                    (TerSurface[bolt->impact_surface].flags & TERSURFACE_BOLT_MIRROR) && !(bolt->flags & BOLT_NO_RICOCHET)) {
                    AddDeflectedBolt(bolt, &bolt->velocity, &bolt->hit_normal, processed);
                    PlaySfx("BlastRic", &bolt->position);
                } else if (!(bolt->flags & BOLT_NO_HIT_SFX)) {
                    PlayBoltHitSfx(bolt);
                }
            }
            if (bolt->owner && (bolt->owner->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                AlertSurroundingCreatures(bolt->owner, &bolt->position);
            }
        } else {
            if (!(bolt->flags & BOLT_NO_COLLIDE)) {
                object = Obj;
                for (j = 0; j < HIGHGAMEOBJECT; j++, object++) {
                    if (!(object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) ||
                        object->dead) {
                        continue;
                    }
                    if (object == bolt->owner || (object->player.flags_e20 & 0x40)) {
                        continue;
                    }
                    if (bolt->owner && bolt->owner->player.rider && object == bolt->owner->player.rider) {
                        continue;
                    }
                    if ((bolt->flags & BOLT_CAN_ONLY_HIT_PLAYERS) && object->player_index == -1 &&
                        (!object->player.rider || object->player.rider->player_index == -1)) {
                        continue;
                    }
                    if (CInfo[object->player.character_context].flags & 0x80) {
                        continue;
                    }
                    if (object->player.character_context == 0 && (object->player.flags_e20 & 0x1000)) {
                        continue;
                    }
                    if (VehicleArea && !BonusArea && bolt->owner && bolt->owner->player_index != -1 && object->player_index != -1) {
                        continue;
                    }
                    if (object->character_data->game_character->flags & CHARACTER_GAME_GHOST) {
                        continue;
                    }
                    if (object->collision_max.x < bolt->bounds_min.x || object->collision_min.x > bolt->bounds_max.x ||
                        object->collision_max.z < bolt->bounds_min.z || object->collision_min.z > bolt->bounds_max.z ||
                        object->collision_max.y < bolt->bounds_min.y || object->collision_min.y > bolt->bounds_max.y) {
                        continue;
                    }
                    if (BoltHitGameObject(bolt, object, points, bolt->collision_radius, processed)) {
                        goto next;
                    }
                }
                if ((bolt->flags & 9) || (bolt->owner && bolt->owner->can_shoot_obstructions)) {
                    if (BoltHitForce(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, processed)) {
                        continue;
                    }
                    if (bolt->owner && bolt->owner->player_slot == 0) {
                        reason = 4;
                    } else if (bolt->owner && bolt->owner->player_slot == 1) {
                        reason = 5;
                    } else {
                        reason = 3;
                    }
                    if (BoltHitParts(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, reason)) {
                        continue;
                    }
                }
                if (WORLD->minikit_stands &&
                    BoltHitMiniKits(bolt, points, &bolt->bounds_min, &bolt->bounds_max, bolt->collision_radius, processed)) {
                    continue;
                }
            }
            if (bolt->type_id == 0x11) {
                effect = WORLD->game_debris_sys->entries[0x52].effect;
                if (effect != -1) {
                    AddVariableShotDebrisEffectTimed1(effect, &bolt->position, 60, FRAMETIME, 0, 0, NULL);
                }
            }
        }
    next:;
    }
}

/* mode 1 leaves out its second gun, 2 the first. */
extern "C" void ShootBolt(GAMEOBJECT *object, int type_id, int mode) {
    i16 sfx_ids[8];
    NUVEC sfx_positions[8];
    NUMTX mtx;
    int bolts[5];
    NUVEC direction;
    NUVEC target;
    NUVEC origin;
    NUVEC velocity;
    NUVEC aim_position;
    BOLTTYPE *type;
    BOLT *bolt;
    NUVEC *position;
    NUVEC *center;
    NUVEC *aim;
    NUVEC *target_velocity;
    float speed;
    float lifetime;
    float distance;
    int unused_slot;
    int bolt_count;
    int sfx_count;
    int fired;
    int joint;
    int slot;
    int i;
    u16 angle;
    u16 pitch;

    bolt_count = 0;
    fired = 0;
    unused_slot = -1;
    type = GetBoltTypeByID(type_id, WORLD);
    speed = type->speed;
    lifetime = type->lifetime;
    sfx_count = 0;
    target = object->player.attack_target_position;
    GetFireOrigin(object, &origin, type_id);
    angle = GetShootDirection(object);
    if (object->player.context_animation == 0x5d) {
        angle += 0x4000;
    } else if (object->player.context_animation == 0x5c) {
        angle += 0xc000;
    } else if (object->player.context_animation == 0x5e) {
        angle += 0x8000;
    }
    if (object->player.flags_e20 & 0x2000) {
        if (!(object->portal_flags & 0x1000) && !object->aim_target && object->player_index != -1 &&
            (object->player.attack_target_velocity.x != 0.0f || object->player.attack_target_velocity.y != 0.0f ||
             object->player.attack_target_velocity.z != 0.0f)) {
            distance = lifetime * speed;
            NuVecSub(&aim_position, &target, &origin);
            NuVecNorm(&aim_position, &aim_position);
            NuVecScale(&aim_position, &aim_position, distance);
            NuVecAdd(&target, &origin, &aim_position);
        } else {
            distance = NuVecDist(&origin, &target, NULL);
        }
    } else {
        distance = 0.0f;
    }
    aim = NULL;
    center = NULL;
    target_velocity = NULL;
    if (object->portal_flags & 0x1000) {
        aim = center = &object->script_target_position;
        if (!(object->portal_flags & 0x2000) && object->engage_predictive) {
            NuVecSub(&velocity, center, &object->previous_script_target_position);
            NuVecScale(&velocity, &velocity, 1.0f / FRAMETIME);
            target_velocity = &velocity;
        }
    } else if (object->aim_target) {
        target_velocity = &object->aim_target->velocity;
        center = &object->aim_target->collision_position;
        if (!(object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) && (object->flags_1f8 & APIOBJECT_SIDE_BADDIE)) {
            aim_position = *center;
            aim_position.y += TargetPosYAdjust(object->aim_target);
            aim = &aim_position;
        } else {
            aim = center;
        }
    } else if (object->player.flags_e20 & 0x2000) {
        aim = center = &target;
    }
    if (object->id == 0xa0 || object->id == 0x8e || object->id == 0xe1) {
        unused_slot = object->player.unknown_699[0];
    }
    for (slot = 0; slot < 5; slot++) {
        if (mode == 1) {
            if (slot == 1) {
                continue;
            }
        } else if (mode == 2) {
            if (slot == 0) {
                continue;
            }
        }
        if (slot == unused_slot) {
            continue;
        }
        switch (object->id) {
            case 0x1f:
            case 0x25:
            case 0x26:
            case 0x6b:
            case 0x86:
            case 0x8f:
                if (object->player.unknown_699[0] == 0 && (slot == 0 || slot == 2)) {
                    continue;
                }
                if (object->player.unknown_699[0] == 1 && (slot == 1 || slot == 3)) {
                    continue;
                }
                break;
            case 0x21:
            case 0x24:
                if (slot != object->player.unknown_699[0]) {
                    continue;
                }
                break;
        }
        if (slot == 4) {
            if (fired) {
                break;
            }
            position = &origin;
        } else {
            if (!object->model_draw_result) {
                continue;
            }
            joint = object->character_data->game_character->weapon_shoot_joints[slot];
            if (joint == -1 || !object->character_model->points_of_interest[joint]) {
                joint = object->character_data->game_character->weapon_joints[slot];
            }
            if (joint == -1 || !object->character_model->points_of_interest[joint]) {
                continue;
            }
            position = (NUVEC *)&object->player.locator_matrices[joint]._30;
            fired = 1;
            if (!position) {
                continue;
            }
        }
        if (type_id == 0x18 || type_id == 0x19 || type_id == 0x1a || type_id == 0x1b || type_id == 0x1c) {
            pitch = type_id != 0x1a ? -0xe38 : -0x71c;
            if (aim) {
                angle = NuAtan2D(aim->x - position->x, aim->z - position->z);
            }
            MtxSetRotationXY(&mtx, pitch, angle);
        } else if (aim) {
            if (target_velocity && object->engage_predictive) {
                CalculateInterceptVector(position, center, target_velocity, speed, &direction, NULL);
            } else {
                NuVecSub(&direction, aim, position);
            }
            FindAnglesXY(&direction, NULL, NULL);
            MtxSetRotationXY(&mtx, temp_zrot, temp_yrot);
        } else {
            VuMtxSetRotationY(&mtx, angle);
        }
        BoltNoSfx = 1;
        bolts[bolt_count++] = AddBolt(object, position, &mtx, type_id, 0);
        if (g_unk03737330 != -1 && sfx_count < 8) {
            sfx_ids[sfx_count] = g_unk03737330;
            sfx_positions[sfx_count] = g_unk03737340;
            sfx_count++;
        }
    }
    object->player.flags_e20 |= 0x4000000;
    if (sfx_count > 0) {
        i = sfx_count > 1 ? qrand() / (0xffff / sfx_count + 1) : 0;
        PlaySfxById(sfx_ids[i], &sfx_positions[i]);
    }
    if ((object->player.flags_e20 & 0x2000) && bolt_count > 1) {
        for (i = 0; i < bolt_count; i++) {
            bolt = &Bolt[bolts[i]];
            lifetime = NuFdiv(distance, bolt->speed * bolt->lifetime) * type->lifetime;
            if (lifetime < bolt->lifetime) {
                bolt->lifetime = lifetime;
            }
        }
    }
}
