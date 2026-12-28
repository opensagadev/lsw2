// from saga-pc src/legoapi/gizbuildit.cpp
#include "legoapi/audio.h"
#include "legogame/move.h"
#include "gameapi/gamelib/apiobject.h"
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
    extern ADDPART Default_ADDPART;
    extern EPISODEAREAS g_unk0064c7c0[3];
    extern int g_unk03706058;
    extern NUHSPECIAL LevHSpecial[];

    void PlaySfx(char *name, NUVEC *position);
    void DeactivateCharacter(char *name);
    GAMEOBJECT *ActivateCharacter(char *name, NUVEC *position, int);
    float FindReflectionNoPlatforms(NUVEC *position);
    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    int MatrixReflectionVU0_AXISY(NUMTX *mtx, float height, NUMTX *reflection);
    void SetHeadTarget(GAMEOBJECT *object, NUVEC *target, int priority, float unknown_1, float unknown_2, float unknown_3);
    void SetKillPartMom(NUVEC *momentum);
    int ReleaseHearts(void);
    void PartStop_Flickerer(PART *part);
    int PartDraw_Flickerer(PART *part);
    void PartImpact_Brick(PART *part);
    void NuMtxGetXAxis(NUMTX *mtx, NUVEC *axis);
    void NuMtxGetYAxis(NUMTX *mtx, NUVEC *axis);
    void NuMtxGetZAxis(NUMTX *mtx, NUVEC *axis);
    int GetSettingI(char *text, char *name, int *value);
    int GetSettingF(char *text, char *name, float *value);
    int ExtractConfigString(char *text, char *dest, int max, int spaces, int any, int slashes);
    int ExtractMultipleStrings(char *text, char **values, int length, int max, char **end);
    void BuildIt_Finish(GIZBUILDIT *buildit);
    void CheckOverflow(WORLDINFO *world);
}

void PushAway(NUVEC *position, float radius, NUVEC *minimum, NUVEC *maximum, GAMEOBJECT *object, int, float, int);

static float g_unk00660c4c;

extern "C" int BuildIts_Configure(WORLDINFO *world, char *text) {
    char key[32];
    char start[32];
    char value[32];
    char pair[32];
    char end[32];
    char names[2][64];
    char *name[2];
    GIZBUILDIT *buildit;
    NUMTX *mtx;
    char *cursor;
    char *next;
    char *section_end;
    char *string;
    char *scan;
    char saved;
    NUVEC start_minimum;
    NUVEC start_maximum;
    NUVEC end_minimum;
    NUVEC end_maximum;
    float setting;
    float dx;
    float dz;
    int pair_length;
    int number;

    name[0] = names[0];
    name[1] = names[1];
    if (!text) {
        return 0;
    }
    buildit = (GIZBUILDIT *)((world->giz_buffer.intaddr + 3) & ~3);
    world->giz_buffer.voidptr = buildit;
    world->buildit_buffer = buildit;
    NuStrCpy(start, "buildit_start");
    NuStrCpy(end, "buildit_end");
    NuStrCpy(pair, "pair=\"");
    pair_length = NuStrLen(pair);
    text = NuStrIStr(text, start);
    while (text) {
        cursor = scan = text + NuStrLen(start);
        next = NuStrIStr(scan, start);
        section_end = NuStrIStr(scan, end);
        if (section_end && (!next || next >= section_end)) {
            saved = *section_end;
            *section_end = 0;
            memset(buildit, 0, sizeof(GIZBUILDIT));
            start_minimum.x = end_minimum.x = 1000000.0f;
            start_maximum.x = end_maximum.x = -1000000.0f;
            start_minimum.y = end_minimum.y = 1000000.0f;
            start_maximum.y = end_maximum.y = -1000000.0f;
            start_minimum.z = end_minimum.z = 1000000.0f;
            start_maximum.z = end_maximum.z = -1000000.0f;
            while (buildit->piece_count < 255) {
                string = NuStrIStr(scan, pair);
                if (!string) {
                    break;
                }
                if (ExtractMultipleStrings(string + pair_length, name, 63, 2, &string) == 2) {
                    if (NuSpecialFind(world->current_gscn, &buildit->pieces[buildit->piece_count].start_special, name[0], 1) &&
                        NuSpecialFind(world->current_gscn, &buildit->pieces[buildit->piece_count].end_special, name[1], 1)) {
                        mtx = NuSpecialGetDrawMtx(&buildit->pieces[buildit->piece_count].start_special);
                        buildit->pieces[buildit->piece_count].start_position = *(NUVEC *)&mtx->_30;
                        if (mtx->_30 < start_minimum.x) {
                            start_minimum.x = mtx->_30;
                        }
                        if (mtx->_30 > start_maximum.x) {
                            start_maximum.x = mtx->_30;
                        }
                        if (mtx->_31 < start_minimum.y) {
                            start_minimum.y = mtx->_31;
                        }
                        if (mtx->_31 > start_maximum.y) {
                            start_maximum.y = mtx->_31;
                        }
                        if (mtx->_32 < start_minimum.z) {
                            start_minimum.z = mtx->_32;
                        }
                        if (mtx->_32 > start_maximum.z) {
                            start_maximum.z = mtx->_32;
                        }
                        buildit->pieces[buildit->piece_count].start_reflection_height = NO_TERRAIN;
                        buildit->pieces[buildit->piece_count].start_mtx = *mtx;
                        mtx = NuSpecialGetDrawMtx(&buildit->pieces[buildit->piece_count].end_special);
                        if (mtx->_30 < end_minimum.x) {
                            end_minimum.x = mtx->_30;
                        }
                        if (mtx->_30 > end_maximum.x) {
                            end_maximum.x = mtx->_30;
                        }
                        if (mtx->_31 < end_minimum.y) {
                            end_minimum.y = mtx->_31;
                        }
                        if (mtx->_31 > end_maximum.y) {
                            end_maximum.y = mtx->_31;
                        }
                        if (mtx->_32 < end_minimum.z) {
                            end_minimum.z = mtx->_32;
                        }
                        if (mtx->_32 > end_maximum.z) {
                            end_maximum.z = mtx->_32;
                        }
                        buildit->pieces[buildit->piece_count].end_position = *(NUVEC *)&mtx->_30;
                        buildit->pieces[buildit->piece_count].end_reflection_height = NO_TERRAIN;
                        buildit->pieces[buildit->piece_count].wobble_time = 0.0f;
                        buildit->pieces[buildit->piece_count].wobble_time = 0.2f;
                        buildit->piece_count++;
                    }
                    scan = string;
                } else {
                    scan += pair_length;
                }
            }
            if (buildit->piece_count > 0) {
                buildit->start_position.x = (start_maximum.x + start_minimum.x) * 0.5f;
                buildit->start_position.y = (start_maximum.y + start_minimum.y) * 0.5f;
                buildit->start_position.z = (start_maximum.z + start_minimum.z) * 0.5f;
                dx = start_maximum.x - start_minimum.x;
                dz = start_maximum.z - start_minimum.z;
                if (dx > dz) {
                    buildit->radius = dx;
                } else {
                    buildit->radius = dz;
                }
                buildit->radius *= g_unk038a7460;
                buildit->flags = GIZBUILDIT_START_PUSH | GIZBUILDIT_PUSH_WHILE_BUILDING;
                buildit->area_hack = -1;
                buildit->collide_y_scale = 100;
                buildit->size = sizeof(GIZBUILDIT) + (buildit->piece_count - 1) * sizeof(GIZBUILDITPIECE);
                buildit->position.x = (end_maximum.x + end_minimum.x) * 0.5f;
                buildit->name[0] = 0;
                buildit->position.y = (end_maximum.y + end_minimum.y) * 0.5f;
                buildit->position.z = (end_maximum.z + end_minimum.z) * 0.5f;
                NuStrCpy(key, "name=\"");
                string = NuStrIStr(cursor, key);
                if (string) {
                    number = ExtractConfigString(string + NuStrLen(key), value, 15, 0, 0, 0);
                    if (number > 0) {
                        NuStrCpy(buildit->name, value);
                    }
                }
                buildit->coin_value = buildit->piece_count * 50;
                if (GetSettingI(cursor, "coin_value=", &number) && number >= 0) {
                    buildit->coin_value = number;
                }
                buildit->hop_mul = 1.0f;
                if (GetSettingF(cursor, "hop_mul=", &setting)) {
                    buildit->hop_mul = setting;
                }
                buildit->coin_y_offset = 0.0f;
                if (GetSettingF(cursor, "coin_y_offset=", &setting)) {
                    buildit->coin_y_offset = setting;
                }
                buildit->move_set_size = 1;
                if (GetSettingI(cursor, "move_set_size=", &number)) {
                    if (number < 1) {
                        number = 1;
                    } else if (number > buildit->piece_count) {
                        number = buildit->piece_count;
                    }
                    buildit->move_set_size = number;
                }
                if (GetSettingI(cursor, "clunk_angle=", &number)) {
                    buildit->clunk_angle = number * 0x10000 / 360;
                    buildit->flags |= GIZBUILDIT_CLUNK_ANGLE;
                }
                buildit->character[0] = 0;
                NuStrCpy(key, "character=\"");
                string = NuStrIStr(cursor, key);
                if (string) {
                    number = ExtractConfigString(string + NuStrLen(key), value, 31, 0, 0, 0);
                    if (number > 0) {
                        NuStrCpy(buildit->character, value);
                        buildit->flags |= GIZBUILDIT_CHARACTER;
                    }
                }
                NuStrCpy(key, "start_push_off");
                string = NuStrIStr(cursor, key);
                if (string) {
                    buildit->flags &= ~GIZBUILDIT_START_PUSH;
                }
                NuStrCpy(key, "end_push_on");
                string = NuStrIStr(cursor, key);
                if (string) {
                    buildit->flags |= GIZBUILDIT_END_PUSH;
                }
                NuStrCpy(key, "push_from_pieces");
                string = NuStrIStr(cursor, key);
                if (string) {
                    buildit->flags |= GIZBUILDIT_PIECE_PUSH;
                }
                NuStrCpy(key, "dont_push_while_building");
                string = NuStrIStr(cursor, key);
                if (string) {
                    buildit->flags &= ~GIZBUILDIT_PUSH_WHILE_BUILDING;
                }
                if (GetSettingI(cursor, "area_hack=", &number) && number >= 0 && number < 4) {
                    buildit->area_hack = number;
                }
                if (GetSettingF(cursor, "collide_y_scale=", &setting)) {
                    number = (int)NuFabs(setting) * 100.0f;
                    if (number > 255) {
                        number = 255;
                    }
                    buildit->collide_y_scale = number;
                }
                buildit = (GIZBUILDIT *)((char *)buildit + buildit->size);
                world->buildit_count++;
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (world->buildit_count > 0) {
        GIZBUILDIT *first = world->buildit_buffer;

        world->giz_buffer.intaddr = ((int)buildit + 3) & ~3;
        world->buildits = (GIZBUILDIT **)world->giz_buffer.voidptr;
        for (number = 0; number < world->buildit_count; number++) {
            world->buildits[number] = first;
            first = (GIZBUILDIT *)((char *)first + first->size);
        }
        world->giz_buffer.voidptr = &world->buildits[number];
    } else {
        world->buildit_buffer = NULL;
    }
    CheckOverflow(world);
    return 1;
}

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
    return 1.0f - (1.0f - NU_SIN_LUT((int)((up * 16384.0f) + 16384.0f))) * up;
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
    ratio = 1.0f - (buildit->time / buildit->step_time);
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
        rotation_mtx._30 = ((end.x - start.x) * ratio) + start.x;
        rotation_mtx._31 = ((end.y - start.y) * ratio) + (NU_SIN_LUT((int)(ratio * 32768.0f)) * 0.1f) + start.y;
        rotation_mtx._32 = ((end.z - start.z) * ratio) + start.z;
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
    int nearest_piece = 0;
    float radius;
    NUVEC maximum = v000;
    NUVEC minimum = v000;
    NUVEC nearest;
    NUVEC piece;
    NUVEC position;
    NUVEC start;
    NUVEC centre;
    float nearest_distance;
    float distance;
    float dx;
    float dz;
    int i;
    int count;

    if (!object || !buildit) {
        return;
    }
    position = object->collision_position;
    minimum.x = 1.0e9f;
    minimum.z = 1.0e9f;
    maximum.x = -1.0e9f;
    maximum.z = -1.0e9f;
    start = buildit->start_position;
    if (buildit->flags & GIZBUILDIT_PIECE_PUSH) {
        nearest_distance = 1.0e9f;
        for (i = 0; i < buildit->piece_count; i++) {
            piece = *NuSpecialGetDrawPos(&buildit->pieces[i].start_special);
            dx = piece.x - position.x;
            dz = piece.z - position.z;
            dx *= dx;
            dz *= dz;
            distance = dx + dz;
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
        count = buildit->piece_count;
        for (i = 0; i < count; i++) {
            piece = *NuSpecialGetDrawPos(&buildit->pieces[i].start_special);
            dx = piece.x - start.x;
            dz = piece.z - start.z;
            maximum.x = maximum.x > dx ? maximum.x : dx;
            maximum.z = maximum.z > dz ? maximum.z : dz;
            minimum.x = minimum.x < dx ? minimum.x : dx;
            minimum.z = minimum.z < dz ? minimum.z : dz;
        }
        radius = maximum.x * maximum.x + maximum.z * maximum.z;
        radius = NuFsqrt(radius);
    }
    maximum.x += nearest.x;
    maximum.z += nearest.z;
    minimum.x += nearest.x;
    minimum.z += nearest.z;
    PushAway(&nearest, radius, &minimum, &maximum, object, 0, 1.0f, 0);
}

extern "C" void BuildItPushAwayFromEnd(GAMEOBJECT *object) {
    GIZBUILDIT *buildit;
    NUVEC centre;
    NUVEC nearest;
    NUVEC position;
    NUVEC end;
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
    int j;
    float largest_distance = -1.0e9f;

    position = object->collision_position;
    for (i = 0; i < WORLD->buildit_count; i++) {
        buildit = WORLD->buildits[i];
        nearest = v000;
        if (!(buildit->flags & GIZBUILDIT_END_PUSH) || !buildit->active || buildit->built_count <= 0) {
            continue;
        }
        end = buildit->position;
        minimum.x = 1.0e9f;
        minimum.z = 1.0e9f;
        maximum.x = -1.0e9f;
        maximum.z = -1.0e9f;
        if (buildit->flags & GIZBUILDIT_PIECE_PUSH) {
            nearest_distance = 1.0e9f;
            for (j = 0; j < buildit->built_count; j++) {
                piece = *NuSpecialGetDrawPos(&buildit->pieces[j].end_special);
                dx = piece.x - position.x;
                dz = piece.z - position.z;
                distance = (dx * dx) + (dz * dz);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = piece;
                    nearest_piece = j;
                }
            }
            NuSpecialGetBounds(&buildit->pieces[nearest_piece].start_special, &minimum, &maximum);
            NuSpecialGetRadius(&buildit->pieces[nearest_piece].start_special, &centre, &radius);
        } else {
            nearest.y = end.y;
            for (j = 0; j < buildit->built_count; j++) {
                piece = *NuSpecialGetDrawPos(&buildit->pieces[j].end_special);
                nearest.x += piece.x;
                nearest.z += piece.z;
                dx = piece.x - end.x;
                dz = piece.z - end.z;
                maximum.x = maximum.x > dx ? maximum.x : dx;
                maximum.z = maximum.z > dz ? maximum.z : dz;
                minimum.x = minimum.x < dx ? minimum.x : dx;
                minimum.z = minimum.z < dz ? minimum.z : dz;
                distance = (dx * dx) + (dz * dz);
                if (distance > largest_distance) {
                    largest_distance = distance;
                }
            }
            nearest.x /= buildit->built_count;
            nearest.z /= buildit->built_count;
            radius = NuFsqrt(largest_distance);
        }
        maximum.x += nearest.x;
        maximum.y = nearest.y + 0.01f;
        maximum.z += nearest.z;
        minimum.x += nearest.x;
        minimum.y = nearest.y;
        minimum.z += nearest.z;
        PushAway(&nearest, radius, &minimum, &maximum, object, 0, 1.0f, 0);
    }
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
        if (buildit && buildit->built_count >= 3 && buildit->built_count < 8) {
            if (ObstacleChain_GetPhase(world, 9) == 1) {
                first[0] = 3;
                count[0] = 5;
                sets = 1;
            }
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

/* Which pieces the level lets the players build. 0 when it has no rules for it. */
extern "C" int LevBuildIt_TurnOff(WORLDINFO *world, GIZBUILDIT *buildit) {
    int lock_first = 0;
    int hide_others = 0;
    GIZBUILDITPIECE *piece;
    int bricks;
    int first;
    int last;
    int count;
    int locked;
    int visible;
    int i;

    switch (world->level_idx) {
        case 0x69:
            if (buildit != LevBuildIt[0]) {
                return 0;
            }
            if (buildit->built_count <= 3 && ObstacleChain_GetPhase(world, 9) != 1) {
                first = 3;
                count = 5;
            } else if (buildit->built_count <= 8 && ObstacleChain_GetPhase(world, 0) != 1) {
                first = 8;
                count = 1;
            } else {
                return 0;
            }
            break;
        case 0xb0:
            if (!LevBuildIt[0]) {
                return 0;
            }
            for (i = 0; i < 7; i++) {
                if (buildit == LevBuildIt[i]) {
                    break;
                }
            }
            if (i >= 7) {
                return 0;
            }
            bricks = Game.gold_bricks;
            if (i == -1) {
                return 0;
            }
            if (bricks < LevBuildIt[i]->piece_count) {
                if (bricks < 0) {
                    bricks = 0;
                }
                first = bricks;
                count = LevBuildIt[i]->piece_count - bricks;
                lock_first = 1;
                hide_others = 1;
                break;
            }
            if (buildit->complete || buildit->built_count) {
                return 0;
            }
            locked = !LevBuildIt_CanStart(world, LevBuildIt[i]);
            piece = buildit->pieces;
            for (i = 0; i < buildit->piece_count; i++, piece++) {
                piece->locked = locked;
                NuSpecialSetVisibility(&buildit->pieces[i].start_special, 1);
            }
            return 1;
        default:
            return 0;
    }
    if (first == -1 || count <= 0) {
        return 0;
    }
    last = first + count - 1;
    piece = buildit->pieces;
    for (i = 0; i < buildit->piece_count; i++, piece++) {
        visible = 1;
        if (i >= first) {
            piece->locked = 1;
            if (i <= last) {
                visible = 0;
            }
        } else {
            piece->locked = lock_first != 0;
        }
        if (hide_others || (i >= first && i <= last)) {
            NuSpecialSetVisibility(&buildit->pieces[i].start_special, visible);
        }
    }
    return 1;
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
                    if (WORLD->level_idx == 0xb && NuSpecialExistsFn(&LevHSpecial[0])) {
                        NuSpecialSetVisibility(&LevHSpecial[0], 0);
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

extern "C" void BuildIts_UpdateAfterCharacters(WORLDINFO *world) {
    GIZBUILDIT *buildit;
    GIZBUILDITPIECE *piece;
    GAMEOBJECT *builder;
    ADDPART params;
    NUMTX mtx;
    NUVEC position;
    NUVEC offset;
    NUVEC momentum;
    NUVEC direction;
    NUVEC axis;
    float time;
    float buzz;
    float chance;
    float ratio;
    int buzz_frames;
    int stop;
    int has_rules;
    int hearts;
    int angle;
    int i;
    int j;

    if (!world->buildit_buffer) {
        return;
    }
    if (g_unk00660c4c > 0.0f) {
        g_unk00660c4c -= FRAMETIME;
    }
    for (i = 0; i < world->buildit_count; i++) {
        buildit = world->buildits[i];
        if (!buildit->active) {
            continue;
        }
        if (buildit->complete == 1) {
            buildit->time += FRAMETIME;
            if (buildit->time >= 0.6f) {
                g_unk03706058 = 1;
                BuildIt_Finish(buildit);
                if (buildit->character[0]) {
                    position = buildit->position;
                    builder = ActivateCharacter(buildit->character, &position, 0);
                    if (builder) {
                        AddGameDebris(world->game_debris_sys, 0x59, &builder->collision_position);
                    } else {
                        for (j = 0; j < buildit->piece_count; j++) {
                            params = Default_ADDPART;
                            params.hspecial = &buildit->pieces[j].end_special;
                            params.mtx = NuSpecialGetDrawMtx(&buildit->pieces[j].end_special);
                            SetKillPartMom(&momentum);
                            params.mom = &momentum;
                            params.radius = 0.1f;
                            params.collide_radius = 0.1f;
                            params.gravity = -5.0f;
                            params.frametime = FRAMETIME;
                            params.StopFn = PartStop_Flickerer;
                            params.DrawFn = PartDraw_Flickerer;
                            params.ImpactFn = PartImpact_Brick;
                            AddPart(&params);
                        }
                    }
                }
                position = buildit->pieces[buildit->piece_count - 1].end_position;
                position.y += buildit->coin_y_offset;
                PlaySfx("MK-Pickup", &position);
                if (world->level_idx == 0x70 && buildit == LevBuildIt[0]) {
                    PlaySfx("CarbonFreezeCrane", &position);
                }
                NewRumbleAllPlayers(0.75f, 0.1f, 0);
                GameCam_Judder(GameCam, -0.4f, 0, NULL);
                hearts = ReleaseHearts();
                if (buildit->coin_value > 0 || hearts) {
                    NuVecRotateX(&direction, &v001, -0x2000);
                    NuVecRotateY(&direction, &direction,
                                 NuAtan2D(buildit->start_position.x - position.x, buildit->start_position.z - position.z));
                    AddPickups(buildit->coin_value, hearts, 0, &position, &direction, 2.0f, -1, 1.75f, NO_TERRAIN, NULL, 1,
                               WORLD->area_index == 27);
                }
                time = 1.0f;
            } else {
                time = buildit->time * 1.6666666f;
            }
            for (j = 0; j < buildit->piece_count; j++) {
                position = buildit->pieces[j].end_position;
                float height = NU_SIN_LUT((int)(time * 32768.0f)) * 0.2f;

                if (buildit->flags & GIZBUILDIT_CLUNK_ANGLE) {
                    offset.x = 0.0f;
                    offset.z = height;
                    offset.y = 0.0f;
                    NuVecRotateY(&offset, &offset, buildit->clunk_angle);
                } else {
                    offset.x = 0.0f;
                    offset.y = height;
                    offset.z = 0.0f;
                }
                NuVecAdd(&position, &position, &offset);
                NuSpecialSetDrawPos(&buildit->pieces[j].end_special, &position);
            }
        } else if (buildit->complete == 0) {
            buzz_frames = 0;
            buzz = 0.0f;
            if (buildit->being_built) {
                builder = GetBuilder(buildit);
                time = buildit->time;
                buildit->time -= FRAMETIME;
                if (buildit->time <= 0.0f) {
                    NuSpecialSetVisibility(&buildit->pieces[buildit->built_count].start_special, 0);
                    NuSpecialSetVisibility(&buildit->pieces[buildit->built_count].end_special, 1);
                    PlaySfx("LegoForm", NuSpecialGetDrawPos(&buildit->pieces[buildit->built_count].end_special));
                    buildit->built_count++;
                    stop = 0;
                    if (buildit->built_count == buildit->piece_count) {
                        buildit->complete = 1;
                        buildit->time = 0.0f;
                        for (j = 0; j < buildit->piece_count; j++) {
                            AddGameDebris(WORLD->game_debris_sys, RANDOM(6) + 0x49, &buildit->pieces[j].end_position);
                        }
                        buzz = 0.1f;
                    } else {
                        BuildIt_SetStepTime(buildit, builder);
                        buzz_frames = 1;
                        stop = LevBuildIt_Stop(world, buildit);
                    }
                    if (builder) {
                        if (buzz > 0.0f) {
                            NewBuzz(builder->player.pad->bound_pad, buzz);
                        } else if (buzz_frames) {
                            NewBuzzFrames(builder->player.pad->bound_pad, buzz_frames);
                        }
                        if (!stop && !buildit->complete && (builder->player.pad->buttons_held & 0x20)) {
                            builder->player.flags_e20_bit_16 = !builder->player.flags_e20_bit_16;
                            if (builder->player.buildit_speed < 10) {
                                builder->player.buildit_speed++;
                            }
                        } else {
                            ReleaseBuildIt(builder, buildit->complete);
                        }
                    }
                } else {
                    if (time == buildit->step_time) {
                        AddGameDebris(WORLD->game_debris_sys, RANDOM(6) + 0x49,
                                      NuSpecialGetDrawPos(&buildit->pieces[buildit->built_count].start_special));
                    }
                    NuSpecialSetVisibility(&buildit->pieces[buildit->built_count].start_special, 0);
                }
            } else {
                buildit->time = buildit->step_time = 0.3f;
                NuSpecialSetVisibility(&buildit->pieces[buildit->built_count].start_special, 1);
            }
        }
        if (buildit->complete) {
            continue;
        }
        has_rules = LevBuildIt_TurnOff(world, buildit);
        if (buildit->complete) {
            continue;
        }
        chance = 0.1f - (buildit->piece_count - buildit->built_count) * 0.002f;
        if (chance < 0.01f) {
            chance = 0.01f;
        }
        if (!buildit->reacting) {
            chance *= 0.1f;
        }
        piece = buildit->pieces;
        j = 0;
        while (j < buildit->piece_count) {
            mtx = piece->start_mtx;
            if (piece->wobble_time > 0.0f) {
                piece->wobble_time -= FRAMETIME;
                if (piece->wobble_time <= 0.0f && g_unk00660c4c <= 0.0f && (buildit->reacting || qrand() < 0x8000)) {
                    PlaySfx("LegoSingle", &buildit->start_position);
                    g_unk00660c4c = 0.2f * (qrand() * (1.0f / 65535.0f)) + 0.1f;
                }
            } else if (j >= buildit->built_count && (!has_rules || !piece->locked) && NuSpecialGetOnScreenFn(&piece->start_special) &&
                       qrand() * (1.0f / 65535.0f) < chance) {
                piece->wobble_time = 0.2f;
                piece->wobble_direction = RANDOM(6);
            }
            if (piece->wobble_time > 0.0f) {
                ratio = piece->wobble_time * 5.0f;
                angle = NU_SIN_LUT((int)((1.0f - ratio) * 65536.0f)) * 3640.0f;
                if (piece->wobble_direction & 1) {
                    angle = -angle;
                }
                if (piece->wobble_direction == 0 || piece->wobble_direction == 1) {
                    NuMtxGetXAxis(&mtx, &axis);
                    NuMtxPreRotateX(&mtx, BuildIt_ScaleWobbleRotation(&axis) * angle);
                } else if (piece->wobble_direction == 2 || piece->wobble_direction == 3) {
                    NuMtxGetYAxis(&mtx, &axis);
                    NuMtxPreRotateY(&mtx, BuildIt_ScaleWobbleRotation(&axis) * angle);
                } else {
                    NuMtxGetZAxis(&mtx, &axis);
                    NuMtxPreRotateZ(&mtx, BuildIt_ScaleWobbleRotation(&axis) * angle);
                }
                mtx._31 += NU_SIN_LUT((int)(ratio * 32768.0f)) * buildit->hop_mul * 0.05f;
            }
            NuSpecialSetDrawMtx(&piece->start_special, &mtx);
            j++, piece++;
        }
    }
}
