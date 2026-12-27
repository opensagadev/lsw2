// from saga-pc src/legogame/gizforce.cpp
extern "C" {
#include <stdio.h>
#include <string.h>
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/effects/objects/part.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/utilities.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvu0.h"
}
#include "legoapi/bolts.h"
#include "legoapi/cheats.h"
#include "legoapi/explosions.h"
#include "legoapi/fx.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/gizturret.h"
#include "legoapi/minikits.h"
#include "legoapi/obstacles.h"
#include "legoapi/parts.h"
#include "legoapi/pushblocks.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/game_deb.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/levels.h"
#include "legogame/move.h"
#include "legogame/players.h"

#define MAX_FORCES 384
#define MAX_FORCE_STACKS 8
#define MAX_FORCE_GROUPS 192

extern "C" {
    extern float Fade;
    extern int BlowUpMiniKitArea;
    extern unsigned char *RoomVisible;
    extern NUHSPECIAL LevHSpecial[];
    extern u64 g_unk037076c0[6]; /* a bit for each force object that has given its pickups */
    extern u16 g_unk03710b32[];  /* by level, a bit for each minikit piece */

    void FUN_0042dde0(WORLDINFO *world);
    void FUN_0042d890(char *file, WORLDINFO *world);
    void CheckOverflow(WORLDINFO *world);
    void MakePartVector(NUVEC *result, NUVEC *momentum, float scale);
    int Draw3DObject(int object, NUVEC *position, u16 x_rotation, u16 y_rotation, u16 z_rotation, float x_scale, float y_scale,
                     float z_scale, int order);
    void PushAway(NUVEC *position, float radius, NUVEC *minimum, NUVEC *maximum, GAMEOBJECT *object, GAMEOBJECT *excluded,
                  float speed_multiplier, int flags);
    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    void EndForce(GAMEOBJECT *object, int unknown);
    void ForceGlowCentreAndRadius(void *glow, GAMEOBJECT *object, NUVEC *centre, float *radius);
    void MosEisley_BlownUpBlowUp(BLOWNUP *blown_up);
    void FUN_00466b40(GAMEOBJECT *object);
    int FindPlayerID(GAMEOBJECT *object);
    void NewBuzz(void *pad, float duration);
}
void EvalAnim2(NUHSPECIAL *special, float frame);
void Tatooine_BlownUpBlowUp(BLOWNUP *blown_up);

int g_unk037122a0;
GIZFORCE *g_unk03711540[MAX_FORCES];  /* what DrawForceImHere looks at */
static int g_unk037128c0[MAX_FORCES]; /* its sound has been played */
static int g_unk037122c0[MAX_FORCES]; /* the same for the groups */
static int g_unk03711b60[MAX_FORCES];

static inline void AngVecSet(NUANGVEC *angles, int x, int y, int z) {
    angles->x = x;
    angles->y = y;
    angles->z = z;
}

void PlayAnim(NUINSTANIM *animation, float *playback, float speed, int forwards) {
    float start;
    float end;
    float step;

    if (ExtrasCheats[8].on) {
        end = 3.0f;
        start = -3.0f;
        step = speed * 3.0f;
    } else {
        end = 1.0f;
        start = -1.0f;
        step = speed;
    }
    animation->playing = 1;
    if (speed >= 0.0f) {
        *playback = SeekLinearF(*playback, forwards ? end : start, step);
    }
    animation->tfactor = animation->fparam1 * *playback;
}

extern "C" void InitForceOnScreenTab(void) {
    GIZFORCE *force;
    int i;

    if (WORLD->unknown_7e8 != 0) {
        return;
    }
    g_unk037122a0 = 0;
    force = WORLD->forces;
    for (i = 0; i < WORLD->force_count; i++, force++) {
        if (RoomVisible[force->room] && (force->visible || force->config->type == 0x2000)) {
            g_unk03711540[g_unk037122a0] = force;
            g_unk037122a0++;
        }
    }
}

extern "C" void LoadForceFile(WORLDINFO *world) {
    char file[0x100];
    int i;

    memset(world->unknown_818, 0, sizeof(world->unknown_818));
    world->unknown_848 = 0;
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->force_configs = (GIZFORCE_CONFIG *)world->giz_buffer.voidptr;
    world->giz_buffer.intaddr += MAX_FORCES * sizeof(GIZFORCE_CONFIG);
    FUN_0042dde0(world);
    world->force_reflection_count = 0;
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    sprintf(file, "%s.for", world->config_file);
    if (NuFileExists(file)) {
        FUN_0042d890(file, world);
    }
    for (i = 0; i < world->force_count; i++) {
        if (world->forces[i].config->reflected) {
            world->force_reflection_count++;
        }
    }
}

extern "C" void AddForcePickups(GIZFORCE *force, int player, NUVEC *position) {
    int coins;
    int hearts;

    if (BlowUpMiniKitArea != 0 && (g_unk037076c0[force->index / 64] & ((u64)1 << (force->index & 63))) != 0) {
        return;
    }
    if (force->unknown_00_3) {
        return;
    }
    coins = force->config->coin_count * force->config->coin_score;
    if (coins > 0 || force->config->heart_count > 0) {
        hearts = ReleaseHearts();
        AddPickups(coins, hearts, 0, position != NULL ? position : &force->position, &force->config->pickup_direction, 5.0f, player,
                   force->config->pickup_scale, 2000000.0f, NULL, force->config->fixed_pickups, WORLD->area_index == 0x1b);
    }
    force->unknown_00_3 = 1;
}

extern "C" char *GetObjShadowName(char *shadow_name, char *name, char *suffix) {
    if (shadow_name != NULL && name != NULL && suffix != NULL) {
        NuStrCpy(shadow_name, name);
        NuStrCat(shadow_name, suffix);
        return shadow_name;
    }
    return NULL;
}

char *GetObjDecalName(char *decal_name, char *name) {
    char suffix[] = "_decal";

    if (decal_name != NULL && name != NULL) {
        NuStrCpy(decal_name, name);
        NuStrCat(decal_name, suffix);
        return decal_name;
    }
    return NULL;
}

extern "C" void InitForceBuffers(WORLDINFO *world) {
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->forces = (GIZFORCE *)world->giz_buffer.voidptr;
    world->giz_buffer.intaddr += MAX_FORCES * sizeof(GIZFORCE);
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->force_stacks = (GIZFORCESTACK *)world->giz_buffer.voidptr;
    world->giz_buffer.intaddr += MAX_FORCE_STACKS * sizeof(GIZFORCESTACK);
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->force_groups = (GIZFORCEGROUP *)world->giz_buffer.voidptr;
    world->giz_buffer.intaddr += MAX_FORCE_GROUPS * sizeof(GIZFORCEGROUP);
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->twin_forces = (GIZFORCE **)world->giz_buffer.voidptr;
    world->giz_buffer.intaddr += 0x9600;
    CheckOverflow(world);
}

extern "C" void SetForceOffset(NUMTX *matrix, NUVEC *origin, float offset, int type) {
    *(NUVEC *)&matrix->_30 = *origin;
    switch (type) {
        case FORCE_TYPE_STACK_X:
            matrix->_30 += offset;
            break;
        case FORCE_TYPE_STACK_MINUS_X:
            matrix->_30 -= offset;
            break;
        case FORCE_TYPE_STACK_Y:
            matrix->_31 += offset;
            break;
        case FORCE_TYPE_STACK_MINUS_Y:
            matrix->_31 -= offset;
            break;
        case FORCE_TYPE_STACK_Z:
            matrix->_32 += offset;
            break;
        case FORCE_TYPE_STACK_MINUS_Z:
            matrix->_32 -= offset;
            break;
    }
}

extern "C" void SetObjToAnimEnd(NUHSPECIAL *special, int to_end) {
    NUINSTANIM *animation = NuSpecialGetInstAnim(special);
    NUANIMDATA *data;

    if (animation != NULL) {
        data = WORLD->current_gscn->instanimdata[animation->anim_ix];
        if (data != NULL) {
            if (to_end) {
                EvalAnim2(special, NuAnimEndFrameOld(data));
            } else {
                EvalAnim2(special, 1.0f);
            }
        }
    }
}

void ResetForceObjectSingle(GIZFORCE *force, int all) {
    NUINSTANIM *animation;

    force->flags &= 0xfc64;
    force->playback = 0.0f;
    if (all) {
        force->unknown_00_3 = 0;
    }
    force->unknown_44.x = 0.0f;
    force->unknown_44.y = 0.0f;
    force->unknown_44.z = 0.0f;
    force->time_left = qrand() * (force->config->random_time * (1.0f / 65535.0f)) + force->config->time;
    force->hits_left = force->config->hit_points;
    force->next_in_stack = NULL;
    force->unknown_a4 = 0.0f;
    force->stack_height = 0.0f;
    force->decal_time = 0.0f;
    animation = NuSpecialGetInstAnim(&force->special);
    if (animation != NULL) {
        animation->playing = 0;
        animation->backwards = 0;
        animation->waiting = 0;
        animation->repeating = 0;
        animation->oscillate = 0;
        animation->ltime = 1.0f;
    }
}

extern "C" int ResetForceObject(GIZFORCE *force, int all) {
    int i;

    if (force != NULL) {
        if (force->group != NULL) {
            for (i = 0; i < force->group->count; i++) {
                ResetForceObjectSingle(force->group->forces[i], all);
            }
            return 1;
        }
        ResetForceObjectSingle(force, all);
        return 0;
    }
    return -1;
}

extern "C" void StoreProgressForce(WORLDINFO *world) {
    GIZFORCE *force;
    int i;
    int j;

    if (world->unknown_7e8 != 0 || world->level_progress == NULL) {
        return;
    }
    memset(world->level_progress->forces_complete, 0, sizeof(world->level_progress->forces_complete));
    memset(world->level_progress->forces_pickups_done, 0, sizeof(world->level_progress->forces_pickups_done));
    memset(world->level_progress->force_stacks, 0, sizeof(world->level_progress->force_stacks));
    for (i = 0; i < world->force_count; i++) {
        force = &world->forces[i];
        if ((force->flags & 0x101) != 0) {
            world->level_progress->forces_complete[i / 64] |= (u64)1 << (i % 64);
        }
        if (force->unknown_00_3) {
            world->level_progress->forces_pickups_done[i / 64] |= (u64)1 << (i % 64);
        }
    }
    for (i = 0; i < MAX_FORCE_STACKS; i++) {
        world->level_progress->force_stacks[i].height = world->force_stacks[i].count;
        force = world->force_stacks[i].first;
        j = world->force_stacks[i].count - 1;
        while (force != NULL && j >= 0) {
            world->level_progress->force_stacks[i].forces[j] = (i16)force->config->index;
            force = force->next_in_stack;
            j--;
        }
    }
}

extern "C" GIZFORCE *FindForceObject(WORLDINFO *world, char *name, NUHSPECIAL *special) {
    GIZFORCE *force = world->forces;
    int i;

    if (world->unknown_7e8 != 0) {
        return NULL;
    }
    for (i = 0; i < world->force_count; i++, force++) {
        if (special != NULL) {
            if (NuSpecialCompare(&force->special, special)) {
                return force;
            }
        } else if (NuStrICmp(force->name, name) == 0) {
            return force;
        }
    }
    return NULL;
}

extern "C" int NumberForceObjects(WORLDINFO *world, GAMEOBJECT *object, int check_object, int ignore_range) {
    GIZFORCE *force;
    NUVEC delta;
    int count = 0;
    int i;

    if (world->unknown_7e8 != 0) {
        return 0;
    }
    force = world->forces;
    for (i = 0; i < world->force_count; i++, force++) {
        if ((force->flags & 3) == 0) {
            if (!check_object ||
                ((force->config->flags & 0x20) != 0 && (force->config->flags & 8) != 0 && (object->character_data->model_flags & 4) != 0 &&
                 (force->platform == -1 || force->platform != object->supporting_platform_id))) {
                if (ignore_range || NuVecDistSqr(&force->position, &object->collision_position, &delta) < force->use_range_squared) {
                    count++;
                }
            }
        }
    }
    return count;
}

extern "C" void CompleteForceObject(GIZFORCE *force, char *name) {
    GIZFORCEGROUP *group;
    NUINSTANIM *animation;
    int index;
    int i;

    if (force == NULL) {
        if (name == NULL) {
            return;
        }
        force = FindForceObject(WORLD, name, NULL);
        if (force == NULL) {
            return;
        }
    }
    if (force->config->type == FORCE_TYPE_GROUP) {
        group = force->group;
        for (i = 0; i < group->count; i++) {
            force = group->forces[i];
            force->flags |= 0x101;
            animation = NuSpecialGetInstAnim(&force->special);
            if (animation != NULL) {
                animation->playing = 0;
                animation->ltime = 1.0e9f;
            }
        }
    } else {
        force->flags |= 1;
        animation = NuSpecialGetInstAnim(&force->special);
        if (animation != NULL) {
            animation->playing = 0;
            animation->ltime = 1.0e9f;
            index = force->config->group_index;
            if (index > -1 && FORCE_IS_STACK(force)) {
                SetForceOffset(NuSpecialGetInstanceMtx(&force->special), force->origin, WORLD->force_stacks[index].height,
                               force->config->type);
            }
        }
    }
}

extern "C" int AngleToForce(NUVEC *position, GIZFORCE *force) {
    NUMTX *matrix = (NUMTX *)NuSpecialGetInstAnim(&force->special);
    NUVEC *force_position;

    if (matrix == NULL) {
        matrix = NuSpecialGetInstanceMtx(&force->special);
    }
    force_position = (NUVEC *)&matrix->_30;
    return NuAtan2D(force_position->x - position->x, force_position->z - position->z);
}

extern "C" void ResetBlowUpEffectKeys(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    int i;

    if (world->unknown_7e8 != 0) {
        return;
    }
    for (i = 0; i < world->blownup_count; i++) {
        blowup = (GIZFORCEBLOWUP *)world->blownups[i];
        if (blowup->effect_after[0]) {
            if ((blowup->force->flags & 0x100) != 0) {
                SetEffectVisiblity(blowup->effect_after, 1);
            } else {
                SetEffectVisiblity(blowup->effect_after, 0);
            }
        }
        if (blowup->effect_before[0]) {
            if ((blowup->force->flags & 0x100) != 0) {
                SetEffectVisiblity(blowup->effect_before, 0);
            } else {
                SetEffectVisiblity(blowup->effect_before, 1);
            }
        }
    }
}

void PartKill_Asteroid(PART *part, int mode) {
    NUVEC *position = (NUVEC *)&part->mtx._30;
    int player;

    AddGameDebris(WORLD->game_debris_sys, 0x5a, position);
    AddGameDebris(WORLD->game_debris_sys, 0x5b, position);
    AddGameDebris(WORLD->game_debris_sys, 0x5c, position);
    AddPartDebris(WORLD->part_debris_sys, 4, position);
    if (part->id == 1) {
        if (mode == KILLPART_MISC2) {
            player = 0;
        } else if (mode == KILLPART_MISC3) {
            player = 1;
        } else {
            return;
        }
        AddMiscPickups(position, player, 1000, 0);
    } else {
        AddMiscPickups(position, -1, 0, 1);
    }
}

static void FUN_0042f8c0(GIZFORCEBLOWUP *blowup, NUVEC *position) {
    ADDPART parameters;
    NUMTX matrix;
    NUANGVEC angles;
    NUVEC centre;
    NUVEC momentum;
    int specials[4] = {0, -1, -1, -1};
    NUHSPECIAL *special;
    PART *part;
    int count;
    int i;

    count = qrand() / 0x5556 + 2;
    for (i = 1; i < count; i++) {
        specials[i] = qrand() / 0x5556 + 1;
    }
    for (i = 0; i < count; i++) {
        special = &LevHSpecial[specials[i]];
        if (!NuSpecialExistsFn(special)) {
            continue;
        }
        AngVecSet(&angles, qrand(), qrand(), qrand());
        NuMtxSetRotateXYZVU0(&matrix, &angles);
        NuMtxTranslate(&matrix, position != NULL ? position : &blowup->force->position);
        momentum.x = momentum.y = 0.0f;
        momentum.z = 3.0f * (qrand() * (1.0f / 65535.0f)) + 2.0f;
        NuVecRotateY(&momentum, &momentum, qrand());
        parameters = Default_ADDPART;
        parameters.mtx = &matrix;
        parameters.mom = &momentum;
        NuSpecialGetRadius(special, &centre, &parameters.radius);
        parameters.collide_radius = parameters.radius;
        parameters.gravity = 0.0f;
        parameters.hspecial = special;
        parameters.flags = 0x8000193;
        if (i == 0) {
            parameters.flags = 0x800019b;
        }
        parameters.frametime = FRAMETIME;
        parameters.CollideFn = PartCollide_3D;
        parameters.KillFn = PartKill_Asteroid;
        parameters.lifeleft = 3.0f * (qrand() * (1.0f / 65535.0f)) + 7.0f;
        part = AddPart(&parameters);
        if (part != NULL) {
            part->id = (i != 0) + 1;
        }
    }
}

extern "C" void AddBlowUpParts(GIZFORCEBLOWUP *blowup, NUVEC *position) {
    ADDPART parameters;
    NUMTX matrix;
    NUMTX *draw_matrix = NULL;
    NUANGVEC angles;
    NUVEC minimum;
    NUVEC maximum;
    NUVEC size;
    NUVEC offset;
    NUVEC user_momentum;
    NUVEC momentum;
    float start = 0.0f;
    float spread = 0.0f;
    int screen_pop;
    int flags;
    int i;

    if (WORLD->area_index == 0xb && NuStrIStr(blowup->force->name, "asteroid") != NULL) {
        FUN_0042f8c0(blowup, position);
    }
    if (blowup->part_count <= 0) {
        return;
    }
    if (blowup->force->user != NULL) {
        user_momentum = blowup->force->user->velocity;
    } else {
        user_momentum = v000;
    }
    if (blowup->spread > 0.0f) {
        draw_matrix = NuSpecialGetDrawMtx(&blowup->force->special);
        NuSpecialGetBounds(&blowup->force->special, &minimum, &maximum);
        NuVecSub(&size, &maximum, &minimum);
        spread = blowup->spread;
        start = (1.0f - spread) * 0.5f;
    }
    screen_pop = WORLD->level_idx == 0x18 && NuStrIStr(blowup->force->name, "screen_pop") != NULL;
    for (i = 0; i < blowup->part_count; i++) {
        if ((blowup->parts[i].flags & 0xe) != 0 || (!screen_pop && (blowup->parts[i].flags & 1) != 0)) {
            continue;
        }
        AngVecSet(&angles, qrand(), qrand(), qrand());
        NuMtxSetRotateXYZVU0(&matrix, &angles);
        if (blowup->spread > 0.0f) {
            offset.x = spread * (size.x * (qrand() * (1.0f / 65535.0f))) + size.x * start + minimum.x;
            offset.y = spread * (size.y * (qrand() * (1.0f / 65535.0f))) + size.y * start + minimum.y;
            offset.z = spread * (size.z * (qrand() * (1.0f / 65535.0f))) + size.z * start + minimum.z;
            NuVecMtxRotate(&offset, &offset, draw_matrix);
            NuVecAdd((NUVEC *)&matrix._30, &offset, position != NULL ? position : &blowup->force->position);
        } else {
            NuMtxTranslate(&matrix, position != NULL ? position : &blowup->force->position);
        }
        if ((blowup->flags & 2) != 0) {
            momentum.z = 0.0f;
            momentum.x = 0.0f;
            momentum.y = 2.0f * (qrand() * (1.0f / 65535.0f));
            NuVecRotateZ(&momentum, &momentum, qrand());
            NuVecRotateX(&momentum, &momentum, qrand());
        } else if (blowup->part_speed != 1.0f) {
            MakePartVector(&momentum, &blowup->force->config->pickup_direction, blowup->part_speed);
        } else {
            MakePartVector(&momentum, &blowup->force->config->pickup_direction, blowup->force->config->pickup_scale);
        }
        if (blowup->user_momentum != 0.0f) {
            momentum.x += user_momentum.x * blowup->user_momentum;
            momentum.y += user_momentum.y * blowup->user_momentum;
            momentum.z += user_momentum.z * blowup->user_momentum;
        }
        parameters = Default_ADDPART;
        flags = blowup->unknown_0 ? 0x491 : 0x90;
        if (blowup->part_bounce <= 0.0f) {
            flags |= 0x100;
        } else {
            parameters.bounce = blowup->part_bounce;
        }
        if ((blowup->parts[i].flags & 0x20) != 0) {
            flags |= 2;
        }
        if ((blowup->parts[i].flags & 0x40) != 0) {
            flags |= 8;
        }
        parameters.mtx = &matrix;
        parameters.mom = &momentum;
        parameters.radius = 0.075f;
        parameters.collide_radius = 0.075f;
        parameters.gravity = blowup->part_gravity;
        parameters.hspecial = &blowup->parts[i].special;
        parameters.flags = flags;
        parameters.frametime = FRAMETIME;
        parameters.StopFn = PartStop_Flickerer;
        parameters.DrawFn = PartDraw_Flickerer;
        parameters.ImpactFn = PartImpact_Brick;
        parameters.lifeleft = 0.5f * (blowup->part_life * (qrand() * (1.0f / 65535.0f))) + blowup->part_life;
        AddPart(&parameters);
    }
}

extern "C" void VehicleMiniKitDetector(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    NUVEC position;
    int i;

    if (SuperStory != 0 || BlowUpMiniKitArea == 0 || Fade != -0.1f || !ExtrasCheats[17].on ||
        !(NuFmod(GameTimer.time_elapsed_mod_seconds, 0.2f) < 0.1f)) {
        return;
    }
    for (i = 0; i < world->blownup_count; i++) {
        blowup = (GIZFORCEBLOWUP *)world->blownups[i];
        if ((blowup->flags & 8) != 0 && (blowup->force->flags & 0x101) == 0) {
            position.x = blowup->force->position.x;
            position.y = blowup->force->position.y + 0.6f;
            position.z = blowup->force->position.z;
            MiniKitDetector(&position);
        }
    }
}

extern "C" void ReSpawnBlowUps(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    NUVEC centre;
    float time;
    float radius;
    float depth;
    int i;
    int j;

    if (world->unknown_7e8 != 0 || world->blownup_count <= 0) {
        return;
    }
    for (i = 0; i < world->blownup_count; i++) {
        blowup = (GIZFORCEBLOWUP *)world->blownups[i];
        if (!(blowup->respawn_time > 0.0f)) {
            continue;
        }
        time = blowup->respawn_time;
        blowup->respawn_time -= FRAMETIME;
        if (blowup->respawn_time <= 0.0f) {
            blowup->unknown_54 = blowup->unknown_55;
            ResetForceObjectSingle(blowup->force, 1);
            NuSpecialSetVisibility(&blowup->force->special, 1);
        } else if (blowup->respawn_time < 0.5f) {
            if (time >= 0.5f) {
                if (blowup->respawn_debris != -1) {
                    AddGameDebris(WORLD->game_debris_sys, blowup->respawn_debris, &blowup->force->position);
                }
                if (NuSpecialExistsFn(&blowup->force->decal_special)) {
                    NuSpecialSetVisibility(&blowup->force->decal_special, 0);
                    *(NUVEC *)&NuSpecialGetInstanceMtx(&blowup->force->decal_special)->_30 = v000;
                }
                if (NuSpecialExistsFn(&blowup->force->shadow_special)) {
                    NuSpecialSetVisibility(&blowup->force->shadow_special, 1);
                }
                for (j = 0; j < blowup->part_count; j++) {
                    if ((blowup->parts[j].flags & 1) != 0) {
                        NuSpecialSetVisibility(&blowup->parts[j].special, 1);
                    } else if ((blowup->parts[j].flags & 2) != 0) {
                        NuSpecialSetVisibility(&blowup->parts[j].special, 0);
                    }
                }
            }
            centre.x = (blowup->force->maximum.x + blowup->force->minimum.x) * 0.5f;
            centre.y = (blowup->force->maximum.y + blowup->force->minimum.y) * 0.5f;
            centre.z = (blowup->force->maximum.z + blowup->force->minimum.z) * 0.5f;
            radius = (blowup->force->maximum.x - blowup->force->minimum.x) * 0.5f;
            depth = (blowup->force->maximum.z - blowup->force->minimum.z) * 0.5f;
            if (depth > radius) {
                radius = depth;
            }
            PushAway(&centre, radius, &blowup->force->minimum, &blowup->force->maximum, NULL, NULL, 1.0f, 4);
        }
    }
}

extern "C" void DrawBlowUpStuff(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    u16 angle;
    u16 tilt;
    float scale;
    int piece;
    int i;

    if (world->unknown_7e8 != 0 || world->blownup_count <= 0) {
        return;
    }
    if (SuperStory == 0 && BlowUpMiniKitArea != 0) {
        scale = AreaMinikitScale;
        angle = (int)(65536.0f * (NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f));
        tilt = (int)(NU_SIN_LUT(angle * 2) * 1820.0f);
        piece = 0;
        for (i = 0; i < world->blownup_count; i++) {
            blowup = (GIZFORCEBLOWUP *)world->blownups[i];
            if ((blowup->flags & 8) != 0) {
                if ((blowup->force->flags & 0x101) == 0 && (u16)(world->level_progress->minikits_taken & (1 << piece)) == 0 &&
                    (u16)(g_unk03710b32[world->level_idx] & (1 << piece)) == 0 && blowup->force->visible) {
                    Draw3DObject(0x1f0, &blowup->force->position, tilt, angle, 0, scale, scale, scale, 2);
                }
                piece++;
            }
        }
    }
    if (GameTimer.update_count % 6 < 3) {
        for (i = 0; i < world->blownup_count; i++) {
            blowup = (GIZFORCEBLOWUP *)world->blownups[i];
            if (blowup->respawn_time > 0.0f && blowup->respawn_time < 0.5f) {
                NuSpecialDrawAt(&blowup->force->special, NuSpecialGetDrawMtx(&blowup->force->special));
            }
        }
    }
}

extern "C" GIZFORCEBLOWUP *FindForceBlowUp(WORLDINFO *world, GIZFORCE *force, int *index, int *flagged_index) {
    GIZFORCEBLOWUP *blowup;
    int flagged;
    int i;

    if (flagged_index != NULL) {
        *flagged_index = -1;
    }
    if (index != NULL) {
        *index = -1;
    }
    if (force != NULL) {
        flagged = 0;
        for (i = 0; i < world->blownup_count; i++) {
            blowup = (GIZFORCEBLOWUP *)world->blownups[i];
            if (blowup->force == force) {
                if (flagged_index != NULL && (blowup->flags & 8) != 0) {
                    *flagged_index = flagged;
                }
                if (index != NULL) {
                    *index = i;
                }
                return blowup;
            }
            if ((blowup->flags & 8) != 0) {
                flagged++;
            }
        }
    }
    if (flagged_index != NULL) {
        *flagged_index = -1;
    }
    if (index != NULL) {
        *index = -1;
    }
    return NULL;
}

extern "C" GIZFORCEBLOWUP *FindNearestBlowUp(WORLDINFO *world, NUVEC *position, float range_squared, int directed, NUVEC *direction,
                                             int unused) {
    GIZFORCEBLOWUP *best;
    GIZFORCEBLOWUP *blowup;
    NUVEC delta;
    float best_distance;
    float distance;
    float near_distance;
    float middle_distance;
    float angle;
    float dot;
    u16 near_angle;
    u16 middle_angle;
    u16 far_angle;
    int i;

    if (world->unknown_7e8 != 0) {
        return NULL;
    }
    best_distance = range_squared;
    best = NULL;
    for (i = 0; i < world->blownup_count; i++) {
        blowup = (GIZFORCEBLOWUP *)world->blownups[i];
        if (blowup->force->active && (blowup->force->flags & 0x103) == 0) {
            distance = NuVecDistSqr(&blowup->force->position, position, &delta);
            if (distance < range_squared) {
                if (directed) {
                    near_angle = TargetDeg_Near;
                    middle_angle = TargetDeg_Mid;
                    far_angle = TargetDeg_Far;
                    near_distance = TargetDist_Near2;
                    middle_distance = TargetDist_Mid2;
                    NuVecNorm(&delta, &delta);
                    delta.y = 0.0f;
                    dot = NuVecDot(&delta, direction);
                    if (distance < near_distance) {
                        angle = near_angle;
                    } else if (distance < middle_distance) {
                        angle = middle_angle;
                    } else {
                        angle = far_angle;
                    }
                    if (!(dot > NU_COS_LUT_F(angle))) {
                        continue;
                    }
                }
                if (distance < best_distance) {
                    best = blowup;
                    best_distance = distance;
                }
            }
        }
    }
    return best;
}

extern "C" void CompleteForceObjects(GIZFORCE *force) {
    GIZFORCEGROUP *group;
    int i;

    if (force == NULL) {
        return;
    }
    if (force->config->type == FORCE_TYPE_GROUP) {
        group = force->group;
        for (i = 0; i < group->count; i++) {
            force = group->forces[i];
            force->flags = (force->flags & 0xefff) | 0x100;
            if (force->user != NULL) {
                force->user->player.gizforce_target = NULL;
                EndForce(force->user, 0);
                force->user = NULL;
            }
        }
    } else {
        force->flags = (force->flags & 0xefff) | 0x100;
        if (force->user != NULL) {
            force->user->player.gizforce_target = NULL;
            EndForce(force->user, 0);
            force->user = NULL;
        }
    }
}

void UpdateDefaultSfxAnimGroup(int index, GIZFORCE *force, i16 *played) {
    if (force->config->sfx == -1) {
        return;
    }
    if (WORLD->default_sfx[force->config->sfx] != -1) {
        if (IsSfxLooping(WORLD->default_sfx[force->config->sfx])) {
            if (played[force->config->group_index] == 0) {
                PlaySfxById(WORLD->default_sfx[force->config->sfx], &WORLD->force_groups[force->config->group_index].position);
                played[force->config->group_index] = 1;
            }
        } else if (g_unk037128c0[index] == 0) {
            PlaySfxById(WORLD->default_sfx[force->config->sfx], &WORLD->force_groups[force->config->group_index].position);
            g_unk037128c0[index] = 1;
        }
    } else if (played[force->config->group_index] == 0) {
        PlaySfx("LegoForm", &force->position);
        played[force->config->group_index] = 1;
    }
}

void UpdateDefaultSfxNormal(int index, GIZFORCE *force, i16 *played) {
    if (force->config->sfx == -1) {
        return;
    }
    if (WORLD->default_sfx[force->config->sfx] != -1) {
        if (IsSfxLooping(WORLD->default_sfx[force->config->sfx])) {
            PlaySfxById(WORLD->default_sfx[force->config->sfx], &force->position);
        } else if (g_unk037128c0[index] == 0) {
            PlaySfxById(WORLD->default_sfx[force->config->sfx], &force->position);
            g_unk037128c0[index] = 1;
        }
    } else {
        PlaySfx("LegoForm", &force->position);
    }
}

extern "C" int ForceUpdateSfx(int index, GIZFORCE *force, i16 *played) {
    NUINSTANIM *animation;
    int proximity = 0;

    if (force->config->type == FORCE_TYPE_PROXIMITY) {
        proximity = 1;
    }
    if (proximity == 0 && ((force->config->flags & 9) == 0 || (force->config->flags & 0x800) != 0)) {
        return 0;
    }
    animation = NuSpecialGetInstAnim(&force->special);
    if (animation == NULL && force->config->type != FORCE_TYPE_PROXIMITY) {
        return 1;
    }
    if (force->process_sfx != -1) {
        if ((animation != NULL && animation->playing) || proximity == 1) {
            if ((animation != NULL && animation->ltime > 1.0f) || proximity == 1) {
                if (IsSfxLooping(force->process_sfx)) {
                    if (force->config->type == FORCE_TYPE_GROUP) {
                        if (played[force->config->group_index] == 0) {
                            PlaySfxById(force->process_sfx, &WORLD->force_groups[force->config->group_index].position);
                            played[force->config->group_index] = 1;
                        }
                    } else {
                        PlaySfxById(force->process_sfx, &force->position);
                    }
                } else if (force->config->type == FORCE_TYPE_GROUP) {
                    if (g_unk037122c0[force->config->group_index] == 0) {
                        PlaySfxById(force->process_sfx, &WORLD->force_groups[force->config->group_index].position);
                        g_unk037122c0[force->config->group_index] = 1;
                    }
                } else if (g_unk037128c0[index] == 0) {
                    PlaySfxById(force->process_sfx, &force->position);
                    g_unk037128c0[index] = 1;
                }
            }
        } else if (animation != NULL && !animation->playing) {
            if (force->config->type == FORCE_TYPE_GROUP) {
                g_unk037122c0[force->config->group_index] = 0;
            } else {
                g_unk037128c0[index] = 0;
            }
        }
    } else if (force->config->sfx != 3) {
        if (!NuSpecialGetVisibilityFn(&force->special)) {
            return 0;
        }
        if (animation != NULL) {
            if (animation->playing) {
                if (animation->ltime > 1.0f) {
                    if (force->config->type == FORCE_TYPE_GROUP) {
                        UpdateDefaultSfxAnimGroup(index, force, played);
                    } else {
                        UpdateDefaultSfxNormal(index, force, played);
                    }
                }
            } else if (force->config->type == FORCE_TYPE_GROUP) {
                g_unk037122c0[force->config->group_index] = 0;
            } else {
                g_unk037128c0[index] = 0;
            }
        }
    }
    return 1;
}

extern "C" void UpdateForceScreenCoordinates(void) {
    GIZFORCE *force;
    NUHSPECIAL *special;
    int i;

    if (WORLD->unknown_7e8 != 0) {
        return;
    }
    force = WORLD->forces;
    for (i = 0; i < WORLD->force_count; i++, force++) {
        if (force->config->type != FORCE_TYPE_PROXIMITY || (force->flags & 0x101) == 0) {
            special = (force->flags & 0x104) == 0x104 ? &force->second_special : &force->special;
            if (special != NULL) {
                force->active = NuSpecialGetVisibilityFn(&force->special);
                if (NuSpecialExistsFn(special) && NuSpecialGetOnScreenFn(special) && NuSpecialGetVisibilityFn(special)) {
                    NuCameraTransformScreenClip(&force->screen_position, &force->position, 1, NULL);
                    force->visible = 1;
                } else {
                    force->screen_position.z = 0.0f;
                    force->visible = 0;
                }
            }
        }
    }
}

extern "C" void DrawForceReflections(WORLDINFO *world) {
    GIZFORCE *force;
    NUMTX reflection;
    NUMTX *matrix;
    float height;
    int i;

    if (world->unknown_7e8 != 0) {
        return;
    }
    force = world->forces;
    for (i = 0; i < world->force_count; i++, force++) {
        if (force->config->reflected && RoomVisible[force->room] && NuSpecialExistsFn(&force->special) &&
            NuSpecialGetVisibilityFn(&force->special)) {
            height = NuSpecialGetMtx(&force->special)->_31;
            height += force->config->reflect_y;
            matrix = (NUMTX *)NuSpecialGetInstAnim(&force->special);
            if (matrix == NULL) {
                matrix = NuSpecialGetInstanceMtx(&force->special);
            }
            if (MatrixReflection(matrix, 2, height, &reflection)) {
                NuRndrStartReflectionRender(0);
                NuSpecialDrawAt(&force->special, &reflection);
                NuRndrEndReflectionRender();
            }
        }
    }
}

extern "C" void IncStackHeight(GIZFORCE *force, GIZFORCESTACK *stacks, int index, int type) {
    GIZFORCESTACK *stack = &stacks[index];
    float size = 0.0f;

    if (stack->complete) {
        return;
    }
    switch (type) {
        case FORCE_TYPE_STACK_X:
        case FORCE_TYPE_STACK_MINUS_X:
            size = force->size.x;
            break;
        case FORCE_TYPE_STACK_Y:
        case FORCE_TYPE_STACK_MINUS_Y:
            size = force->size.y;
            break;
        case FORCE_TYPE_STACK_Z:
        case FORCE_TYPE_STACK_MINUS_Z:
            size = force->size.z;
            break;
    }
    force->height = stack->count;
    stack->count++;
    if (stack->count == stack->total) {
        stack->complete = 1;
    }
    force->next_in_stack = stack->first;
    stack->first = force;
    force->stack_height = stack->height;
    stack->height += size;
    stacks->state = 1;
}

extern "C" void DecStackHeight(GIZFORCE *force, GIZFORCESTACK *stacks, int index, int type) {
    GIZFORCESTACK *stack = &stacks[index];
    float size = 0.0f;

    if (stack->count > 0) {
        switch (type) {
            case FORCE_TYPE_STACK_X:
            case FORCE_TYPE_STACK_MINUS_X:
                size = force->size.x;
                break;
            case FORCE_TYPE_STACK_Y:
            case FORCE_TYPE_STACK_MINUS_Y:
                size = force->size.y;
                break;
            case FORCE_TYPE_STACK_Z:
            case FORCE_TYPE_STACK_MINUS_Z:
                size = force->size.z;
                break;
        }
        stack->count--;
        stack->complete = 0;
        stack->height -= size;
        if (stack->count == 0) {
            stack->first = NULL;
        } else {
            stack->first = stack->first->next_in_stack;
        }
        stacks->state = 2;
    }
}

extern "C" void StartForceUnstack(GIZFORCE *force) {
    GIZFORCE *top = WORLD->force_stacks[force->config->group_index].first;

    top->flags &= ~1;
    NuSpecialGetInstAnim(&top->special)->playing = 1;
    top->playback = 0.0f;
    top->flags = (top->flags & 0xfeff) | 0x80;
}

extern "C" void HitForceJudder(void) {
    float amount = VehicleArea != 0 ? -0.4f : -0.2f;

    if (qrand() < 0x8000) {
        amount = -amount;
    }
    GameCam_Judder(GameCam, amount, 2, NULL);
}

extern "C" void KnockPushBlock(GIZFORCE *force, NUVEC *direction) {
    PUSH_BLOCK *block = NULL;
    int i;

    for (i = 0; i < WORLD->push_block_count; i++) {
        if (WORLD->push_blocks[i].force == force) {
            block = &WORLD->push_blocks[i];
            break;
        }
    }
    if (block != NULL) {
        block->velocity.x = -direction->x;
        block->velocity.y = -direction->y;
        block->velocity.z = -direction->z;
        NuVecScale(&block->velocity, &block->velocity, 0.005f);
        block->flag_007 = 1;
    }
}

extern "C" void SwitchOffPushBlock(GIZFORCE *force) {
    PUSH_BLOCK *block = NULL;
    int i;

    if (force->config->type != FORCE_TYPE_PUSH_BLOCK) {
        return;
    }
    for (i = 0; i < WORLD->push_block_count; i++) {
        if (WORLD->push_blocks[i].force == force) {
            block = &WORLD->push_blocks[i];
            break;
        }
    }
    if (block != NULL && block->snap_obstacles[1] != NULL) {
        EvalAnim2(&block->force->special, 1.0e9f);
        ((unsigned int *)block->snap_obstacles[1])[0x70 / 4] |= 0x4000;
        NuSpecialSetVisibility(&block->force->special, 0);
        if (NuSpecialExistsFn(&block->force->shadow_special)) {
            NuSpecialSetVisibility(&block->force->shadow_special, 0);
        }
    }
}

static int HitForceReject(GIZFORCE *force) {
    if ((force->flags & 2) != 0 || FORCE_IS_STACK(force) || force->hits_left <= 0.0f) {
        return 1;
    }
    if (force->config->type != FORCE_TYPE_BLEND && NuSpecialGetInstAnim(&force->special) != NULL) {
        return NuSpecialGetInstAnim(&force->special)->playing;
    }
    return 0;
}

extern "C" void RattleForce(GIZFORCE *force, float x, float y, float z) {
    NUMTX *matrix = NuSpecialGetInstanceMtx(&force->special);

    matrix->_30 = 0.05f * (qrand() * (1.0f / 65535.0f)) - 0.025f + force->origin->x + x;
    matrix->_31 = 0.05f * (qrand() * (1.0f / 65535.0f)) - 0.025f + force->origin->y + y;
    matrix->_32 = 0.05f * (qrand() * (1.0f / 65535.0f)) - 0.025f + force->origin->z + z;
    if (force->process_sfx != -1) {
        PlaySfxById(force->process_sfx, &force->position);
    } else {
        PlaySfx("LegShakeL", &force->position);
    }
}

extern "C" void SetForceOriginPos(GIZFORCE *force) {
    NUMTX *matrix = NuSpecialGetInstanceMtx(&force->special);
    NUMTX *origin = NuSpecialGetMtx(&force->special);

    matrix->_30 = origin->_30;
    matrix->_31 = origin->_31;
    matrix->_32 = origin->_32;
}

extern "C" void ReleaseForce(GAMEOBJECT *object, int unknown) {
    int i;

    switch (object->player.character_context) {
        case 8:
            if (object->player_controlled) {
                GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
            }
            if (object->player.gizforce_target != NULL) {
                if (object->player.gizforce_target->config->type == FORCE_TYPE_GROUP) {
                    for (i = 0; i < object->player.gizforce_target->group->count; i++) {
                        if ((object->player.gizforce_target->group->forces[i]->flags & 2) != 0) {
                            object->player.gizforce_target->group->forces[i]->flags ^= 2;
                        }
                    }
                } else if ((object->player.gizforce_target->flags & 2) != 0) {
                    object->player.gizforce_target->flags ^= 2;
                }
            }
            EndForce(object, unknown);
            break;
        case 28:
            if (object->player.force_target != NULL) {
                if (object->player.force_target->player.character_context == 29) {
                    object->player.force_target->player.character_context = -1;
                    object->player.force_target->player.force_target = NULL;
                }
                object->player.force_target = NULL;
            }
            EndForce(object, unknown);
            break;
        case 30:
            if (object->player.force_part != NULL) {
                object->player.force_part->id &= ~(1 << object->player_index);
                if (object->player.force_part->id == 0) {
                    object->player.force_part->id = -1;
                }
                object->player.force_part->gravity = GameDeflectPartGravity;
                object->player.force_part = NULL;
            }
            object->player.character_context = -1;
            EndForce(object, unknown);
            break;
        case 35:
            object->player.character_context = -1;
            object->player.ground_contact_grace_timer = 0.0f;
            break;
    }
}

extern "C" void DrawTwinForceObjects(void) {
    NUMTX matrix;
    NUINSTANIM *animation;
    NUANIMDATA *data;
    int i;

    if (WORLD->unknown_7e8 != 0) {
        return;
    }
    for (i = 0; i < WORLD->twin_force_count; i++) {
        if (!NuSpecialGetVisibilityFn(&WORLD->twin_forces[i]->special) && WORLD->twin_forces[i]->complete) {
            matrix = *NuSpecialGetDrawMtx(&WORLD->twin_forces[i]->special);
            animation = NuSpecialGetInstAnim(&WORLD->twin_forces[i]->second_special);
            if (animation != NULL) {
                data = WORLD->twin_forces[i]->second_special.scene->instanimdata[animation->anim_ix];
                if (data != NULL) {
                    NuAnimData2CalcMatrix(data, 0, animation->ltime, &matrix);
                    *(NUVEC *)&matrix._30 = *(NUVEC *)&NuSpecialGetDrawMtx(&WORLD->twin_forces[i]->special)->_30;
                }
            }
            NuSpecialDrawAt(&WORLD->twin_forces[i]->second_special, &matrix);
        }
    }
}

extern "C" GIZFORCE *FindForcePlatID(int platform) {
    GIZFORCE *force;
    int i;

    if (WORLD->unknown_7e8 != 0) {
        return NULL;
    }
    force = WORLD->forces;
    for (i = 0; i < WORLD->force_count; i++, force++) {
        if (!HitForceReject(force) && force->platform == platform) {
            return force;
        }
    }
    return NULL;
}

extern "C" GIZFORCE *TargetForce(GAMEOBJECT *object, NUVEC *position, NUVEC *direction, float range, float range_squared, int unknown,
                                 int directed, int flat, int bolt_type) {
    NUVEC aim = *direction;
    BOLTTYPE *type = GetBoltTypeByID(bolt_type, WORLD);
    u16 near_angle = TargetDeg_Near;
    u16 middle_angle = TargetDeg_Mid;
    u16 far_angle = TargetDeg_Far;
    float near_distance = TargetDist_Near2;
    float middle_distance = TargetDist_Mid2;
    NUVEC minimum;
    NUVEC maximum;
    NUVEC delta;
    NUVEC target;
    GIZFORCE *force;
    GIZFORCE *best;
    GIZFORCE *current;
    float best_distance;
    float distance;
    float dot;
    int angle;
    int only_first;
    int not_first;
    int not_zero;
    int i;

    if (WORLD->unknown_7e8 != 0) {
        return NULL;
    }
    if (object->player_controlled) {
        if ((WORLD->level_idx == 0x98 || WORLD->level_idx == 0x56) && bolt_type != 9 && bolt_type != 0x14) {
            near_distance = 6.25f;
            middle_distance = 100.0f;
            near_angle = 0x2aaa;
            middle_angle = 0x2000;
            far_angle = 0x1555;
        } else if (object->id == 0x2a || object->id == 0xcd || (WORLD->level_idx == 0x8c && object->id == 0x19)) {
            near_angle = 0x1555;
            middle_angle = 0xe38;
            far_angle = 0x71c;
        }
    }
    force = WORLD->forces;
    best = NULL;
    current = NULL;
    best_distance = 100000000.0f;
    minimum.x = position->x - range;
    minimum.z = position->z - range;
    maximum.x = range + position->x;
    maximum.z = range + position->z;
    if (directed) {
        aim = *direction;
        if ((type->flags & 0x10000) != 0) {
            aim.y = 0.0f;
            NuVecNorm(&aim, &aim);
        }
    }
    only_first = WORLD->level_idx == 0x88 && object->id == 0xcd;
    not_first = WORLD->level_idx == 0x7d && object->player_controlled;
    not_zero = WORLD->level_idx == 0x92 && object->player_controlled && object->id == 0x9b;
    for (i = 0; i < WORLD->force_count; i++, force++) {
        if (!force->active) {
            continue;
        }
        if ((force->config->flags & 0x4000) != 0) {
            if (!unknown || force->position.y > object->collision_min.y) {
                continue;
            }
        } else if (unknown) {
            if (force->position.y > object->collision_min.y) {
                continue;
            }
        } else if ((force->config->flags & 4) == 0) {
            continue;
        }
        if ((force->flags & 0x101) != 0 || HitForceReject(force)) {
            continue;
        }
        if (only_first) {
            if (force != LevForceObj[0] && force != LevForceObj[1] && force != LevForceObj[2] && force != LevForceObj[3]) {
                continue;
            }
        } else if (not_first) {
            if (force == LevForceObj[0] || ((force == LevForceObj[1] || force == LevForceObj[2]) && Obstacle_AtStart(LevGizObst[1]))) {
                continue;
            }
        } else if (not_zero && force == LevForceObj[0]) {
            continue;
        }
        if (force->position.x < minimum.x || force->position.x > maximum.x || force->position.z < minimum.z ||
            force->position.z > maximum.z) {
            continue;
        }
        if (!flat) {
            distance = NuVecDistSqr(&force->position, position, &delta);
        } else {
            target = force->position;
            target.y = position->y;
            distance = NuVecDistSqr(&target, position, &delta);
        }
        if (distance < range_squared) {
            if (!directed) {
                NuVecRotateY(&aim, &v001, NuAtan2D(force->position.x - position->x, force->position.z - position->z));
            }
            if ((type->flags & 0x10000) != 0) {
                delta.y = 0.0f;
            }
            NuVecNorm(&delta, &delta);
            dot = NuVecDot(&delta, &aim);
            if (distance < near_distance && directed) {
                angle = near_angle;
            } else if (distance < middle_distance) {
                angle = middle_angle;
            } else {
                angle = far_angle;
            }
            if (dot > NU_COS_LUT(angle) && distance < best_distance) {
                if (force == (GIZFORCE *)object->player.collision_target) {
                    current = force;
                } else {
                    best = force;
                    best_distance = distance;
                }
            }
        }
    }
    if (best == NULL && current != NULL) {
        best = current;
    }
    return best;
}

extern "C" void ResetForceLineOfSight(GAMEOBJECT *object) {
    if (object->player.gizforce_los_info != NULL) {
        memset(object->player.gizforce_los_info, 0, 0x600);
    }
    if (object->player.unknown_070 != NULL) {
        memset(object->player.unknown_070, -1, 0x30);
    }
}

extern "C" void DrawForceImHere(void) {
    unsigned char used[MAX_FORCE_GROUPS];
    NUVEC centre;
    NUVEC offset;
    GIZFORCE *force;
    GIZFORCE *glowing;
    GAMEOBJECT *object;
    float radius;
    unsigned char glows;
    int debris;
    int i;
    int j;

    NuMemSet128(used, 0, sizeof(used) / 16);
    if (WORLD->unknown_7e8 != 0) {
        return;
    }
    for (i = 0; i < g_unk037122a0; i++) {
        force = g_unk03711540[i];
        glows = 0;
        if ((force->flags & 0x103) != 0 && !FORCE_IS_STACK(force)) {
            continue;
        }
        if (force->group != NULL && used[force->config->group_index] == 1) {
            continue;
        }
        if ((force->config->type & 0x7000) != 0) {
            continue;
        }
        if ((force->config->flags & 1) != 0) {
            debris = 0x6a;
        } else if ((force->config->flags & 8) != 0) {
            debris = 0x6b;
        } else {
            continue;
        }
        for (j = 0; j < 8; j++) {
            object = Player[j];
            if (object != NULL && object->player_controlled && object->player.glow_kind == 0) {
                glowing = (GIZFORCE *)object->player.glow_object;
                if (glowing != NULL) {
                    if (glowing->group != NULL) {
                        used[glowing->config->group_index] = 1;
                    } else if (glowing == force) {
                        glows = 1;
                    }
                }
            }
        }
        if (glows || (force->group != NULL && used[force->config->group_index])) {
            continue;
        }
        radius = 0.0f;
        ForceGlowCentreAndRadius(force, NULL, &centre, &radius);
        offset.x = 0.0f;
        offset.y = qrand() / (65535.0f / (radius * 0.5f) + 1.0f);
        offset.z = 0.0f;
        NuVecRotateZ(&offset, &offset, qrand());
        NuVecRotateY(&offset, &offset, qrand());
        NuVecAdd(&centre, &centre, &offset);
        AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[debris].effect, &centre, (int)(radius * 90.0f), FRAMETIME, 0, 0,
                                          NULL);
        if (force->group != NULL) {
            used[force->config->group_index] = 1;
        }
    }
}

extern "C" void Force_FixUpBlowUpsAndTurrets(WORLDINFO *world) {
    GIZFORCE *force;
    int index;
    int i;

    if (world->unknown_7e8 != 0) {
        return;
    }
    force = world->forces;
    for (i = 0; i < world->force_count; i++, force++) {
        FindForceBlowUp(world, force, &index, NULL);
        force->blow_up_index = index;
        FindTurretByHSpecial(world->turret_sys, &force->special, &index);
        force->turret_index = index;
    }
}

extern "C" void ConstantForceRumble(void *pad, float strength, float offset) {
    float time = NuFmod(GameTimer.time_elapsed + offset, 1.25f);

    if (time < 1.0f) {
        time = 1.0f - NuFabs(NU_COS_LUT_F(time * 32768.0f));
    } else {
        time = 0.0f;
    }
    strength *= time;
    if (pad != NULL) {
        NewRumble(pad, strength);
    } else {
        NewRumbleAllPlayers(strength, 0.0f, 0);
    }
}

static char *GetBObjName(char *second_name, char *name) {
    char *out;

    if (second_name != NULL && name != NULL) {
        out = second_name;
        do {
            *out = *name++;
            if (*out++ == '_') {
                break;
            }
        } while (*name != '\0');
        return second_name;
    }
    return NULL;
}

void SetupForceGlobalArray(WORLDINFO *world) {
    char suffix[] = "b";
    char name[0x100];
    NUHSPECIAL special;
    NUVEC minimum;
    NUVEC maximum;
    GIZFORCE *force;
    NUINSTANIM *animation;
    char *object_name;
    int sfx;
    int blow_up_sfx;
    int return_sfx;
    int index;
    int i;
    int j;

    if (world->unknown_7e8 != 0 || world->current_gscn == NULL) {
        return;
    }
    for (force = world->forces; force != &world->forces[MAX_FORCES]; force++) {
        blow_up_sfx = force->complete_sfx;
        return_sfx = force->return_sfx;
        sfx = force->process_sfx;
        memset(force, 0, sizeof(GIZFORCE));
        force->complete_sfx = blow_up_sfx;
        force->process_sfx = sfx;
        force->return_sfx = return_sfx;
    }
    world->force_count = 0;
    force = world->forces;
    for (i = 0; i < MAX_FORCE_STACKS; i++) {
        world->force_stacks[i].count = 0;
        world->force_stacks[i].total = 0;
        world->force_stacks[i].complete = 0;
        world->force_stacks[i].height = 0.0f;
    }
    for (i = 0; i < MAX_FORCE_GROUPS; i++) {
        for (j = 0; j < 208; j++) {
            world->force_groups[i].forces[j] = NULL;
        }
        world->force_groups[i].count = 0;
    }
    for (i = 0; i < world->force_config_count; i++) {
        if (world->force_count == MAX_FORCES) {
            break;
        }
        index = world->force_configs[i].index;
        if (index == -1) {
            continue;
        }
        force->index = i;
        if (world->current_gscn->display_list != NULL) {
            object_name = world->current_gscn->display_list->specials[index].name;
        } else {
            object_name = world->current_gscn->specials[index].name;
        }
        if (!NuSpecialFind(world->current_gscn, &force->special, object_name, 1)) {
            continue;
        }
        NuSpecialGetBounds(&force->special, &minimum, &maximum);
        force->name = object_name;
        force->config = &world->force_configs[i];
        force->origin = (NUVEC *)&NuSpecialGetMtx(&force->special)->_30;
        force->visible = 0;
        force->active = NuSpecialGetVisibilityFn(&force->special);
        animation = NuSpecialGetInstAnim(&force->special);
        if (animation != NULL) {
            if (force->config->type != FORCE_TYPE_BLEND) {
                animation->playing = 0;
                animation->backwards = 0;
                animation->waiting = 0;
                animation->repeating = 0;
                animation->oscillate = 0;
            }
            animation->ltime = 1.0f;
            animation->tfactor = animation->fparam1;
        }
        force->flags &= 0xfefc;
        force->playback = 0.0f;
        force->screen_position.z = 0.0f;
        force->room =
            world->current_gscn != NULL ? NuPortalWhichRoom(world->current_gscn, (NUVEC *)&NuSpecialGetMtx(&force->special)->_30) : -1;
        force->user = NULL;
        if (force->config->radius < 0.02f) {
            force->use_range_squared = 0.0004f;
        } else if (force->config->radius > 100.0f) {
            force->use_range_squared = 10000.0f;
        } else {
            force->use_range_squared = force->config->radius * force->config->radius;
        }
        force->unknown_00_3 = 0;
        memset(name, 0, sizeof(name));
        if (GetObjShadowName(name, object_name, "_shadow") && NuSpecialFind(world->current_gscn, &special, name, 1)) {
            force->shadow_special = special;
            force->shadow_origin = (NUVEC *)&NuSpecialGetMtx(&special)->_30;
        }
        memset(name, 0, sizeof(name));
        if (GetObjDecalName(name, object_name) && NuSpecialFind(world->current_gscn, &special, name, 1)) {
            force->decal_special = special;
            NuSpecialSetVisibility(&special, 0);
            force->unknown_21_1 = 0;
        }
        if (force->config->type == FORCE_TYPE_BLEND) {
            memset(name, 0, sizeof(name));
            if (GetBObjName(name, object_name)) {
                strcat(name, suffix);
                if (NuSpecialFind(world->current_gscn, &special, name, 1)) {
                    force->flags |= 4;
                    force->second_special = special;
                    NuSpecialSetVisibility(&special, 0);
                    world->twin_forces[world->twin_force_count] = force;
                    world->twin_force_count++;
                }
            }
        }
        if (FORCE_IS_STACK(force)) {
            force->unknown_44.x = 0.0f;
            force->unknown_44.y = 0.0f;
            force->unknown_44.z = 0.0f;
            force->size.x = maximum.x - minimum.x;
            force->size.y = maximum.y - minimum.y;
            force->size.z = maximum.z - minimum.z;
            force->next_in_stack = NULL;
            if (force->config->group_index > -1 && force->config->group_index < MAX_FORCE_STACKS) {
                world->force_stacks[force->config->group_index].total++;
                world->force_stacks[force->config->group_index].first = NULL;
            }
        }
        force->group = NULL;
        if (force->config->type == FORCE_TYPE_GROUP) {
            index = force->config->group_index;
            if (index != -1 && index < MAX_FORCE_GROUPS && world->force_groups[index].count < 208) {
                world->force_groups[index].forces[world->force_groups[index].count] = force;
                world->force_groups[index].count++;
            }
            force->group = &world->force_groups[index];
        }
        world->force_count++;
        force++;
    }
}

extern "C" void FUN_00432560(WORLDINFO *world) {
    int i;

    if (world->unknown_7e8 != 0) {
        return;
    }
    for (i = 0; i < MAX_FORCES; i++) {
        world->forces[i].process_sfx = -1;
        world->forces[i].complete_sfx = -1;
        world->forces[i].return_sfx = -1;
    }
    SetupForceGlobalArray(world);
    memset(g_unk037128c0, 0, sizeof(g_unk037128c0));
    memset(g_unk037122c0, 0, sizeof(g_unk037122c0));
    memset(g_unk03711b60, 0, sizeof(g_unk03711b60));
}

extern "C" void BlowUpForceObject(GIZFORCE *force, int effects, int player) {
    GIZFORCEBLOWUP *blowup;
    NUMTX *decal;
    NUVEC *position;
    u64 *done;
    u64 bit;
    int already_done;
    int old_flags = force->flags;
    int flagged;
    int flags;
    int piece;
    int i;

    if (WORLD->unknown_7e8 != 0) {
        return;
    }
    bit = (u64)1 << (force->index & 63);
    done = &g_unk037076c0[force->index / 64];
    already_done = (int)(*done & bit);
    WORLD->level_progress->forces_blown_up[force->index / 64] |= (u64)1 << (force->index % 64);
    NuSpecialSetVisibility(&force->special, 0);
    force->flags = (force->flags & 0xeffd) | 0x101;
    if (NuSpecialExistsFn(&force->shadow_special)) {
        NuSpecialSetVisibility(&force->shadow_special, 0);
    }
    if (NuSpecialExistsFn(&force->decal_special)) {
        NuSpecialSetVisibility(&force->decal_special, 1);
        force->decal_time = 0.1f;
        *(NUVEC *)&NuSpecialGetInstanceMtx(&force->decal_special)->_30 = v000;
        if (force->config->type == FORCE_TYPE_PUSH_BLOCK) {
            if (NuSpecialExistsFn(&force->shadow_special)) {
                NuSpecialSetVisibility(&force->shadow_special, 0);
            }
            decal = NuSpecialGetInstanceMtx(&force->decal_special);
            position = (NUVEC *)&NuSpecialGetInstanceMtx(&force->special)->_30;
            decal->_30 = position->x;
            decal->_32 = position->z;
            decal->_31 = GameShadow(NULL, position, 5.0f, -1) + 0.005f;
        }
    }
    blowup = FindForceBlowUp(WORLD, force, NULL, &flagged);
    if (blowup != NULL) {
        for (i = 0; i < blowup->part_count; i++) {
            if ((blowup->parts[i].flags & 0xc) == 0 && (blowup->parts[i].flags & 3) != 0 && NuSpecialExistsFn(&blowup->parts[i].special)) {
                NuSpecialSetVisibility(&blowup->parts[i].special, !blowup->parts[i].unknown_0);
            }
        }
        if (effects) {
            switch (WORLD->area_index) {
                case 2:
                    MosEisley_BlownUpBlowUp((BLOWNUP *)blowup);
                    break;
                case 1:
                    Tatooine_BlownUpBlowUp((BLOWNUP *)blowup);
                    break;
                case 0x1c:
                    MosEisley_BlownUpBlowUp((BLOWNUP *)blowup);
                    break;
                case 0x17:
                    if (WORLD->level_idx == 0x9c || WORLD->level_idx == 0x9d || WORLD->level_idx == 0x9e) {
                        if (force->user != NULL) {
                            FUN_00466b40(force->user);
                        }
                    }
                    break;
            }
            for (i = 0; i < 3; i++) {
                if (blowup->debris[i] != -1) {
                    AddGameDebris(WORLD->game_debris_sys, blowup->debris[i], &force->position);
                }
            }
            if (blowup->effect_after[0]) {
                SetEffectVisiblity(blowup->effect_after, 1);
            }
            if (blowup->effect_before[0]) {
                SetEffectVisiblity(blowup->effect_before, 0);
            }
            if (blowup->part_effect != -1) {
                AddFiniteShotPART(blowup->part_effect, &blowup->force->position, 1);
            }
            switch (Level) {
                case 14:
                    break;
                default:
                    if (blowup->sfx_id != -1) {
                        PlaySfxById(blowup->sfx_id, &blowup->force->position);
                    }
                    break;
                case 0xae:
                    PlaySfx("exp_debris", &blowup->force->position);
                    break;
            }
            AddBlowUpParts(blowup, NULL);
            if (SuperStory == 0 && already_done == 0 && (blowup->flags & 8) != 0 && (old_flags & 0x101) == 0) {
                piece = 1 << flagged;
                if ((u16)(WORLD->level_progress->minikits_taken & piece) == 0 && (u16)(g_unk03710b32[WORLD->level_idx] & piece) == 0) {
                    PickupMiniPiece(&blowup->force->position);
                }
            }
            if ((blowup->flags & 4) != 0) {
                flags = (blowup->flags & 0x10) != 0 ? 8 : 7;
                if ((blowup->flags & 0x40000) != 0) {
                    flags |= 0x200;
                }
                AddExplosion(&blowup->force->position, blowup->explosion_radius, 0.5f, NULL, -1, flags);
            }
            if (force->complete_sfx != -1) {
                PlaySfxById(force->complete_sfx, &force->position);
            }
            if ((blowup->flags & 0xe0) != 0) {
                if ((blowup->flags & 0x20) != 0) {
                    GameCam_NewShake(GameCam, 0.5f, 0.5f, 1.0f);
                } else if ((blowup->flags & 0x80) != 0) {
                    GameCam_NewShake(GameCam, 1.5f, 1.5f, 1.0f);
                } else {
                    GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
                }
            }
            if ((blowup->flags & 0x100000) != 0) {
                NewRumbleAllPlayers(1.0f, 0.1f, 0);
            } else if ((blowup->flags & 0x200000) != 0) {
                NewRumbleAllPlayers(0.5f, 0.0f, 1);
            }
            if ((blowup->flags & 0x8000) != 0 && player != -1) {
                Player[player]->velocity.x *= 0.33333334f;
                Player[player]->velocity.y *= 0.33333334f;
                Player[player]->velocity.z *= 0.33333334f;
            }
            if (blowup->respawn_seconds > 0) {
                blowup->respawn_time = blowup->respawn_seconds;
            }
        }
        if ((blowup->flags & 8) != 0 && flagged != -1) {
            WORLD->level_progress->minikits_taken |= 1 << flagged;
        }
    }
    if (effects) {
        AddForcePickups(force, player, NULL);
    }
    *done |= bit;
}

void FinishForceObject(GIZFORCE *force) {
    if (force == NULL) {
        return;
    }
    if (force->user != NULL) {
        if ((force->flags & 0x80) == 0 && force->user->player_controlled && (force->flags & 1) == 0) {
            NewBuzz(force->user->player.pad->bound_pad, 0.1f);
        }
        EndForce(force->user, 0);
        force->user->player.gizforce_target = NULL;
        force->user = NULL;
    }
    if ((force->config->flags & 0x8000) != 0) {
        BlowUpForceObject(force, 1, force->user != NULL ? FindPlayerID(force->user) : -1);
    }
    force->flags = (force->flags & 0xff05) | 1;
}

void UpdateProximityObject(WORLDINFO *world, GIZFORCE *force) {
    NUINSTANIM *animation;

    if (force->complete) {
        return;
    }
    if (NuSpecialExistsFn(&force->special) && NuSpecialGetInstAnim(&force->special) != NULL) {
        animation = NuSpecialGetInstAnim(&force->special);
        if (NuAnimEndFrameOld(force->special.scene->instanimdata[animation->anim_ix]) > animation->ltime) {
            PlayAnim(animation, &force->playback, FRAMETIME * 5.0f, 1);
            return;
        }
    } else if (force->config->random_time + force->config->time > 0.0f) {
        force->time_left -= FRAMETIME;
        if (force->time_left > 0.0f) {
            return;
        }
    }
    BlowUpForceObject(force, 1, force->user != NULL ? FindPlayerID(force->user) : -1);
    if (force->blow_up_index != -1 && (((GIZFORCEBLOWUP *)world->blownups[force->blow_up_index])->flags & 0x80000) != 0) {
        return;
    }
    HitForceJudder();
}
