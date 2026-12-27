// from saga-pc src/legoapi/gizspinner.cpp
extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/gameanim.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/obstacles.h"
#include "legoapi/spinners.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/players.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"

    int MatrixReflectionVU0_AXISY(NUMTX *mtx, float height, NUMTX *reflection);
    void CheckOverflow(WORLDINFO *world);
    int GetSettingI(char *text, char *name, int *value);
    int GetSettingF(char *text, char *name, float *value);
    int ExtractConfigString(char *text, char *dest, int max, int spaces, int any, int slashes);
}
#include "nu2api/numath/vumtx.h"
#include <string.h>

extern "C" {

    static int Spinner_GetState(GIZSPINNER *spinner) {
        return GameAnimSet_IsAnimationReset(spinner->anim_set) != 0         ? 0
               : GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) != 0 ? 2
                                                                            : 1;
    }

    /* Reads the spinners from the text of a level. */
    int Spinners_Configure(WORLDINFO *world, char *text) {
        char specials[8 * 64 * sizeof(NUHSPECIAL)];
        char name[64];
        char end_name[32];
        char start_name[32];
        char key[32];
        NUVEC min;
        NUVEC max;
        NUHSPECIAL special;
        GIZSPINNER *spinner;
        char *start;
        char *next;
        char *end;
        char *cursor;
        char *found;
        char saved;
        int length;
        int value;
        float width;
        float depth;
        float collide_radius;
        float target_radius;
        float setting;
        int j;

        if (text == NULL) {
            return 0;
        }
        spinner = (GIZSPINNER *)(((unsigned int)world->giz_buffer.voidptr + 3) & ~3);
        world->giz_buffer.voidptr = spinner;
        world->spinners = spinner;
        NuStrCpy(start_name, "spinner_start");
        NuStrCpy(end_name, "spinner_end");
        text = NuStrIStr(text, start_name);
        while (text != NULL && world->spinner_count < 8) {
            start = text + NuStrLen(start_name);
            next = NuStrIStr(start, start_name);
            end = NuStrIStr(start, end_name);
            if (end != NULL && (next == NULL || next >= end)) {
                saved = *end;
                *end = 0;
                memset(spinner, 0, sizeof(GIZSPINNER));
                spinner->speed = 1.0f;
                NuStrCpy(key, "spin_obj=\"");
                found = NuStrIStr(start, key);
                if (found != NULL) {
                    length = NuStrLen(key);
                    value = ExtractConfigString(found + length, name, 63, 0, 0, 0);
                    if (value > 0 && NuSpecialFind(world->current_gscn, &spinner->special, name, 1) != 0) {
                        spinner->position = *NuSpecialGetDrawPos(&spinner->special);
                        NuStrCpy(key, "reset_spinner");
                        if (NuStrIStr(start, key) != NULL) {
                            spinner->obstacle = Obstacle_FindFromHSpecial(world, &spinner->special, NULL);
                            spinner->obstacle->has_spinner = 1;
                            spinner->flags |= 0x1000;
                        }
                        NuStrCpy(key, "move_obj=\"");
                        length = NuStrLen(key);
                        cursor = start;
                        while (spinner->object_count < 64) {
                            found = NuStrIStr(cursor, key);
                            if (found == NULL) {
                                break;
                            }
                            value = ExtractConfigString(found + length, name, 63, 0, 0, 0);
                            if (value > 0) {
                                cursor = found + value + length + 1;
                                if (NuSpecialFind(world->current_gscn, &special, name, 1) != 0 && NuSpecialGetInstAnim(&special) != NULL) {
                                    ((NUHSPECIAL *)specials)[world->spinner_count * 64 + spinner->object_count] = special;
                                    spinner->object_count++;
                                }
                            } else {
                                cursor += length;
                            }
                        }
                        if (spinner->object_count > 0) {
                            NuSpecialGetBounds(&spinner->special, &min, &max);
                            width = max.x - min.x;
                            depth = max.z - min.z;
                            if (width > depth) {
                                spinner->target_radius = width;
                            } else {
                                spinner->target_radius = depth;
                            }
                            spinner->target_y_offset = 0.0f;
                            spinner->collide_radius = spinner->target_radius * 0.5f;
                            spinner->target_radius *= 0.4f;
                            spinner->steps = 4;
                            spinner->paddle_offset = 0;
                            if (GetSettingF(start, "anim_speed=", &setting)) {
                                spinner->speed = setting;
                            }
                            if (GetSettingF(start, "target_radius=", &setting) && setting != 0.0f) {
                                target_radius = setting;
                                *(unsigned int *)&spinner->target_radius = *(unsigned int *)&target_radius & 0x7fffffff;
                            }
                            if (GetSettingF(start, "collide_radius=", &setting) && setting != 0.0f) {
                                collide_radius = setting;
                                *(unsigned int *)&spinner->target_radius = *(unsigned int *)&collide_radius & 0x7fffffff;
                            }
                            if (GetSettingF(start, "target_yoffset=", &setting)) {
                                spinner->target_y_offset = setting;
                            }
                            if (GetSettingI(start, "spinner_angle=", &value)) {
                                spinner->reset_rotation = (value << 16) / 360;
                            }
                            if (NuStrIStr(start, "reverse_spinner_rotation") != NULL) {
                                spinner->flags |= SPINNER_REVERSED;
                            }
                            if (NuStrIStr(start, "reverse_anim_direction") != NULL) {
                                spinner->flags |= SPINNER_ENDLESS;
                            }
                            if (NuStrIStr(start, "push_only") != NULL) {
                                spinner->flags |= SPINNER_PASSIVE;
                            }
                            if (NuStrIStr(start, "end_lock") != NULL) {
                                spinner->flags |= SPINNER_END_LOCK;
                            }
                            if (NuStrIStr(start, "forwards_only") != NULL) {
                                spinner->flags |= SPINNER_ONLY_FORWARDS;
                            }
                            if (NuStrIStr(start, "backwards_only") != NULL) {
                                spinner->flags |= SPINNER_ONLY_BACKWARDS;
                            }
                            if (GetSettingI(start, "paddle_count=", &value)) {
                                if (value < 1) {
                                    value = 1;
                                } else if (value > 5) {
                                    value = 5;
                                }
                                spinner->steps = value;
                            }
                            if (GetSettingI(start, "paddle_target_offset_angle=", &value)) {
                                spinner->paddle_offset = (value << 16) / 360;
                            }
                            if (NuStrIStr(start, "x_axis") != NULL && (spinner->flags & SPINNER_PASSIVE) == 0) {
                                spinner->flags |= SPINNER_X_AXIS;
                            }
                            world->spinner_count++;
                            spinner++;
                        }
                    }
                }
                *end = saved;
                text = end + NuStrLen(end_name);
            } else {
                text += NuStrLen(start_name);
            }
            text = NuStrIStr(text, start_name);
        }
        if (world->spinner_count > 0) {
            world->giz_buffer.voidptr = (void *)(((unsigned int)spinner + 3) & ~3);
            for (value = 0; value < world->spinner_count; value++) {
                world->spinners[value].anim_set = GameAnimSet_Create(world->game_anim_sys, &world->giz_buffer, &world->buffer_end, 0,
                                                                     world->spinners[value].object_count);
                if (world->spinners[value].anim_set != NULL) {
                    for (j = 0; j < world->spinners[value].object_count; j++) {
                        GameAnimSet_AddSpecial(world->spinners[value].anim_set, &((NUHSPECIAL *)specials)[value * 64 + j]);
                    }
                }
            }
        } else {
            world->spinners = NULL;
        }
        CheckOverflow(world);
        return 1;
    }

    /* Turns it back and lets go of the characters that push it. */
    void Spinner_SetToStart(GIZSPINNER *spinner) {
        NUMTX matrix;
        int i;

        if (spinner == NULL) {
            return;
        }
        spinner->rotation = spinner->reset_rotation;
        spinner->target_rotation = spinner->rotation;
        spinner->start_rotation = spinner->rotation;
        spinner->timer = 0.0f;
        spinner->player = -1;
        spinner->state = Spinner_GetState(spinner);
        VuMtxSetRotationY(&matrix, spinner->rotation);
        NuMtxTranslate(&matrix, &spinner->position);
        NuSpecialSetDrawMtx(&spinner->special, &matrix);
        spinner->flags = (spinner->flags & ~(SPINNER_PUSHED | SPINNER_NUDGE_POSITIVE | SPINNER_NUDGE_NEGATIVE)) | SPINNER_UNKNOWN_10;
        for (i = 0; i < 8; i++) {
            if (Player[i] != NULL && Player[i]->player.character_context == 0x29 && Player[i]->player.pushed_spinner == spinner) {
                Player[i]->player.character_context = -1;
            }
        }
    }

    void Spinners_Reset(WORLDINFO *world) {
        GIZSPINNER *spinner;
        int i;

        spinner = world->spinners;
        if (spinner == NULL) {
            return;
        }
        for (i = 0; i < world->spinner_count; ++i, ++spinner) {
            if (world->level_progress != NULL && (world->level_progress->flags & 2) != 0) {
                spinner->rotation = world->level_progress->spinners[i].rotation;
                if (world->level_progress->spinners[i].position == 1.0f) {
                    GameAnimSet_JumpToEnd(spinner->anim_set);
                } else {
                    GameAnimSet_JumpToAnimPos(spinner->anim_set, world->level_progress->spinners[i].position);
                }
            } else {
                spinner->rotation = spinner->reset_rotation;
                GameAnimSet_JumpToAnimPos(spinner->anim_set, 0.0f);
            }
            spinner->target_rotation = spinner->rotation;
            spinner->start_rotation = spinner->rotation;
            spinner->timer = 0.0f;
            spinner->player = -1;
            spinner->state = GameAnimSet_IsAnimationReset(spinner->anim_set) != 0         ? 0
                             : GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) != 0 ? 2
                                                                                          : 1;
            spinner->flags = (spinner->flags & ~0x300) | SPINNER_UNKNOWN_10;
            NewTerrPlatformsOff();
            spinner->floor_height = GameShadow(NULL, (NUVEC *)&NuSpecialGetMtx(&spinner->special)->_30, 5.0f, -1);
            if (spinner->floor_height != 2000000.0f && ShadowInfo() == 2) {
                spinner->flags |= SPINNER_OVER_PLATFORM;
            }
        }
    }

    GIZSPINNER *Spinner_Find(WORLDINFO *world, NUVEC *position, int passive) {
        GIZSPINNER *spinner;
        GIZSPINNER *best;
        float best_distance;
        float distance;
        int i;

        spinner = world->spinners;
        if (spinner == NULL) {
            return NULL;
        }
        best = NULL;
        best_distance = 10000.0f;
        for (i = 0; i < world->spinner_count; ++i, ++spinner) {
            if (passive != 0) {
                if ((spinner->flags & SPINNER_PASSIVE) == 0) {
                    continue;
                }
            } else if ((spinner->flags & SPINNER_PASSIVE) != 0) {
                continue;
            }
            if (NuSpecialGetVisibilityFn(&spinner->special) != 0) {
                distance = NuVecDistSqr(position, NuSpecialGetPos(&spinner->special), NULL);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = spinner;
                }
            }
        }
        return best;
    }

    GIZSPINNER *Spinner_FindBySpecialName(WORLDINFO *world, char *name) {
        int i;

        if (world == NULL || name == NULL) {
            return NULL;
        }
        for (i = 0; i < world->spinner_count; ++i) {
            GIZSPINNER *spinner = &world->spinners[i];

            if (spinner != NULL && NuStrCmp(NuSpecialGetName(&spinner->special), name) == 0) {
                return spinner;
            }
        }
        return NULL;
    }

    /* 0: it can't be pushed now, 1: it is hidden, 2: it is at its end, 3: it turns. */
    int Spinner_Spin(GIZSPINNER *spinner, int direction) {
        int step;

        if ((spinner->flags & SPINNER_ONLY_FORWARDS) != 0 && direction != SPINNER_PUSH_FORWARDS) {
            return 2;
        }
        if ((spinner->flags & SPINNER_ONLY_BACKWARDS) != 0 && direction != SPINNER_PUSH_BACKWARDS) {
            return 2;
        }
        if (spinner->rotation == spinner->target_rotation && !(spinner->timer > 0.0f) && spinner->anim_set != NULL &&
            spinner->player == -1) {
            if (GameAnimSet_GetVisibility(spinner->anim_set) != 2) {
                return 1;
            }
            if ((direction == SPINNER_PUSH_FORWARDS && (spinner->flags & SPINNER_ENDLESS) == 0) ||
                (direction != SPINNER_PUSH_FORWARDS && (spinner->flags & SPINNER_ENDLESS) != 0)) {
                if (GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) != 0) {
                    return 2;
                }
                GameAnimSet_SetTFactor(spinner->anim_set, spinner->speed);
                if (direction == SPINNER_PUSH_FORWARDS) {
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->flags |= SPINNER_FORWARDS;
                    } else {
                        spinner->flags &= ~SPINNER_FORWARDS;
                    }
                } else {
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->flags &= ~SPINNER_FORWARDS;
                    } else {
                        spinner->flags |= SPINNER_FORWARDS;
                    }
                }
            } else {
                if (GameAnimSet_IsAnimationReset(spinner->anim_set) != 0) {
                    return 2;
                }
                GameAnimSet_SetTFactor(spinner->anim_set, -spinner->speed);
                if (direction == SPINNER_PUSH_BACKWARDS) {
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->flags &= ~SPINNER_FORWARDS;
                    } else {
                        spinner->flags |= SPINNER_FORWARDS;
                    }
                } else {
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->flags |= SPINNER_FORWARDS;
                    } else {
                        spinner->flags &= ~SPINNER_FORWARDS;
                    }
                }
            }
            step = 0x10000 / spinner->steps;
            if ((spinner->flags & SPINNER_FORWARDS) != 0) {
                spinner->target_rotation = spinner->rotation + step;
            } else {
                spinner->target_rotation = spinner->rotation - step;
            }
            GameAnimSet_Play(spinner->anim_set);
            spinner->start_rotation = spinner->rotation;
            spinner->timer = 0.25f;
            return 3;
        }
        return 0;
    }

    int Spinner_Push(GIZSPINNER *spinner, int direction) {
        int step = (int)(FRAMETIME * 5461.0f);
        int result = 0;
        int at_start;
        int at_end;
        int moving;
        int let_go;
        int end_lock;

        spinner->flags &= ~(SPINNER_NUDGE_POSITIVE | SPINNER_NUDGE_NEGATIVE);
        if ((spinner->flags & SPINNER_HALTED) != 0) {
            spinner->flags &= ~SPINNER_HALTED;
        } else {
            at_start = GameAnimSet_IsAnimationReset(spinner->anim_set);
            at_end = GameAnimSet_IsAnimationFinished(spinner->anim_set, 0);
            end_lock = spinner->flags & SPINNER_END_LOCK;
            moving = 0;
            let_go = 0;
            if (direction == SPINNER_PUSH_FORWARDS) {
                if ((spinner->flags & SPINNER_ENDLESS) != 0) {
                    if (!at_start) {
                        if (at_end && end_lock) {
                            let_go = 1;
                        } else {
                            moving = 1;
                        }
                    }
                } else if (!at_end) {
                    moving = 1;
                }
                if (moving) {
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->rotation += step;
                    } else {
                        spinner->rotation -= step;
                    }
                    spinner->flags |= SPINNER_PUSHED;
                    result = 1;
                } else {
                    spinner->flags &= ~SPINNER_PUSHED;
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->flags |= SPINNER_NUDGE_POSITIVE;
                    } else {
                        spinner->flags |= SPINNER_NUDGE_NEGATIVE;
                    }
                    if (let_go) {
                        direction = -1;
                    }
                }
            } else {
                if ((spinner->flags & SPINNER_ENDLESS) != 0) {
                    if (!at_end) {
                        moving = 1;
                    }
                } else if (!at_start) {
                    if (at_end && end_lock) {
                        let_go = 1;
                    } else {
                        moving = 1;
                    }
                }
                if (moving) {
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->rotation -= step;
                    } else {
                        spinner->rotation += step;
                    }
                    spinner->flags |= SPINNER_PUSHED;
                    result = 1;
                } else {
                    spinner->flags &= ~SPINNER_PUSHED;
                    if ((spinner->flags & SPINNER_REVERSED) != 0) {
                        spinner->flags |= SPINNER_NUDGE_NEGATIVE;
                    } else {
                        spinner->flags |= SPINNER_NUDGE_POSITIVE;
                    }
                    if (let_go) {
                        direction = -1;
                    }
                }
            }
        }
        if (RotDiff(spinner->rotation, spinner->start_rotation) >= 0) {
            spinner->flags &= ~SPINNER_FORWARDS;
        } else {
            spinner->flags |= SPINNER_FORWARDS;
        }
        spinner->target_rotation = spinner->rotation;
        spinner->start_rotation = spinner->rotation;
        spinner->timer = 0.0f;
        spinner->player = direction;
        return result;
    }

    void Spinner_PushFail(GAMEOBJECT *object, GIZSPINNER *spinner) {
        NUVEC position;

        NewBuzzFrames(object->player.pad->bound_pad, 1);
        position.x = object->player.pushed_spinner->position.x;
        position.y = object->player.pushed_spinner->position.y + (0.25f * (qrand() / 65535.0f) + 0.15f);
        position.z = object->player.pushed_spinner->position.z;
        AddGameDebris(WORLD->game_debris_sys, 0, &position);
        AddGameDebris(WORLD->game_debris_sys, 0x55, &position);
        PlaySfx("fly_paddle_stuck", &position);
    }

    void Spinners_Update(WORLDINFO *world) {
        NUMTX matrix;
        NUVEC minimum;
        NUVEC maximum;
        GIZSPINNER *spinner;
        GAMEOBJECT *object;
        OBSTACLE *obstacle;
        int stopped;
        int index;
        int i;
        int radial;
        u16 movement;
        int difference;
        int previous_state;
        int no_judder;
        int nudge_positive;
        int nudge_negative;
        int playing;
        float speed;
        float radius;
        float dx;
        float dz;
        float blend;

        spinner = world->spinners;
        if (spinner == NULL) {
            return;
        }
        for (index = 0; index < world->spinner_count; index++, spinner++) {
            stopped = 0;
            no_judder = spinner->flags & SPINNER_UNKNOWN_10;
            spinner->flags &= ~SPINNER_UNKNOWN_10;
            nudge_positive = spinner->flags & SPINNER_NUDGE_POSITIVE;
            nudge_negative = spinner->flags & SPINNER_NUDGE_NEGATIVE;
            spinner->flags &= ~(SPINNER_NUDGE_POSITIVE | SPINNER_NUDGE_NEGATIVE);
            if ((spinner->flags & SPINNER_HALTED) != 0) {
                GameAnimSet_Stop(spinner->anim_set);
                stopped = 1;
            }
            if (NuSpecialGetVisibilityFn(&spinner->special) == 0) {
                if (VehicleArea != 0) {
                    obstacle = Obstacle_FindFromHSpecial(WORLD, &spinner->special, NULL);
                    if (obstacle != NULL && obstacle->chain != -1 && obstacle->chain_phase > 0) {
                        i = obstacle->chain_phase - 1;
                        if (ObstacleChain_GetPhase(WORLD, obstacle->chain) == i) {
                            obstacle = ObstacleChains_FindPhase(WORLD, obstacle->chain, i, NULL);
                            if (obstacle != NULL && obstacle->anim_set != NULL && GameAnimSet_IsAnimationReset(obstacle->anim_set) == 0) {
                                stopped = 1;
                            }
                        }
                    }
                }
                if (stopped == 0) {
                    goto next;
                }
            }
            minimum.x = spinner->position.x;
            minimum.x -= spinner->collide_radius;
            maximum.x = spinner->collide_radius + spinner->position.x;
            minimum.z = spinner->position.z;
            minimum.z -= spinner->collide_radius;
            maximum.z = spinner->collide_radius + spinner->position.z;
            if ((spinner->flags & SPINNER_PASSIVE) == 0) {
                object = Obj;
                for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
                    if ((object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0 || object->dead != 0 ||
                        (object->player.flags_e20 & 0x40) != 0 || object->player.character_context == 0x3d ||
                        object->player.character_context == 0x3b || object->player.character_context == 0x3e ||
                        minimum.x > object->collision_max.x || maximum.x < object->collision_min.x || minimum.z > object->collision_max.z ||
                        maximum.z < object->collision_min.z) {
                        continue;
                    }
                    radius = object->bounds_radius + spinner->collide_radius + 0.5f;
                    dx = object->position.x - spinner->position.x;
                    dz = object->position.z - spinner->position.z;
                    if (!(dx * dx + dz * dz < radius * radius)) {
                        continue;
                    }
                    radial = dx == 0.0f && dz == 0.0f ? qrand() : NuAtan2D(dx, dz);
                    if (object->velocity.x == 0.0f && object->velocity.z == 0.0f) {
                        speed = object->character_data->game_character->tiptoe_speed;
                        movement = object->facing_angle;
                    } else {
                        movement = NuAtan2D(object->velocity.x, object->velocity.z);
                        speed = NuFsqrt(object->velocity.x * object->velocity.x + object->velocity.z * object->velocity.z);
                        if (speed < object->character_data->game_character->tiptoe_speed) {
                            speed = object->character_data->game_character->tiptoe_speed;
                        } else if (speed < object->character_data->game_character->run_speed) {
                            speed = object->character_data->game_character->run_speed;
                        }
                    }
                    if (RotDiff(radial, movement) < 0) {
                        radial += 0xcaab;
                    } else {
                        radial += 0x3555;
                    }
                    object->velocity.x = NU_SIN_LUT((u16)radial) * speed;
                    object->velocity.z = NU_COS_LUT((u16)radial) * speed;
                }
            }
            if (stopped == 0) {
                previous_state = spinner->state;
                if (spinner->timer > 0.0f) {
                    spinner->timer -= FRAMETIME;
                    if (spinner->timer <= 0.0f) {
                        spinner->rotation = spinner->target_rotation;
                        GameAnimSet_Stop(spinner->anim_set);
                    } else {
                        blend = NU_SIN_LUT((int)((1.0f - spinner->timer * 4.0f) * 16384.0f));
                        difference = RotDiff(spinner->start_rotation, spinner->target_rotation);
                        if ((spinner->flags & SPINNER_FORWARDS) != 0 && difference < 0) {
                            difference += 0x10000;
                        } else if ((spinner->flags & SPINNER_FORWARDS) == 0 && difference > 0) {
                            difference -= 0x10000;
                        }
                        spinner->rotation = (int)(difference * blend + spinner->start_rotation);
                    }
                } else if (spinner->player != -1) {
                    playing = 0;
                    if ((spinner->player == SPINNER_PUSH_FORWARDS && (spinner->flags & SPINNER_ENDLESS) == 0) ||
                        (spinner->player != SPINNER_PUSH_FORWARDS && (spinner->flags & SPINNER_ENDLESS) != 0)) {
                        if (GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) == 0) {
                            GameAnimSet_SetTFactor(spinner->anim_set, spinner->speed);
                            playing = 1;
                        }
                    } else {
                        if (GameAnimSet_IsAnimationReset(spinner->anim_set) == 0) {
                            GameAnimSet_SetTFactor(spinner->anim_set, -spinner->speed);
                            playing = 1;
                        }
                    }
                    if (playing != 0) {
                        GameAnimSet_Play(spinner->anim_set);
                    } else {
                        GameAnimSet_Stop(spinner->anim_set);
                    }
                } else {
                    GameAnimSet_Stop(spinner->anim_set);
                    spinner->flags &= ~SPINNER_PUSHED;
                }
                VuMtxSetRotationY(&matrix, spinner->rotation);
                if (nudge_positive != 0) {
                    VuMtxRotateY(&matrix, 0x222);
                } else if (nudge_negative != 0) {
                    VuMtxRotateY(&matrix, -0x222);
                }
                NuMtxTranslate(&matrix, &spinner->position);
                NuSpecialSetDrawMtx(&spinner->special, &matrix);
                spinner->state = Spinner_GetState(spinner);
                if (no_judder == 0 && previous_state == 1 && spinner->state != 1) {
                    NewRumbleAllPlayers(0.0f, 0.1f, 0);
                    GameCam_Judder(GameCam, -0.2f, 0, NULL);
                    PlaySfx("fly_paddle_stuck", &spinner->position);
                    spinner->flags |= 0x2000;
                }
            }
        next:
            spinner->player = -1;
        }
    }

    /* The nearest paddle that a character can reach. */
    NUVEC *Spinner_Target(WORLDINFO *world, NUVEC *position, NUVEC *direction, float range, float range_squared, int directed) {
        GIZSPINNER *spinner = world->spinners;
        NUVEC target = v000;
        NUVEC best_target = v000;
        NUVEC facing = *direction;
        NUVEC minimum;
        NUVEC maximum;
        NUVEC normal;
        NUVEC delta;
        NUVEC towards;
        NUVEC *best;
        float best_dot;
        float distance;
        float dot;
        int step;
        int i;
        int j;
        u16 angle;
        u16 normal_angle;
        u16 cone;

        if (spinner == NULL) {
            return NULL;
        }
        best = NULL;
        best_dot = 0.0f;
        minimum.x = position->x - range;
        minimum.z = position->z - range;
        maximum.x = position->x + range;
        maximum.z = position->z + range;
        for (i = 0; i < world->spinner_count; i++, spinner++) {
            if (NuSpecialGetVisibilityFn(&spinner->special) == 0 || (spinner->flags & SPINNER_PASSIVE) != 0 ||
                spinner->position.x < minimum.x || spinner->position.x > maximum.x || spinner->position.z < minimum.z ||
                spinner->position.z > maximum.z) {
                continue;
            }
            target.y = spinner->position.y + spinner->target_y_offset;
            step = 0x10000 / spinner->steps;
            angle = spinner->paddle_offset + spinner->reset_rotation + spinner->rotation;
            normal_angle = angle + 0x4000;
            for (j = 0; j < spinner->steps; j++, angle += step, normal_angle += step) {
                target.x = NU_SIN_LUT(angle) * spinner->target_radius + spinner->position.x;
                target.z = (NU_COS_LUT(angle) * spinner->target_radius) + spinner->position.z;
                normal.x = NU_SIN_LUT(normal_angle);
                normal.z = NU_COS_LUT(normal_angle);
                if (directed == 0) {
                    NuVecRotateY(&towards, &v001, NuAtan2D(spinner->position.x - position->x, spinner->position.z - position->z));
                    dot = NuFabs(towards.x * normal.x + towards.z * normal.z);
                } else {
                    dot = NuFabs(normal.z * direction->z + normal.x * direction->x);
                }
                if (!(dot > NU_COS_LUT(0x2000))) {
                    continue;
                }
                distance = NuVecDistSqr(&target, position, &delta);
                if (!(distance < range_squared)) {
                    continue;
                }
                if (directed == 0) {
                    NuVecRotateY(&facing, &v001, NuAtan2D(target.x - position->x, target.z - position->z));
                } else {
                    facing = *direction;
                }
                NuVecNorm(&delta, &delta);
                dot = NuVecDot(&delta, &facing);
                if (distance < TargetDist_Near2 && directed != 0) {
                    cone = TargetDeg_Near;
                } else if (distance < TargetDist_Mid2) {
                    cone = TargetDeg_Mid;
                } else {
                    cone = TargetDeg_Far;
                }
                if (dot > NU_COS_LUT(cone)) {
                    NuVecRotateY(&delta, &v001, NuAtan2D(target.x - position->x, target.z - position->z));
                    dot = delta.x * facing.x + delta.z * facing.z;
                    if (dot > best_dot) {
                        NuVecAdd(&best_target, &v000, &target);
                        best = &best_target;
                        best_dot = dot;
                    }
                }
            }
        }
        return best;
    }

    void Spinners_StoreProgress(WORLDINFO *world) {
        GIZSPINNER *spinner;
        int i;

        if (world->level_progress == NULL || world->spinners == NULL) {
            return;
        }
        spinner = world->spinners;
        for (i = 0; i < world->spinner_count; i++, spinner++) {
            world->level_progress->spinners[i].rotation = spinner->target_rotation;
            if (GameAnimSet_IsAnimationReset(spinner->anim_set) != 0) {
                world->level_progress->spinners[i].position = 0.0f;
            }
            if (GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) != 0) {
                world->level_progress->spinners[i].position = 1.0f;
            } else {
                world->level_progress->spinners[i].position = GameAnimSet_GetAnimPos(spinner->anim_set, 0);
            }
        }
    }

    void Spinners_DrawReflections(WORLDINFO *world) {
        NUMTX reflection;
        NUMTX *matrix;
        GIZSPINNER *spinner;
        float height;
        int i;

        if (world == NULL) {
            return;
        }
        spinner = world->spinners;
        if (spinner == NULL) {
            return;
        }
        for (i = 0; i < world->spinner_count; i++, spinner++) {
            if (spinner != NULL && (spinner->flags & SPINNER_OVER_PLATFORM) != 0 && NuSpecialExistsFn(&spinner->special) != 0 &&
                NuSpecialGetVisibilityFn(&spinner->special) != 0) {
                height = spinner->floor_height;
                matrix = NuSpecialGetDrawMtx(&spinner->special);
                if (MatrixReflectionVU0_AXISY(matrix, height, &reflection) != 0) {
                    NuRndrStartReflectionRender(0);
                    NuSpecialDrawAt(&spinner->special, &reflection);
                    NuRndrEndReflectionRender();
                }
            }
        }
    }
}
