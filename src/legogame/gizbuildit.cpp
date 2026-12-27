// from saga-pc src/legoapi/gizbuildit.cpp
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizmo.h"
#include "legoapi/obstacles.h"
#include "legoapi/parts.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/levels.h"
#include "legogame/players.h"

extern "C" {
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuquat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <string.h>

#define RANDOM(n) (qrand() / (0xffff / (n) + 1))
#define NO_TERRAIN 2000000.0f
#define CHARACTER_CONTEXT_BUILD_IT 46

/* The areas that belong to an episode. */
typedef struct EPISODEAREAS {
    unsigned char unknown_00[0x13];
    signed char unknown_13;
    signed char unknown_14;
    unsigned char unknown_15[3];
} EPISODEAREAS;

extern "C" {
    extern NUVEC v010;
    extern float g_unk038a7460;
    extern EPISODEAREAS g_unk0064c7c0[3];
    extern int g_unk03706058;
    extern NUHSPECIAL g_unk0370e080;

    int qrand(void);
    void PlaySfx(char *name, NUVEC *position);
    int EpisodeComplete(int episode, int);
    void DeactivateCharacter(char *name);
    GAMEOBJECT *ActivateCharacter(char *name, NUVEC *position, int);
    float FindReflectionNoPlatforms(NUVEC *position);
    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    int MatrixReflectionVU0_AXISY(NUMTX *mtx, float height, NUMTX *reflection);
    int AddGameDebris(struct APIDEBRISSYS *system, int type, NUVEC *position);
    void SetHeadTarget(GAMEOBJECT *object, NUVEC *target, int priority, float unknown_1, float unknown_2, float unknown_3);
    void SetKillPartMom(NUVEC *momentum);
    int ReleaseHearts(void);
    void ReleaseBuildIt(GAMEOBJECT *object, int finished);
    void BuildIt_Finish(GIZBUILDIT *buildit);
}

void PushAway(NUVEC *position, float radius, NUVEC *minimum, NUVEC *maximum, GAMEOBJECT *object, int, float, int);

static float g_unk00660c4c;

extern "C" GIZBUILDIT *BuildIt_Find(WORLDINFO *world, char *name) {
    GIZBUILDIT *buildit;
    int i;

    if (!world->buildit_buffer) {
        return NULL;
    }
    for (i = 0; i < world->buildit_count; i++) {
        buildit = world->buildits[i];
        if (!NuStrICmp(buildit->name, name)) {
            return buildit;
        }
    }
    return NULL;
}

/* The player that builds it. */
static GAMEOBJECT *GetBuilder(GIZBUILDIT *buildit) {
    GAMEOBJECT *object;
    int i;

    for (i = 0; i < 8; i++) {
        object = Player[i];
        if (object && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
            object->player.character_context == CHARACTER_CONTEXT_BUILD_IT && object->player.buildit == buildit) {
            return object;
        }
    }
    return NULL;
}

extern "C" void BuildIts_UpdateBeforeCharacters(WORLDINFO *world) {
    int i;

    if (world->buildit_buffer) {
        for (i = 0; i < world->buildit_count; i++) {
            GIZBUILDIT *buildit = world->buildits[i];

            buildit->being_built = 0;
            buildit->reacting = 0;
        }
    }
}

static float BuildIt_ScaleWobbleRotation(NUVEC *axis) {
    NUVEC direction;
    float up;

    NuVecNorm(&direction, axis);
    up = NuFabs(NuVecDot(&direction, &v010));
    return 1.0f - (1.0f - NU_SIN_LUT((int)(up * 16384.0f + 16384.0f))) * up;
}

extern "C" GIZBUILDIT *BuildIt_FindNearest(WORLDINFO *world, GAMEOBJECT *object, int to_build) {
    GIZBUILDIT *buildit;
    GIZBUILDIT *nearest;
    NUVEC position;
    float bottom;
    float top;
    float nearest_distance;
    float distance;
    float height;
    float radius;
    int i;
    int j;

    if (!world->buildit_buffer) {
        return NULL;
    }
    position = object->collision_position;
    bottom = object->lower_position.y;
    top = object->upper_position.y;
    nearest = NULL;
    nearest_distance = 1000000.0f;
    for (i = 0; i < world->buildit_count; i++) {
        buildit = world->buildits[i];
        if (!buildit->active) {
            continue;
        }
        if (to_build) {
            if (buildit->complete) {
                continue;
            }
            for (j = 0; j < 8; j++) {
                if (Player[j] && Player[j]->player.character_context == CHARACTER_CONTEXT_BUILD_IT &&
                    Player[j]->player.buildit == buildit) {
                    break;
                }
            }
            if (j < 8) {
                continue;
            }
            for (j = 0; j < buildit->piece_count; j++) {
                if (NuSpecialGetVisibilityFn(&buildit->pieces[j].start_special)) {
                    break;
                }
            }
            if (j == buildit->piece_count) {
                continue;
            }
        }
        height = buildit->radius * (buildit->collide_y_scale * 0.01f);
        if (buildit->start_position.y - height > top || height + buildit->start_position.y < bottom) {
            continue;
        }
        radius = buildit->radius + 0.3f;
        distance = NuVecXZDistSqr(&buildit->start_position, &position, NULL);
        if (distance < radius * radius && distance < nearest_distance) {
            nearest_distance = distance;
            nearest = buildit;
        }
    }
    return nearest;
}

extern "C" GIZBUILDIT *BuildIt_AnyReacting(WORLDINFO *world) {
    GIZBUILDIT *buildit;
    int i;

    if (world->buildit_buffer) {
        for (i = 0; i < world->buildit_count; i++) {
            buildit = world->buildits[i];
            if (buildit->active && buildit->reacting && !buildit->being_built) {
                return buildit;
            }
        }
    }
    return NULL;
}

extern "C" void BuildIts_Draw(WORLDINFO *world) {
    GIZBUILDIT *buildit;
    GIZBUILDITPIECE *piece;
    NUMTX reflection;
    NUMTX *mtx;
    int i;
    int j;

    if (!world->buildit_buffer) {
        return;
    }
    for (i = 0; i < world->buildit_count; i++) {
        buildit = world->buildits[i];
        if (!buildit->active) {
            continue;
        }
        piece = buildit->pieces;
        for (j = 0; j < buildit->piece_count; j++, piece++) {
            if (NuSpecialGetVisibilityFn(&piece->start_special) && piece->start_reflection_height != NO_TERRAIN) {
                mtx = NuSpecialGetDrawMtx(&piece->start_special);
                MatrixReflectionVU0_AXISY(mtx, piece->start_reflection_height, &reflection);
                NuSpecialDrawAt(&piece->start_special, &reflection);
            }
            if (NuSpecialGetVisibilityFn(&piece->end_special) && piece->end_reflection_height != NO_TERRAIN) {
                mtx = NuSpecialGetDrawMtx(&piece->end_special);
                MatrixReflectionVU0_AXISY(mtx, piece->end_reflection_height, &reflection);
                NuSpecialDrawAt(&piece->end_special, &reflection);
            }
        }
    }
}

extern "C" int BuildIt_AtStart(GIZBUILDIT *buildit) {
    return buildit && !buildit->built_count && !buildit->being_built;
}

extern "C" int BuildIt_AtEnd(GIZBUILDIT *buildit) {
    return buildit && buildit->complete == 2;
}

extern "C" void BuildIt_TurnOff(GIZBUILDIT *buildit) {
    int i;

    if (buildit) {
        for (i = 0; i < buildit->piece_count; i++) {
            NuSpecialSetVisibility(&buildit->pieces[i].start_special, 0);
            NuSpecialSetVisibility(&buildit->pieces[i].end_special, 0);
        }
        buildit->active = 0;
    }
}

extern "C" void BuildIts_StoreProgress(WORLDINFO *world) {
    int i;

    if (world->level_progress && world->buildit_buffer) {
        for (i = 0; i < world->buildit_count; i++) {
            world->level_progress->buildits_built[i] = world->buildits[i]->built_count;
        }
    }
}

extern "C" void BuildIt_SetHeadTarget(GIZBUILDIT *buildit, GAMEOBJECT *object) {
    int piece = buildit->built_count;

    if (piece >= buildit->piece_count) {
        piece = buildit->piece_count - 1;
    }
    SetHeadTarget(object, &buildit->pieces[piece].start_position, 0, 2.0f, 1.0f, 2.0f);
}

extern "C" void DrawBuildItPiece(GAMEOBJECT *object, int reflect) {
    GIZBUILDIT *buildit = object->player.buildit;
    GIZBUILDITPIECE *piece;
    NUMTX mtx;
    NUMTX start_mtx;
    NUMTX end_mtx;
    NUMTX rotation_mtx;
    NUMTX reflection;
    NUQUAT start_rotation;
    NUQUAT end_rotation;
    NUQUAT rotation;
    NUVEC start;
    NUVEC end;
    float ratio;

    if (!buildit->being_built || buildit->complete) {
        return;
    }
    piece = &buildit->pieces[buildit->built_count];
    ratio = 1.0f - buildit->time / buildit->step_time;
    mtx = *NuSpecialGetDrawMtx(&piece->start_special);
    if (ratio > 0.0f) {
        start_mtx = mtx;
        start_mtx._30 = start_mtx._31 = start_mtx._32 = 0.0f;
        end_mtx = *NuSpecialGetDrawMtx(&piece->end_special);
        end_mtx._30 = end_mtx._31 = end_mtx._32 = 0.0f;
        NuMtxToQuat(&start_mtx, &start_rotation);
        NuMtxToQuat(&end_mtx, &end_rotation);
        NuQuatSlerp(&rotation, &start_rotation, &end_rotation, ratio);
        NuQuatToMtx(&rotation, &rotation_mtx);
        start = *(NUVEC *)&mtx._30;
        end = piece->end_position;
        rotation_mtx._30 = (end.x - start.x) * ratio + start.x;
        rotation_mtx._31 = (end.y - start.y) * ratio + NU_SIN_LUT((int)(ratio * 32768.0f)) * 0.1f + start.y;
        rotation_mtx._32 = (end.z - start.z) * ratio + start.z;
        mtx = rotation_mtx;
    }
    NuSpecialDrawAt(&piece->end_special, &mtx);
    if (reflect && MatrixReflection(&mtx, object->reflection_enabled, object->reflection_height, &reflection)) {
        NuRndrStartReflectionRender(0);
        NuSpecialDrawAt(&piece->end_special, &reflection);
        NuRndrEndReflectionRender();
    }
}

extern "C" void GetBuildItPlayerPos(GAMEOBJECT *object, NUVEC *position, NUVEC *target) {
    NUVEC total;
    NUVEC *end_position;
    int piece;
    int first;
    int end;
    int count;
    float dx;
    float dz;
    float scale;

    piece = object->player.buildit->built_count;
    if (piece >= object->player.buildit->piece_count) {
        piece = object->player.buildit->piece_count;
    }
    if (position) {
        piece = piece / object->player.buildit->move_set_size * object->player.buildit->move_set_size;
        count = 1;
        end = piece + 1;
        while (count < object->player.buildit->move_set_size && end < object->player.buildit->piece_count) {
            count++;
            end++;
        }
        total = v000;
        for (; piece < end; piece++) {
            NuVecAdd(&total, &total, NuSpecialGetDrawPos(&object->player.buildit->pieces[piece].start_special));
        }
        if (count > 1) {
            NuVecScale(position, &total, 1.0f / count);
        } else {
            *position = total;
        }
        position->x = (object->player.buildit->start_position.x + position->x) * 0.5f;
        position->z = (object->player.buildit->start_position.z + position->z) * 0.5f;
        end_position = NuSpecialGetDrawPos(&object->player.buildit->pieces[object->player.buildit->built_count].end_special);
        dx = position->x - end_position->x;
        dz = position->z - end_position->z;
        scale = 1.0f / NuFsqrt(dx * dx + dz * dz);
        position->x += scale * object->bounds_radius * dx;
        position->z += scale * object->bounds_radius * dz;
    }
    if (target) {
        *target = *NuSpecialGetDrawPos(&object->player.buildit->pieces[piece].end_special);
    }
}

extern "C" void ReleaseBuildIt(GAMEOBJECT *object, int finished) {
    float curve;

    if (object->player.character_context == CHARACTER_CONTEXT_BUILD_IT) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        curve = 0.6f;
        if (!finished) {
            curve = 0.0f;
        }
        GameCam_Blend(GameCam, 0.5f, curve, 1);
    }
}

extern "C" void BuildItPushAwayFromStart(GAMEOBJECT *object, GIZBUILDIT *buildit) {
    NUVEC centre = v000;
    NUVEC nearest = v000;
    NUVEC position;
    NUVEC start;
    NUVEC piece;
    NUVEC minimum;
    NUVEC maximum;
    float nearest_distance;
    float distance;
    float radius;
    float dx;
    float dz;
    int nearest_piece = 0;
    int i;

    if (!object || !buildit) {
        return;
    }
    position = object->collision_position;
    start = buildit->start_position;
    minimum.x = 1.0e9f;
    minimum.z = 1.0e9f;
    maximum.x = -1.0e9f;
    maximum.z = -1.0e9f;
    if (buildit->flags & GIZBUILDIT_PIECE_PUSH) {
        nearest_distance = 1.0e9f;
        for (i = 0; i < buildit->piece_count; i++) {
            piece = *NuSpecialGetDrawPos(&buildit->pieces[i].start_special);
            dx = piece.x - position.x;
            dz = piece.z - position.z;
            distance = dx * dx + dz * dz;
            if (distance < nearest_distance) {
                nearest_distance = distance;
                nearest = piece;
                nearest_piece = i;
            }
        }
        NuSpecialGetBounds(&buildit->pieces[nearest_piece].start_special, &minimum, &maximum);
        NuSpecialGetRadius(&buildit->pieces[nearest_piece].start_special, &centre, &radius);
    } else {
        nearest = buildit->start_position;
        for (i = 0; i < buildit->piece_count; i++) {
            piece = *NuSpecialGetDrawPos(&buildit->pieces[i].start_special);
            dx = piece.x - start.x;
            dz = piece.z - start.z;
            if (dx > maximum.x) {
                maximum.x = dx;
            }
            if (dz > maximum.z) {
                maximum.z = dz;
            }
            if (dx < minimum.x) {
                minimum.x = dx;
            }
            if (dz < minimum.z) {
                minimum.z = dz;
            }
        }
        radius = NuFsqrt(maximum.x * maximum.x + maximum.z * maximum.z);
    }
    maximum.x += nearest.x;
    maximum.z += nearest.z;
    minimum.x += nearest.x;
    minimum.z += nearest.z;
    PushAway(&nearest, radius, &minimum, &maximum, object, 0, 1.0f, 0);
}

extern "C" float BuildItMul(GAMEOBJECT *object) {
    int built;
    int half;
    int speed;
    int left;

    if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && ExtrasCheats[14].on) {
        return 3.0f;
    }
    speed = object->player.buildit_speed;
    built = object->player.buildit->built_count - speed;
    left = object->player.buildit->piece_count;
    half = (left + built) / 2;
    if (built + speed >= half) {
        speed = left - built - speed;
    }
    if (speed > 10) {
        speed = 10;
    } else if (speed < 0) {
        speed = 0;
    }
    return speed * 0.1f + 1.0f;
}

extern "C" int LevBuildIt_Stop(WORLDINFO *world, GIZBUILDIT *buildit) {
    if (world->level_idx == 0x69 && buildit == LevBuildIt[0]) {
        if (buildit->built_count == 3 && ObstacleChain_GetPhase(world, 9) != 1) {
            return 1;
        }
        if (buildit->built_count == 8 && ObstacleChain_GetPhase(world, 0) != 1) {
            return 1;
        }
    }
    return 0;
}

extern "C" int LevBuildIt_CanStart(WORLDINFO *world, GIZBUILDIT *buildit) {
    switch (world->level_idx) {
        case 0x69:
            if (buildit == LevBuildIt[0]) {
                if (buildit->built_count >= 3 && buildit->built_count < 8 && !ObstacleChain_GetPhase(world, 9)) {
                    return 0;
                }
                if (buildit->built_count == 8 && !ObstacleChain_GetPhase(world, 0)) {
                    return 0;
                }
            }
            break;
        case 0xb0:
            if (LevBuildIt[0]) {
                if (buildit == LevBuildIt[0]) {
                    if (Game.gold_bricks < LevBuildIt[0]->piece_count) {
                        return 0;
                    }
                    if (!EpisodeComplete(0, 0)) {
                        return 0;
                    }
                } else if (buildit == LevBuildIt[1]) {
                    if (Game.gold_bricks < LevBuildIt[1]->piece_count) {
                        return 0;
                    }
                    if (!EpisodeComplete(1, 0)) {
                        return 0;
                    }
                } else if (buildit == LevBuildIt[2]) {
                    if (Game.gold_bricks < LevBuildIt[2]->piece_count) {
                        return 0;
                    }
                    if (!EpisodeComplete(2, 0)) {
                        return 0;
                    }
                } else if (buildit == LevBuildIt[3]) {
                    if (Game.gold_bricks < LevBuildIt[3]->piece_count) {
                        return 0;
                    }
                    if (!EpisodeComplete(0, 0) || !EpisodeComplete(1, 0) || !EpisodeComplete(2, 0)) {
                        return 0;
                    }
                } else if (buildit == LevBuildIt[4]) {
                    if (Game.gold_bricks < LevBuildIt[4]->piece_count) {
                        return 0;
                    }
                }
            }
            break;
    }
    return 1;
}

extern "C" void LevBuildIt_Reset(WORLDINFO *world) {
    GIZBUILDIT *buildit = NULL;
    int first[2];
    int count[2];
    int sets = 0;
    int i;

    if (world->level_idx == 0x69) {
        buildit = LevBuildIt[0];
        if (buildit && buildit->built_count >= 3 && buildit->built_count < 8 && ObstacleChain_GetPhase(world, 9) == 1) {
            first[0] = 3;
            count[0] = 5;
            sets = 1;
        }
    }
    for (i = 0; i < sets; i++) {
        while (count[i] > 1) {
            if (first[i] < buildit->built_count) {
                NuSpecialSetVisibility(&buildit->pieces[first[i]].start_special, 0);
            }
            first[i]++;
            count[i]--;
        }
    }
}

extern "C" void BuildIt_Finish(GIZBUILDIT *buildit) {
    buildit->complete = 2;
    if (buildit->flags & GIZBUILDIT_CHARACTER) {
        BuildIt_TurnOff(buildit);
    }
    if (WORLD->level_idx == 0xb0) {
        if (buildit == LevBuildIt[0]) {
            Game.area_save[g_unk0064c7c0[0].unknown_13].unlocked = 1;
            Game.area_save[g_unk0064c7c0[0].unknown_14].unlocked = 1;
            Game.unknown_38b |= 1;
        } else if (buildit == LevBuildIt[1]) {
            Game.area_save[g_unk0064c7c0[1].unknown_13].unlocked = 1;
            Game.area_save[g_unk0064c7c0[1].unknown_14].unlocked = 1;
            Game.unknown_38b |= 2;
        } else if (buildit == LevBuildIt[2]) {
            Game.area_save[g_unk0064c7c0[2].unknown_13].unlocked = 1;
            Game.area_save[g_unk0064c7c0[2].unknown_14].unlocked = 1;
            Game.unknown_38b |= 4;
        } else if (buildit == LevBuildIt[3]) {
            Game.area_save[27].unlocked = 1;
            Game.unknown_38b |= 8;
        } else if (buildit == LevBuildIt[4]) {
            Game.unknown_38b |= 0x10;
        }
    }
}

extern "C" void BuildIt_SetStepTime(GIZBUILDIT *buildit, GAMEOBJECT *object) {
    buildit->step_time = 0.3f;
    if (object) {
        buildit->step_time = 0.3f / BuildItMul(object);
    }
    buildit->time = buildit->step_time;
}

/* With first, a buildit that is half done does not start all over: only the pieces after the half come apart. */
extern "C" void BuildIt_SetToStart(GIZBUILDIT *buildit, int effect, int first) {
    GIZBUILDITPIECE *piece;
    float built;
    int i;

    if (!buildit) {
        return;
    }
    if (first) {
        built = (float)buildit->built_count / buildit->piece_count;
        if (built < 0.5f) {
            first = 0;
        } else if (built < 0.9f) {
            first = buildit->piece_count >> 1;
        } else {
            first = buildit->built_count;
        }
    } else {
        first = 0;
    }
    buildit->active = 1;
    piece = &buildit->pieces[first];
    for (i = first; i < buildit->piece_count; i++, piece++) {
        if (effect && NuSpecialGetVisibilityFn(&piece->end_special)) {
            AddGameDebris(WORLD->game_debris_sys, RANDOM(6) + 0x49, &piece->end_position);
        }
        NuSpecialSetVisibility(&piece->start_special, 1);
        NuSpecialSetDrawMtx(&piece->start_special, &piece->start_mtx);
        NuSpecialSetVisibility(&piece->end_special, 0);
    }
    buildit->time = buildit->step_time = 0.3f;
    buildit->built_count = first;
    buildit->reacting = 0;
    buildit->being_built = 0;
    buildit->complete = 0;
    if (buildit->character[0]) {
        DeactivateCharacter(buildit->character);
    }
}

extern "C" void BuildIt_SetToEnd(GIZBUILDIT *buildit) {
    int i;

    if (buildit) {
        buildit->active = 1;
        for (i = 0; i < buildit->piece_count; i++) {
            NuSpecialSetVisibility(&buildit->pieces[i].start_special, 0);
            NuSpecialSetVisibility(&buildit->pieces[i].end_special, 1);
        }
        buildit->time = buildit->step_time = 0.3f;
        buildit->built_count = buildit->piece_count;
        buildit->reacting = 0;
        buildit->being_built = 0;
        BuildIt_Finish(buildit);
    }
}

extern "C" void BuildIts_Reset(WORLDINFO *world) {
    GIZBUILDIT *buildit;
    GIZBUILDITPIECE *piece;
    NUMTX mtx;
    int turned_off;
    int i;
    int j;

    if (!world->buildit_buffer) {
        return;
    }
    g_unk00660c4c = 0.2f;
    for (i = 0; i < world->buildit_count; i++) {
        buildit = world->buildits[i];
        turned_off = 0;
        if (world->level_progress) {
            buildit->built_count = world->level_progress->buildits_built[i];
            if (buildit->built_count >= buildit->piece_count) {
                buildit->built_count = buildit->piece_count;
                BuildIt_Finish(buildit);
                if (!buildit->active) {
                    turned_off = 1;
                }
            } else {
                buildit->complete = 0;
                if (buildit->character[0]) {
                    DeactivateCharacter(buildit->character);
                    if (WORLD->level_idx == 0xb && NuSpecialExistsFn(&g_unk0370e080)) {
                        NuSpecialSetVisibility(&g_unk0370e080, 0);
                    }
                }
            }
        }
        if (world->level_idx == 0xb0) {
            for (j = 0; j < 5; j++) {
                if (buildit == LevBuildIt[j] && (Game.unknown_38b & (1 << j))) {
                    buildit->built_count = buildit->piece_count;
                    BuildIt_Finish(buildit);
                } else {
                    buildit->built_count = 0;
                    buildit->complete = 0;
                }
            }
        } else if (!world->level_progress) {
            buildit->built_count = 0;
            buildit->complete = 0;
        }
        piece = buildit->pieces;
        for (j = 0; j < buildit->piece_count; j++, piece++) {
            NuSpecialSetDrawMtx(&piece->start_special, &piece->start_mtx);
            piece->start_reflection_height = FindReflectionNoPlatforms((NUVEC *)&piece->start_mtx._30);
            NuSpecialSetVisibility(&piece->start_special, !turned_off && j >= buildit->built_count);
            mtx = *NuSpecialGetDrawMtx(&piece->end_special);
            *(NUVEC *)&mtx._30 = piece->end_position;
            NuSpecialSetDrawMtx(&piece->end_special, &mtx);
            piece->end_reflection_height = FindReflectionNoPlatforms((NUVEC *)&mtx._30);
            NuSpecialSetVisibility(&piece->end_special, j < buildit->built_count && !turned_off);
        }
        buildit->time = buildit->step_time = 0.3f;
        buildit->reacting = 0;
        buildit->being_built = 0;
        if (!turned_off) {
            buildit->active = 1;
        }
    }
}

/* The part of BuildIts_UpdateAfterCharacters that gives the functions above their caller. */
extern "C" float Unk_InlineUser_004087a0(GIZBUILDIT *buildit, NUVEC *axis) {
    GAMEOBJECT *builder = GetBuilder(buildit);

    BuildIt_SetStepTime(buildit, builder);
    return BuildIt_ScaleWobbleRotation(axis);
}
