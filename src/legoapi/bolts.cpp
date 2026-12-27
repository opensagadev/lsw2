// from saga-pc src/legoapi/bolts.cpp
#include "legoapi/bolts.h"
#include "legoapi/world.h"
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/characters.h"
#include "legoapi/gamepads.h"
#include "legoapi/parts.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}

#include <string.h>

#define NO_TERRAIN 2000000.0f

struct GIZSPINNER_s;

extern "C" {
    extern int Paused;
    extern NUVEC ShadNorm;
    extern int g_unk00683c5c;
    extern int g_unk0370fe04;
    extern u16 g_unk0370fe0c;
    extern PLAYERCHARACTERCONFIG g_unk037135c0[];

    int qrand(void);
    void PlaySfx(char *name, NUVEC *position);
    void FindAnglesXY(NUVEC *direction, u16 *x_rotation, u16 *y_rotation);
    int LineIntersectSphere(NUVEC *origin, NUVEC *direction, NUVEC *center, float radius_squared, float *distance_squared);
    int LineIntersectCircle(NUVEC *origin, NUVEC *direction, NUVEC *center, float radius_squared);
    int SphereSphereOverlapScaleY(NUVEC *position_a, float radius_a, float y_radius_a, NUVEC *position_b, float radius_b, float y_radius_b);
    int AddGameDebris(struct APIDEBRISSYS *system, int type, NUVEC *position);
    void AddPartDebris(struct partdebrissys_s *system, int type, NUVEC *position);
    void ThermalDetonate(NUVEC *position);
    int TerrainPlatId(void);
    struct GIZSPINNER_s *Spinner_Find(WORLDINFO *world, NUVEC *position, int);
    int Spinner_Spin(struct GIZSPINNER_s *spinner, int surface);
    int FUN_00434c10(GAMEOBJECT *owner, NUVEC *points, int count, float radius, NUVEC *minimum, NUVEC *maximum, BOLT *bolt, int how,
                     unsigned char *hit_flags);
    int MatrixReflectionVU0_AXISY(NUMTX *mtx, float height, NUMTX *reflection);
}

static int g_unk00660c40;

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
    memset(g_unk03737360, 0, sizeof(g_unk03737360));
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
    BOLT *bolt = g_unk03737360;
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
        hit = FUN_00434c10(bolt->owner, hit_points, count, radius, minimum, maximum, bolt, 5, hit_flags);
    } else {
        hit = FUN_00434c10(bolt->owner, hit_points, count, radius, minimum, maximum, bolt, 1, hit_flags);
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
        g_unk00683c5c = 1;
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
    g_unk00683c5c = 0;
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

    out->x = incoming->x - normal->x * twice_dot;
    out->y = incoming->y - normal->y * twice_dot;
    out->z = incoming->z - normal->z * twice_dot;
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
    int glow_drawn;
    int object_drawn;
    int i;

    bolt = g_unk03737360;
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
        object_drawn = NuSpecialExistsFn(&type->object_special) ? NuSpecialDrawAt(&type->object_special, &mtx) : 0;
        glow_drawn = NuSpecialExistsFn(&type->glow_special) ? NuSpecialDrawAt(&type->glow_special, &mtx) : 0;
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
        if (object_drawn || glow_drawn) {
            bolt->drawn = 1;
        } else if (!Paused && bolt->drawn && !(bolt->flags & BOLT_KEEP_OFF_SCREEN)) {
            EndBolt(bolt, 0);
        }
    }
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
    bolt = g_unk03737360;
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
        g_unk0370fe04 += 10922.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
        g_unk0370fe0c += 10922.0f * (qrand() * (1.0f / 65535.0f)) - 5461.0f;
    }
    MtxSetRotationXY(&mtx, g_unk0370fe04, g_unk0370fe0c);
    type_id = bolt->type_id == 0xf ? 0x10 : bolt->type_id;
    offset = bolt->ray_radius * 1.01f;
    position = bolt->position;
    position.x += reflected.x * offset;
    position.y += reflected.y * offset;
    position.z += reflected.z * offset;
    index = AddBolt(NULL, &position, &mtx, type_id, bolt->hit_flags);
    if (processed && index != -1) {
        processed[index] = 1;
    }
}

void updateBolt_PhotonTorpedo(BOLT *bolt) {
    NUVEC delta;

    if (bolt->owner && bolt->owner->player.torpedo) {
        HomeNearestTorpTarget(bolt, bolt->owner->player.torpedo);
        if (bolt->owner->player.torpedo->target) {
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

/* The part of UpdateBolts that gives the functions above their callers. */
extern "C" void Unk_InlineUser_00404630(BOLT *bolt, NUVEC *points, NUVEC *movement, float radius, unsigned char *processed) {
    if (bolt->flags & 0x1000) {
        OrientateBolt(bolt);
    }
    GetBoltPoints(bolt, points);
    if (BoltHitForce(bolt, points, &bolt->bounds_min, &bolt->bounds_max, radius, processed)) {
        return;
    }
    if (BoltHitParts(bolt, points, &bolt->bounds_min, &bolt->bounds_max, radius, GetBoltKillMode(bolt))) {
        return;
    }
    if (BoltRayCast(bolt, &bolt->previous_position, movement, bolt->ray_radius) && BoltHitSpinner(bolt, processed)) {
        EndBolt(bolt, 1);
    }
}
