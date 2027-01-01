// from saga-pc src/legogame/cable.cpp
#include "legogame/cable.h"
#include "legogame/levels.h"
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/gamepads.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/gamecam.h"
#include "legogame/game_obj.h"
#include "legogame/players.h"
#include "legogame/zipup.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <math.h>
#include <string.h>

#define MAX_CABLES 8

/* A leg of a walker that the cable is wound around. */
#define CABLE_LEG(cable, leg) ((NUVEC *)&(cable)->target->player.locator_matrices[atat_locators[leg]]._30)

extern "C" {
    void PlaySfx(char *name, NUVEC *position);
    int XZLinesIntersect(NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *d, float *first, float *second);
    float NuLineToPointDistSqrEx(NUVEC *start, NUVEC *end, NUVEC *point, NUVEC *closest);
    extern int Done_AnyTowCable;
    extern NUMTL *g_unk037106f0;
}

int FaceOpponent(GAMEOBJECT *object, NUVEC *position);
extern NUMTL *ropemtl;

static int atat_locators[4] = {0, 1, 2, 3};
static float cable_speed = 10.0f;
float max_cable_length = 10.0f;
static float tow_length = 6.0f;
static float targetmomf = 3.0f;
static float ownermomf = 5.0f;
static float cable_gravity = 3.0f;
static float cable_damping = 2.0f;
static float nsegments_per_unit = 6.0f;
static float cable_slack = 1.0f;
static float slack_factor = 1.0f;
static int solid_cable;
static int nsegments_drawn;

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

extern "C" void UpdateCables(void) {
    NUVEC path[16];
    NUVEC source_impulse;
    NUVEC closest;
    NUVEC offset;
    NUVEC delta;
    CABLE *cable;
    float along0;
    float along1;
    int index;

    cable = g_unk03735fe0;
    for (index = 0; index < MAX_CABLES; index++, cable++) {
        int release;
        int snapped;
        int count;
        int i;
        float distance;
        if (!cable->active) {
            continue;
        }
        if (cable->released) {
            int grounded = 1;
            cable->total_length = 0.0f;
            for (i = 0; i < cable->point_count; i++) {
                float ground = GameShadow(NULL, &cable->points[i], 5.0f, -1);
                if (ground == 2000000.0f) {
                    ground = cable->points[i].y;
                }
                cable->velocities[i].x -= cable->velocities[i].x * cable_damping * FRAMETIME;
                cable->velocities[i].y -= cable_gravity * FRAMETIME;
                cable->velocities[i].z -= cable->velocities[i].z * (cable_damping * FRAMETIME);
                cable->points[i].x += FRAMETIME * cable->velocities[i].x;
                cable->points[i].y += FRAMETIME * cable->velocities[i].y;
                cable->points[i].z += cable->velocities[i].z * FRAMETIME;
                if (cable->points[i].y < ground) {
                    cable->points[i].y = ground;
                } else {
                    grounded = 0;
                }
                if (i < cable->point_count - 1) {
                    cable->segment_lengths[i] = NuVecDist(&cable->points[i + 1], &cable->points[i], &delta);
                    cable->total_length += cable->segment_lengths[i];
                }
            }
            if (grounded) {
                if (cable->source && cable->source->cable == cable) {
                    cable->source->cable = NULL;
                }
                memset(cable, 0, sizeof(*cable));
            }
            continue;
        }
        release = 0;
        snapped = 0;
        if (cable->target && cable->target->floor_height < -100.0f) {
            release = 1;
        }
        if (!cable->source || !(cable->source->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || cable->source->dead ||
            (cable->source->player.flags_e20 & 0x40) ||
            (cable->target && cable->target->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) ||
            (cable->can_detach && cable->source->player.pad->bound_pad && (cable->source->player.pad->bound_pad->paddata_db & 0x20))) {
            release = 1;
        } else {
            cable->can_detach = 1;
            count = 1;
            path[0] = cable->source->collision_position;
            if (!cable->target || !(cable->target->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || cable->target->dead) {
                release = 1;
            } else {
                if (cable->target->id == 0x2a) {
                    int last;
                    NUVEC *last_position;
                    if (cable->wrap_count == 0) {
                        int selected = 0;
                        float nearest = 1.0e9f;
                        for (i = 0; i < 4; i++) {
                            distance = NuVecDistSqr(&path[0], CABLE_LEG(cable, i), &delta);
                            if (distance < nearest) {
                                nearest = distance;
                                selected = i;
                            }
                        }
                        cable->wrap_indices[cable->wrap_count] = selected;
                        cable->wrap_count++;
                    }
                    last = cable->wrap_indices[cable->wrap_count - 1];
                    last_position = CABLE_LEG(cable, last);
                    if (cable->wrap_count > 1) {
                        int next;
                        int direction;
                        int angle;
                        int next_angle;
                        int turn;
                        NUVEC *next_position;
                        NUVEC *previous_position;
                        int previous = cable->wrap_indices[cable->wrap_count - 2];
                        if ((last + 1) % 4 == previous) {
                            next = (last + 3) % 4;
                            direction = -1;
                        } else {
                            next = (last + 1) % 4;
                            direction = 1;
                        }
                        next_position = CABLE_LEG(cable, next);
                        previous_position = CABLE_LEG(cable, previous);
                        NuVecSub(&delta, &path[0], CABLE_LEG(cable, last));
                        angle = NuAtan2D(delta.x, delta.z);
                        NuVecSub(&delta, next_position, last_position);
                        next_angle = NuAtan2D(delta.x, delta.z);
                        turn = NuAngSub(next_angle, angle) * direction;
                        if (cable->wrap_count < 15 && turn > 0) {
                            cable->wrap_indices[cable->wrap_count] = next;
                            cable->wrap_count++;
                            if (cable->wrap_count == 15) {
                                if (WORLD->level_idx == 0x47) {
                                    DeactivatePlayer(cable->target, 60.0f, NULL);
                                } else {
                                    DeactivatePlayer(cable->target, 30.0f, NULL);
                                }
                                PlaySfx("AT_AT_FALL", &cable->target->collision_position);
                                release = 1;
                            }
                        } else {
                            NuVecSub(&delta, last_position, previous_position);
                            next_angle = NuAtan2D(delta.x, delta.z);
                            if (NuAngSub(next_angle, angle) * direction < 0) {
                                cable->wrap_indices[cable->wrap_count] = 0xff;
                                cable->wrap_count--;
                            }
                        }
                    } else {
                        int next = (last + 1) % 4;
                        NUVEC *next_position = CABLE_LEG(cable, next);
                        NUVEC *opposite_position = CABLE_LEG(cable, (last + 2) % 4);
                        int previous = (last + 3) % 4;
                        NUVEC *previous_position = CABLE_LEG(cable, previous);
                        NUVEC *previous_opposite_position = CABLE_LEG(cable, (previous + 3) % 4);
                        if (XZLinesIntersect(&path[0], last_position, next_position, opposite_position, &along0, &along1)) {
                            cable->wrap_indices[cable->wrap_count] = next;
                            cable->wrap_count++;
                        } else if (XZLinesIntersect(&path[0], last_position, previous_position, previous_opposite_position, &along0,
                                                    &along1)) {
                            cable->wrap_indices[cable->wrap_count] = previous;
                            cable->wrap_count++;
                        }
                    }
                } else if (cable->target->id == 0x31) {
                    cable->target->player.character_context = 53;
                    cable->target->player.context_timer = 0.0f;
                }
                if (cable->wrap_count) {
                    for (i = cable->wrap_count - 1; i >= 0; i--) {
                        if (cable->target->character_model->points_of_interest[cable->wrap_indices[i]]) {
                            path[count] = *CABLE_LEG(cable, cable->wrap_indices[i]);
                            count++;
                            if (cable->target->id == 0x2a && i > 1) {
                                delta.x = 0.0f;
                                delta.y = (i - 1) * 0.02f;
                                delta.z = 0.0f;
                                NuVecMtxRotate(&delta, &delta,
                                               &cable->target->player.locator_matrices[atat_locators[cable->wrap_indices[i]]]);
                                NuVecAdd(&path[count - 1], &path[count - 1], &delta);
                            }
                        }
                    }
                } else {
                    path[1] = cable->target->collision_position;
                    count = 2;
                }
            }
            if (!release) {
                if (!(cable->source->character_data->game_character->flags & CHARACTER_GAME_CAN_DRAG_BOMBS)) {
                    release = 1;
                } else {
                    distance = NuVecDistSqr(&path[0], &path[1], &delta);
                    if (NewRayCast(&path[1], &delta, 0.0f, 0)) {
                        release = 1;
                        snapped = 1;
                    }
                }
            }
            if (!release) {
                int obstructed = 0;
                for (i = 0; i < HIGHGAMEOBJECT; i++) {
                    GAMEOBJECT *object = &Obj[i];
                    if (!(object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) ||
                        object->dead || (object->player.flags_e20 & 0x40) || (object->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                        continue;
                    }
                    if (object->id != 0x2a && object->id != 0x31 && object->id != 0xa0 && object->id != 0xe1) {
                        continue;
                    }
                    if (object->cable && (object->cable->target == cable->target || object->cable->target == cable->source)) {
                        continue;
                    }
                    if (object == cable->source || object == cable->target) {
                        continue;
                    }
                    float nearest = NuLineToPointDistSqrEx(&path[0], &path[1], &object->collision_position, &closest);
                    float range = object->bounds_half_height + object->bounds_radius;
                    if (nearest < range * range && closest.y < object->bounds_half_height + object->collision_position.y &&
                        closest.y > object->collision_position.y - object->bounds_half_height) {
                        offset.x = object->collision_position.x - closest.x;
                        offset.z = object->collision_position.z - closest.z;
                        range = object->bounds_radius;
                        if (offset.x * offset.x + offset.z * offset.z < range * range) {
                            obstructed = 1;
                            break;
                        }
                    }
                }
                if (obstructed) {
                    release = 1;
                    snapped = 1;
                } else {
                    if (cable->target && (cable->target->flags_1fc_word & APIOBJECT_FLAG_CHARACTER)) {
                        if (cable->target->id != 0x2a) {
                            cable->target->being_towed = 1;
                            AIScriptSetBaseScriptStateByName(&cable->target->ai_packet.processor, "BeingTowed");
                            cable->target->ai_packet.opponent = (APIOBJECT *)cable->source;
                            FaceOpponent(cable->target, &cable->source->collision_position);
                            if ((cable->target->flags_ef0 & 0x1000) && !(CInfo[cable->target->player.character_context].flags & 1)) {
                                cable->target->movement_facing_angle += 0x8000;
                            }
                            cable->target->ai_packet.speed = 1;
                            cable->target->flags_ef0 |= 0x1000;
                        }
                        if (distance > tow_length * tow_length) {
                            NuVecScale(&delta, &delta, FRAMETIME);
                            NuVecScale(&offset, &delta, targetmomf);
                            NuVecScale(&source_impulse, &delta, ownermomf);
                            if (cable->max_length == 1.0e9f && cable->target->id != 0x2a) {
                                offset.y = 0.0f;
                                NuVecAdd(&cable->target->velocity, &cable->target->velocity, &offset);
                                if (cable->total_length > tow_length) {
                                    cable->pull_time += FRAMETIME;
                                    cable->target->no_time_based_update = 1;
                                } else {
                                    cable->pull_time = 0.0f;
                                }
                                if ((cable->target->id == 0xa0 || cable->target->id == 0xe1) && cable->pull_time > 1.5f) {
                                    FUN_00409280(cable->target);
                                    release = 1;
                                }
                            }
                            NuVecSub(&cable->source->velocity, &cable->source->velocity, &source_impulse);
                        }
                    }
                    if (!release) {
                        cable->total_length = 0.0f;
                        if (cable->max_length == 1.0e9f) {
                            cable->point_count = count;
                            for (i = 0; i < count; i++) {
                                cable->points[i] = path[i];
                                if (i < count - 1) {
                                    cable->segment_lengths[i] = NuVecDist(&path[i + 1], &path[i], &delta);
                                    cable->total_length += cable->segment_lengths[i];
                                }
                            }
                        } else {
                            cable->max_length += FRAMETIME * cable_speed;
                            cable->points[0] = path[0];
                            float remaining = cable->max_length;
                            cable->point_count = 1;
                            for (i = 0; i < count - 1; i++) {
                                distance = NuVecDist(&path[i + 1], &path[i], &delta);
                                if (remaining >= distance) {
                                    cable->segment_lengths[i] = distance;
                                    cable->total_length += distance;
                                    cable->points[cable->point_count] = path[i + 1];
                                    remaining -= distance;
                                    cable->point_count++;
                                    if (i == count - 2) {
                                        cable->max_length = 1.0e9f;
                                        PlaySfx("TowCable_Latch", &path[i + 1]);
                                        if (cable->source && (cable->source->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                                            Done_AnyTowCable = 1;
                                        }
                                    }
                                } else {
                                    cable->segment_lengths[i] = remaining;
                                    cable->total_length += remaining;
                                    NuVecScale(&delta, &delta, NuFdiv(remaining, distance));
                                    NuVecAdd(&cable->points[cable->point_count], &cable->points[cable->point_count - 1], &delta);
                                    cable->point_count++;
                                    break;
                                }
                            }
                        }
                        if (cable->source && cable->target) {
                            for (i = 0; i < cable->point_count; i++) {
                                if (i) {
                                    cable->velocities[i] = cable->target->velocity;
                                } else {
                                    cable->velocities[i] = cable->source->velocity;
                                }
                            }
                        }
                    }
                }
            }
        }
        if (release) {
            cable->released = 1;
            if (cable->target) {
                cable->target->no_time_based_update = 0;
                cable->target->being_towed = 0;
            }
            if (snapped) {
                PlaySfx("TowCable_Snap", &cable->points[0]);
            } else {
                PlaySfx("TowCable_Detach", &cable->points[0]);
            }
            if (cable->source) {
                if (cable->source == player || cable->source == player2) {
                    GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
                }
            }
            if (cable->source && cable->source->cable == cable) {
                cable->source->cable = NULL;
                cable->source = NULL;
            }
            cable->target = NULL;
            cable->velocities[0].y = 0.0f;
        }
    }
}

extern "C" void DrawCables(void) {
    NUVTX_TC1 vertices[2];
    NUVEC step;
    NUVEC previous;
    NUVEC cursor;
    NUVEC endpoint;
    CABLE *cable;
    float height;
    float distance_along;
    float fraction;
    float subdivisions;
    float ground_start;
    float ground_end;
    float ground;
    float count;
    float step_length;
    float along;
    int index;
    int i;

    nsegments_drawn = 0;
    vertices[1].diffuse = vertices[0].diffuse = ExtrasCheats[4].on ? 0xff103f10 : 0xff000000;
    cable = g_unk03735fe0;
    for (index = 0; index < MAX_CABLES; index++, cable++) {
        if (!cable->active) {
            continue;
        }
        distance_along = 0.0f;
        height = cable->points[cable->point_count - 1].y - cable->points[0].y;
        if (cable->released) {
            cable->slack += cable_slack * FRAMETIME * slack_factor;
            if (cable->slack > cable_slack) {
                cable->slack = cable_slack;
            }
        } else if (cable->total_length >= tow_length) {
            cable->slack = 0.0f;
        } else {
            fraction = cable->total_length / tow_length;
            if (fraction > 1.0f) {
                fraction = 1.0f;
            }
            cable->slack = (1.0f - fraction) * cable_slack;
        }
        if (cable->slack == 0.0f) {
            for (i = 0; i < cable->point_count - 1; i++) {
                fraction = NuFdiv(distance_along, cable->total_length);
                vertices[0].pnt = cable->points[i];
                vertices[0].pnt.y = (fraction * height) + cable->points[0].y;
                distance_along += cable->segment_lengths[i];
                fraction = NuFdiv(distance_along, cable->total_length);
                vertices[1].pnt = cable->points[i + 1];
                vertices[1].pnt.y = (fraction * height) + cable->points[0].y;
                if (solid_cable) {
                    DrawRopeSingle(&vertices[0].pnt, &vertices[1].pnt, 1.0f, ropemtl, fraction, fraction, 10.0f, 5.0f);
                } else {
                    NuRndrLine3d(vertices, g_unk037106f0, NULL);
                }
            }
        } else {
            subdivisions = nsegments_per_unit * cable->total_length;
            endpoint = cable->points[0];
            endpoint.y = (0.0f * height) + cable->points[0].y;
            ground_end = GameShadow(NULL, &endpoint, 5.0f, -1);
            if (ground_end == 2000000.0f) {
                ground_end = endpoint.y;
            }
            for (i = 0; i < cable->point_count - 1; i++) {
                ground_start = ground_end;
                previous = endpoint;
                fraction = NuFdiv(distance_along + cable->segment_lengths[i], cable->total_length);
                endpoint = cable->points[i + 1];
                endpoint.y = (fraction * height) + cable->points[0].y;
                ground_end = GameShadow(NULL, &endpoint, 5.0f, -1);
                if (ground_end == 2000000.0f) {
                    ground_end = endpoint.y;
                }
                NuVecSub(&step, &endpoint, &previous);
                count = (float)ceil((double)(NuFdiv(cable->segment_lengths[i], cable->total_length) * subdivisions));
                step_length = NuFdiv(cable->segment_lengths[i], count);
                NuVecScale(&step, &step, NuFdiv(step_length, cable->segment_lengths[i]));
                cursor = previous;
                for (along = 0.0f; (along + step_length * 0.5f) < cable->segment_lengths[i]; along += step_length) {
                    vertices[0].pnt = cursor;
                    fraction = NuFdiv(distance_along + along, cable->total_length);
                    fraction = NU_SIN_LUT_F(fraction * 32768.0f) * cable->slack;
                    vertices[0].pnt.y -= fraction;
                    ground = NuFdiv(along, cable->segment_lengths[i]);
                    ground = (1.0f - ground) * ground_start + ground * ground_end + 0.05f;
                    if (vertices[0].pnt.y < ground) {
                        vertices[0].pnt.y = ground;
                    }
                    NuVecAdd(&cursor, &cursor, &step);
                    vertices[1].pnt = cursor;
                    fraction = NuFdiv(distance_along + along + step_length, cable->total_length);
                    if (fraction > 1.0f) {
                        fraction = 1.0f;
                    }
                    fraction = NU_SIN_LUT_F(fraction * 32768.0f) * cable->slack;
                    vertices[1].pnt.y -= fraction;
                    ground = NuFdiv(along + step_length, cable->segment_lengths[i]);
                    ground = (1.0f - ground) * ground_start + ground * ground_end + 0.05f;
                    if (vertices[1].pnt.y < ground) {
                        vertices[1].pnt.y = ground;
                    }
                    if (solid_cable) {
                        DrawRopeSingle(&vertices[0].pnt, &vertices[1].pnt, 1.0f, ropemtl, fraction, fraction, 10.0f, 5.0f);
                    } else {
                        NuRndrLine3d(vertices, g_unk037106f0, NULL);
                    }
                    nsegments_drawn++;
                }
                distance_along += cable->segment_lengths[i];
            }
        }
    }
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
